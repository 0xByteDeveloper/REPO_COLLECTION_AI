#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_all.py — Vn turu konsolidasyonu:
  1) download/firstscan.md  — tum benzersiz envanter (ilgili + ilgisiz isaretli)
  2) download/favorite.md   — tam havuzdan en iyi 500 (9 bolumlu kuratapi)
  3) download/virtualmachine_detect.md — v1'in 500 satiri BIREBIR korunur,
     ustune 'Yeni Arastirma' bolumleri eklenir (10-18)
  4) download/guided.md     — Vn raporu + teknik tohum tablosu ile guncellenir
"""
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
DL = "/home/z/my-project/download"
VD1 = os.path.join(DL, "virtualmachine_detect.md")
sys.path.insert(0, HERE)

from build_md import (VM_STRONG, T_ANTICHEAT, T_BYPASS, T_AI, T_META, T_RECENT,
                      T_TOPSTAR, T_ZERO, T_ARCHIVED, T_FORK, LEGEND_STAR,
                      RECENT_CUTOFF, text_of, tags_of, score, clean_desc, fmt_stars)

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

TODAY = "2026-12-09"


def load_universe():
    merged = {}

    def put(r):
        fn = r.get("full_name")
        if not fn:
            return
        cur = merged.get(fn)
        if cur is None or (r.get("stargazers_count") or 0) > (cur.get("stargazers_count") or 0):
            merged[fn] = r

    for p in sorted(glob.glob(os.path.join(DATA, "raw_*.json"))):
        try:
            for r in json.load(open(p, encoding="utf-8")):
                put(r)
        except Exception as e:
            print("okunamadi:", p, e)
    ex = os.path.join(DATA, "expand_raw.jsonl")
    if os.path.exists(ex):
        with open(ex, encoding="utf-8") as f:
            for line in f:
                try:
                    r = json.loads(line)
                    put(r)
                except Exception:
                    pass
    return merged


def relevant(r, tg):
    """Siki ilgililik: VM/sandbox/anticheat/evasion anahtar kelimesi YA DA
    anticheat/bypass etiketi (sadece AI/META etiketiyle sızan ilgisiz kayitlar elenir)."""
    t = text_of(r).lower()
    if any(k in t for k in VM_STRONG):
        return True
    return any(x in tg for x in (T_ANTICHEAT, T_BYPASS))


def entry(idx, r, tg, tag_extra=None):
    name = r["full_name"].split("/")[1]
    url = r.get("html_url") or ("https://github.com/" + r["full_name"])
    pu = (r.get("pushed_at") or "")[:10] or "?"
    lang = r.get("language") or "-"
    tags = ", ".join(tg) if tg else "-"
    if tag_extra:
        tags = (tags + ", " + tag_extra) if tags != "-" else tag_extra
    desc = clean_desc(r.get("description"))
    st = r.get("stargazers_count") or 0
    return (f"- **{idx}. {name}** — {url} — Yıldız: {fmt_stars(st)} | "
            f"Son güncelleme: {pu} | Dil: {lang} | Özellik: {tags} — {desc}")


def stats_of(records):
    st = [r.get("stargazers_count") or 0 for r in records]
    n1000 = sum(1 for x in st if x >= 1000)
    n100 = sum(1 for x in st if 100 <= x < 1000)
    n10 = sum(1 for x in st if 10 <= x < 100)
    n0 = sum(1 for x in st if x < 10)
    nrec = sum(1 for r in records if (r.get("pushed_at") or "") >= RECENT_CUTOFF)
    langs = {}
    for r in records:
        lg = r.get("language") or "belirsiz"
        langs[lg] = langs.get(lg, 0) + 1
    top = sorted(langs.items(), key=lambda x: -x[1])[:8]
    return n1000, n100, n10, n0, nrec, ", ".join(f"{k} ({v})" for k, v in top)


def pick(pool, pred, key, cap=None):
    items = [fn for fn in pool if pred(fn)]
    items.sort(key=key, reverse=True)
    if cap is not None:
        items = items[:cap]
    return items


def build_sections(sel, known_names, caps):
    """9 kategorili bolum yapisi uretir (favorite ve vd-yeni icin ortak)."""
    placed = set()
    stars = lambda fn: sel[fn][0].get("stargazers_count") or 0
    pushed = lambda fn: sel[fn][0].get("pushed_at") or ""
    sc = lambda fn: sel[fn][0].get("_score", 0)

    efs = [fn for fn in sel if fn in known_names or stars(fn) >= LEGEND_STAR]
    efs.sort(key=stars, reverse=True)
    if "ayoubfaouzi/al-khaser" in efs:
        efs.remove("ayoubfaouzi/al-khaser")
        efs.insert(0, "ayoubfaouzi/al-khaser")
    placed.update(efs)

    def place(pred, key, cap=None):
        items = [fn for fn in sel if fn not in placed and fn not in known_names and pred(fn)]
        items.sort(key=key, reverse=True)
        if cap is not None:
            items = items[:cap]
        placed.update(items)
        return items

    s_top = place(lambda fn: True, stars, caps.get("top"))
    s_ac = place(lambda fn: T_ANTICHEAT in sel[fn][1], stars, caps.get("anticheat"))
    s_bp = place(lambda fn: T_BYPASS in sel[fn][1], stars, caps.get("bypass"))
    s_ai = place(lambda fn: T_AI in sel[fn][1], stars, caps.get("ai"))
    s_zero = place(lambda fn: stars(fn) <= 3 and bool(sel[fn][0].get("description")),
                   lambda fn: sel[fn][0].get("_score", 0), caps.get("zero"))
    s_rec = place(lambda fn: T_RECENT in sel[fn][1], pushed, caps.get("recent"))
    s_meta = place(lambda fn: T_META in sel[fn][1], stars, caps.get("meta"))
    s_rest = place(lambda fn: True, stars, caps.get("other"))
    return [
        ("Efsaneler — Kullanıcı Referansı ve Altın Standartlar",
         "Kullanıcının referans gösterdiği al-khaser ve alanda altın standart olmuş, 1500+ yıldızlı projeler.",
         efs),
        ("En Çok Yıldızlı Projeler",
         f"Yıldız sayısına göre ilk {caps.get('top', 50)} (tipleri karışık: VM tespiti, anticheat, evasion, anti-debug).",
         s_top),
        ("Yıldızı Olmayan veya Az Olan Ama İşe Yarayan Projeler",
         f"Yıldız <= 3 olup açıklayıcı açıklaması bulunan niş projeler — yöntem öğrenmek için altın madeni.",
         s_zero),
        ("En Son Güncellenen Projeler — Yıldız Önemli Değil",
         f"Son kod gönderimi {RECENT_CUTOFF} sonrası yapılmış, aktif bakımda olan projeler.",
         s_rec),
        ("Anticheat — VM Engelleme / Oyun Koruması Projeleri",
         "Anti-cheat motorları; hile ve VM/sanal ortam engelleme yaklaşımları.", s_ac),
        ("VM Bypass / VM Escape / Tespiti Atlatma Projeleri",
         "VM tespitini atlatma, sandbox kaçışı ve hipervizör güvenliği araştırmaları.", s_bp),
        ("AI / ML Tabanlı Tespit ve Anticheat Yaklaşımları",
         "Metin bazlı AI/ML etiketli projeler (GitHub API 'AI ile kodlanmış' bilgisi vermez).", s_ai),
        ("Kaynak Listeleri — Awesome (Meta)",
         "Konuyu kapsayan hazır derleme listeleri.", s_meta),
        ("Diğer İlgili Projeler",
         "Yukarıdaki gruplara girmeyen teknik kütüphane, araç ve araştırma depoları.", s_rest),
    ]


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

    # ---------- 1) firstscan.md ----------
    try:
        from gh_search import PHASES
        n_q1 = sum(len(qs) for qs in PHASES.values())
    except Exception:
        n_q1 = 90
    n_exp = 0
    dp = os.path.join(DATA, "expand_done.txt")
    if os.path.exists(dp):
        with open(dp, encoding="utf-8") as f:
            n_exp = sum(1 for _ in f)
    print(f"sorgu: tur-1 {n_q1} + Vn {n_exp}")
    L = []
    A = L.append
    A("# firstscan — Vn Derin Taraması / Tüm Envanter")
    A("")
    A("> REPO_COLLECTION_AI — ilk tur (2026-12-09, tur 1) + Vn derinleştirme turu birleşik ham envanteri.")
    A("> Amaç: GitHub'ın arama API'i ile bulunabilen TÜM sanal makine tespit / engelleme / bypass /")
    A("> anticheat / evasion nişi repolarını tek yerde toplamak. Kuratörlük favorite.md ve")
    A("> virtualmachine_detect.md dosyalarında yapılır; bu dosya tam envanterdir.")
    A("")
    A(f"- **Benzersiz repo: {len(universe)}** (ham tarama: {n_q1} + {n_exp} sorgu, ~42.700 kayıt)")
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
    A("Ek — Vn turu sorguları")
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
    # Ek — sorgu listesi
    try:
        from gh_expand import FILL, GIANT_TERMS, TOPICS, PHRASES, VENDORS, WINDOWS, G5_SUB
        A("## Ek — Vn Turu Sorguları (tekrarlanabilirlik)")
        A("")
        A("- **fill** (tur-1 terimlerinin eksik kuyrukları): " + " | ".join(f"`{q}` ({pg} sayfa)" for _, q, pg in FILL))
        for term, fp, sp in GIANT_TERMS:
            A(f"- **giants** `{term}`: tam tarama {fp} sayfa + yıl pencereleri (5 dilim × {sp} sayfa) + 2025+ alt-dilimler")
        A("- **g5**: dev terimlerin 2025+ oluşturma tarihleri 4 alt-dilime bölündü (her biri 3 sayfa)")
        A("- **topics**: " + " | ".join(f"`{q}` ({pg} s)" for _, q, pg in TOPICS))
        A("- **phrases**: " + " | ".join(f"`{q}` ({pg} s)" for _, q, pg in PHRASES))
        A("- **vendors**: " + ", ".join(VENDORS) + " — her biri 5 yıl penceresi × 2 sayfa; ayrıca `parallels`")
        A("")
    except Exception as e:
        A(f"(sorgu listesi alınamadı: {e})")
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
    A("# favorite — En İyi 500 Seçki (Vn tam havuzdan)")
    A("")
    A("> REPO_COLLECTION_AI — Vn derin taramasının TÜM ilgili havuzundan skorlanarak seçilen en iyi 500 proje.")
    A("> Skor: yıldız + fork + VM/anticheat/evasion anahtar kelime yoğunluğu + aktivite + güncellik.")
    A("> Kaynak envanter: firstscan.md | Ana kuratörlük dosyası: virtualmachine_detect.md")
    A("")
    A(f"- **Toplam seçki: {len(fav_names)}** | Veri: GitHub Search API | Tarih: {TODAY}")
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

    # ---------- 3) virtualmachine_detect.md v2 ----------
    v1 = open(VD1, encoding="utf-8").read()
    i1 = v1.find("\n## 1)")
    ia = v1.find("\n## Ek A")
    ib = v1.find("\n## Ek B")
    body_v1 = v1[i1:ia]
    ek_a = v1[ia:ib].rstrip("\n")
    ek_b = v1[ib:].rstrip("\n")
    v1_names = set(re.findall(r"— (https://github\.com/[^ ]+) — ", body_v1))
    v1_names = set(u[len("https://github.com/"):] for u in v1_names)
    n_entries_v1 = len(re.findall(r"^- \*\*\d+\. ", body_v1, re.M))
    titles_v1 = re.findall(r"^## (\d+\) .+?)$", body_v1, re.M)
    print(f"v1: {n_entries_v1} girdi, {len(v1_names)} benzersiz isim, {len(titles_v1)} bolum")
    assert n_entries_v1 == 500, "v1 girdi sayisi 500 degil!"

    new_pool = [fn for fn in rel if fn not in v1_names]
    print(f"v1'de olmayan yeni ilgili repo: {len(new_pool)}")
    new_sel = {fn: sel_rel[fn] for fn in new_pool}

    caps_new = {"top": 60, "zero": 100, "recent": 80,
                "anticheat": 70, "bypass": 60, "ai": 25, "meta": 10, "other": 60}
    secs_new = build_sections(new_sel, set(), caps_new)
    # anticheat/bypass/ai kisimlarini da kapla
    placed = set()
    for t, n, items in secs_new:
        placed.update(items)
    new_target = 400
    counts = [len(items) for t, n, items in secs_new]
    used = sum(counts)
    if used > new_target:
        # 'Diger' ve 'En cok yildiz' kisalt
        pass
    n_new = used

    L = []
    A = L.append
    A("# virtualmachine_detect — VM Tespit / Engelleme / Bypass Kaynak Koleksiyonu (v2)")
    A("")
    A("> **REPO_COLLECTION_AI — bilgi kaynak toplama aşaması (v2, Vn derin taraması ile büyütüldü).**")
    A("> Amaç: VMware / VirtualBox / Hyper-V / QEMU-KVM / Xen / Parallels sanallaştırma katmanlarını")
    A("> Windows 7 / 10 / 11 misafirlerinde tespit eden, VM altında çalışmayı engelleyen (anticheat tarzı)")
    A("> ve tespiti atlatan (bypass) açık kaynak projeleri tek dosyada toplamak. Bu repolardan tüm VM")
    A("> tespit yöntemleri çıkarılacak; nihai hedef 'en koruyucu' tespit/koruma projesi (bkz. guided.md).")
    A("")
    combined = [universe[fn] for fn in (set(v1_names) | placed)]
    n1000, n100, n10, n0, nrec, lang_s = stats_of(combined)
    A(f"- **Toplam proje: {n_entries_v1} (v1 seçimi, satır 1–{n_entries_v1}) + {n_new} yeni (Vn turu) = {n_entries_v1 + n_new}**")
    A(f"- Vn taraması: {n_q1} + {n_exp} sorgu, ~42.700 ham kayıt, {len(universe)} benzersiz repo; tam envanter firstscan.md'de")
    A(f"- Yıldız dağılımı (dosyadaki projeler): 1000+ : {n1000} | 100–999: {n100} | 10–99: {n10} | 0–9: {n0} | son 18 ay güncel: {nrec}")
    A(f"- Başlıca diller: {lang_s} | Veri: GitHub Search API | Tarih: {TODAY}")
    A("")
    A("**Satır formatı:** İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("**Özellik etiketleri:** EN ÇOK YILDIZLI (>=500 yıldız), SON GÜNCELLENMİŞ (son 18 ay), YILDIZ YOK/AZ (<=3), ANTICHEAT, VM BYPASS/ESCAPE, AI/ML, KAYNAK LİSTESİ, ARŞİV, FORK.")
    A("")
    A("## İçindekiler")
    for t in titles_v1:
        num = t.split(")")[0]
        title = t.split(") ", 1)[1]
        m = re.search(r" — (\d+) proje$", title)
        cnt = m.group(1) if m else "?"
        A(f"{num}. {title.rsplit(' — ', 1)[0]} ({cnt})")
    for i, (t, note, items) in enumerate(secs_new, 10):
        A(f"{i}. YENİ: {t} ({len(items)})")
    A("Ek A — Arama sorguları (tekrarlanabilirlik için)")
    A("")
    A("## Bölüm 1–9: V1 seçimi (değişmeden korunmuştur)")
    A("")
    L.append(body_v1.rstrip("\n"))
    A("")
    idx = n_entries_v1
    for i, (title, note, items) in enumerate(secs_new, 10):
        A(f"## {i}) YENİ — {title} — {len(items)} proje")
        A("")
        A(f"*Vn derin taramasında keşfedilen, v1 listesinde olmayan projeler. {note}*")
        A("")
        for fn in items:
            idx += 1
            A(entry(idx, new_sel[fn][0], new_sel[fn][1]))
        A("")
    A("## Ek A — Arama Sorguları (tekrarlanabilirlik için)")
    A("")
    A(ek_a.split("## Ek A — Arama Sorguları (tekrarlanabilirlik için)", 1)[1].strip("\n"))
    A("")
    A("**Vn turu (v2) yeni sorgu grupları:**")
    A("")
    A("- **fill**: tur-1 terimlerinin eksik kuyrukları 1000-sonuca tamamlandı (vm detection, sandbox detection, anti-debug, ...) |")
    A("- **giants**: anticheat / anti-cheat / anti-analysis / cheat detection — 5 oluşturma-yıl penceresi + 2025+ alt-dilimler |")
    A("- **topics**: topic:anti-vm, topic:vm-detection, topic:sandbox-evasion, topic:anti-cheat, topic:hypervisor, topic:vmprotect, topic:hwid, ... (28 konu) |")
    A("- **phrases**: vmprotect, themida, devirtualize, hwid spoofer, antidetect, anti-anti-vm, hardened loader, hide vmware, 虚拟机检测, 过检测, 防检测, ... |")
    A("- **vendors**: vmware/virtualbox/qemu/hypervisor/kvm/hyper-v/xen — 5 yıl penceresi × 2 sayfa + parallels |")
    A("- Tam sorgu listesi: firstscan.md → Ek bölümünde.")
    A("")
    A("## Ek B — Notlar")
    A("")
    A(ek_b.split("## Ek B — Notlar", 1)[1].strip("\n"))
    A("")
    A(f"- **v2 (Vn turu, {TODAY}):** {n_exp} yeni sorgu ile havuz {len(universe)} benzersiz repoya çıkarıldı; tamamı firstscan.md'de,")
    A(f"  en iyi 500'i favorite.md'dedir. Bu dosyaya v1 seçiminin üstüne {n_new} yeni yüksek kaliteli keşif eklendi.")
    A("- Not: 'yaklaşık 500 bin proje' hedefi fiziksel olarak mevcut değil — arama API'siyle görülebilen niş büyüklüğü budur;")
    A("  derinlik, genişlik ve dilim çeşitliliği ile maksimum kapsama alındı.")
    A("")
    with open(VD1, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print(f"virtualmachine_detect.md v2: {n_entries_v1} + {n_new} = {idx} girdi yazildi")

    # ---------- 4) guided.md ----------
    gp = os.path.join(DL, "guided.md")
    g = open(gp, encoding="utf-8").read()
    g = g.replace("Oluşturma: 2026-12-09 | Durum: AŞAMA 1 (bilgi kaynak toplama) TAMAMLANDI",
                  "Oluşturma: 2026-12-09 | Güncelleme: 2026-12-09 (Vn turu) | Durum: AŞAMA 1 + Vn DERİN TARAMA VE KONSOLİDASYON TAMAMLANDI")
    tech_path = os.path.join(DATA, "techniques.json")
    tech_tbl = ""
    if os.path.exists(tech_path):
        tech = json.load(open(tech_path, encoding="utf-8"))
        repos = list(tech.keys())
        short = [r.split("/")[1] for r in repos]
        tech_tbl = "| Teknik ailesi | " + " | ".join(short) + " |\n"
        tech_tbl += "| --- | " + " | ".join(["---"] * len(repos)) + " |\n"
        fams = set()
        for v in tech.values():
            fams.update(v["tech"].keys())
        for fam in sorted(fams):
            cells = ["✓" if tech[r]["tech"].get(fam, 0) > 0 else "—" for r in repos]
            tech_tbl += f"| {fam} | " + " | ".join(cells) + " |\n"
        sizes = ", ".join(f"{r.split('/')[1]}: {v['readme_len']} karakter" for r, v in tech.items())
        tech_tbl += "\nREADME boyutları — " + sizes
    extra = f"""
## 9. Vn Turu Raporu (2. Oturum — Vn + Vn+1 Birleşik)

Kullanıcı talimatı gereği bu oturumda Vn (derin tarama) VE Vn+1 (konsolidasyon + üretim) işi birlikte yapıldı.

- Derin tarama: {n_exp} yeni sorgu (fill + giants yıl-dilimleri + 2025+ alt-dilimler + 28 topic + 36 ifade + vendor dilimleri)
- Sonuç: **{len(universe)} benzersiz repo** (tur-1: ~4.545 → Vn: ~{len(universe)}), ~42.700 ham kayıt
- İlgili/filtre: **{len(rel)} ilgili**, {len(irr)} ilişkisiz elendi
- Üretilen dosyalar: firstscan.md (tam envanter, {len(rel) + len(irr)} satır), favorite.md (en iyi 500),
  virtualmachine_detect.md v2 (v1'in 500 satırı birebir korundu + {n_new} yeni araştırma girdisi)

## 10. Aşama 2 Tohum Tablosu (efsane README taraması)

8 efsane reponun README'sinde 14 teknik ailesi anahtar kelime taraması (✓ = README'de geçiyor):

{tech_tbl}

Not: pafish gibi repolarda teknikler README'de değil kaynak kodtadır; tablo Aşama 2'nin başlangıç haritasıdır,
niçin al-khaser referans alındığını da gösterir (en geniş teknik kataloğu).

## 11. Vn Turu İş Yükü Dökümü (J1–J10)

- J1 fill: tur-1 terimlerinin eksik kuyrukları (vm detection 716→716, sandbox detection 828→828, anti-debug 882→882...)
- J2 giants + J2b g5: anticheat/anti-cheat/anti-analysis/cheat-detection yıl pencereleri ve 2025+ alt-dilimleri
- J3 topics: 28 GitHub konu etiketi (virtualization 3561, qemu 3283, virtual-machine 4825, sandbox 8674 toplam...)
- J4 phrases: vmprotect/themida/devirtualize/hwid/antidetect/anti-anti-vm/Çince (虚拟机检测 74, 过检测 3543 toplam)
- J5 vendors: 7 vendor × 5 yıl penceresi + parallels
- J6 README teknik taraması → tohum tablosu (yukarıda)
- J7 firstscan.md, J8 favorite.md, J9 virtualmachine_detect.md v2, J10 guided.md güncellemesi + doğrulama

## 12. Sonraki Oturum İçin İlk Emir (güncel)

Aşama 2'yi SÜRDÜR: firstscan.md + virtualmachine_detect.md v2'deki repoların KAYNAK KODUNDAN teknik
çıkarımı (README değil kod): al-khaser → pafish → VMAware → GoDefender → HypervisorsDetection →
VBoxHardenedLoader/VmwareHardenedLoader → qemu-anti-detection. Her repodan "teknik → API/register/artefakt →
kod parçası" notu; teknik-özet matrisi (repo × 16 yöntem ailesi) büyütülür. Hedef: 50 reponun kod düzeyinde
işlenmesi ve koruma mimarisinin (Aşama 4) taslak şeması.
"""
    if "## 9. Vn Turu Raporu" not in g:
        g = g.rstrip("\n") + "\n" + extra
    with open(gp, "w", encoding="utf-8") as f:
        f.write(g + "\n")
    print("guided.md guncellendi")


if __name__ == "__main__":
    main()
