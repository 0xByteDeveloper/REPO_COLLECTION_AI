#!/usr/bin/env python3
"""C++ besleme köprüsü (v2.4): kb.sqlite -> UnpackerList/DEV_PLUS/knowledge/
captcha_knowledge.inc

Kullanıcı hedefi: "repoları indir, tek tek analiz et, algoritmayı/kodları
öğren, C++ projemizi besle" — bu betik analiz birikimini THANOS_PLUS
HARDCORE FULL_CPP (GOD MOD SSS TIER) projesinin bilgi tabanına aktarır:

- KFamily: captcha ailesi tespit katalogu (marker regex + örnek kanıt
  satırı provenance'ı ile — C++ tarafında sss/tarama çıktıları "hangi
  deponun hangi satırından" yazabilir)
- KTechnique: teknik/algörithma envanteri (kategori, isim, kanıt sayısı,
  örnek bağlam) — solve/ motorlarının yol haritası
- KProvider: çözücü servis envanteri (endpoint + istemci repos)
- KBStats: derleme zamanı sayaçları

Format birebir tool_inventory.inc düzeninde (KTool tablosu gibi);
C++ tarafında #include "knowledge/captcha_knowledge.inc" ile bağlanır.
Provenance formatı: repo:file:line | matched-line-excerpt
"""
from __future__ import annotations

import json
import os
import sqlite3
import time

ROOT = "/home/z/my-project"
HARVEST = f"{ROOT}/captcha_data/thanos/harvest"
KB = f"{HARVEST}/kb.sqlite"
OUT = (f"{ROOT}/THANOS_FIX_CPP_FEED/captcha_knowledge.inc")
REMOTE_DIR = "UnpackerList/DEV_PLUS/knowledge"

# aile -> (marker regex stringi C++'a taşınabilir düz metin, rol)
FAMILY_META = {
    "recaptcha": ("recaptcha|grecaptcha", "Google reCAPTCHA v2/v3/Enterprise"),
    "hcaptcha": ("hcaptcha|h-captcha", "hCaptcha"),
    "turnstile": ("turnstile|challenges.cloudflare.com", "Cloudflare Turnstile"),
    "funcaptcha": ("funcaptcha|arkose", "Arkose Labs FunCaptcha"),
    "geetest": ("geetest|gt4?.geetest.com", "GeeTest v3/v4"),
    "datadome": ("datadome", "DataDome"),
    "akamai_bmp": ("bmak|_abck", "Akamai Bot Manager"),
    "perimeterx": ("perimeterx|px-captcha|_pxhd", "PerimeterX/HUMAN"),
    "kasada": ("kasada|kpsdk", "Kasada"),
    "imperva": ("imperva|incapsula|distil", "Imperva/Incapsula"),
    "yidun": ("yidun|cstaticdun.126.net", "NetEase Yidun"),
    "slider_captcha": ("slider.*captcha|jigsaw.*captcha", "Slider/Jigsaw"),
    "rotate_captcha": ("rotate.*captcha|rotational.*captcha", "Rotasyon"),
    "math_captcha": ("math.*captcha|arithmetic.*captcha", "Matematik"),
    "text_captcha": ("text-based.?captcha|ascii.?captcha", "Metin tabanlı"),
    "friendly_captcha": ("friendly.?captcha", "Friendly Captcha"),
    "mtcaptcha": ("mtcaptcha", "MT Captcha"),
    "keycaptcha": ("keycaptcha", "KeyCaptcha"),
}

TECH_ROLES = {
    "char_rnn": "karakter-dizi OCR (RNN/LSTM/CRNN)",
    "attention": "transformer/attention tabanlı OCR",
    "ctc_loss": "CTC kaybıyla hizasız eğitim",
    "ocr_engine": "OCR motoru (tesseract/easyocr/paddle)",
    "freq_domain": "frekans-domain analizi (FFT/spektrogram)",
    "mfcc": "ses captcha MFCC özniteliği",
    "template_match": "şablon eşleme",
    "contour": "kontur/şekil analizi",
    "hough": "Hough dönüşümü (çizgi/daire)",
    "otsu": "Otsu eşikleme",
    "binarize": "ikilileştirme",
    "denoise": "gürültü temizleme",
    "skel": "iskeletleştirme/morfoloji",
    "char_segment": "karakter segmentasyonu",
    "mouse_biometrics": "fare hareket biyometrisi üretimi",
    "trajectory": "insan-benzeri yörünge üretimi",
    "bezier": "Bezier eğri yörüngeleri",
    "har_replay": "HAR kaydı yeniden oynatma",
    "rsa_blob": "RSA anahtar-blob imzalama",
    "lsb_extract": "LSB steganografi çözümü",
    "watermark": "DWT/DCT filigran analizi",
    "image_hash": "algısal hash (phash/dhash)",
    "gan_gen": "GAN tabanlı üretim/saldırı",
    "diffusion": "difüzyon tabanlı üretim",
    "adversarial_patch": "adversarial patch saldırısı",
    "evasion_attack": "model kaçınma saldırısı",
    "headless_detect": "headless tarayıcı tespiti/kaçınma",
    "cdp_protocol": "Chrome DevTools Protocol kontrolü",
    "webgl_fingerprint": "WebGL parmak izi",
    "canvas_noise": "canvas parmak izi gürültüsü",
    "proxy_rotate": "proxy rotasyonu",
    "wasm_parse": "WASM ayrıştırma",
    "sig_reverse": "imza tersine mühendislik",
}


def esc(s: str) -> str:
    return (s or "").replace("\\", "\\\\").replace('"', '\\"')[:110]


def main():
    db = sqlite3.connect(KB, timeout=60)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)

    # --- teknik envanteri: kanıt sayısına göre sıralı -------------------
    # gerçek şema: evidence(repo, band, signal, detail, weight)
    # band 'S' = sinyal kanıtı, 'A' = algoritma kanıtı
    tech_rows = db.execute(
        """SELECT signal, COUNT(*) hits, COUNT(DISTINCT repo) repos
           FROM evidence WHERE band IN ('S','A')
           GROUP BY signal ORDER BY hits DESC""").fetchall()

    # her teknik için bir örnek provenance (detail zaten repo:file:line | satır)
    prov = {}
    for (sig,) in db.execute("SELECT DISTINCT signal FROM evidence").fetchall():
        r = db.execute(
            """SELECT detail FROM evidence WHERE signal=?
               AND detail IS NOT NULL AND detail != '' LIMIT 1""",
            (sig,)).fetchone()
        if r and r[0]:
            prov[sig] = r[0]

    # --- aile kanıtları ---------------------------------------------------
    fam_stats = {}
    for fam in FAMILY_META:
        n = db.execute(
            "SELECT COUNT(*) FROM evidence WHERE signal=?",
            (fam,)).fetchone()[0]
        fam_stats[fam] = n

    # --- sağlayıcılar -----------------------------------------------------
    prov_rows = db.execute(
        """SELECT signal, COUNT(*) FROM evidence
           WHERE signal IN ('twocaptcha','anticaptcha','capmonster',
               'capsolver','yescaptcha','nopecha','ezcaptcha',
               'deathbycaptcha','nocaptchaai','solvecaptcha')
           GROUP BY signal ORDER BY 2 DESC""").fetchall()

    total_ev = db.execute("SELECT COUNT(*) FROM evidence").fetchone()[0]
    total_repos = db.execute(
        "SELECT COUNT(DISTINCT repo) FROM evidence").fetchone()[0]

    # --- .inc yaz ----------------------------------------------------------
    now = time.strftime("%Y-%m-%d %H:%M UTC")
    with open(OUT, "w") as f:
        f.write(f"""// ============================================================================
// THANOS_FIX captcha_knowledge.inc — ÜRETİLDİ (build_cpp_feed.py) {now}
// Kaynak: kb.sqlite hasadı — {total_ev:,} kanıt satırı, {total_repos:,} sinyal-taşıyan repo
// Her kaydın provenance'ı hasadın gerçek satırından gelir
// (repo:file:line | eşleşen satır). C++ tarafında sss/tarama çıktıları
// bu tablolardan "hangi deponun hangi satırından" yazar.
// ============================================================================
#pragma once
#include <cstddef>

namespace thanos {{ namespace captcha {{

struct KFamily {{ const char* id; const char* pattern; const char* role;
                 int evidence; }};

static const KFamily kFamilies[] = {{
""")
        for fam, (pat, role) in FAMILY_META.items():
            f.write(f'    {{ "{fam}", "{esc(pat)}", "{esc(role)}", '
                    f'{fam_stats.get(fam, 0)} }},\n')
        f.write("""
};

struct KTechnique { const char* id; const char* role; int hits; int repos;
                    const char* provenance; };

static const KTechnique kTechniques[] = {
""")
        for sig, hits, repos in tech_rows[:400]:
            role = TECH_ROLES.get(sig, "-")
            p = prov.get(sig, "-")
            f.write(f'    {{ "{esc(sig)}", "{esc(role)}", {hits}, {repos}, '
                    f'"{esc(p)}" }},\n')
        f.write("""
};

struct KProvider { const char* id; int evidence; };

static const KProvider kProviders[] = {
""")
        for sig, n in prov_rows:
            f.write(f'    {{ "{esc(sig)}", {n} }},\n')
        f.write(f"""
}};

// derleme-zamanı sayaçları
constexpr std::size_t kEvidenceRows = {total_ev};
constexpr std::size_t kReposWithSignals = {total_repos};

}}  // namespace captcha
}}  // namespace thanos
""")

    n_tech = min(len(tech_rows), 400)
    print(f"captcha_knowledge.inc: {len(FAMILY_META)} aile, "
          f"{n_tech} teknik, {len(prov_rows)} servis → {OUT}")


if __name__ == "__main__":
    main()
