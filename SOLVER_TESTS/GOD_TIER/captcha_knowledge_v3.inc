// ============================================================================
// captcha_knowledge_v3.inc — THANOS_FIX v3 (GOD SSS TIER MVP) ÜRETİMİ
// Üretici: scripts/make_report_v3.py · Tarih: 2026-12-13
// Aileler + sağlayıcılar v2 feed'inden aynen alınır; kSolverTests tablosu v3 ölçümlerini
// içerir: her satırın kaynağı olan JSON dosyası 'source' sütunundadır.
// UYARI: tüm ölçümler sentetik üreteçtedir (gen_testset.py); gerçek site ölçümü değildir.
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
struct KSolverTest { const char* engine; const char* strategy; const char* split;
                    double exact_pct; double cacc_pct; int n; const char* source; };
static const KSolverTest kSolverTests[] = {
    { "v2/GOD", "mbr_topk3", "Dev", 80.33, 95.25, 300, "results_god_dev.json" },
    { "v2/GOD", "mbr_topk3", "Held-out", 69.67, 93.10, 300, "results_god_final.json" },
    { "v2/GOD", "mbr_topk3", "Kör", 72.00, 93.54, 600, "results_god_blind.json" },
    { "v2/GOD", "mbr_topk3", "Temiz", 77.60, 94.49, 500, "results_god_clean.json" },
    { "v3/GOD", "tek_ag_levtop3_maskeli", "Dev", 81.67, 94.26, 300, "results/exp/set_common_levtop3_n0_l0.json" },
    { "v3/GOD", "tek_ag_levtop3_maskeli", "Held-out", 72.33, 92.82, 300, "results/exp/set2_common_levtop3_n0_l0.json" },
    { "v3/GOD", "tek_ag_levtop3_maskeli", "Kör", 74.33, 92.51, 600, "results/exp/set3_common_levtop3_n0_l0.json" },
    { "v3/GOD", "tek_ag_levtop3_maskeli", "Temiz", 79.40, 93.91, 500, "results/exp/setc_common_levtop3_n0_l0.json" },
    { "v3/GOD", "iki_ag_olasilik_tipografi", "Dev", 80.67, 93.99, 300, "results/exp/set_common-beta_nb_n0_l1_typo.json" },
    { "v3/GOD", "iki_ag_olasilik_tipografi", "Held-out", 79.67, 94.31, 300, "results/exp/set2_common-beta_nb_n0_l1_typo.json" },
    { "v3/GOD", "iki_ag_olasilik_tipografi", "Kör", 77.33, 92.94, 600, "results/exp/set3_common-beta_nb_n0_l1_typo.json" },
    { "v3/GOD", "iki_ag_olasilik_tipografi", "Temiz", 80.80, 93.95, 500, "results/exp/setc_common-beta_nb_n0_l1_typo.json" },
    { "v3/GOD", "TESLIM_genel", "Dev", 84.67, 94.86, 300, "results/exp/set_common_levtop3_n0_l0_typo.json" },
    { "v3/GOD", "TESLIM_genel", "Held-out", 80.00, 94.63, 300, "results/exp/set2_common_levtop3_n0_l0_typo.json" },
    { "v3/GOD", "TESLIM_genel", "Kör", 80.83, 93.90, 600, "results/exp/set3_common_levtop3_n0_l0_typo.json" },
    { "v3/GOD", "TESLIM_genel", "Temiz", 85.20, 95.32, 500, "results/exp/setc_common_levtop3_n0_l0_typo.json" },
    { "v3/CRNN", "uzman_128x48", "Dev", 97.67, 99.47, 300, "results_specialist_v3.json" },
    { "v3/CRNN", "uzman_128x48", "Held-out", 97.67, 99.42, 300, "results_specialist_v3.json" },
    { "v3/CRNN", "uzman_128x48", "Kör", 97.83, 99.50, 600, "results_specialist_v3.json" },
    { "v3/CRNN", "uzman_128x48", "Temiz", 97.40, 99.35, 500, "results_specialist_v3.json" },
};

}} // namespace
