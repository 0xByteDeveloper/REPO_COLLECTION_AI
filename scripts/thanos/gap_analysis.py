#!/usr/bin/env python3
"""Gap analysis: corpus signals vs THANOS_FIX v1.0 coverage.

Outputs the concrete v1.1 integration list with per-signal repo counts,
plus the top repos per missing technique for reference mining.
"""
import json
from collections import defaultdict

THANOS = "/home/z/my-project/captcha_data/thanos"
sigs = json.load(open(f"{THANOS}/analysis_signals.json"))

# v1.0 coverage: techniques already implemented
COVERED = {
    # cv
    "template_match", "canny_edges", "sobel_gradient", "absdiff_frames",
    "morphology", "contour_detect", "threshold_otsu", "alpha_crop",
    "warp_affine", "resize_interp", "nms", "ddddocr", "onnx_runtime",
    "pretrained_ocr", "resnet", "cnn_model",
    # crypto
    "aes_gcm", "sha256_pow", "scrypt_pow", "hashcash", "hmac_sign",
    "md5_checksum", "murmurhash",
    # stealth
    "webdriver_hide", "webgl_spoof", "useragent_pool", "headless_flag",
    "navigator_props", "undetected_chromedriver", "patchright", "camoufox",
    # flow
    "route_fulfill", "challenge_click", "token_harvest", "callback_hook",
    "mouse_steps", "wait_selector", "retry_ladder", "session_cookies",
    "iframe_switch",
    # transport
    "tls_impersonate", "header_sec_ch", "requests_session",
    # provider
    "twocaptcha", "anticaptcha", "capmonster", "yescaptcha", "endpoint_task",
    # detect
    "sitekey_extract", "dom_marker_scan", "response_code_check",
    "challenge_marker", "header_marker", "captcha_classify",
}

# what v1.0 is missing -> v1.1 integration plan
PLAN = {
    "cookie_marker":        "detector: cookie-based wall detection (__ddg/datadome/_pxhd/visid_incap/incap_ses)",
    "fingerprint_spoof":    "stealth: coordinated fingerprint injection (canvas+audio+fonts+screen)",
    "canvas_noise":         "stealth: canvas toDataURL noise hook",
    "audio_fp_spoof":       "stealth: AudioContext fingerprint spoof",
    "font_enumeration":     "stealth: font enumeration counter",
    "screen_spoof":         "stealth: screen property spoofing",
    "worker_context":       "stealth: Service Worker context tricks",
    "notification_perms":   "stealth: permissions query normalization (v1.0 partial)",
    "proxy_rotation":       "transport: proxy pool rotation helper",
    "rate_limit_dodge":     "transport: 429/Retry-After backoff strategy",
    "websocket":            "transport: websocket challenge channel support",
    "dns_over_https":       "transport: DoH resolution helper",
    "mouse_bezier":         "flow: bezier-curve human mouse paths",
    "drag_simulation":      "flow: full drag sequences (down/move/up with jitter)",
    "keyboard_events":      "flow: human typing with delays",
    "iframe_shadow_dom":    "flow: shadow DOM piercing selectors",
    "audio_download":       "audio: challenge download flow + vosk/whisper backends",
    "ssim_compare":         "slider: SSIM gap refinement pass",
    "orb_features":         "slider: ORB feature matching fallback",
    "hough_transform":      "slider: Hough line gap detection variant",
    "flood_fill":           "cv: flood-fill segmentation for icon captchas",
    "color_histogram":      "click: color histogram icon matching",
    "harris_corners":       "cv: corner-based piece alignment",
    "siamese_similarity":   "click: Siamese network similarity ranking hook",
    "crnn_ctc":             "ocr: CRNN/CTC model hook (captcha_trainer lineage)",
    "char_embedding":       "ocr: charset embedding config for custom models",
    "lstm_rnn":             "ocr: RNN head for long charsets",
    "quantization":         "ml: ONNX int8 quantized inference hook",
    "protobuf_encode":      "crypto: protobuf payload encoder (arkose/px)",
    "jwt_decode":           "crypto: JWT challenge token inspection",
    "rsa_encrypt":          "crypto: RSA public-key encryption (arkose blobs)",
    "rc4":                  "crypto: RC4 challenge payload decrypt",
    "msgpack":              "crypto: msgpack payload encode/decode",
    "capsolver":            "provider: CapSolver adapter",
    "nopecha":              "provider: NopeCHA adapter",
    "deathbycaptcha":       "provider: DeathByCaptcha adapter",
    "ezcaptcha":            "provider: EzCaptcha adapter",
    "grpc":                 "transport: gRPC solving services",
}

# count repos per missing technique + collect top example repos
missing = defaultdict(list)
for repo, cats in sigs.items():
    flat = set()
    for cat, lst in cats.items():
        flat.update(lst)
    for tech in PLAN:
        if tech in flat and tech not in COVERED:
            missing[tech].append(repo)

print(f"{'technique':<22} {'repos':>5}  v1.1 action")
print("-" * 100)
rows = []
for tech, repos in sorted(missing.items(), key=lambda kv: -len(kv[1])):
    rows.append({"tech": tech, "repo_count": len(repos),
                 "action": PLAN[tech], "examples": repos[:5]})
    print(f"{tech:<22} {len(repos):>5}  {PLAN[tech][:70]}")

json.dump(rows, open(f"{THANOS}/gap_analysis.json", "w"), indent=1)
print(f"\nmissing techniques: {len(missing)}/{len(PLAN)}")
