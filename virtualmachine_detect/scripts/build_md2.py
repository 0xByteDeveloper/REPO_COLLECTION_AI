#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_md2.py — Vn+Vn+1 çıktı üretici:
  firstscan.md  → taranan TÜM evren (ilgililik filtresiz, ham)
  favorite.md   → en iyi seçilen 500
  virtualmachine_detect.md v2 → önceki 500 + yeni araştırma eklentileri (YENİ etiketi)
Satır formatı: İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — açıklama
"""
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
DL = "/home/z/my-project/download"
sys.path.insert(0, HERE)
from gh_search import PHASES, KNOWN
from gh_search2 import PHASES2, CODE_QUERIES

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

TODAY = "2026-12-09"
TARGET_FAV = 500
ADD_CAP = 400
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
T_PROTECT = "KORUMA/PACKER/HWID"
T_NEW = "YENİ ARAŞTIRMA"

VM_STRONG = [
    "anti-vm", "vmware", "virtualbox", "qemu", "kvm", "hyper-v", "hypervisor", "xen",
    "sandbox", "virtual machine", "virtualmachine", "vm detection", "vm-detection",
    "vmdetect", "anti-sandbox", "anti-debug", "anti-debugging", "antidebug",
    "anti-analysis", "vm escape", "vm-escape", "vm bypass", "isvm", "vmcheck",
    "vm detector", "vm detect", "detect vm", "sandbox evasion", "parallels",
    "hwid", "vmprotect", "themida", "enigma protector", "devirtualiz",
    "code virtualizer", "anti-tamper", "anti-frida", "frida detection",
    "red pill", "redpill", "scoopydoo", "rdtsc", "cpuid", "sandboxie",
    "virtual pc", "wine detection", "emulation detection", "anti-emulation",
    "anti emulator", "anti virtualization", "virtualization detection",
    "虚拟机", "反虚拟机", "反调试", "反沙箱", "反作弊", "过检测", "防检测", "硬件指纹",
    "battleye", "easyanticheat", "easy anti cheat", "kernel anticheat",
]


def text_of(r):
    return ((r.get("full_name") or "") + " " + (r.get("description") or "") + " "
            + " ".join(r.get("topics") or []))


def load_all():
    merged = {}
    for p in sorted(glob.glob(os.path.join(DATA, "raw_*.json"))):
        try:
            with open(p, encoding="utf-8") as f:
                items = json.load(f)
        except Exception as e:
            print("okunamadı:", p, e)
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
                            "cheat-detector", "cheat detector", "battleye", "easyanticheat",
                            "easy anti cheat")):
        tags.append(T_ANTICHEAT)
    vmish = any(k in t for k in ("vm", "virtual", "sandbox", "vmware", "virtualbox",
                                 "qemu", "kvm", "hyper-v", "hypervisor", "xen"))
    bypassish = any(k in t for k in ("bypass", "escape", "unhook"))
    if bypassish and vmish:
        tags.append(T_BYPASS)
    if any(k in t for k in ("vmprotect", "themida", "enigma protector", "devirtualiz",
                            "code virtualizer", "anti-tamper", "hwid")):
        tags.append(T_PROTECT)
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
    if T_PROTECT in tg:
        s += 15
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


def old_selected_names():
    p = os.path.join(DL, "virtualmachine_detect.md")
    names = set()
    if os.path.exists(p):
        with open(p, encoding="utf-8") as f:
            t = f.read()
        for m in re.finditer(r'https://github\.com/([A-Za-z0-9_.\-]+)/([A-Za-z0-9_.\-]+)', t):
            names.add(f"{m.group(1)}/{m.group(2)}")
    return names


def relevant(r, tg):
    t = text_of(r).lower()
    if any(k in t for k in VM_STRONG):
        return True
    return any(x in tg for x in (T_ANTICHEAT, T_AI, T_META, T_BYPASS, T_PROTECT))


def entry_line(idx, fn, r, tg, new_set):
    name = fn.split("/")[1] if "/" in fn else fn
    url = r.get("html_url") or ("https://github.com/" + fn)
    pu = (r.get("pushed_at") or "")[:10] or "?"
    lang = r.get("language") or "-"
    if new_set and fn in new_set:
        tg = [T_NEW] + list(tg)
    tag_s = ", ".join(tg) if tg else "-"
    desc = clean_desc(r.get("description"))
    extra = ""
    if fn == "ayoubfaouzi/al-khaser":
        extra = (" — **KULLANICI REFERANSI:** efsane anti-analysis araç seti "
                 "(anti-VM, anti-debug, anti-dump; orijinal LordNoteworthy/al-khaser bu adrese taşınmıştır)")
    if r.get("parent"):
        extra += f" (fork — kaynak: {r['parent']})"
    return (f"- **{idx}. {name}** — {url} — Yıldız: {fmt_stars(r.get('stargazers_count') or 0)} | "
            f"Son güncelleme: {pu} | Dil: {lang} | Özellik: {tag_s} — {desc}{extra}\n")


def build_sections(sel_map, known_names):
    placed = set()

    def stars(r):
        return r.get("stargazers_count") or 0

    def pushed(r):
        return r.get("pushed_at") or ""

    efs = [fn for fn in sel_map if fn in known_names or stars(sel_map[fn][0]) >= LEGEND_STAR]
    efs.sort(key=lambda fn: stars(sel_map[fn][0]), reverse=True)
    if "ayoubfaouzi/al-khaser" in efs:
        efs.remove("ayoubfaouzi/al-khaser")
        efs.insert(0, "ayoubfaouzi/al-khaser")
    placed.update(efs)

    def place(pred, sorter, cap=None):
        items = [fn for fn in sel_map
                 if fn not in placed and fn not in known_names
                 and pred(sel_map[fn][0], sel_map[fn][1])]
        items.sort(key=lambda fn: sorter(sel_map[fn][0]), reverse=True)
        if cap:
            items = items[:cap]
        placed.update(items)
        return items

    sec_top = place(lambda r, tg: True, stars, TOPSTAR_CAP)
    sec_anticheat = place(lambda r, tg: T_ANTICHEAT in tg, stars)
    sec_protect = place(lambda r, tg: T_PROTECT in tg, stars)
    sec_bypass = place(lambda r, tg: T_BYPASS in tg, stars)
    sec_ai = place(lambda r, tg: T_AI in tg, stars)
    sec_zero = place(lambda r, tg: (r.get("stargazers_count") or 0) <= 3 and bool(r.get("description")),
                     lambda r: score(r, tags_of(r)), ZERO_CAP)
    sec_recent = place(lambda r, tg: T_RECENT in tg, pushed, RECENT_CAP)
    sec_meta = place(lambda r, tg: T_META in tg, stars)
    sec_rest = place(lambda r, tg: True, stars)

    unplaced = [fn for fn in sel_map if fn not in placed]
    if unplaced:
        print("UYARI: yerleşmeyen:", len(unplaced), unplaced[:5])

    return [
        ("Efsaneler — Kullanıcı Referansı ve Altın Standartlar",
         "Kullanıcının referans gösterdiği al-khaser ve alanda altın standart olmuş, 1500+ yıldızlı projeler.",
         efs),
        ("En Çok Yıldızlı Projeler",
         f"Yıldız sayısına göre ilk {TOPSTAR_CAP} (tipleri karışık: VM tespiti, anticheat, evasion, anti-debug).",
         sec_top),
        ("Yıldızı Olmayan veya Az Olan Ama İşe Yarayan Projeler",
         "Yıldız <= 3 olup açıklayıcı açıklaması bulunan niş projeler — yöntem öğrenmek için altın madeni.",
         sec_zero),
        ("En Son Güncellenen Projeler — Yıldız Önemli Değil",
         f"Son kod gönderimi {RECENT_CUTOFF} sonrası, aktif bakımda olan projeler (yıldızına bakılmaksızın).",
         sec_recent),
        ("Anticheat — VM Engelleme / Oyun Koruması Projeleri",
         "Anti-cheat motorları; hile ve VM/sanal ortam engelleme yaklaşımları.",
         sec_anticheat),
        ("Yazılım Koruması / Packer / HWID — VMProtect Çevresi",
         "VMProtect, Themida, Enigma koruma-analiz repoları, devirtualizasyon ve HWID spoofing "
         "(kullanıcının 'vmprotectte VM koruması' hedefinin kaynak tabanı).",
         sec_protect),
        ("VM Bypass / VM Escape / Tespiti Atlatma Projeleri",
         "VM tespitini atlatma, sandbox kaçışı ve hipervizör güvenliği araştırmaları.",
         sec_bypass),
        ("AI / ML Tabanlı Tespit ve Anticheat Yaklaşımları",
         "Açıklama veya konu metninde AI/ML ifadeleri geçen projeler (metin bazlı etikettir).",
         sec_ai),
        ("Kaynak Listeleri — Awesome (Meta)",
         "Konuyu kapsayan hazır derleme listeleri; daha derin kaynak madenciliği için başlangıç noktaları.",
         sec_meta),
        ("Diğer İlgili Projeler",
         "Taramayla gelen ve yukarıdaki gruplara girmeyen teknik kütüphane, araç ve araştırma depoları.",
         sec_rest),
    ]


def stats_of(sel_map):
    st_list = [r.get("stargazers_count") or 0 for r, tg in sel_map.values()]
    langs = {}
    for r, tg in sel_map.values():
        lg = r.get("language") or "belirsiz"
        langs[lg] = langs.get(lg, 0) + 1
    return {
        "n": len(sel_map),
        "n1000": sum(1 for x in st_list if x >= 1000),
        "n100": sum(1 for x in st_list if 100 <= x < 1000),
        "n10": sum(1 for x in st_list if 10 <= x < 100),
        "n0": sum(1 for x in st_list if x < 10),
        "nrec": sum(1 for r, tg in sel_map.values() if (r.get("pushed_at") or "") >= RECENT_CUTOFF),
        "langs": ", ".join(f"{k} ({v})" for k, v in sorted(langs.items(), key=lambda x: -x[1])[:8]),
    }


def emit_doc(path, title, head_extra, secs, sel_map, new_set, appendix, notes):
    st = stats_of(sel_map)
    L = []
    A = L.append
    A(f"# {title}\n\n")
    A("> **REPO_COLLECTION_AI — bilgi kaynak toplama aşaması.**\n")
    A("> Amaç: VMware / VirtualBox / Hyper-V / QEMU-KVM / Xen / Parallels sanallaştırma katmanlarını\n")
    A("> Windows 7 / 10 / 11 misafirlerinde tespit eden, VM altında çalışmayı engelleyen (anticheat tarzı)\n")
    A("> ve tespiti atlatan (bypass) açık kaynak projeleri tek dosyada toplamak. Nihai hedef 'en koruyucu'\n")
    A("> tespit/koruma projesi (bkz. guided.md).\n\n")
    A(f"- **Toplam proje: {st['n']}** | Veri: GitHub Search + Code API | Toplama tarihi: {TODAY}\n")
    A(f"- Yıldız dağılımı: 1000+ : {st['n1000']} | 100–999: {st['n100']} | 10–99: {st['n10']} | 0–9: {st['n0']}\n")
    A(f"- Son 18 ayda güncellenen: {st['nrec']}\n")
    A(f"- Başlıca diller: {st['langs']}\n")
    for x in head_extra:
        A(x + "\n")
    A("\n**Satır formatı:** İsim — repo adresi — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.\n\n")
    A("**Özellik etiketleri:** EN ÇOK YILDIZLI (>=500 yıldız), SON GÜNCELLENMİŞ (son 18 ay), "
      "YILDIZ YOK/AZ (<=3), ANTICHEAT, KORUMA/PACKER/HWID, VM BYPASS/ESCAPE, AI/ML, "
      "KAYNAK LİSTESİ, YENİ ARAŞTIRMA (bu sürümde derin kazıyla eklenen), ARŞİV, FORK.\n\n")
    A("## İçindekiler\n")
    for i, (t, note, items) in enumerate(secs, 1):
        A(f"{i}. {t} ({len(items)})\n")
    if appendix:
        A("Ek A — Arama sorguları (tekrarlanabilirlik için)\n")
    A("\n")
    idx = 0
    for i, (t, note, items) in enumerate(secs, 1):
        A(f"## {i}) {t} — {len(items)} proje\n\n*{note}*\n\n")
        for fn in items:
            idx += 1
            r, tg = sel_map[fn]
            A(entry_line(idx, fn, r, tg, new_set))
        A("\n")
    if appendix:
        A("## Ek A — Arama Sorguları (tekrarlanabilirlik için)\n\n")
        for line in appendix:
            A(line + "\n")
        A("\n")
    A("## Ek B — Notlar\n\n")
    for line in notes:
        A(line + "\n")
    A("\n")
    with open(path, "w", encoding="utf-8") as f:
        f.write("".join(L))
    print(f"YAZILDI: {path} ({st['n']} proje, {idx} girdi satırı, {os.path.getsize(path) / 1024:.0f} KB)")


def query_appendix():
    lines = []
    for pname, qs in PHASES.items():
        lines.append(f"- **{pname}**: " + " | ".join(f"`{q}` (sıralama={s or 'best'}, {p} sayfa)" for q, s, p in qs))
    for pname, qs in PHASES2.items():
        lines.append(f"- **derin-kazı/{pname}**: " + " | ".join(f"`{q}` (sıralama={s or 'best'}, {p} sayfa)" for q, s, p in qs))
    lines.append("- **kod-araması (CPUID imza dizileri):** " + " | ".join(f"`{q}`" for q in CODE_QUERIES))
    al = os.path.join(DATA, "awesome_lists.json")
    if os.path.exists(al):
        with open(al, encoding="utf-8") as f:
            lines.append("- **awesome-list taraması (README bağlantı madenciliği):** "
                         + " | ".join("`" + x + "`" for x in json.load(f)))
    lines.append("- **Efsane referanslar (manuel):** " + ", ".join(f"`{k}`" for k in KNOWN))
    return lines


def main():
    all_repos = load_all()
    known = {}
    kp = os.path.join(DATA, "raw_known.json")
    if os.path.exists(kp):
        with open(kp, encoding="utf-8") as f:
            for r in json.load(f):
                if r.get("full_name"):
                    known[r["full_name"]] = r
    known_names = set(known)
    old_set = old_selected_names()
    print(f"birleşik havuz: {len(all_repos)} | efsane: {len(known_names)} | önceki seçim: {len(old_set)}")

    pool = []
    pool_names = set()
    dropped_fork = 0
    dropped_rel = 0
    for r in all_repos:
        fn = r.get("full_name")
        if not fn:
            continue
        st = r.get("stargazers_count") or 0
        if r.get("fork") and st < 100 and fn not in known_names:
            dropped_fork += 1
            continue
        tg = tags_of(r)
        if fn not in known_names and not relevant(r, tg):
            dropped_rel += 1
            continue
        if fn not in pool_names:
            pool.append(r)
            pool_names.add(fn)
    for fn, r in known.items():
        if fn not in pool_names:
            pool.append(r)
            pool_names.add(fn)
    print(f"filtreli havuz: {len(pool)} (fork elenen {dropped_fork}, ilgisiz elenen {dropped_rel})")

    scored = []
    for r in pool:
        tg = tags_of(r)
        scored.append((score(r, tg), r, tg))
    scored.sort(key=lambda x: x[0], reverse=True)

    # FAVORİ: en iyi 500
    fav_names = set(known_names)
    zero_added = 0
    for s, r, tg in scored:
        if zero_added >= ZERO_CAP:
            break
        fn = r["full_name"]
        if ((r.get("stargazers_count") or 0) <= 3 and r.get("description") and fn not in fav_names):
            fav_names.add(fn)
            zero_added += 1
    for s, r, tg in scored:
        if len(fav_names) >= TARGET_FAV:
            break
        fav_names.add(r["full_name"])
    fav_map = {fn: (r, tags_of(r)) for s, r, tg in scored if r["full_name"] in fav_names}
    for fn, r in known.items():
        fav_map.setdefault(fn, (r, tags_of(r)))
    print(f"favorite: {len(fav_map)}")

    # DETECT v2: favori + önceki seçim + en iyi yeni eklentiler
    det_names = set(fav_names) | (old_set & pool_names)
    target_det = min(len(pool), TARGET_FAV + ADD_CAP)
    for s, r, tg in scored:
        if len(det_names) >= target_det:
            break
        det_names.add(r["full_name"])
    det_map = {fn: (r, tags_of(r)) for s, r, tg in scored if r["full_name"] in det_names}
    for fn, r in known.items():
        det_map.setdefault(fn, (r, tags_of(r)))
    new_set = {fn for fn in det_map if fn not in old_set}
    print(f"detect v2: {len(det_map)} (yeni eklenen: {len(new_set)})")

    # FIRSTSCAN: tüm evren
    universe = sorted(all_repos, key=lambda r: (r.get("stargazers_count") or 0), reverse=True)
    tiers = [
        ("1000+ Yıldız", lambda st: st >= 1000),
        ("100–999 Yıldız", lambda st: 100 <= st < 1000),
        ("10–99 Yıldız", lambda st: 10 <= st < 100),
        ("1–9 Yıldız", lambda st: 1 <= st < 10),
        ("0 Yıldız", lambda st: st < 1),
    ]
    L = []
    A = L.append
    A("# firstscan — İlk Taramanın Tam Evreni (HAM)\n\n")
    A("> **REPO_COLLECTION_AI — Vn+Vn+1 derin kazı.** Bu dosya, tüm sorgu dalgalarının, kod-aramasının ve\n")
    A("> awesome-list taramasının birleştirilmiş HAM evrenidir: ilgililik/fork filtresi UYGULANMAMIŞTIR.\n")
    A("> Filtrelenmiş 'en iyi' alt kümeler için bkz. favorite.md ve virtualmachine_detect.md.\n\n")
    A(f"- **Toplam benzersiz repo: {len(universe)}** | Veri: GitHub Search + Code API | Toplama tarihi: {TODAY}\n")
    tier_counts = []
    for name, pred in tiers:
        cnt = sum(1 for r in universe if pred(r.get("stargazers_count") or 0))
        tier_counts.append((name, cnt))
    A("- Katmanlar: " + " | ".join(f"{n}: {c}" for n, c in tier_counts) + "\n\n")
    A("**Satır formatı:** İsim — repo adresi — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.\n\n")
    idx = 0
    for tname, pred in tiers:
        group = [r for r in universe if pred(r.get("stargazers_count") or 0)]
        A(f"## {tname} — {len(group)} repo\n\n")
        for r in group:
            idx += 1
            fn = r.get("full_name") or "?"
            A(entry_line(idx, fn, r, tags_of(r), None))
        A("\n")
    A("## Notlar\n\n")
    A("- Bu evren, GitHub'da bu nişte bulunabilir repo evreninin tamamına yakınıdır (arama API'si\n")
    A("  ilk 1000 sonuçla sınırlıdır; nadir taşmalar olabilir).\n")
    A("- Fork'lar ve düşük yıldızlı taşmalar bilinçli olarak korunmuştur: bu bir ham ilk taramadır.\n")
    A("- Sıralama yıldıza göredir; ilgililik değerlendirmesi favorite/virtualmachine_detect dosyalarında yapılmıştır.\n\n")
    fs_path = os.path.join(DL, "firstscan.md")
    with open(fs_path, "w", encoding="utf-8") as f:
        f.write("".join(L))
    print(f"YAZILDI: {fs_path} ({len(universe)} repo, {idx} girdi satırı, {os.path.getsize(fs_path) / 1024:.0f} KB)")

    # FAVORITE.MD
    fav_secs = build_sections(fav_map, known_names)
    emit_doc(os.path.join(DL, "favorite.md"),
             "favorite — En İyi Seçilen 500 Proje",
             [f"- Bu dosya, firstscan.md evreninden ({len(universe)} repo) skorlama ve kotalarla seçilen "
              f"en iyi {TARGET_FAV} projedir."],
             fav_secs, fav_map, None,
             query_appendix(),
             [f"- Seçim {TODAY} itibarıyla; yıldız < 100 fork'lar ve ilgisiz kayıtlar elenmiştir.",
              "Tam evren için bkz. firstscan.md; genişletilmiş sürüm için bkz. virtualmachine_detect.md."])

    # DETECT v2
    det_secs = build_sections(det_map, known_names)
    src_counts = {}
    for nm in ("code", "awesome"):
        p = os.path.join(DATA, f"raw_{nm}.json")
        if os.path.exists(p):
            with open(p, encoding="utf-8") as f:
                src_counts[nm] = len(json.load(f))
    deep_total = sum(src_counts.values())
    head_extra = [
        f"- **Bu sürümde yeni eklenen: {len(new_set)} proje** (derin kazı: kod-araması, awesome-list taraması, "
        f"Çince + sentetik + topic sorguları).",
        f"- Derin kazı kaynak kayıtları: kod-araması {src_counts.get('code', 0)} + awesome {src_counts.get('awesome', 0)} "
        f"= {deep_total} yeni ham kayıt.",
        "- Önceki sürümün 500 projesi korunmuş, üzerine eklemeler yapılmıştır (Vn+Vn+1 birleşik tur).",
    ]
    emit_doc(os.path.join(DL, "virtualmachine_detect.md"),
             "virtualmachine_detect — VM Tespit / Engelleme / Bypass Kaynak Koleksiyonu (v2)",
             head_extra,
             det_secs, det_map, new_set,
             query_appendix(),
             [f"- Yıldız sayıları ve tarihler {TODAY} itibarıyla GitHub API'sinden alınmıştır.",
              "'AI ile yapılmış' bilgisi GitHub API'sinde bulunmadığından, AI/ML etiketi açıklama ve konu metnine göre atanmıştır.",
              "YENİ ARAŞTIRMA etiketi bu sürümde derin kazıyla (kod-araması/awesome/Çince/sentetik sorgular) eklenen projeleri gösterir.",
              "Yıldız < 100 fork'lar gürültü olarak elenmiştir; efsane seviye fork/mirror'lar üstte işaretlenmiştir.",
              "Bu dosya, github.com/0xByteDeveloper/REPO_COLLECTION_AI deposunun virtualmachine_detect bölümünün kaynakçasıdır.",
              "Tam ham evren: firstscan.md | En iyi 500: favorite.md | Yol haritası: guided.md",
              "Liste araştırma ve savunma amaçlıdır; her proje kendi lisansına tabidir."])
    for i, (t, note, items) in enumerate(det_secs, 1):
        print(f"  detect bolum {i}: {t} -> {len(items)}")


if __name__ == "__main__":
    main()
