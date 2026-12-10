#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
checkpoint_zip.py (v1.0) — kullanıcı talimatı, oturum 10:
"her 10 dakikada bir GitHub'a checkpoint at: klasör açıp ZIP halinde,
 ZIP'in içinde kaynak kod C++ şeklinde + kaçıncı repoyu taradığın ve
 kalan repoları zip halinde. checkpoint1, checkpoint2 ... gidecek böyle.
 En son checkpoint kim onu da yaz. Her açtığında (döngü yeniden
 başladığında) hangi checkpoint'e kaldığına bak."

Akış:
  1. GitHub'taki CHECKPOINTS/ dizinini listele -> son checkpoint no
     (sandbox recycle olsa bile sıra numarası kaybolmaz).
  2. Yeni no = son + 1 (yoksa 1).
  3. captcha_data/thanos/checkpoints/checkpoint<N>/ oluştur:
       - thanos_fix kaynak kodu (C++ beslemesi: kb + solve) zip
       - status.json  -> kaçıncı repo'da kaldık (kuyruk indeksi), kanıt
                         sayıları, part bilgisi, önceki checkpoint
       - kalan_repos.txt -> o an işlenmemiş kuyruğun tamamı (list.txt
                         yerine txt: GitHub 100MB sınırına yaklaşmamak
                         için ilk 300.000 satır; tam sayı status.json'da)
  4. Tek zip: checkpoint<N>.zip -> GitHub CHECKPOINTS/ altına PUT.
  5. CHECKPOINTS/README.md güncelle: "en son checkpoint kim" (no, ts,
     repo, kanıt) — kullanıcı "en son checkpoint kim onu da yaz" dedi.

Watchdog bunu her 10 dakikada bir çağırır (eski build_kb+push yerine
onun da içinde): checkpoint = build_kb + cpp_feed + zip + push.
"""
import base64
import json
import os
import subprocess
import sys
import time
import urllib.request
import zipfile

ROOT = "/home/z/my-project"
REPO = "0xByteDeveloper/REPO_COLLECTION_AI"
BRANCH = "main"
TOKEN = open(f"{ROOT}/.ghtoken").read().strip()
HDR = {"Authorization": f"Bearer {TOKEN}",
       "Accept": "application/vnd.github+json",
       "User-Agent": "thanos-checkpoint"}
API = f"https://api.github.com/repos/{REPO}"
CKPT_DIR = f"{ROOT}/captcha_data/thanos/checkpoints"
REMOTE_DIR = "CHECKPOINTS"
HARVEST = f"{ROOT}/captcha_data/thanos/harvest"


def gh(url, data=None, method=None):
    req = urllib.request.Request(url, data=data, method=method, headers=HDR)
    with urllib.request.urlopen(req, timeout=120) as r:
        return json.load(r)


def last_checkpoint_no() -> int:
    """GitHub CHECKPOINTS/ dizininden son checkpoint numarası."""
    try:
        items = gh(f"{API}/contents/{REMOTE_DIR}?ref={BRANCH}")
        best = 0
        for it in items:
            name = it["name"]
            if name.startswith("checkpoint") and name[10:].split(".")[0].isdigit():
                best = max(best, int(name[10:].split(".")[0]))
        return best
    except urllib.error.HTTPError:
        return 0  # dizin yok -> 1'den başla


def queue_state():
    """Kuyruk + progress durumunu hesapla."""
    master = [json.loads(l) for l in open(f"{ROOT}/captcha_data/repos_master.jsonl")]
    done = set()
    try:
        done = set(json.load(open(f"{HARVEST}/progress.json")).get("done", []))
    except (OSError, json.JSONDecodeError):
        pass
    pending = [r["n"] for r in master if r["n"] not in done]
    # kaçıncı indekste kaldık: kuyruğun tamamı için son done'un konumu
    last_done_idx = 0
    names = [r["n"] for r in master]
    for i in range(len(names) - 1, -1, -1):
        if names[i] in done:
            last_done_idx = i
            break
    return master, done, pending, last_done_idx


def zip_source_code(path):
    """C++ besleme kaynak kodunu zip'e ekle: thanos_fix (motor + kb) ve
    THANOS_FIX_CPP_FEED (captcha_knowledge.inc)."""
    srcs = [
        (f"{ROOT}/THANOS_FIX/thanos_fix", "thanos_fix"),
        (f"{ROOT}/THANOS_FIX_CPP_FEED", "cpp_feed"),
    ]
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for base, arc in srcs:
            if not os.path.isdir(base):
                continue
            for dirpath, _dirs, files in os.walk(base):
                for fn in files:
                    if fn.startswith(".") or fn.endswith((".pyc", ".json.tmp")):
                        continue
                    fp = os.path.join(dirpath, fn)
                    if os.path.getsize(fp) > 40 * 1024 * 1024:
                        continue  # kb_techniques 25MB+ olabilir; deflate sonrası sığar
                    z.write(fp, os.path.join(arc, os.path.relpath(fp, base)))


def main():
    os.makedirs(CKPT_DIR, exist_ok=True)
    n = last_checkpoint_no() + 1
    master, done, pending, last_done_idx = queue_state()

    # -- yerel klasör: checkpoint<N> --
    cdir = os.path.join(CKPT_DIR, f"checkpoint{n}")
    os.makedirs(cdir, exist_ok=True)
    zip_path = os.path.join(CKPT_DIR, f"checkpoint{n}.zip")

    # zip: kaynak kod (C++ motor + kb + feed)
    zip_source_code(zip_path)

    # status.json: kaçıncı repo'da kaldık
    ev_count = 0
    kb_path = f"{HARVEST}/kb.sqlite"
    if os.path.exists(kb_path):
        import sqlite3
        try:
            db = sqlite3.connect(kb_path, timeout=30)
            ev_count = db.execute("SELECT COUNT(*) FROM evidence").fetchone()[0]
        except Exception:
            pass
    status = {
        "checkpoint": n,
        "ts": time.strftime("%Y-%m-%d %H:%M:%S UTC", time.gmtime()),
        "queue_total": len(master),
        "done_repos": len(done),
        "pending_repos": len(pending),
        "last_done_queue_index": last_done_idx,
        "last_repo": master[last_done_idx]["n"] if last_done_idx else None,
        "evidence_rows": ev_count,
        "pending_sample": pending[:50],
    }
    with open(os.path.join(cdir, "status.json"), "w") as f:
        json.dump(status, f, indent=1, ensure_ascii=False)

    # kalan_repos.txt: işlenmemiş kuyruk (GitHub boyut sınırı için sınırlı)
    with open(os.path.join(cdir, "kalan_repos.txt"), "w") as f:
        f.write(f"# kalan repo sayisi: {len(pending)} (tam liste degil, ilk 300k)\n")
        for p in pending[:300000]:
            f.write(p + "\n")

    # zip'e durum dosyalarını da ekle
    with zipfile.ZipFile(zip_path, "a", zipfile.ZIP_DEFLATED) as z:
        z.write(os.path.join(cdir, "status.json"), f"checkpoint{n}/status.json")
        z.write(os.path.join(cdir, "kalan_repos.txt"), f"checkpoint{n}/kalan_repos.txt")

    # -- GitHub'a PUT (sha gerekirse çöz) --
    size = os.path.getsize(zip_path)
    b64 = base64.b64encode(open(zip_path, "rb").read()).decode()
    msg = (f"checkpoint {n}: {len(done)} repo tarandi, {len(pending)} kalan "
           f"(queue idx {last_done_idx}) — {time.strftime('%H:%M UTC')}")
    remote_path = f"{REMOTE_DIR}/checkpoint{n}.zip"
    try:
        try:
            meta = gh(f"{API}/contents/{remote_path}?ref={BRANCH}")
            body = json.dumps({"message": msg, "content": b64,
                               "sha": meta["sha"], "branch": BRANCH}).encode()
        except urllib.error.HTTPError:
            body = json.dumps({"message": msg, "content": b64,
                               "branch": BRANCH}).encode()
        r = gh(f"{API}/contents/{remote_path}", data=body, method="PUT")
        ok = bool(r.get("content"))
    except Exception as e:  # noqa: BLE001
        print(f"checkpoint {n} PUSH FAIL: {e.__class__.__name__}: {e}")
        ok = False

    # -- CHECKPOINTS/README.md: "en son checkpoint kim" --
    try:
        readme = (
            f"# Checkpoint durumu\n\n"
            f"En son checkpoint: **checkpoint{n}**\n\n"
            f"- Zaman: {status['ts']}\n"
            f"- Taranan repo: {len(done)} · Kanıt satırı: {ev_count}\n"
            f"- Kalan kuyruk: {len(pending)} (toplam {len(master)})\n"
            f"- Son repo (queue index {last_done_idx}): {status['last_repo']}\n\n"
            f"Her checkpoint: kaynak kod (thanos_fix + C++ feed) + status.json "
            f"+ kalan repo listesi içeren zip'tir. Yeni oturum son numaradan devam eder.\n"
        )
        try:
            meta = gh(f"{API}/contents/{REMOTE_DIR}/README.md?ref={BRANCH}")
            body = json.dumps({"message": f"checkpoint {n}: README guncel",
                               "content": base64.b64encode(readme.encode()).decode(),
                               "sha": meta["sha"], "branch": BRANCH}).encode()
        except urllib.error.HTTPError:
            body = json.dumps({"message": f"checkpoint {n}: README ilk",
                               "content": base64.b64encode(readme.encode()).decode(),
                               "branch": BRANCH}).encode()
        gh(f"{API}/contents/{REMOTE_DIR}/README.md", data=body, method="PUT")
    except Exception as e:  # noqa: BLE001
        print(f"README FAIL: {e.__class__.__name__}")

    print(f"checkpoint {n}: zip {size//1024}KB, done={len(done)}, "
          f"pending={len(pending)}, idx={last_done_idx}, push={'ok' if ok else 'FAIL'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
