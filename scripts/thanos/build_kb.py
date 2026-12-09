#!/usr/bin/env python3
"""GOD MOD SSS TIER — KB builder.

Distills the harvest evidence (kb.sqlite) into the shipped knowledge base:

  thanos_fix/kb/kb_markers.json     — detection markers per family, each
                                      with a corpus evidence count
  thanos_fix/kb/kb_techniques.json  — technique table (implementation
                                      module + evidence counts + top repos)
  thanos_fix/kb/kb_endpoints.json   — solver-provider endpoints with
                                      evidence counts
  thanos_fix/kb/kb_stats.json       — sweep statistics for docs

Every KB entry carries `evidence` = number of repos where the signal was
seen live, so the detector can prefer high-evidence markers.
"""
import json
import os
import sqlite3
import time

ROOT = "/home/z/my-project"
HARVEST = f"{ROOT}/captcha_data/thanos/harvest"
KB_DB = f"{HARVEST}/kb.sqlite"
KB_OUT = f"{ROOT}/THANOS_FIX/thanos_fix/kb"
os.makedirs(KB_OUT, exist_ok=True)

# marker strings for detection, per family — these become detector rules
FAMILY_MARKERS = {
    "ddddocr":            ["ddddocr", "DdddOcr"],
    "geetest":            ["geetest", "gee-test", "gt.js", "极验"],
    "arkose":             ["arkose", "funcaptcha", "arkoselabs"],
    "datadome":           ["datadome", "__ddg", "ddg9"],
    "perimeterx":         ["perimeterx", "_pxhd", "human-security", "px-cdn"],
    "incapsula":          ["incapsula", "visid_incap", "incap_ses"],
    "kasada":             ["kasada", "kpsdk", "x-kpsdk-ct"],
    "awswaf":             ["awswaf", "aws-waf", "challenge.js"],
    "cloudflare_turnstile": ["challenges.cloudflare.com/turnstile",
                             "cf-turnstile", "turnstile.js"],
    "hcaptcha":           ["hcaptcha.com", "h-captcha", "hcaptcha"],
    "recaptcha":          ["google.com/recaptcha", "g-recaptcha",
                           "grecaptcha"],
    "mtcaptcha":          ["mtcaptcha", "mtcv1"],
    "friendly_captcha":   ["friendlycaptcha", "friendly-challenge",
                           "frc-captcha"],
    "keycaptcha":         ["keycaptcha"],
    "altcha":             ["altcha"],
    # --- GOD MOD v2 deep-pass families (harvested from top-100K sweep)
    "imperva":            ["imperva", "dxsecurity", "r3f"],
    "akamai_bmp":         ["_abck", "bmak", "akamai"],
    "shape_security":     ["shapesecurity", "shape-security"],
    "yundun":             ["yundun", "云盾"],
    "yidun":              ["yidun", "易盾"],
    "vaptcha":            ["vaptcha"],
    "dingxiang":          ["dingxiang", "顶象"],
    "tongdun":            ["tongdun", "同盾"],
    "recaptcha_v3":       ["grecaptcha.execute", "recaptcha/enterprise"],
    "geetest_v4":         ["geetest-v4", "gt4"],
    "cloudflare_challenge": ["cf-challenge", "__cf_chl", "challenge-platform"],
    "svg_captcha":        ["svg-captcha", "svgCaptcha"],
    "gif_captcha":        ["gif-captcha", "gifCaptcha"],
    "canvas_captcha":     ["canvas-captcha"],
    "captcha_generator":  ["captcha-generator", "captcha/gen"],
    "rapidocr":           ["rapidocr"],
    "tr_ocr":             ["trocr", "TrOCR"],
    "captcha_trainer":    ["captcha-trainer"],
    "muggle_ocr":         ["muggle-ocr"],
    "cnocr":              ["cnocr"],
    "slider_captcha":     ["slider", "jigsaw", "滑块"],
    "click_captcha":      ["点选", "文字点选", "click-captcha"],
    "rotate_captcha":     ["rotate-captcha", "旋转验证码", "rotcaptcha"],
    "audio_captcha":      ["audio-captcha", "语音验证码"],
    "math_captcha":       ["math-captcha", "计算验证码"],
    "chinese_ocr":        ["中文验证码", "汉字验证码"],
}

TECHNIQUE_MAP = {
    # signal -> (thanos_fix implementation, description)
    "template_match":     ("solve.slider.slide_match", "cv2.matchTemplate piece-on-background"),
    "absdiff":            ("solve.slider.slide_comparison", "absdiff two-frame gap location"),
    "canny":              ("solve.slider (edge variant)", "Canny edge template matching"),
    "sobel":              ("solve.slider.gap_from_gradient", "column Sobel energy notch detection"),
    "ssim":               ("solve.slider.refine_with_ssim", "windowed SSIM refinement (dual-mode)"),
    "orb":                ("solve.slider.gap_from_orb", "ORB feature matching fallback"),
    "hough":              ("solve.slider.gap_from_hough", "Hough vertical-line gap detection"),
    "morphology":         ("solve.slider.slide_comparison", "morphological cleanup of diff mask"),
    "contours":           ("solve.click.find_targets", "contour-based icon detection"),
    "otsu":               ("common.images", "Otsu binarization preprocessing"),
    "trajectory":         ("solve.slider.human_trajectory", "humanized slider trajectory"),
    "bezier":             ("browser.stealth.human_move", "bezier-arc mouse paths"),
    "ctc":                ("solve.ocr_engine.CustomOnnxOcr", "CTC greedy decoding for CRNN models"),
    "crnn":               ("solve.ocr_engine.CustomOnnxOcr", "CRNN ONNX inference hook"),
    "siamese":            ("solve.click (similarity hook)", "Siamese icon-similarity ranking"),
    "cnn":                ("solve.ocr_engine (onnxruntime)", "CNN inference via onnxruntime"),
    "pow_sha256":         ("solve.pow_solver.aws_waf", "sha256 leading-zero PoW"),
    "pow_scrypt":        ("solve.pow_solver (scrypt variant)", "scrypt memory-hard PoW"),
    "tls_impersonate":    ("transport.http_stealth.make_session", "curl_cffi TLS impersonation"),
    "patchright":         ("browser.stealth", "patchright patched-Playwright backend"),
    "camoufox":           ("browser.stealth", "camoufox anti-fp Firefox backend"),
    "undetected_chromedriver": ("browser.stealth", "undetected-chromedriver fallback"),
    "stealth_js":         ("browser.stealth.EVASION_JS", "stealth evasion script battery"),
    "webdriver_patch":    ("browser.stealth.EVASION_JS", "navigator.webdriver removal"),
    "route_fulfill":      ("browser.stealth.TurnstileWidgetSolver", "route.fulfill widget hosting"),
    "iframe_shadow":      ("browser.stealth.find_in_shadow_roots", "shadow-DOM piercing"),
    "proto_encode":       ("solve.crypto_kit.pb_encode_fields", "protobuf wire encoding"),
    "rsa_blob":           ("solve.crypto_kit.rsa_encrypt_pkcs1", "RSA PKCS1 blob encryption"),
    "rc4_stream":         ("solve.crypto_kit.rc4_crypt", "RC4 stream cipher payloads"),
    "ddddocr":            ("solve.ocr_engine (ddddocr backend)", "ddddocr ONNX OCR engine"),
    "har_replay":         ("browser.stealth (har replay)", "HAR capture replay"),
    "redis_cache":        ("server.app (state store)", "redis-backed session cache"),
    "sift":               ("solve.slider.gap_from_features", "SIFT feature matching"),
    "hough_circle":       ("solve.click.find_targets", "HoughCircles target detection"),
    "adaptive_thresh":    ("common.images", "adaptive thresholding"),
    "hmac_sign":          ("solve.crypto_kit", "HMAC request signing"),
    "aes_payload":        ("solve.crypto_kit", "AES payload decryption"),
    "chacha20":           ("solve.crypto_kit", "ChaCha20 stream payloads"),
    "jwt_session":        ("transport.http_stealth", "JWT session tokens"),
    "canvas_fingerprint": ("browser.stealth (fp spoof)", "canvas fingerprint spoofing"),
    "webgl_fingerprint":  ("browser.stealth (fp spoof)", "WebGL fingerprint spoofing"),
    "audio_fingerprint":  ("browser.stealth (fp spoof)", "audio context fingerprint spoofing"),
    "mouse_biometrics":   ("browser.stealth.human_move", "humanized mouse biometrics"),
    "touch_biometrics":   ("browser.stealth.human_move", "touch event biometrics"),
    "device_fp_js":       ("browser.stealth.EVASION_JS", "fingerprint.js countermeasures"),
    "headless_detect":    ("browser.stealth", "headless detection evasion"),
    "proxy_rotate":       ("transport.http_stealth", "proxy pool rotation"),
    "cdp_protocol":       ("browser.stealth", "raw CDP automation"),
    "beam_decode":        ("solve.ocr_engine", "beam-search CTC decoding"),
    "resnet_backbone":    ("solve.rotation (RotNet)", "ResNet angle backbone"),
    "img_denoise":        ("common.images", "noise removal preprocessing"),
    "img_threshold":      ("common.images", "binarization preprocessing"),
    "pow_hashcash":       ("solve.pow_solver", "hashcash proof-of-work"),
    "pow_v2_sha3":        ("solve.pow_solver", "keccak/sha3 PoW variant"),

    "onnxruntime":        ("solve.ocr_engine", "direct onnxruntime inference"),
    "opencv":             ("solve.slider + solve.click + solve.rotation", "OpenCV CV core"),
    "rotatenet":          ("solve.rotation", "RotNet ResNet angle regression"),
    "tesseract":          ("solve.ocr_engine (tesseract fallback)", "pytesseract fallback OCR"),
    "easyocr":            ("solve.ocr_engine (easyocr fallback)", "easyocr fallback OCR"),
    "paddleocr":          ("solve.ocr_engine (paddle fallback)", "paddleocr fallback OCR"),
}


# mined class/function-name markers (JOB Vn+1) — observed in >=15 repos,
# noise-filtered (jQuery/Vue internals, school-select systems removed)
MINED_FUNC_MARKERS = {
    "solver_class":      ["class Solver", "CaptchaSolver", "def solve(",
                          "async def solve", "solve_captcha"],
    "captcha_service":   ["CaptchaService", "get_captcha", "new_captcha",
                           "refresh_captcha", "captcha_required"],
    "challenge_flow":    ["class Challenge", "initChallenge",
                           "challenge_token", "verify_challenge"],
    "crypto_helpers":    ["aes_encrypt", "aes_decrypt", "EncryptCookies",
                           "get_encrypted_password", "getEncryptedPassword"],
    "tracker_biometrics": ["ScrollTracker", "track_mouse", "gesture_track",
                            "humanize", "humanized_move"],
    "solver_state":      ["SolverParameter", "SolverState",
                          "solver_config", "solver_timeout"],
    "fingerprint_class": ["FingerprintEntry", "fingerprintjs",
                          "device_fingerprint", "fp_collect"],
    "predictor_class":   ["class Predictor", "def predict(", "inference",
                          "run_inference", "model_predict"],
}

ENDPOINT_MAP = {
    "twocaptcha":         ["https://2captcha.com/in.php", "https://2captcha.com/res.php"],
    "anticaptcha":        ["https://api.anti-captcha.com/createTask",
                           "https://api.anti-captcha.com/getTaskResult"],
    "capmonster":         ["https://api.capmonster.cloud/createTask",
                           "https://api.capmonster.cloud/getTaskResult"],
    "capsolver":          ["https://api.capsolver.com/createTask",
                           "https://api.capsolver.com/getTaskResult"],
    "yescaptcha":         ["https://api.yescaptcha.com/createTask",
                           "https://api.yescaptcha.com/getTaskResult"],
    "nopecha":            ["https://api.nopecha.com/token/",
                           "https://api.nopecha.com/ocr/"],
    "ezcaptcha":          ["https://api.ez-captcha.com/createTask",
                           "https://api.ez-captcha.com/getTaskResult"],
    "deathbycaptcha":     ["http://api.dbcapi.me/api/captcha"],
    # v2.2.2 (JOB Vn+2): corpus-mined providers (evidence-verified)
    "nocaptchaai":        ["https://token.nocaptchaai.com/token",
                           "https://manage.nocaptchaai.com/api/"],
    "solvecaptcha":       ["https://api.solvecaptcha.com/"],
    "endpoints":          [],   # generic createTask pattern
}


def main():
    db = sqlite3.connect(KB_DB, timeout=60)
    db.row_factory = sqlite3.Row

    # signal -> (repo count, top example repos)
    sig_stats = {}
    for row in db.execute("""
        SELECT signal, COUNT(DISTINCT repo) AS repos
        FROM evidence GROUP BY signal ORDER BY repos DESC
    """):
        sig_stats[row["signal"]] = row["repos"]
    top_repos = {}
    for sig in sig_stats:
        rows = db.execute(
            "SELECT DISTINCT repo FROM evidence WHERE signal=? LIMIT 5",
            (sig,)).fetchall()
        top_repos[sig] = [r["repo"] for r in rows]

    # --- markers ------------------------------------------------------
    markers = {}
    for fam, marks in FAMILY_MARKERS.items():
        ev = sig_stats.get(fam, 0)
        markers[fam] = {
            "markers": marks,
            "evidence_repos": ev,
            "example_repos": top_repos.get(fam, []),
        }

    # --- techniques ---------------------------------------------------
    techniques = {}
    for sig, (impl, desc) in TECHNIQUE_MAP.items():
        techniques[sig] = {
            "implementation": impl,
            "description": desc,
            "evidence_repos": sig_stats.get(sig, 0),
            "example_repos": top_repos.get(sig, []),
        }
    # families without a fixed mapping still recorded for coverage stats
    for sig in sig_stats:
        if sig not in techniques and sig not in FAMILY_MARKERS \
                and not sig.startswith("prov_"):
            techniques[sig] = {
                "implementation": "(harvest observation)",
                "description": "signal observed in corpus",
                "evidence_repos": sig_stats[sig],
                "example_repos": top_repos.get(sig, []),
            }

    # --- mined func markers (Vn+1) --------------------------------------
    for fam, marks in MINED_FUNC_MARKERS.items():
        key = f"mined_{fam}"
        if key not in markers:
            markers[key] = {
                "markers": marks,
                "evidence_repos": sum(sig_stats.get(m, 0) for m in marks
                                      if m in sig_stats) or
                                 sig_stats.get(fam, 0),
                "example_repos": [],
                "source": "func-name mining (Vn+1)",
            }

    # --- endpoints ------------------------------------------------------
    endpoints = {}
    for prov, urls in ENDPOINT_MAP.items():
        endpoints[prov] = {
            "urls": urls,
            "evidence_repos": sig_stats.get(prov, 0),
            "example_repos": top_repos.get(prov, []),
        }

    # --- stats ----------------------------------------------------------
    total_ev = db.execute("SELECT COUNT(*) c FROM evidence").fetchone()["c"]
    n_repos = db.execute(
        "SELECT COUNT(DISTINCT repo) c FROM evidence").fetchone()["c"]
    stats = {
        "built_at": time.time(),
        "evidence_rows": total_ev,
        "repos_with_signals": n_repos,
        "distinct_signals": len(sig_stats),
        "top_signals": dict(list(sig_stats.items())[:20]),
    }
    # add sweep progress if state exists
    state_p = f"{HARVEST}/progress.json"
    if os.path.exists(state_p):
        st = json.load(open(state_p))
        stats["sweep"] = {
            "processed_total": st.get("processed_total", 0),
            "done_repos": len(st.get("done", [])),
            "stat": st.get("stat", {}),
        }

    # events-based count is the live truth while running
    ev_p = f"{HARVEST}/events.jsonl"
    if os.path.exists(ev_p):
        n = 0
        with open(ev_p) as f:
            for _ in f:
                n += 1
        stats["sweep"] = stats.get("sweep", {})
        stats["sweep"]["events_total"] = n

    json.dump(markers, open(f"{KB_OUT}/kb_markers.json", "w"), indent=1)
    json.dump(techniques, open(f"{KB_OUT}/kb_techniques.json", "w"), indent=1)
    json.dump(endpoints, open(f"{KB_OUT}/kb_endpoints.json", "w"), indent=1)
    json.dump(stats, open(f"{KB_OUT}/kb_stats.json", "w"), indent=1)

    print(f"KB built: {len(markers)} families, {len(techniques)} techniques, "
          f"{len(endpoints)} providers")
    print(f"evidence rows: {total_ev}, repos with signals: {n_repos}")
    print("top signals:", list(sig_stats.items())[:8])


if __name__ == "__main__":
    main()
