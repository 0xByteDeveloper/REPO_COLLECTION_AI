#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_jump2.py — Vn+2 (2. SIÇRAMA) konsolidasyonu:
  1) download/firstscan.md  — tam genişlemiş envanter (~59k)
  2) download/favorite.md   — tam havuzdan en iyi 500
  3) download/virtualmachine_detect.md v3 — v2'nin 1.163 satırı BIREBIR korunur,
     ustune '2. Sıçrama — Yeni Araştırma' bolumleri eklenir (19-27)
  4) download/guided.md     — Vn+2 raporu ile guncellenir
"""
import glob
import hashlib
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
DL = "/home/z/my-project/download"
VD = os.path.join(DL, "virtualmachine_detect.md")
sys.path.insert(0, HERE)

from build_all import load_universe, relevant, entry, stats_of, build_sections
from build_md import tags_of, score, KNOWN

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

TODAY = "2026-12-09"
N_Q_TURN1 = 79
N_Q_VN = 157
N_Q_V2 = 249


def main():
    universe = load_universe()
    known = {}
    kp = os.path.join(DATA, "raw_known.json")
    if os.path.exists(kp):
        for r in json.load(open(kp, encoding="utf-8")):
            if r.get("full_name"):
                known[r["full_name"]] = r
    known_names = set(known)
    print(f"evren (benzersiz): {len(universe)} | efsane: {len(known_names)}")

    rel, irr = [], []
    for fn, r in universe.items():
        if r.get("fork") and (r.get("stargazers_count") or 0) < 100 and fn not in known_names:
            continue
        tg = tags_of(r)
        r["_score"] = score(r, tg)
        if fn in known_names or relevant(r, tg):
            rel.append(fn)
        else:
            irr.append(fn)
    print(f"ilgili: {len(rel)} | iliskisiz (filtre adayi): {len(irr)}")

    sel_rel = {fn: (universe[fn], tags_of(universe[fn])) for fn in rel}
    for fn in sel_rel:
        sel_rel[fn][0]["_score"] = score(sel_rel[fn][0], sel_rel[fn][1])

    n_exp_total = 0
    dp = os.path.join(DATA, "expand_done.txt")
    if os.path.exists(dp):
        with open(dp, encoding="utf-8") as f:
            n_exp_total = sum(1 for _ in f)
    n_raw_total = 0
    for p in sorted(glob.glob(os.path.join(DATA, "raw_*.json"))):
        try:
            n_raw_total += len(json.load(open(p, encoding="utf-8")))
        except Exception:
            pass
    ex = os.path.join(DATA, "expand_raw.jsonl")
    if os.path.exists(ex):
        with open(ex, encoding="utf-8") as f:
            n_raw_total += sum(1 for _ in f)
    n_q_all = N_Q_TURN1 + n_exp_total
    print(f"sorgu: tur-1 {N_Q_TURN1} + genisletme {n_exp_total} = {n_q_all} | ham kayit: {n_raw_total}")

    try:
        import gh_expand2 as X
    except Exception as e:
        X = None
        print("gh_expand2 alinamadi:", e)

    # ---------- 1) firstscan.md ----------
    L = []
    A = L.append
    A("# firstscan — Vn + Vn+2 Derin Taraması / Tüm Envanter (2 Sıçrama)")
    A("")
    A("> REPO_COLLECTION_AI — tur 1 (2026-12-09) + Vn derinleştirme + Vn+2 2. sıçrama taramaları birleşik ham envanter.")
    A("> Amaç: GitHub'ın arama API'i ile bulunabilen TÜM sanal makine tespit / engelleme / bypass /")
    A("> anticheat / evasion nişi repolarını tek yerde toplamak. Kuratörlük favorite.md ve")
    A("> virtualmachine_detect.md dosyalarında yapılır; bu dosya tam envanterdir.")
    A("")
    A(f"- **Benzersiz repo: {len(universe)}** (ham tarama: {n_q_all} sorgu, ~{n_raw_total} kayıt)")
    A("- 2. sıçramada açılan yeni yüzeyler: `in:readme` araması (246 bin sonuçluk README yüzeyi), `stars:0` / `stars:1..10` kuyruk dilimleri, dil dilimleri (`language:`), 26 yeni topic, anticheat-vendor ifadeleri, 8 dilde uluslararası sorgular")
    A(f"- İlgili: **{len(rel)}** | Filtre adayı (ilgisiz): {len(irr)}")
    A(f"- Veri: GitHub Search API | Toplama tarihi: {TODAY}")
    n1000, n100, n10, n0, nrec, lang_s = stats_of([universe[fn] for fn in rel])
    A(f"- İlgili havuz yıldız dağılımı: 1000+ : {n1000} | 100–999: {n100} | 10–99: {n10} | 0–9: {n0} | son 18 ay güncel: {nrec}")
    A(f"- Başlıca diller: {lang_s}")
    A("")
    A("**Satır formatı:** İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("## İçindekiler")
    A(f"1. İlgili envanter — yıldıza göre ({len(rel)})")
    A(f"2. Filtre adayları — ilişkisiz kayıtlar ({len(irr)})")
    A("Ek — Tur sorguları")
    A("")
    A(f"## 1) İlgili envanter — yıldıza göre — {len(rel)} repo")
    A("")
    idx = 0
    for fn in sorted(rel, key=lambda f: (universe[f].get("stargazers_count") or 0), reverse=True):
        idx += 1
        A(entry(idx, universe[fn], tags_of(universe[fn])))
    A("")
    A(f"## 2) Filtre adayları — ilişkisiz kayıtlar — {len(irr)} repo")
    A("")
    A("*Aşağıdaki kayıtlar taramaya takıldı ama VM/anticheat/evasion bağlantısı taşımadığı için kuratörlük dışı bırakılmıştır (İLİŞİKSİZ etiketi).*")
    A("")
    for fn in sorted(irr, key=lambda f: (universe[f].get("stargazers_count") or 0), reverse=True):
        idx += 1
        A(entry(idx, universe[fn], tags_of(universe[fn]), "İLİŞİKSİZ (filtre adayı)"))
    A("")
    if X:
        A("## Ek — Tur Sorguları (tekrarlanabilirlik)")
        A("")
        A("- **Vn turu (157 sorgu):** fill / giants yıl-dilimleri / 28 topic / 36 ifade / 7 vendor × 5 yıl penceresi — detay: virtualmachine_detect.md Ek A")
        A("")
        A(f"- **Vn+2 turu (2. sıçrama, {N_Q_V2} sorgu) sorgu aileleri:**")
        A("- **readme (37):** 8 çekirdek terim `in:readme` × hem best-match hem stars sıralı (10 sayfa) — " + " | ".join(f"`{t}`" for t in X.RM_BOTH) + "; ayrıca 21 vendor/araç terimi (`vmware detection in:readme` ... `pafish in:readme`, `al-khaser in:readme`, `vmaware in:readme`)")
        A("- **langs (32):** " + " | ".join(f"`{t} language:{lg}` ({pg}s)" for t, lg, pg in X.LANGS))
        A("- **topics2 (26):** " + " | ".join(f"`topic:{t}` ({pg}s)" for t, pg in X.TOPICS2))
        A("- **stars (42):** büyük topluların GÖRÜNMEYEN kuyruğu yıldız aralığına bölündü: " + " ; ".join(f"`{base}` → " + ", ".join(r for r, _ in slices) for base, slices in X.STAR_SLICES))
        A("- **fill2 (36):** " + " | ".join(f"`{t}` ({pg}s)" for t, pg in X.FILL2))
        A("- **windows2 (17):** " + " | ".join(f"`{t} {w}`" for t, w, pg in X.WINDOWS2))
        A("- **phrases2 (39):** anticheat vendorları ve evasion araç aileleri — " + " | ".join(f"`{t}`" for t, pg in X.PHRASES2))
        A("- **intl2 (21):** JP/KR/RU/ES/FR/DE/PT/CN — " + " | ".join(f"`{t}`" for t, pg in X.INTL2))
        A("")
    with open(os.path.join(DL, "firstscan.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print(f"firstscan.md: {idx} satir yazildi")

    # ---------- 2) favorite.md ----------
    scored = sorted(rel, key=lambda fn: sel_rel[fn][0]["_score"], reverse=True)
    target = 500
    fav_names = set(known_names)
    zero_added = 0
    for fn in scored:
        if zero_added >= 130:
            break
        if (sel_rel[fn][0].get("stargazers_count") or 0) <= 3 and sel_rel[fn][0].get("description") and fn not in fav_names:
            fav_names.add(fn)
            zero_added += 1
    for fn in scored:
        if len(fav_names) >= target:
            break
        fav_names.add(fn)
    sel_fav = {fn: sel_rel[fn] for fn in fav_names if fn in sel_rel}
    secs_fav = build_sections(sel_fav, known_names, {"top": 50, "zero": 130, "recent": 130})
    L = []
    A = L.append
    A("# favorite — En İyi 500 Seçki (Vn + Vn+2 tam havuzdan)")
    A("")
    A("> REPO_COLLECTION_AI — 2 sıçramalı derin taramanın TÜM ilgili havuzundan skorlanarak seçilen en iyi 500 proje.")
    A("> Skor: yıldız + fork + VM/anticheat/evasion anahtar kelime yoğunluğu + aktivite + güncellik.")
    A("> Kaynak envanter: firstscan.md | Ana kuratörlük dosyası: virtualmachine_detect.md")
    A("")
    A(f"- **Toplam seçki: {len(fav_names)}** | Veri: GitHub Search API | Tarih: {TODAY}")
    A(f"- Havuz: {len(universe)} benzersiz repo, {n_q_all} sorgu, ~{n_raw_total} ham kayıt (2 sıçrama)")
    n1000, n100, n10, n0, nrec, lang_s = stats_of([sel_fav[fn][0] for fn in sel_fav])
    A(f"- Yıldız dağılımı: 1000+ : {n1000} | 100–999: {n100} | 10–99: {n10} | 0–9: {n0} | son 18 ay güncel: {nrec}")
    A(f"- Başlıca diller: {lang_s}")
    A("")
    A("**Satır formatı:** İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("## İçindekiler")
    for i, (t, note, items) in enumerate(secs_fav, 1):
        A(f"{i}. {t} ({len(items)})")
    A("")
    idx = 0
    for i, (title, note, items) in enumerate(secs_fav, 1):
        A(f"## {i}) {title} — {len(items)} proje")
        A("")
        A(f"*{note}*")
        A("")
        for fn in items:
            idx += 1
            r, tg = sel_fav[fn]
            extra = ""
            if fn == "ayoubfaouzi/al-khaser":
                extra = " — **KULLANICI REFERANSI:** efsane anti-analysis araç seti"
            A(entry(idx, r, tg, extra.strip() or None))
        A("")
    with open(os.path.join(DL, "favorite.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print(f"favorite.md: {idx} satir yazildi")

    # ---------- 3) virtualmachine_detect.md v3 ----------
    shutil.copy2(VD, os.path.join(DATA, "v2_backup.md"))
    v2 = open(VD, encoding="utf-8").read()
    i1 = v2.find("\n## 1)")
    ia = v2.find("\n## Ek A")
    ib = v2.find("\n## Ek B")
    body = v2[i1:ia]
    ek_a = v2[ia:ib].rstrip("\n")
    ek_b = v2[ib:].rstrip("\n")
    body_hash = hashlib.md5(body.encode("utf-8")).hexdigest()
    v2_names = set(u[len("https://github.com/"):] for u in re.findall(r"— (https://github\.com/[^ ]+) — ", body))
    n_entries_v2 = len(re.findall(r"^- \*\*\d+\. ", body, re.M))
    titles = re.findall(r"^## (\d+\)) (.+?)(?: — (\d+) proje)?$", body, re.M)
    print(f"v2: {n_entries_v2} girdi, {len(v2_names)} benzersiz isim | body md5: {body_hash}")
    assert n_entries_v2 == 1163, f"v2 girdi sayisi 1163 degil: {n_entries_v2}"

    new_pool = [fn for fn in rel if fn not in v2_names]
    print(f"v2'de olmayan yeni ilgili repo: {len(new_pool)}")
    new_sel = {fn: sel_rel[fn] for fn in new_pool}

    caps_new = {"top": 60, "zero": 100, "recent": 80,
                "anticheat": 70, "bypass": 60, "ai": 25, "meta": 10, "other": 60}
    secs_new = build_sections(new_sel, set(), caps_new)
    n_new = sum(len(items) for t, n, items in secs_new)

    L = []
    A = L.append
    A("# virtualmachine_detect — VM Tespit / Engelleme / Bypass Kaynak Koleksiyonu (v3)")
    A("")
    A("> **REPO_COLLECTION_AI — bilgi kaynak toplama aşaması (v3, 2 sıçramalı derin tarama ile büyütüldü).**")
    A("> Amaç: VMware / VirtualBox / Hyper-V / QEMU-KVM / Xen / Parallels sanallaştırma katmanlarını")
    A("> Windows 7 / 10 / 11 misafirlerinde tespit eden, VM altında çalışmayı engelleyen (anticheat tarzı)")
    A("> ve tespiti atlatan (bypass) açık kaynak projeleri tek dosyada toplamak. Bu repolardan tüm VM")
    A("> tespit yöntemleri çıkarılacak; nihai hedef 'en koruyucu' tespit/koruma projesi (bkz. guided.md).")
    A("")
    A(f"- **Toplam proje: 500 (v1) + 663 (Vn turu) + {n_new} (Vn+2 2. sıçrama) = {1163 + n_new}**")
    A(f"- Tarama: {n_q_all} sorgu (79 + 157 + {N_Q_V2}), ~{n_raw_total} ham kayıt, {len(universe)} benzersiz repo; tam envanter firstscan.md'de")
    combined = [universe[fn] for fn in (set(v2_names) | {f for t, n, items in secs_new for f in items})]
    n1000, n100, n10, n0, nrec, lang_s = stats_of(combined)
    A(f"- Yıldız dağılımı (dosyadaki projeler): 1000+ : {n1000} | 100–999: {n100} | 10–99: {n10} | 0–9: {n0} | son 18 ay güncel: {nrec}")
    A(f"- Başlıca diller: {lang_s} | Veri: GitHub Search API | Tarih: {TODAY}")
    A("")
    A("**Satır formatı:** İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("**Özellik etiketleri:** EN ÇOK YILDIZLI (>=500 yıldız), SON GÜNCELLENMİŞ (son 18 ay), YILDIZ YOK/AZ (<=3), ANTICHEAT, VM BYPASS/ESCAPE, AI/ML, KAYNAK LİSTESİ, ARŞİV, FORK.")
    A("")
    A("## İçindekiler")
    for num_title in titles:
        num = num_title[0]
        title = num_title[1]
        cnt = num_title[2] or "?"
        A(f"{num[:-1]}. {title.rsplit(' — ', 1)[0]} ({cnt})")
    for i, (t, note, items) in enumerate(secs_new, 19):
        A(f"{i}. 2. SIÇRAMA: {t} ({len(items)})")
    A("Ek A — Arama sorguları (tekrarlanabilirlik için)")
    A("")
    A("## Bölüm 1–18: V1 + Vn seçimi (değişmeden korunmuştur)")
    A("")
    L.append(body.rstrip("\n"))
    A("")
    idx = n_entries_v2
    for i, (title, note, items) in enumerate(secs_new, 19):
        A(f"## {i}) 2. SIÇRAMA — YENİ — {title} — {len(items)} proje")
        A("")
        A(f"*Vn+2 2. sıçramada (in:readme yüzeyi, yıldız-kuyruğu dilimleri, dil/topic dilimleri, anticheat-vendor ve uluslararası sorgular) keşfedilen yeni projeler. {note}*")
        A("")
        for fn in items:
            idx += 1
            A(entry(idx, new_sel[fn][0], new_sel[fn][1]))
        A("")
    A("## Ek A — Arama Sorguları (tekrarlanabilirlik için)")
    A("")
    A(ek_a.split("## Ek A — Arama Sorguları (tekrarlanabilirlik için)", 1)[1].strip("\n"))
    A("")
    if X:
        A("**Vn+2 turu (v3, 2. sıçrama) yeni sorgu grupları:**")
        A("")
        A("- **readme (37 sorgu):** `in:readme` — isim/açıklama/konu dışındaki TAM README yüzeyi: 8 çekirdek terim (" + ", ".join(f"`{t}`" for t in X.RM_BOTH) + ") best-match + stars sıralı 10'ar sayfa; ayrıca 21 vendor/araç terimi")
        A("- **stars (42 sorgu):** büyük topluların görünmeyen kuyruğu yıldız aralığına bölündü — " + " ; ".join(f"`{b}`: {', '.join(r for r, _ in sl)}" for b, sl in X.STAR_SLICES))
        A("- **langs (32 sorgu):** çekirdek terimler `language:` C / C++ / C# / Python / Rust / Go / Assembly / PowerShell dilimlerine bölündü")
        A("- **topics2 (26 sorgu):** " + ", ".join(f"`topic:{t}`" for t, pg in X.TOPICS2))
        A("- **fill2 (36 sorgu):** kalan büyük terimlerin kuyrukları 1000 sonuca tamamlandı (" + ", ".join(f"`{t}`" for t, pg in X.FILL2[:12]) + ", ...)")
        A("- **windows2 (17 sorgu):** hwid spoofer / sandbox evasion / anti-vm / vm escape / vmprotect / hwid / antidetect oluşturma-yıl pencereleri")
        A("- **phrases2 (39 sorgu):** anticheat vendorları (easy anti cheat, battleye, eac/vanguard/faceit bypass), spoofer ailesi, stealth/hidden hypervisor, teknik terimler (cpuid, rdtsc, sidt, sgdt, vm fingerprinting)")
        A("- **intl2 (21 sorgu):** Japonca/Korece/Rusça/İspanyolca/Almanca/Fransızca/Portekizce/Çince (仮想マシン 検出, 가상머신 탐지, античит, 虚拟机 逃逸, 反调试, 反虚拟机, ...)")
        A("- Tam sorgu listesi: firstscan.md → Ek bölümünde.")
        A("")
    A("## Ek B — Notlar")
    A("")
    A(ek_b.split("## Ek B — Notlar", 1)[1].strip("\n"))
    A("")
    A(f"- **v3 (Vn+2 2. sıçrama turu, {TODAY}):** {N_Q_V2} yeni sorgu ile havuz {len(universe)} benzersiz repoya çıkarıldı")
    A(f"  (31.585 → {len(universe)}); önceki 1.163 satır birebir korundu, üstüne {n_new} yeni keşif eklendi. 2. sıçramanın")
    A("  yeni yüzeyleri: README içeriği (`in:readme` — tek terimde 246 bin sonuç), sıfır/düşük yıldız kuyrukları (`stars:0`, `stars:1..10`),")
    A("  dil dilimleri (`language:`), 26 yeni topic, anticheat-vendor ifadeleri ve 8 dilde uluslararası sorgular.")
    A("- Not: arama API'si sorgu başına ilk 1.000 sonucu gösterir; 'yaklaşık 500 bin proje' hedefi fiziksel olarak mevcut değil —")
    A("  2 sıçrama + dilim çeşitliliği ile nişin API üzerinden görülebilir kısmının tamamına yaklaşılmıştır.")
    A("")
    with open(VD, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print(f"virtualmachine_detect.md v3: 1163 + {n_new} = {idx} girdi yazildi")

    # koruma dogrulamasi: v3 icindeki eski govde birebir mi? (onek eslesmesi)
    v3 = open(VD, encoding="utf-8").read()
    j1 = v3.find("\n## 1)")
    ok = v3[j1:j1 + len(body)] == body
    print(f"v3 govde-koruma dogrulamasi: {'TAMAM (birebir onek eslesti)' if ok else 'HATA!'}")
    assert ok

    # ---------- 4) guided.md ----------
    gp = os.path.join(DL, "guided.md")
    g = open(gp, encoding="utf-8").read()
    g = g.replace(
        "Oluşturma: 2026-12-09 | Güncelleme: 2026-12-09 (Vn turu) | Durum: AŞAMA 1 + Vn DERİN TARAMA VE KONSOLİDASYON TAMAMLANDI",
        "Oluşturma: 2026-12-09 | Güncelleme: 2026-12-09 (Vn + Vn+2 turları) | Durum: AŞAMA 1 + 2 SİÇRAMALI DERİN TARAMA TAMAMLANDI")
    extra = f"""
## 13. Vn+2 Turu Raporu (3. Oturum — 2. Sıçrama)

Kullanıcı talimatı: "31 bin repo iyi — aynı böyle bir sıçrama daha yap." Bu oturum tamammen o sıçramadır.

- Yeni sorgu: **{N_Q_V2}** (toplam {n_q_all} sorgu, ~{n_raw_total} ham kayıt)
- Sonuç: **{len(universe)} benzersiz repo** (Vn: 31.585 → Vn+2: {len(universe)}, +%{(len(universe) - 31585) * 100 // 31585})
- İlgili/filtre: **{len(rel)} ilgili**, {len(irr)} ilişkisiz (sıkı VM/anticheat/bypass anahtar filtresi)
- Sıçramayı açan yeni yüzeyler:
  - `in:readme` — isim/açıklama/konu DIŞINDA kalan README yüzeyi ("vm detection in:readme" tek başına 246.093 sonuç)
  - `stars:0` / `stars:1..10` — büyük topluların (topic:sandbox 8.674, topic:virtual-machine 4.825, 过检测 3.543) API'nin 1000-sonuç perdesinin arkasındaki kuyruğu
  - `language:` dil dilimleri (C/C++/C#/Python/Rust/Go/Assembly/PowerShell), 26 yeni topic, anticheat-vendor ifadeleri (easy anti cheat, battleye, eac/vanguard/faceit bypass, kmbox, pcileech), spoofer/stealth-hypervisor aileleri, 8 dilde uluslararası sorgular
- Üretilen/güncellenen dosyalar: firstscan.md ({len(rel) + len(irr)} satır), favorite.md (en iyi 500, yeni havuzdan),
  virtualmachine_detect.md **v3** (önceki 1.163 satır birebir korundu + {n_new} yeni = {1163 + n_new}), guided.md

## 14. Sonraki Oturum İçin İlk Emir (en güncel)

Aşama 2'yi SÜRDÜR: virtualmachine_detect.md v3 + firstscan.md'deki repoların KAYNAK KODUNDAN teknik
çıkarımı (README değil kod): al-khaser → pafish → VMAware → GoDefender → HypervisorsDetection →
VBoxHardenedLoader/VmwareHardenedLoader → qemu-anti-detection → Vn+2 sıçramasında bulunan sıfır-yıldızlı
niş hazineleri (firstscan.md 1. bölüm sıralamasında üstte gelen yeni adaylar). Her repodan
"teknik → API/register/artefakt → kod parçası" notu; teknik-özet matrisi (repo × 16 yöntem ailesi)
büyütülür. Hedef: 50 reponun kod düzeyinde işlenmesi ve koruma mimarisinin (Aşama 4) taslak şeması.
Tarama tarafında API yüzeyi doyuma ulaşmıştır; yeni repo keşfi bundan sonra Aşama 2 sırasında
kod-içi atıflarla (README'de geçen bağlı repolar) organik olarak yapılacaktır.
"""
    if "## 13. Vn+2 Turu Raporu" not in g:
        g = g.rstrip("\n") + "\n" + extra
    with open(gp, "w", encoding="utf-8") as f:
        f.write(g + "\n")
    print("guided.md guncellendi")


if __name__ == "__main__":
    main()
