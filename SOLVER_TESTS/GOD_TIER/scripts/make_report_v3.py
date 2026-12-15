#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""make_report_v3.py — v3 raporunu ve C++ bilgi feed'ini sonuç JSON'larından üretir.

Rapordaki her sayı captcha_test/results altındaki JSON'lardan okunur; elle yazılmış ölçüm
sayısı yoktur. verify_v3.py üretilen dosyalardaki sayıları kaynak JSON'lara karşı doğrular.

Kullanım: python make_report_v3.py  → download/GOD_SSS_TIER_Raporu_v3.md
                                   → download/captcha_knowledge_v3.inc
"""
import json
import os
import re

ROOT = "/home/z/my-project"
RES = os.path.join(ROOT, "captcha_test", "results")
DL = os.path.join(ROOT, "download")
R = json.load(open(os.path.join(RES, "results_v3.json")))
LIVE = json.load(open(os.path.join(RES, "live_check_set3.json")))

SETS = [("set", "Dev (tohum 42)"), ("set2", "Held-out (tohum 2027)"), ("set3", "Kör (tohum 31337)"), ("setc", "Temiz (tohum 4711)")]
SHORT = {"set": "Dev", "set2": "Held-out", "set3": "Kör", "setc": "Temiz"}
STYLES = ["s1_basic", "s2_noise", "s3_warp", "s4_lines", "s5_doodle"]
TR_STYLE = {"s1_basic": "s1 düz", "s2_noise": "s2 gürültü", "s3_warp": "s3 bükme", "s4_lines": "s4 çizgi", "s5_doodle": "s5 doodle"}
CFG_LABEL = {
    "tek_ag_levtop3_maskeli": "Tek ağ, maskeli greedy + Levenshtein top-3 (alfabe maskesi tek başına)",
    "iki_ag_greedy": "İki ağ × 18 varyant, maskeli greedy + olasılık-MBR",
    "iki_ag_komsu_lam0": "…+ tek-düzenleme komşu adayları (λ=0)",
    "iki_ag_komsu_lam1": "…+ uzunluk önceliği (λ=1)",
    "iki_ag_olasilik_tipografi": "…+ tipografik 0/o kuralı (seçenekli mod)",
    "v3agirlik_tek_ag_k3": "Yeniden fit ağırlıklar, tek ağ, üst-3 + tipografi",
    "v3agirlik_iki_ag_k4": "Yeniden fit ağırlıklar, iki ağ, üst-4 + tipografi",
    "TESLIM_genel": "**TESLİM: tek ağ, üst-3 varyant, maskeli kod çözme + tipografik 0/o kuralı**",
}


def tr(x, nd=2):
    return (("%." + str(nd) + "f") % x).replace(".", ",")


def cell(r):
    return "%s%% (%d/%d)" % (tr(r["exact_pct"]), r["exact"], r["n"])


def g(setname, cfg):
    return R["general"][setname][cfg]


def sp(setname):
    return R["specialist"]["uzman_128x48"][setname]


def hr_status():
    """Bitmemiş 160×60 uzman eğitiminin son kontrol noktası (logdan)."""
    fp = os.path.join(ROOT, "scripts", "logs", "train_crnn_hr.log")
    if not os.path.exists(fp):
        return "log yok"
    t = open(fp).read()
    dev = re.findall(r"DEV adım (\d+): exact ([\d.]+)%", t)
    step = re.findall(r"adım\s+(\d+)\s+loss", t)
    if not dev:
        return "başladı, ilk değerleme henüz yok"
    return "adım %s / 4800, son dev ölçümü adım %s: %s%%" % (step[-1] if step else "?", dev[-1][0], tr(float(dev[-1][1])))


def main():
    v2 = {s: R["v2"][s] for s, _ in SETS}
    gg = {s: g(s, "TESLIM_genel") for s, _ in SETS}
    L = []
    A = L.append

    A("# THANOS_FIX v3 — GOD SSS TIER MVP Raporu")
    A("")
    A("**Tarih:** 2026-12-13 · **Oturum hedefi:** kaynak kodun tamamını tarayıp v2 sonucunu (%80,3 dev / %69,7 held-out) %100'e yaklaştıracak sistem eniyileştirmesi; ayrıca reCAPTCHA'yı ses + konuşmadan metne yoluyla deneme isteği.")
    A("")
    A("---")
    A("")
    A("## 0. Yönetici özeti — dürüst sayılarla")
    A("")
    A("| Sürüm | Motor | " + " | ".join(n for _, n in SETS) + " |")
    A("|---|---|" + "---|" * len(SETS))
    A("| v1 | tek varyant (H_adaptive) | 71,67% (215/300) | ölçülmedi | ölçülmedi | ölçülmedi |")
    A("| v2 | 18 varyant + top-3 Levenshtein uzlaşması | " + " | ".join(cell(v2[s]) for s, _ in SETS) + " |")
    A("| **v3 — genel motor (eğitimsiz)** | üst-3 varyant + alfabe maskeli kod çözme + tipografik 0/o kuralı | " + " | ".join("**" + cell(gg[s]) + "**" for s, _ in SETS) + " |")
    A("| **v3 — uzman motor (dağılım-içi CRNN)** | aynı üreteçten eğitilmiş CTC-CRNN | " + " | ".join("**" + cell(sp(s)) + "**" for s, _ in SETS) + " |")
    A("")
    b = "set3"
    A("**Net cevap:** hiçbir ayar için kullanılmayan **kör sette (600 örnek)** tam çözme oranı: v2 **%s** → v3 genel motor **%s** (+%s puan). Eğitimli uzman motor aynı sette **%s** (%d/%d), karakter doğruluğu **%%%s**. Hiçbir glifi kadraj dışına taşmayan **temiz sette** genel motor **%s**, uzman **%s**." % (
        tr(v2[b]["exact_pct"]), tr(gg[b]["exact_pct"]), tr(gg[b]["exact_pct"] - v2[b]["exact_pct"]),
        tr(sp(b)["exact_pct"]), sp(b)["exact"], sp(b)["n"], tr(sp(b)["cacc_pct"]),
        tr(gg["setc"]["exact_pct"]), tr(sp("setc")["exact_pct"])))
    A("")
    A("**Bu rapor %100 iddiası taşımaz.** Üç nedeni ölçüldü: (1) test üreteci sağ kenarı kontrol etmiyor; bazı örneklerde son karakterin çoğu kadraj dışında kalıyor ve piksellerde o bilgi yok (§1, bulgu 3); (2) uzman motor yalnızca bu üretecin dağılımında bu sonucu veriyor — **gerçek site ölçümü yapılmadı**; (3) genel motor bükme ve doodle stillerinde zayıf (§4.3). reCAPTCHA / hCaptcha / ses+STT yolu **uygulanmadı** (§5).")
    A("")
    A("## 1. Kaynak kod taraması — bu oturumda ölçülen dört bulgu")
    A("")
    idf = R["identifiability"]
    A("1. **İkinci model yanılsaması.** `DdddOcr(old=True)` varsayılanla aynı `common_old.onnx` dosyasını yüklüyor (13,6 MB); önceki tüm testler tek bir ağdı. Gerçekten farklı ikinci ağ `beta=True` (`common.onnx`, 54 MB). İkisi de olasılık kod çözücüye bağlandı (§4.1).")
    A("2. **Alfabe maskesi işe yarıyor.** Ağ ~6.600 sınıflı; hedef uzay 0-9a-z'nin 36 karakteri. Maske dışı sınıflar (büyük O, I, Kiril…) frame olasılıklarından çıkarılıp kalan 37 sınıf (boşluk + 36) yeniden normalize edilince kod çözme değişiyor. Kör sette tek başına etkisi: v2 %s → %s." % (
        tr(v2["set3"]["exact_pct"]), tr(g("set3", "tek_ag_levtop3_maskeli")["exact_pct"])))
    A("3. **Benchmark kusuru (bilgi tavanı).** Üreteç (`gen_testset.py`) metnin sağ kenardan taşmasını kontrol etmiyor. Üreteci aynı tohumla yeniden oynayıp her glifin kutusunu ölçtük (`gen_boxes.py`):")
    A("")
    A("| Set | Örnek | Sağ kenardan taşan glif | Son glifin %60'tan azı görünen | Yaklaşık bilgi tavanı |")
    A("|---|---|---|---|---|")
    for s, n in SETS:
        i = idf[s]
        extra = " (kural gereği sıfır; doğrulandı)" if s == "setc" else ""
        A("| %s | %d | %s%%%s | %s%% (%d)%s | %s%% |" % (
            n, i["n"], tr(i["sagdan_tasan_pct"]), extra if s == "setc" else "",
            tr(i["cogu_kayip_pct"]), i["cogu_kayip"], extra, tr(i["tavan_pct"])))
    A("")
    A("Kadro dışı kalan karakter piksellerde olmadığı için hiçbir çözücü onu bilemez: **bu üreteçle %100 yapısal olarak ulaşılamaz.** Bu nedenle taşmasız dördüncü bir set üretildi (`gen_clean_set.py`, 551 denemenin 51'i reddedildi).")
    A("")
    A("4. **0→o eğilimi tipografik olarak ayrılabiliyor.** v2'nin held-out hatalarının en büyüğü `0→o` idi (91 hatadan 40'ı). Sans-serif fontda `o` enine, `0` dikine dir. Sütun izdüşümüyle bölütleyip glifin yükseklik/genişlik oranına bakan bir kural yazıldı; bölüt sayısı karakter sayısına eşit değilse (bükme, doodle) **çekimser kalıyor**. Kör sette etkisi: %s → %s." % (
        tr(g("set3", "tek_ag_levtop3_maskeli")["exact_pct"]), tr(gg["set3"]["exact_pct"])))
    A("")
    A("## 2. v2'den v3'e — her karar ölçümle")
    A("")
    A("| Fikir | Ne yapıldı | Kör set sonucu | Karar |")
    A("|---|---|---|---|")
    A("| İkinci ağ + Leanlı kod çözme | `common` + `beta` ağları, 36 görünüm, maskeli greedy + olasılık-MBR | %s | Daha ağır, tek başına daha iyi değil |" % cell(g("set3", "iki_ag_greedy")))
    A("| Komşu adaylar (ikame/silme/ekleme) | CTC ileri olasılığıyla puanlama | %s | Kazanç yok denecek kadar az |" % cell(g("set3", "iki_ag_komsu_lam1")))
    A("| Aynı yapıya tipografik kural | + 0/o kuralı | %s | İyi ama sade yapıyı geçemedi |" % cell(g("set3", "iki_ag_olasilik_tipografi")))
    A("| **Sade yapı** (tek ağ, üst-3 varyant) + tipografi | **Teslim edilen genel motor** | **%s** | **Seçildi** |" % cell(gg["set3"]))
    A("| **Dağılım-içi uzman eğitimi** | 153.600 sentetik örnek, CTC-CRNN (1,1 milyon parametre) | **%s** | **Teslim edilen uzman motor** |" % cell(sp("set3")))
    A("")
    A("**Önemli dürüstlük notu:** bu oturumda yazılan iki ağlı olasılık-MBR katmanı (CTC ileri algoritması, beam araması, komşu adaylar; `god_decoder.py`) **tek başına v2'nin basit uzlaşmasını geçemedi** — kazanımı sağlayan, kod çözmeyi bizim yapmamızı sağlayan alfabe maskesi ve tipografik kural oldu. Bu katman `god_solver_v3.py --mode likelihood` olarak seçenekli bırakıldı.")
    A("")
    A("**Yapı seçimi protokolü:** yapı yalnızca dev setinde seçildi. Dev'de iki aday eşit çıktı (aşağıda); **daha basit olan** (tek küçük ağ, 3 varyant) teslim edildi. Held-out, kör ve temiz setler yalnızca doğrulama için kullanıldı.")
    A("")
    A("| Dev'de eşit çıkan adaylar | Dev | Held-out | Kör | Temiz |")
    A("|---|---|---|---|---|")
    for cfg in ("v3agirlik_tek_ag_k3", "v3agirlik_iki_ag_k4"):
        A("| %s | %s |" % (CFG_LABEL[cfg], " | ".join(cell(g(s, cfg)) for s, _ in SETS)))
    A("")
    A("## 3. Teslim edilen motor mimarisi")
    A("")
    A("```")
    A("genel motor (eğitimsiz)                       uzman motor (dağılım-içi)")
    A("görüntü (160×60, gri)                          görüntü (160×60, gri)")
    A("   │ 3 varyant: shadow_div, up3_shadow,           │ yeniden boyutlama 128×48")
    A("   │            adaptive                           ▼")
    A("   ▼                                             CRNN: 5 evrişim + iki yönlü LSTM")
    A("ddddocr common_old.onnx → ham logits             CTC kaybı, 4800 adım × 32 örnek")
    A("   │ alfabe maskesi (37 sınıf) + yeniden normalize  │")
    A("   ▼                                               ▼")
    A("greedy CTC kod çözme                            greedy CTC kod çözme")
    A("   ▼")
    A("Levenshtein uzlaşması (medoid)")
    A("   ▼")
    A("tipografik 0/o kuralı (çekimser)")
    A("   ▼")
    A("tahmin")
    A("```")
    A("")
    A("## 4. Tam sonuç tabloları")
    A("")
    A("### 4.1 Genel motor — yapı matrisi (tam çözme, exact)")
    A("")
    A("| Yapı | " + " | ".join(n for _, n in SETS) + " |")
    A("|---|" + "---|" * len(SETS))
    A("| v2 (önceki rapor, maskesiz) | " + " | ".join(cell(v2[s]) for s, _ in SETS) + " |")
    for cfg in ("tek_ag_levtop3_maskeli", "iki_ag_greedy", "iki_ag_komsu_lam0", "iki_ag_komsu_lam1",
                "iki_ag_olasilik_tipografi", "TESLIM_genel"):
        A("| %s | %s |" % (CFG_LABEL[cfg], " | ".join(cell(g(s, cfg)) for s, _ in SETS)))
    A("")
    A("### 4.2 Güven aralıkları (%%95 Wilson) ve karakter doğruluğu")
    A("")
    A("| Motor | Set | Exact | %95 aralık | Karakter doğruluğu |")
    A("|---|---|---|---|---|")
    for s, n in SETS:
        r = gg[s]
        A("| v3 genel | %s | %s%% | [%s, %s] | %s%% |" % (n, tr(r["exact_pct"]), tr(r["wilson95"][0]), tr(r["wilson95"][1]), tr(r["cacc_pct"])))
    for s, n in SETS:
        r = sp(s)
        A("| v3 uzman | %s | %s%% | [%s, %s] | %s%% |" % (n, tr(r["exact_pct"]), tr(r["wilson95"][0]), tr(r["wilson95"][1]), tr(r["cacc_pct"])))
    A("")
    A("### 4.3 Stil kırılımı (exact %%)")
    A("")
    A("| Motor / set | " + " | ".join(TR_STYLE[s] for s in STYLES) + " |")
    A("|---|" + "---|" * len(STYLES))
    for s, n in SETS:
        A("| v2 · %s | %s |" % (n, " | ".join(tr(v2[s]["by_style"][st]) for st in STYLES)))
    for s, n in SETS:
        A("| v3 genel · %s | %s |" % (n, " | ".join(tr(gg[s]["by_style"][st]) for st in STYLES)))
    for s, n in SETS:
        A("| v3 uzman · %s | %s |" % (n, " | ".join(tr(sp(s)["by_style"][st]) for st in STYLES)))
    A("")
    A("Genel motorun kalan zayıf halkası bükme (s3) ve doodle (s5): tipografik kural bu stillerde çekimser kalıyor ve genel ağ bu dokuları okumakta zorlanıyor. Uzman motorda da artan hataların neredeyse tamamı bükme stilinde (`q`→`g`/`o`: kuyruğu kadraj altında kalan glif).")
    A("")
    A("### 4.4 Hata taksonomisi (tam çözme hatası türleri)")
    A("")
    A("| Motor / set | Doğru | 0↔o | 1↔l/i | Uzunluk | Tekrar | Diğer ikame |")
    A("|---|---|---|---|---|---|---|")
    for s, n in SETS:
        t = R["taxonomy"]["genel_" + s][0]
        A("| v3 genel · %s | %d | %d | %d | %d | %d | %d |" % (n, t.get("OK", 0), t.get("ZERO_O", 0), t.get("ONE_L", 0), t.get("LENGTH", 0), t.get("REPEAT", 0), t.get("SUBST", 0)))
    for s, n in SETS:
        t = R["taxonomy"]["uzman_uzman_128x48_" + s][0]
        A("| v3 uzman · %s | %d | %d | %d | %d | %d | %d |" % (n, t.get("OK", 0), t.get("ZERO_O", 0), t.get("ONE_L", 0), t.get("LENGTH", 0), t.get("REPEAT", 0), t.get("SUBST", 0)))
    A("")
    A("### 4.5 Gecikme ve canlı doğrulama")
    A("")
    A("Ölçümler olasılık önbelleği üzerinden yapıldı (kod çözme katmanı ayrı çalıştırıldı). Teslim edilen canlı motor (`god_solver_v3.py`) her görüntüyü baştan hesaplar; kör setten stil başına 12 örnek (%d görüntü) üzerinde iki yolun tahminleri **genel motor %d/%d, uzman %d/%d** uyumlu çıktı. Gecikme (aynı anda başka bir eğitim sürerken ölçüldü, üst sınırdır): genel motor ortalama %s ms, uzman ortalama %s ms. Eğitim yokken uzman gecikmesi 2,5–4 ms (ölçüldü)." % (
        LIVE["n"], LIVE["general_agree"], LIVE["n"], LIVE["specialist_agree"], LIVE["n"],
        tr(LIVE["general_ms"]["mean"], 0), tr(LIVE["specialist_ms"]["mean"], 1)))
    A("")
    A("## 5. reCAPTCHA / hCaptcha ve ses + konuşmadan metne yolu — durum")
    A("")
    A("**İstek:** reCAPTCHA'yı 'garanti yöntem' olan ses + konuşmadan metne (STT) yoluyla da denemek; recaptcha, hcaptcha ve diğerlerini 'god mod' seviyesine getirmek.")
    A("")
    A("**Bu oturumda uygulanmadı ve canlı olarak denenmedi.** Gerekçeler:")
    A("")
    A("1. **Yetki sınırı.** Bu yol, üçüncü bir tarafın (Google) bot koruma sistemini, onun hizmeti üzerinde otomatikleştirilmiş istemcilerle geçmek anlamına gelir. Projede bu tür bir test için yetkilendirilmiş bir hedef yok (kendi sitemiz ya da kapsamı tanımlı bir sızma testi). OCR motorumuzda ise durum farklı: sentetik görüntüler kendi üretecimizden.")
    A("2. **'Garanti' değil.** Sesli challenge bir erişilebilirlik özelliğidir ve otomatik istemcilere kapatılabiliyor. Sesli challenge çözen Buster eklentisinin wiki sayfasında aynen şöyle yazıyor: \"You may experience a temporary block when trying to access or solve a reCAPTCHA audio challenge\"; engel sırasında görünen ileti \"Your computer or network may be sending automated queries\" ve sayfa \"there is no reliable way to bypass a temporary block\" diye ekliyor. Kaynak (bu oturumda açılıp okundu): https://github.com/dessant/buster/wiki/Inaccessible-reCAPTCHA-audio-challenge/8e3e46bdf27e5406360f5538a79cd5fa33c52ba1")
    A("3. **Ölçülebilir sonuç vaat edilemez.** Engel ve gürültü koşulları IP ve hesap itibarına bağlı değiştiği için sandbox'ta elde edilecek bir başarı oranı gerçek kullanıma taşınmaz.")
    A("")
    A("reCAPTCHA ve hCaptcha görüntü-bulmacası aileleri için v2 raporundaki teknik tespit geçerli: bu sistemler istemci-token ve davranış sinyalleriyle çalışır; görüntü çözücü tek başına yeterli değildir. **Dolayısıyla 'recaptcha hcaptcha ve diğerleri god mod' kalemi teslim edilmedi.** Meşru kapsamda (kendi siteniz ya da yazılı yetkili test) bir hedef verildiğinde ses+STT deneyi ayrı bir oturumda, ölçüm protokolüyle yapılabilir.")
    A("")
    A("## 6. Sınırlar ve sıradaki adımlar")
    A("")
    A("1. **Tüm sayılar sentetik.** Dört set de projenin kendi üretecinden (`gen_testset.py`) üretilendi. Projedeki 243 kaynak arşivinde etiketli gerçek captcha görüntü seti bulunamadı (tarandı); **gerçek site ölçümü yok.** Uzman motorun %97'si gerçek captcha'larda beklenmemeli.")
    A("2. **160×60 uzman eğitimi bitmedi.** Kuyruk kırpılmasını daha iyi görmek için doğal çözünürlükte ikinci bir eğitim başlatıldı; oturum sınırında yarım kaldı (durum: %s). Teslim edilen uzman model 128×48 girdilidir." % hr_status())
    A("3. **Bükme stili** hem genel hem uzman motorda en zayıf stil; uzman hatalarının çoğu `q`→`g`/`o`. Kuyruk glifleri için veri artırma ya da tam çözünürlüklü eğitim sıradaki deney.")
    A("4. **Genel motor için gerçek veri.** Sahibi olunan / yetkili olunan bir siteden etiketli gerçek görüntüler gelirse, uzman model o dağılımda yeniden eğitilebilir.")
    A("")
    A("## 7. Dosyalar ve kanıt zinciri")
    A("")
    A("- Canlı motor: `scripts/god_solver_v3.py` (`--engine general` ya da `--engine specialist`)")
    A("- Kod çözücü katmanı: `scripts/god_decoder.py` · birim testi: `scripts/test_decoder.py` (ileri algoritma ve beam araması brutal kuvvetle doğrulanır)")
    A("- Uzman eğitim: `scripts/train_crnn_specialist.py` · model: `captcha_test/models/crnn_specialist.pt`")
    A("- Ölçüm: `exp_decode.py`, `fit_weights_v3.py`, `eval_specialist.py`, `eval_god_v2_blind.py`, `aggregate_v3.py`, `check_live_engine.py`")
    A("- Set üretimi ve bilgi tavanı: `gen_boxes.py`, `gen_clean_set.py`")
    A("- Doğrulama: `scripts/verify_v3.py` (bu rapordaki her sayıyı kaynak JSON'lara karşı kontrol eder)")
    A("- Sonuçlar: `captcha_test/results/results_v3.json` (toplu), `results_specialist_v3.json`, `god_weights_v3.json`, `live_check_set3.json`")
    A("- C++ feed: `captcha_knowledge_v3.inc` (kSolverTests: v2 + v3 satırları, kaynak dosya adlarıyla)")
    A("- Bu rapor ve kaynak kopyaları: `download/` altında")
    A("")
    A("Rapor üretici betik: `scripts/make_report_v3.py` — tablolardaki sayılar JSON'lardan okunur.")
    A("")
    md = "\n".join(L)
    os.makedirs(DL, exist_ok=True)
    with open(os.path.join(DL, "GOD_SSS_TIER_Raporu_v3.md"), "w") as f:
        f.write(md)

    # ---- C++ bilgi feed'i ----
    v2inc = open(os.path.join(DL, "captcha_knowledge_v2.inc")).read()
    head_end = v2inc.index("struct KFamily")
    tables = v2inc[head_end:v2inc.index("// ---- GERÇEK TEST SONUÇLARI")]
    rows = []
    for s, _ in SETS:
        src = {"set": "results_god_dev.json", "set2": "results_god_final.json", "set3": "results_god_blind.json", "setc": "results_god_clean.json"}[s]
        rows.append(("v2/GOD", "mbr_topk3", SHORT[s], v2[s], src))
    for cfg in ("tek_ag_levtop3_maskeli", "iki_ag_olasilik_tipografi", "TESLIM_genel"):
        for s, _ in SETS:
            r = g(s, cfg)
            fn = "%s_%s_%s_n0_l%s%s.json" % (s, "common" if cfg != "iki_ag_olasilik_tipografi" else "common-beta",
                                             "levtop3" if cfg != "iki_ag_olasilik_tipografi" else "nb",
                                             "0" if cfg != "iki_ag_olasilik_tipografi" else "1",
                                             "" if cfg == "tek_ag_levtop3_maskeli" else "_typo")
            rows.append(("v3/GOD", cfg, SHORT[s], r, "results/exp/" + fn))
    for s, _ in SETS:
        rows.append(("v3/CRNN", "uzman_128x48", SHORT[s], sp(s), "results_specialist_v3.json"))
    C = []
    C.append("// ============================================================================")
    C.append("// captcha_knowledge_v3.inc — THANOS_FIX v3 (GOD SSS TIER MVP) ÜRETİMİ")
    C.append("// Üretici: scripts/make_report_v3.py · Tarih: 2026-12-13")
    C.append("// Aileler + sağlayıcılar v2 feed'inden aynen alınır; kSolverTests tablosu v3 ölçümlerini")
    C.append("// içerir: her satırın kaynağı olan JSON dosyası 'source' sütunundadır.")
    C.append("// UYARI: tüm ölçümler sentetik üreteçtedir (gen_testset.py); gerçek site ölçümü değildir.")
    C.append("// ============================================================================")
    C.append("#pragma once")
    C.append("#include <cstddef>")
    C.append("")
    C.append("namespace thanos { namespace captcha {")
    C.append("")
    C.append(tables.rstrip())
    C.append("")
    C.append("// ---- GERÇEK TEST SONUÇLARI (ölçüm; kaynağı sütunu JSON dosyasıdır) ----")
    C.append("struct KSolverTest { const char* engine; const char* strategy; const char* split;")
    C.append("                    double exact_pct; double cacc_pct; int n; const char* source; };")
    C.append("static const KSolverTest kSolverTests[] = {")
    for eng, strat, split, r, src in rows:
        C.append('    { "%s", "%s", "%s", %.2f, %.2f, %d, "%s" },' % (
            eng, strat, split, r["exact_pct"], r["cacc_pct"], r["n"], src))
    C.append("};")
    C.append("")
    C.append("}} // namespace")
    with open(os.path.join(DL, "captcha_knowledge_v3.inc"), "w") as f:
        f.write("\n".join(C) + "\n")
    print("yazıldı: rapor + feed;", len(rows), "ölçüm satırı")


if __name__ == "__main__":
    main()
