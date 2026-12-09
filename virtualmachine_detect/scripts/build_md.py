#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_md.py — scripts/data/raw_*.json dosyalarini birlestirir, skorlar,
~500 proje secer ve download/virtualmachine_detect.md dosyasini uretir.
Satir formati: isim — repo — Yildiz | Son guncelleme | Dil | Ozellik — aciklama
"""
import glob
import json
import os
import sys

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
OUT_PATH = "/home/z/my-project/download/virtualmachine_detect.md"

sys.path.insert(0, HERE)
from gh_search import PHASES, KNOWN

TODAY = "2026-12-09"
TARGET = 500
RECENT_CUTOFF = "2025-06-01"
TOPSTAR_CAP = 50
ZERO_CAP = 130
RECENT_CAP = 130
LEGEND_STAR = 1500

T_ANTICHEAT = "ANTICHEAT"
T_BYPASS = "VM BYPASS/ESCAPE"
T_AI = "AI/ML"
T_META = "KAYNAK LİSTESİ"
T_RECENT = "SON GÜNCELLENMİŞ"
T_TOPSTAR = "EN ÇOK YILDIZLI"
T_ZERO = "YILDIZ YOK/AZ"
T_ARCHIVED = "ARŞİV"
T_FORK = "FORK"

VM_STRONG = [
    "anti-vm", "vmware", "virtualbox", "qemu", "kvm", "hyper-v", "hypervisor", "xen",
    "sandbox", "virtual machine", "virtualmachine", "vm detection", "vm-detection",
    "vmdetect", "anti-sandbox", "anti-debug", "anti-debugging", "antidebug",
    "anti-analysis", "vm escape", "vm-escape", "vm bypass", "isvm", "vmcheck",
    "vm detector", "vm detect", "detect vm", "sandbox evasion", "parallels",
]


def text_of(r):
    return ((r.get("full_name") or "") + " " + (r.get("description") or "") + " "
            + " ".join(r.get("topics") or []))


def load_all():
    merged = {}
    for p in sorted(glob.glob(os.path.join(DATA, "raw_*.json"))):
        try:
            items = json.load(open(p, encoding="utf-8"))
        except Exception as e:
            print("okunamadi:", p, e)
            continue
        for r in items:
            fn = r.get("full_name")
            if not fn:
                continue
            cur = merged.get(fn)
            if cur is None or (r.get("stargazers_count") or 0) > (cur.get("stargazers_count") or 0):
                merged[fn] = r
    return list(merged.values())


def tags_of(r):
    t = text_of(r).lower()
    tags = []
    if any(k in t for k in ("anticheat", "anti-cheat", "anti cheat", "cheat detection",
                            "cheat-detector", "cheat detector")):
        tags.append(T_ANTICHEAT)
    vmish = any(k in t for k in ("vm", "virtual", "sandbox", "vmware", "virtualbox",
                                 "qemu", "kvm", "hyper-v", "hypervisor", "xen"))
    bypassish = any(k in t for k in ("bypass", "escape", "unhook"))
    if bypassish and vmish:
        tags.append(T_BYPASS)
    if any(k in t for k in ("machine learning", "deep learning", "neural", " llm", "gpt",
                            "artificial intelligence", "ai-", " ai ", "tensorflow",
                            "pytorch", "chatgpt")):
        tags.append(T_AI)
    if "awesome" in t:
        tags.append(T_META)
    if (r.get("pushed_at") or "") >= RECENT_CUTOFF:
        tags.append(T_RECENT)
    st = r.get("stargazers_count") or 0
    if st >= 500:
        tags.append(T_TOPSTAR)
    elif st <= 3:
        tags.append(T_ZERO)
    if r.get("archived"):
        tags.append(T_ARCHIVED)
    if r.get("fork"):
        tags.append(T_FORK)
    return tags


def score(r, tg):
    t = text_of(r).lower()
    s = (r.get("stargazers_count") or 0) + 2 * (r.get("forks_count") or 0)
    hits = 0
    for k in VM_STRONG:
        if k in t:
            hits += 1
            if hits >= 3:
                break
    s += hits * 25
    if T_ANTICHEAT in tg:
        s += 20
    if T_BYPASS in tg:
        s += 20
    if T_AI in tg:
        s += 12
    if r.get("description"):
        s += 8
    if r.get("language") in ("C", "C++", "C#", "Rust", "Assembly", "Go", "Zig"):
        s += 10
    if T_RECENT in tg:
        s += 12
    if T_ARCHIVED in tg:
        s -= 12
    jvm_noise = (any(k in t for k in ("jvm", "jdk", "java virtual"))
                 and T_ANTICHEAT not in tg and hits == 0)
    if jvm_noise:
        s -= 400
    return s


def clean_desc(d):
    d = " ".join((d or "").split())
    if len(d) > 160:
        d = d[:157].rstrip() + "..."
    return d if d else "(açıklama yok)"


def fmt_stars(st):
    if st >= 1000:
        return f"{st / 1000:.1f}k".replace(".0k", "k")
    return str(st)


def main():
    all_repos = load_all()
    known = {}
    kp = os.path.join(DATA, "raw_known.json")
    if os.path.exists(kp):
        for r in json.load(open(kp, encoding="utf-8")):
            if r.get("full_name"):
                known[r["full_name"]] = r
    known_names = set(known)
    print(f"benzersiz repo havuzu: {len(all_repos)} | efsane referans: {len(known_names)}")

    # Ilgililik filtresi: metninde hicbir VM/sandbox/anticheat/evasion anahtar
    # kelimesi gecmeyen ve hicbir ozellik etiketi tasiyan kayitlar elenir.
    def relevant(r, tg):
        t = text_of(r).lower()
        if any(k in t for k in VM_STRONG):
            return True
        return any(x in tg for x in (T_ANTICHEAT, T_AI, T_META, T_BYPASS))

    pool = []
    pool_names = set()
    skipped = 0
    for r in all_repos:
        fn = r.get("full_name")
        st = r.get("stargazers_count") or 0
        if r.get("fork") and st < 100 and fn not in known_names:
            continue
        tg = tags_of(r)
        if fn not in known_names and not relevant(r, tg):
            skipped += 1
            continue
        if fn not in pool_names:
            pool.append(r)
            pool_names.add(fn)
    print("ilgililik filtresiyle elenen:", skipped)

    scored = []
    for r in pool:
        tg = tags_of(r)
        scored.append((score(r, tg), r, tg))
    scored.sort(key=lambda x: x[0], reverse=True)

    # Kullanici talebi: "yildizi olmayan ama bircok ise yarayanlar" icin ayri kota.
    # Once en iyi ZERO_CAP adet yildizsiz-aciklamali proje secime zorla dahil edilir,
    # kalan slotlar en yuksek skorlularla doldurulur.
    selected_names = set(known_names)
    zero_added = 0
    for s, r, tg in scored:
        if zero_added >= ZERO_CAP:
            break
        fn = r["full_name"]
        if ((r.get("stargazers_count") or 0) <= 3 and r.get("description")
                and fn not in selected_names):
            selected_names.add(fn)
            zero_added += 1
    print("yildizsiz kota eklenen:", zero_added)
    for s, r, tg in scored:
        if len(selected_names) >= TARGET:
            break
        selected_names.add(r["full_name"])
    sel = {}
    for s, r, tg in scored:
        if r["full_name"] in selected_names:
            sel[r["full_name"]] = (r, tg)
    for fn, r in known.items():
        sel.setdefault(fn, (r, tags_of(r)))

    total = len(sel)
    print("secilen toplam proje:", total)

    def stars(r):
        return r.get("stargazers_count") or 0

    def pushed(r):
        return r.get("pushed_at") or ""

    placed = set()

    # 1) efsaneler: kullanicinin referansi + 1500+ yildizlilar
    efs = [fn for fn in sel if fn in known_names or stars(sel[fn][0]) >= LEGEND_STAR]
    efs.sort(key=lambda fn: stars(sel[fn][0]), reverse=True)
    if "ayoubfaouzi/al-khaser" in efs:
        efs.remove("ayoubfaouzi/al-khaser")
        efs.insert(0, "ayoubfaouzi/al-khaser")
    placed.update(efs)

    def place(pred, sorter, cap=None):
        items = [fn for fn in sel
                 if fn not in placed and fn not in known_names
                 and pred(sel[fn][0], sel[fn][1])]
        items.sort(key=lambda fn: sorter(sel[fn][0]), reverse=True)
        if cap:
            items = items[:cap]
        placed.update(items)
        return items

    sec_top = place(lambda r, tg: True, stars, TOPSTAR_CAP)
    sec_anticheat = place(lambda r, tg: T_ANTICHEAT in tg, stars)
    sec_bypass = place(lambda r, tg: T_BYPASS in tg, stars)
    sec_ai = place(lambda r, tg: T_AI in tg, stars)
    sec_zero = place(lambda r, tg: (r.get("stargazers_count") or 0) <= 3 and bool(r.get("description")),
                     lambda r: score(r, tags_of(r)), ZERO_CAP)
    sec_recent = place(lambda r, tg: T_RECENT in tg, pushed, RECENT_CAP)
    sec_meta = place(lambda r, tg: T_META in tg, stars)
    sec_rest = place(lambda r, tg: True, stars)

    unplaced = [fn for fn in sel if fn not in placed]
    if unplaced:
        print("UYARI: yerlesmeyen kayit var:", len(unplaced), unplaced[:5])

    secs = [
        ("Efsaneler — Kullanıcı Referansı ve Altın Standartlar",
         "Kullanıcının referans gösterdiği al-khaser ve alanda altın standart olmuş, 1500+ yıldızlı projeler.",
         efs),
        ("En Çok Yıldızlı Projeler",
         f"Yıldız sayısına göre ilk {TOPSTAR_CAP} (tipleri karışık: VM tespiti, anticheat, evasion, anti-debug).",
         sec_top),
        ("Yıldızı Olmayan veya Az Olan Ama İşe Yarayan Projeler",
         f"Yıldız <= 3 olup açıklayıcı açıklaması bulunan niş projeler — yöntem öğrenmek için altın madeni "
         f"(bu gruptaki {ZERO_CAP} en yüksek skorlu).",
         sec_zero),
        ("En Son Güncellenen Projeler — Yıldız Önemli Değil",
         f"Son kod gönderimi {RECENT_CUTOFF} tarihinden sonra yapılmış, aktif bakımda olan projeler "
         f"(yıldızına bakılmaksızın, itibar sinyali olarak).",
         sec_recent),
        ("Anticheat — VM Engelleme / Oyun Koruması Projeleri",
         "Anti-cheat motorları; hile ve VM/sanal ortam engelleme yaklaşımları.",
         sec_anticheat),
        ("VM Bypass / VM Escape / Tespiti Atlatma Projeleri",
         "VM tespitini atlatma, sandbox kaçışı ve hipervizör güvenliği araştırmaları "
         "(saldırgan bakışı anlamak için: koruma, bypass bilinmeden güçlü olmaz).",
         sec_bypass),
        ("AI / ML Tabanlı Tespit ve Anticheat Yaklaşımları",
         "Açıklama veya konu metninde AI/ML ifadeleri geçen projeler "
         "(not: GitHub API 'AI ile kodlanmış' bilgisi vermez; etiket metin bazlıdır).",
         sec_ai),
        ("Kaynak Listeleri — Awesome (Meta)",
         "Konuyu kapsayan hazır derleme listeleri; daha derin kaynak madenciliği için başlangıç noktaları.",
         sec_meta),
        ("Diğer İlgili Projeler",
         "Taramayla gelen ve yukarıdaki gruplara girmeyen teknik kütüphane, araç ve araştırma depoları.",
         sec_rest),
    ]

    # istatistikler
    st_list = [stars(sel[fn][0]) for fn in sel]
    n_1000 = sum(1 for x in st_list if x >= 1000)
    n_100 = sum(1 for x in st_list if 100 <= x < 1000)
    n_10 = sum(1 for x in st_list if 10 <= x < 100)
    n_0 = sum(1 for x in st_list if x < 10)
    n_rec = sum(1 for fn in sel if (sel[fn][0].get("pushed_at") or "") >= RECENT_CUTOFF)
    langs = {}
    for fn in sel:
        lg = sel[fn][0].get("language") or "belirsiz"
        langs[lg] = langs.get(lg, 0) + 1
    top_langs = sorted(langs.items(), key=lambda x: -x[1])[:8]
    lang_str = ", ".join(f"{k} ({v})" for k, v in top_langs)

    L = []
    A = L.append
    A("# virtualmachine_detect — VM Tespit / Engelleme / Bypass Kaynak Koleksiyonu")
    A("")
    A("> **REPO_COLLECTION_AI — bilgi kaynak toplama aşaması.**")
    A("> Amaç: VMware / VirtualBox / Hyper-V / QEMU-KVM / Xen / Parallels sanallaştırma katmanlarını")
    A("> Windows 7 / 10 / 11 misafirlerinde tespit eden, VM altında çalışmayı engelleyen (anticheat tarzı)")
    A("> ve tespiti atlatan (bypass) açık kaynak projeleri tek dosyada toplamak. Bu repolardan tüm VM")
    A("> tespit yöntemleri çıkarılacak; nihai hedef 'en koruyucu' tespit/koruma projesi (bkz. guided.md).")
    A("")
    A(f"- **Toplam proje: {total}** (hedef ~500) | Veri: GitHub Search API | Toplama tarihi: {TODAY}")
    A(f"- Yıldız dağılımı: 1000+ : {n_1000} | 100–999: {n_100} | 10–99: {n_10} | 0–9: {n_0}")
    A(f"- Son 18 ayda güncellenen: {n_rec}")
    A(f"- Başlıca diller: {lang_str}")
    A("")
    A("**Satır formatı:** İsim — repo adresi — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("**Özellik etiketleri:** EN ÇOK YILDIZLI (>=500 yıldız), SON GÜNCELLENMİŞ (son 18 ay), "
      "YILDIZ YOK/AZ (<=3), ANTICHEAT, VM BYPASS/ESCAPE, AI/ML, KAYNAK LİSTESİ, ARŞİV, FORK.")
    A("")
    A("## İçindekiler")
    for i, (t, note, items) in enumerate(secs, 1):
        A(f"{i}. {t} ({len(items)})")
    A("Ek A — Arama sorguları (tekrarlanabilirlik için)")
    A("")

    idx = 0
    for i, (title, note, items) in enumerate(secs, 1):
        A(f"## {i}) {title} — {len(items)} proje")
        A("")
        A(f"*{note}*")
        A("")
        for fn in items:
            idx += 1
            r, tg = sel[fn]
            name = fn.split("/")[1] if "/" in fn else fn
            url = r.get("html_url") or ("https://github.com/" + fn)
            pu = (r.get("pushed_at") or "")[:10] or "?"
            lang = r.get("language") or "-"
            tag_s = ", ".join(tg) if tg else "-"
            desc = clean_desc(r.get("description"))
            extra = ""
            if fn == "ayoubfaouzi/al-khaser":
                extra = (" — **KULLANICI REFERANSI:** efsane anti-analysis araç seti "
                         "(anti-VM, anti-debug, anti-dump; orijinal LordNoteworthy/al-khaser bu adrese taşınmıştır)")
            if r.get("parent"):
                extra += f" (fork — kaynak: {r['parent']})"
            A(f"- **{idx}. {name}** — {url} — Yıldız: {fmt_stars(stars(r))} | "
              f"Son güncelleme: {pu} | Dil: {lang} | Özellik: {tag_s} — {desc}{extra}")
        A("")

    A("## Ek A — Arama Sorguları (tekrarlanabilirlik için)")
    A("")
    for pname, qs in PHASES.items():
        A(f"- **{pname}**: " + " | ".join(f"`{q}` (sıralama={s or 'best'}, {p} sayfa)" for q, s, p in qs))
    A(f"- **Efsane referanslar (manuel):** " + ", ".join(f"`{k}`" for k in KNOWN))
    A("")
    A("## Ek B — Notlar")
    A("")
    A(f"- Yıldız sayıları ve tarihler {TODAY} itibarıyla GitHub API'sinden alınmıştır.")
    A("- 'AI ile yapılmış' bilgisi GitHub API'sinde bulunmadığından, AI/ML etiketi açıklama ve konu "
      "metnine göre atanmıştır.")
    A("- Yıldız < 100 olan fork'lar gürültü olarak elenmiştir; efsane seviyedeki fork/mirror'lar üstte işaretlenmiştir.")
    A("- Bu dosya, github.com/0xByteDeveloper/REPO_COLLECTION_AI deposunun virtualmachine_detect bölümünün kaynakçasıdır.")
    A("- Liste araştırma ve savunma amaçlıdır; her proje kendi lisansına tabidir.")
    A("- Sonraki adım için bkz. guided.md: yöntem çıkarımı → kapsam matrisi → 'en koruyucu' projenin inşası.")
    A("")

    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    with open(OUT_PATH, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")

    size_kb = os.path.getsize(OUT_PATH) / 1024
    print(f"YAZILDI: {OUT_PATH}  ({total} proje, {idx} satır girdi, {size_kb:.0f} KB)")
    for i, (t, note, items) in enumerate(secs, 1):
        print(f"  bolum {i}: {t} -> {len(items)}")


if __name__ == "__main__":
    main()
