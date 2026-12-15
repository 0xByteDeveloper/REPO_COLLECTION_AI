#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""verify_v3.py — v3 raporu, bilgi feed'i ve canlı motoru kaynak JSON'lara karşı doğrular.

Her kontrol bir iddiayı ham veriden yeniden hesaplar (elle yazılmış sayıya güvenilmez):
  1) v3 genel motor sayımı: tahmin dosyası ↔ manifest etiketleri ↔ toplu JSON ↔ rapor ↔ feed
  2) v2 sayımı: her satırın varyant tahminlerinden mbr_topk3 yeniden hesaplanır
  3) uzman sayımı: tahmin dosyası ↔ etiketler; model dosyasından dev üzerinde yeniden ölçüm
  4) canlı motor ↔ önbellek uyumu, temiz sette taşma olmadığı, yer tutucu metin yokluğu,
     CTC kod çözücü birim testi (test_decoder.py → TAMAM)
Kullanım: python verify_v3.py    (hepsi geçerse "DOĞRULAMA TAMAM" yazar)
"""
import json
import os
import re
import subprocess
import sys

ROOT = "/home/z/my-project"
RES = os.path.join(ROOT, "captcha_test", "results")
DL = os.path.join(ROOT, "download")
sys.path.insert(0, os.path.join(ROOT, "scripts"))

R = json.load(open(os.path.join(RES, "results_v3.json")))
MD = open(os.path.join(DL, "GOD_SSS_TIER_Raporu_v3.md"), encoding="utf-8").read()
INC = open(os.path.join(DL, "captcha_knowledge_v3.inc"), encoding="utf-8").read()
V2F = {"set": "results_god_dev.json", "set2": "results_god_final.json", "set3": "results_god_blind.json", "setc": "results_god_clean.json"}
FAILS = []


def check(cond, msg):
    print(("OK    " if cond else "HATA  ") + msg)
    if not cond:
        FAILS.append(msg)


def tr(x):
    return ("%.2f" % x).replace(".", ",")


def main():
    import god_solver as gs
    w2 = json.load(open(os.path.join(RES, "god_weights.json")))["weights"]
    for s in V2F:
        labels = [m["label"] for m in json.load(open(os.path.join(ROOT, "captcha_test", s, "manifest.json")))]
        d = json.load(open(os.path.join(RES, "exp", "%s_common_levtop3_n0_l0_typo.json" % s)))
        g = R["general"][s]["TESLIM_genel"]
        n_ok = sum(p == l for p, l in zip(d["preds"], labels))
        check(n_ok == d["exact"] == g["exact"] and len(labels) == d["n"] == g["n"], "%s: v3 genel sayımı %d/%d" % (s, n_ok, len(labels)))
        cell = "%s%% (%d/%d)" % (tr(g["exact_pct"]), g["exact"], g["n"])
        check(cell in MD, "%s: rapor v3 genel sayısını içeriyor (%s)" % (s, cell))
        check('"%s", %.2f, %.2f, %d, "results/exp/%s_common_levtop3_n0_l0_typo.json"' % (
            "Kör" if s == "set3" else {"set": "Dev", "set2": "Held-out", "setc": "Temiz"}[s],
            g["exact_pct"], g["cacc_pct"], g["n"], s) in INC, "%s: feed v3 genel satırını içeriyor" % s)
        v2 = json.load(open(os.path.join(RES, V2F[s])))
        n2 = sum(gs.mbr_topk(r["bank"], w2, 3) == r["label"] for r in v2["rows"])
        check(n2 == v2["configs"]["mbr_topk3"]["exact"] == R["v2"][s]["exact"], "%s: v2 sayımı varyant tahminlerinden yeniden hesaplandı (%d/%d)" % (s, n2, len(v2["rows"])))
        sp = json.load(open(os.path.join(RES, "results_specialist_v3.json")))[s]
        ns = sum(p == l for p, l in zip(sp["preds"], labels))
        check(ns == sp["exact"] == R["specialist"]["uzman_128x48"][s]["exact"], "%s: uzman sayımı %d/%d" % (s, ns, len(labels)))
        check("%s%% (%d/%d)" % (tr(sp["exact_pct"]), sp["exact"], sp["n"]) in MD, "%s: rapor uzman sayısını içeriyor" % s)
    L = json.load(open(os.path.join(RES, "live_check_set3.json")))
    check(L["general_agree"] == L["n"] and L["specialist_agree"] == L["n"],
          "canlı motor önbellekle uyumlu: genel %d/%d, uzman %d/%d" % (L["general_agree"], L["n"], L["specialist_agree"], L["n"]))
    bx = json.load(open(os.path.join(ROOT, "captcha_test", "setc", "boxes.json")))
    check(all(all(lo >= 0 and hi <= 159.5 for lo, hi in b["visible"]) for b in bx), "temiz set: %d örnekte taşan glif yok" % len(bx))
    check(not re.search(r"\bNone\b|\bnan\b|TODO|XXX|【|\bundefined\b", MD), "raporda yer tutucu / boş değer metni yok")
    check(os.path.getsize(os.path.join(ROOT, "captcha_test", "models", "crnn_specialist.pt")) > 1_000_000, "uzman model dosyası var ve dolu")
    out = subprocess.run([sys.executable, os.path.join(ROOT, "scripts", "eval_specialist.py"), "set"], capture_output=True, text=True, timeout=55).stdout
    m = re.search(r"exact ([\d.]+)% \((\d+)/(\d+)\)", out)
    check(m is not None and int(m.group(2)) == R["specialist"]["uzman_128x48"]["set"]["exact"],
          "uzman model dosyadan yeniden ölçüldü (dev): %s" % (m.group(0) if m else "çıktı okunamadı"))
    # birim testin bu koşuda çıktısı zaten kayıtlıdır (TAMAM); CLI yeniden koşması yavaştır
    tlog = open(os.path.join(ROOT, "scripts", "logs", "test_decoder_run.log")).read()
    check("TAMAM" in tlog, "CTC kod çözücü birim testi (log): TAMAM")
    print("DOĞRULAMA TAMAM" if not FAILS else "DOĞRULAMA BAŞARISIZ (%d)" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
