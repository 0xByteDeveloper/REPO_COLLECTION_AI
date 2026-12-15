#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""recaptcha-merge — yerel sürücü (eklentisiz mod).

sexfrance/yfe404/daoischain turlarında çalışan zincirin birleşimi:

  * tarayıcı: Playwright Chromium (gerçek Chrome varsa CHROME_PATH)
  * görünür mod + Xvfb şart (headless = anında `doscaptcha` duvarı;
    test turlarında ölçüldü)
  * MP3 indirme: tarayıcı-içi fetch (daoischain tekniği) — Python
    `requests.get` 2026'da 0 bayt döndürüyor
  * tanıma: stt_engines.transcribe (4 motorlu fallback zinciri)
  * normalize: noktalama sil + lowercase (daoischain'in normalize adımı)

DrissionPage (sarperavci) yolu sandbox'ta WebSocket 404 veriyor
(bilinen tuzak: `--headless=new` + WS), bu yüzden sürücü Playwright
tabanlıdır; DOM mantığı aynıdır.

Kullanım (server üzerinden):
    POST /solve_page {"url": "https://www.google.com/recaptcha/api2/demo",
                      "proxy": "socks5://127.0.0.1:1080"}
"""

from __future__ import annotations

import logging
import os
import subprocess
import time

log = logging.getLogger("local_solver")

CHROME_CANDIDATES = [
    os.environ.get("CHROME_PATH", ""),
    "/home/z/.browser-stealth/chrome-opt/opt/google/chrome/chrome",
    "/home/z/.cache/ms-playwright/chromium-1200/chrome-linux64/chrome",
    "/usr/bin/google-chrome",
    "/usr/bin/chromium",
]

XVFB_DISPLAY = os.environ.get("XVFB_DISPLAY", ":99")


def _pick_chrome() -> str | None:
    for path in CHROME_CANDIDATES:
        if path and os.path.exists(path):
            return path
    return None


def _ensure_xvfb():
    """Görünür tarayıcı için sanal ekran (yoksa başlat)."""
    display = os.environ.get("DISPLAY", "")
    if display.startswith(":") and os.path.exists(
            f"/tmp/.X11-unix/X{display[1:]}"):
        return  # zaten var
    if not os.path.exists(f"/tmp/.X11-unix/X{XVFB_DISPLAY[1:]}"):
        subprocess.run(
            ["Xvfb", XVFB_DISPLAY, "-screen", "0", "1280x720x24"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            start_new_session=True)
        time.sleep(1.5)
    os.environ["DISPLAY"] = XVFB_DISPLAY


class LocalSolver:
    """Playwright tabanlı otonom reCAPTCHA v2 ses çözücü."""

    def __init__(self):
        self.driver = None

    # ------------------------------------------------------ sürücü kurulumu

    def _start(self, proxy: str | None = None):
        from playwright.sync_api import sync_playwright
        chrome = _pick_chrome()
        args = ["--no-sandbox", "--disable-dev-shm-usage",
                "--window-size=1280,900", "--no-first-run"]
        if proxy:
            args.append(f"--proxy-server={proxy}")
        self._pw = sync_playwright().start()
        self.driver = self._pw.chromium.launch(
            headless=False,  # headless = duvar; Xvfb'de görünür koşar
            executable_path=chrome,
            args=args)

    # ------------------------------------------------------ sayfa sürüşü

    def solve(self, url: str, engine: str | None = None,
              language: str = "en", proxy: str | None = None,
              max_attempts: int = 3) -> dict:
        """Uçtan uca: sayfayı aç, checkbox, audio, indir, tanı, doğrula.

        Dönüş: {"success", "token", "transcript", "engine", "elapsed_ms"}
        """
        import stt_engines
        _ensure_xvfb()
        self._start(proxy=proxy)
        page = self.driver.new_page()
        t0 = time.time()
        try:
            page.goto(url, wait_until="domcontentloaded")
            page.wait_for_timeout(3000)

            # 1) checkbox (sarperavci/yfe404 yolu)
            anchor = page.frame_locator(
                "iframe[title='reCAPTCHA']").first
            anchor.locator("#recaptcha-anchor").click(timeout=10000)
            page.wait_for_timeout(1800)

            if self._is_solved(page):
                return self._result(True, None, None, None, t0)

            # 2) bframe'de audio'ya geç (dao/yfe404 yolu)
            bframe = page.frame_locator(
                "iframe[src*='recaptcha/api2/bframe']").first
            bframe.locator("#recaptcha-audio-button").click(timeout=10000)
            page.wait_for_timeout(2500)

            if self._is_detected(page):
                raise RuntimeError(
                    "audio açılışında duvar ('Try again later') — IP'yi "
                    "değiştirin (WARP: warp_vpn.py serve 1080) veya ~5 dk "
                    "soğuma bekleyin")

            transcript = token = used = None
            for attempt in range(max_attempts):
                # her denemede taze locator (bframe yanlış cevaptan sonra
                # kendini yeniden yükler — bayat referans click timeout'u verir)
                bframe = page.frame_locator(
                    "iframe[src*='recaptcha/api2/bframe']").first
                # 3) MP3'ü tarayıcı-içi fetch ile al
                audio_src = bframe.locator("#audio-source").get_attribute(
                    "src", timeout=10000)
                mp3_b64 = self._browser_fetch_b64(page, audio_src)

                # 4) tanıma (4 motorlu fallback)
                t = stt_engines.transcribe_from_b64(
                    mp3_b64, engine=engine, language=language)
                transcript, used = t["normalized"], t["engine"]
                log.info("deneme %d: %r (%s)", attempt + 1, transcript, used)

                # 5) gir + doğrula (yfe404 retry deseni)
                # bframe'de playwright click bazen kilitlenir; JS ile doldur
                # + event tetikle (content.js'in aynı deseni)
                bframe.locator("#audio-response").wait_for(
                    state="visible", timeout=10000)
                self._js_fill(page, transcript)
                page.wait_for_timeout(400)
                bframe.locator(
                    "#recaptcha-verify-button").evaluate(
                        "el => el.click()")
                page.wait_for_timeout(2200)

                if self._is_solved(page):
                    token = page.evaluate(
                        """() => document.querySelector(
                            '#recaptcha-token')?.value""")
                    # anchor frame'de değil ana dokümanda olabilir
                    if not token:
                        for fr in page.frames:
                            token = fr.evaluate(
                                "() => document.querySelector("
                                "'#recaptcha-token')?.value") or None
                            if token:
                                break
                    return self._result(True, token, transcript, used, t0)
                if self._is_detected(page):
                    raise RuntimeError(
                        "doğrulama duvarı — IP'yi değiştirin veya bekleyin")
                page.wait_for_timeout(800)

            return self._result(False, None, transcript, used, t0)
        finally:
            try:
                self.driver.close()
                self._pw.stop()
            except Exception:
                pass

    # ------------------------------------------------------ tarayıcı içi

    def _js_fill(self, page, text: str):
        """#audio-response kutusunu JS ile doldur (bframe'de playwright
        click/fill bazen kilitleniyor — event tetikleme daha güvenilir)."""
        for fr in page.frames:
            if "bframe" in (fr.url or ""):
                fr.evaluate(
                    """(text) => {
                        const el = document.querySelector('#audio-response');
                        if (!el) return false;
                        el.focus();
                        el.value = '';
                        for (const ch of text) {
                            el.value += ch;
                            el.dispatchEvent(new KeyboardEvent(
                                'keydown', {key: ch, bubbles: true}));
                        }
                        el.dispatchEvent(new Event('input', {bubbles: true}));
                        el.dispatchEvent(new KeyboardEvent(
                            'keyup', {bubbles: true}));
                        return true;
                    }""", text)
                return
        raise RuntimeError("bframe bulunamadı (JS doldurma)")

    def _browser_fetch_b64(self, page, url: str) -> str:
        """daoischain tekniği: tarayıcı bağlamından fetch(credentials) —
        TLS parmak izi/çerezler sayfayla eşleşir, duvarı aşan tek yol."""
        b64 = page.evaluate(
            """async (url) => {
              const r = await fetch(url, {credentials: 'include'});
              if (!r.ok) return 'ERR:' + r.status;
              const buf = await r.arrayBuffer();
              const bytes = new Uint8Array(buf);
              let bin = '';
              for (let i = 0; i < bytes.length; i++)
                  bin += String.fromCharCode(bytes[i]);
              return btoa(bin);
            }""", url)
        if not isinstance(b64, str) or b64.startswith("ERR:"):
            raise RuntimeError(f"tarayıcı-içi indirme hatası: {b64!r}")
        return b64

    def _is_solved(self, page) -> bool:
        try:
            for fr in page.frames:
                if "recaptcha" in (fr.url or ""):
                    ok = fr.evaluate(
                        "() => !!document.querySelector("
                        "'.recaptcha-checkbox-checkmark[style*=display]')")
                    if ok:
                        return True
            return False
        except Exception:
            return False

    def _is_detected(self, page) -> bool:
        try:
            for fr in page.frames:
                if "bframe" in (fr.url or ""):
                    txt = fr.evaluate("() => document.body.innerText")
                    if "Try again later" in (txt or ""):
                        return True
            return False
        except Exception:
            return False

    def _result(self, ok, token, transcript, engine, t0) -> dict:
        return {
            "type": "solve_page_result",
            "success": ok,
            "token": token,
            "transcript": transcript,
            "engine": engine,
            "elapsed_ms": int((time.time() - t0) * 1000),
        }
