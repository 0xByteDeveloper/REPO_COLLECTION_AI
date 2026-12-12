// ============================================================================
// captcha_knowledge_v2.inc — THANOS_FIX v2 (GOD SSS TIER) ÜRETİMİ
// Üretici: scripts/make_kb_v2.py · Tarih: 2026-12-12
// İki kaynak birleşir:
//   1) kb.sqlite hasadı (THANOS_FIX/thanos_fix/kb) — aileler + sağlayıcılar
//   2) GERÇEK TEST sonuçları (captcha_test/results) — aşağıda kSolverTests
//      tablosunda her satır, hangi JSON'dan geldiğiyle birlikte yazılır.
// ============================================================================
#pragma once
#include <cstddef>

namespace thanos { namespace captcha {

struct KFamily { const char* id; const char* role; int repos; };
static const KFamily kFamilies[] = {
    { "ddddocr", "ddddocr", 0 },
    { "geetest", "geetest", 0 },
    { "arkose", "arkose", 0 },
    { "datadome", "datadome", 0 },
    { "perimeterx", "perimeterx", 0 },
    { "incapsula", "incapsula", 0 },
    { "kasada", "kasada", 0 },
    { "awswaf", "awswaf", 0 },
    { "cloudflare_turnstile", "cloudflare_turnstile", 0 },
    { "hcaptcha", "hcaptcha", 0 },
    { "recaptcha", "recaptcha", 0 },
    { "mtcaptcha", "mtcaptcha", 0 },
    { "friendly_captcha", "friendly_captcha", 0 },
    { "keycaptcha", "keycaptcha", 0 },
    { "altcha", "altcha", 0 },
    { "imperva", "imperva", 0 },
    { "akamai_bmp", "akamai_bmp", 0 },
    { "shape_security", "shape_security", 0 },
    { "yundun", "yundun", 0 },
    { "yidun", "yidun", 0 },
    { "vaptcha", "vaptcha", 0 },
    { "dingxiang", "dingxiang", 0 },
    { "tongdun", "tongdun", 0 },
    { "recaptcha_v3", "recaptcha_v3", 0 },
    { "geetest_v4", "geetest_v4", 0 },
    { "cloudflare_challenge", "cloudflare_challenge", 0 },
    { "svg_captcha", "svg_captcha", 0 },
    { "gif_captcha", "gif_captcha", 0 },
    { "canvas_captcha", "canvas_captcha", 0 },
    { "captcha_generator", "captcha_generator", 0 },
    { "rapidocr", "rapidocr", 0 },
    { "tr_ocr", "tr_ocr", 0 },
    { "captcha_trainer", "captcha_trainer", 0 },
    { "muggle_ocr", "muggle_ocr", 0 },
    { "cnocr", "cnocr", 0 },
    { "slider_captcha", "slider_captcha", 0 },
    { "click_captcha", "click_captcha", 0 },
    { "rotate_captcha", "rotate_captcha", 0 },
    { "audio_captcha", "audio_captcha", 0 },
    { "math_captcha", "math_captcha", 0 },
    { "chinese_ocr", "chinese_ocr", 0 },
    { "mined_solver_class", "mined_solver_class", 0 },
    { "mined_captcha_service", "mined_captcha_service", 0 },
    { "mined_challenge_flow", "mined_challenge_flow", 0 },
    { "mined_crypto_helpers", "mined_crypto_helpers", 0 },
    { "mined_tracker_biometrics", "mined_tracker_biometrics", 0 },
    { "mined_solver_state", "mined_solver_state", 0 },
    { "mined_fingerprint_class", "mined_fingerprint_class", 0 },
    { "mined_predictor_class", "mined_predictor_class", 0 },
};

struct KProvider { const char* id; const char* kind; int refs; };
static const KProvider kProviders[] = {
    { "twocaptcha", "solver_api", 0 },
    { "anticaptcha", "solver_api", 0 },
    { "capmonster", "solver_api", 0 },
    { "capsolver", "solver_api", 0 },
    { "yescaptcha", "solver_api", 0 },
    { "nopecha", "solver_api", 0 },
    { "ezcaptcha", "solver_api", 0 },
    { "deathbycaptcha", "solver_api", 0 },
    { "nocaptchaai", "solver_api", 0 },
    { "solvecaptcha", "solver_api", 0 },
    { "endpoints", "solver_api", 0 },
};

// ---- GERÇEK TEST SONUÇLARI (ölçüm; kaynağı sütunu JSON dosyasıdır) ----
struct KSolverTest { const char* engine; const char* strategy;
                    double exact_pct; double cacc_pct; double mean_ms;
                    int n; const char* source; };
static const KSolverTest kSolverTests[] = {
    { "tesseract/ddddocr", "A_tess_raw", 15.67, 47.22, 121.0, 300, "results.json" },
    { "tesseract/ddddocr", "B_tess_chain", 8.33, 34.57, 302.0, 300, "results.json" },
    { "tesseract/ddddocr", "C_dddd_raw", 71.0, 91.16, 11.0, 300, "results.json" },
    { "tesseract/ddddocr", "D_dddd_chain", 36.67, 68.39, 10.0, 300, "results.json" },
    { "tesseract/ddddocr", "E_dddd_char", 31.0, 60.76, 20.0, 300, "results.json" },
    { "tesseract/ddddocr", "F_ensemble", 43.0, 72.02, 0.0, 300, "results.json" },
    { "ddddocr", "G_dddd_denoise", 70.0, 90.01, 11.6, 300, "results_g.json" },
    { "ddddocr", "H_dddd_adaptive", 71.67, 91.13, 11.9, 300, "results_g.json" },
    { "GOD/ddddocr", "variant:shadow_div", 77.33, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:up3_shadow", 76.67, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:adaptive", 71.67, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:unsharp", 71.33, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:raw", 71.0, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:gamma08", 71.0, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:up2_unsharp", 70.67, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD/ddddocr", "variant:clahe", 70.33, 0.0, 0.0, 300, "results_god_dev.json" },
    { "GOD", "unweighted_mbr", 70.33, 91.37, 329.2, 300, "results_god_dev.json" },
    { "GOD", "weighted_mbr", 70.33, 91.31, 329.2, 300, "results_god_dev.json" },
    { "GOD", "mbr_topk6", 71.67, 91.6, 329.2, 300, "results_god_dev.json" },
    { "GOD", "mbr_topk4", 79.33, 94.72, 329.2, 300, "results_god_dev.json" },
    { "GOD", "mbr_topk3", 80.33, 95.25, 329.2, 300, "results_god_dev.json" },
    { "GOD", "mbr_topk2", 77.33, 94.37, 329.2, 300, "results_god_dev.json" },
    { "GOD", "route_consensus", 71.67, 91.23, 329.2, 300, "results_god_dev.json" },
    { "GOD", "mbr_topk3 [held-out]", 69.67, 93.1, 340.6, 300, "results_god_final.json" },
};

}} // namespace
