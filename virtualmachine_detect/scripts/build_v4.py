#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_v4.py — Vn+3 turu konsolidasyonu (kod-içi arama + Aşama 2 teknik çıkarımı):
  1) firstscan.md  — 60.676 repoluk tam envanter (kod-arama keşfi dahil)
  2) favorite.md   — tam havuzdan en iyi 500
  3) virtualmachine_detect.md v4 — v3'ün 1.641 girdisi BİREBİR korunur,
     üstüne bölüm 28 (kod-arama keşfi) + 29 (62 repo × 17 aile matrisi) +
     30 (teknik kataloğu) eklenir
  4) guided.md     — Vn+3 raporu + sonraki tur emri
"""
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
DL = "/home/z/my-project/download"
VD = os.path.join(DL, "virtualmachine_detect.md")
FS = os.path.join(DL, "firstscan.md")
GV = os.path.join(DL, "guided.md")
sys.path.insert(0, HERE)

from build_md import (VM_STRONG, T_ANTICHEAT, T_BYPASS, T_AI, T_META, T_RECENT,
                      T_TOPSTAR, T_ZERO, T_ARCHIVED, T_FORK, LEGEND_STAR,
                      RECENT_CUTOFF, text_of, tags_of, score, clean_desc, fmt_stars)
from build_all import relevant, entry, stats_of, build_sections
from phase2_extract import FAMILIES as P2_FAMILIES

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

FAM_ORDER_NAMES = [name for name, _ in P2_FAMILIES]

TODAY = "2026-12-09"
N_CS_QUERIES = 35


def load_universe_v4():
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
            j = json.load(open(p, encoding="utf-8"))
            if isinstance(j, dict):
                items = j.get("items", [])
            elif isinstance(j, list):
                items = j
            else:
                items = []
            for r in items:
                put(r)
        except Exception as e:
            print("okunamadi:", p, e)
    for line in open(os.path.join(DATA, "expand_raw.jsonl"), encoding="utf-8"):
        try:
            put(json.loads(line))
        except Exception:
            pass
    # Vn+3: kod-arama keşfi (gerçek metadata ile)
    for line in open(os.path.join(DATA, "codesearch_meta.json"), encoding="utf-8"):
        try:
            put(json.loads(line))
        except Exception:
            pass
    return merged


# ---------------------------------------------------------------- Aşama 2 bulguları
def load_findings():
    rows = []
    for line in open(os.path.join(DATA, "phase2_findings.jsonl"), encoding="utf-8"):
        try:
            rows.append(json.loads(line))
        except Exception:
            pass
    return rows


# 17 teknik ailesi — sırası phase2_extract.FAMILIES ile aynı
FAM_SHORT = [
    "F1 CPUID vendor imzası", "F2 CPUID 0x40000000 yaprağı", "F3 I/O port kapısı (VMXh)",
    "F4 RDTSC zamanlama", "F5 SIDT/SGDT/SLDT/SMSW", "F6 Kayıt defteri anahtarları",
    "F7 MAC önekleri", "F8 SMBIOS/DMI/WMI sorguları", "F9 Sanal sürücü/dosya artefaktları",
    "F10 Süreç/pencere sayımı", "F11 Sanal disk/BIOS modeli", "F12 Zamanlama sezgileri",
    "F13 Anti-debug yoldaşları", "F14 VM karakter dizileri", "F15 HWID/parmak izi",
    "F16 vmcall/vmport/hypercall", "F17 VM marka dizileri",
]

FAM_SIGNALS = [
    # (açıklama, somut sinyaller)
    ("CPUID EAX=0x40000000 hipervizör satıcı dizesi ile sanallaştırıcı kimliğının doğrudan okunması.",
     "CPUID leaf 0x40000000 → EBX:EDX:ECX: 'VMwareVMware' (VMware) · 'KVMKVMKVM' (KVM) · 'XenVMMXenVMM' (Xen) · 'VBoxVBoxVBox' (VirtualBox, leaf 0x40000006) · 'Microsoft Hv' (Hyper-V) · 'prl hyperv' (Parallels); ayrıca CPUID.1 ECX bit31 = hipervizör var"),
    ("CPUID hypervisor yaprak ailesi (0x40000000–03) ile arayüz/özellik/öneri bitlerinin sorgulanması.",
     "0x40000001 (arayüz imzası, örn. 'hv#1' Hyper-V) · 0x40000002 (ev sahibi-uzlaşma özellikleri) · 0x40000003 (Hyper-V önerileri: EAX=1 → aydınlatılmış I/O) · KVM özellik bitleri"),
    ("VMware geri kapısı (backdoor I/O port): ECX='VMXh' büyüsüyle 0x5658 portuna yazma.",
     "port 0x5658 (VMware backdoor) · port 0x5659 (yüksek bant genişliği) · EAX=0x564D5868 ('VMXh') · komutlar: 0x0A sürüm, 0x10 mesaj, 0x14 'BDOOR' RPC"),
    ("RDTSC talimat çifti + CPUID bariyeri ile VM-Exit geçiş maliyetinin ölçülmesi.",
     "__rdtsc() çifti arasına CPUID serileştirme → gecikme eşiği (tipik >1000 döngü = VM) · Locky uyarlaması: GetProcessHeap+Clamp · RDTSC öncesi/sonrası delta"),
    ("SIDT/SGDT/SLDT/STR/SMSW ile IDTR/GDTR/LDTR/TR taban adreslerinin sızdırılması.",
     "__sidt() → IDT tabanı (tek CPU'lu misafirde 0xFFxxxxxx civarı = VM) · __sgdt() · __sldt() · __str() (TR seçici 0x00/0x40/0x80) · SMSW'de PE biti"),
    ("Sanal makine yazılımının bıraktığı kayıt defteri (registry) kalıntılarının okunması.",
     "HKLM\\HARDWARE\\DESCRIPTION\\System\\BIOS (SystemBiosVersion) · HKLM\\SYSTEM\\CurrentControlSet\\Services\\{VBoxDrv,VBoxMouse,VBoxVideo,VBoxGuest,vmci,vmtoolsd,xenservice,qemu-ga} · HKLM\\SOFTWARE\\Oracle\\VirtualBox Guest Additions · HKLM\\SOFTWARE\\VMware, Inc.\\VMware Tools · HKLM\\SYSTEM\\...\\Disk\\VBOX_*"),
    ("Sanal ağ kartı MAC öneklerinin eşleştirilmesi.",
     "VMware: 00:0C:29 / 00:50:56 / 00:05:69 · VirtualBox: 08:00:27 · Hyper-V: 00:15:5D · Parallels: 00:1C:42 · KVM/QEMU: 52:54:00 · Xen: 00:16:3E → GetAdaptersAddresses / GetAdaptersInfo / ifconfig"),
    ("SMBIOS/DMI tabloları ve WMI sınıflarıyla donanım kimliği sorgulama.",
     "GetSystemFirmwareTable('RSMB') · EnumSystemFirmwareTables · Win32_ComputerSystem (Manufacturer/Model: 'VMware, Inc.' / 'innotek GmbH' / 'QEMU' / 'Xen' / 'Microsoft Corporation') · Win32_BIOS SerialNumber · Win32_BaseBoard · Win32_DiskDrive · /sys/class/dmi/id/*"),
    ("Sanal makine sürücülerinin ve araç dosyalarının diskte varlık kontrolü.",
     "C:\\Windows\\System32\\drivers\\{VBoxMouse.sys,VBoxVideo.sys,VBoxGuest.sys,vboxsf.sys,vboxvideo.sys,vmci.sys} · vmtoolsd.exe · VBoxService.exe · VBoxTray.exe · qemu-ga.exe · xenservice.exe · prl_tools.exe · C:\\Program Files\\VMware\\VMware Tools\\"),
    ("Sanal makine süreçlerinin/pencerelerinin sayımı yoluyla tespit.",
     "CreateToolhelp32Snapshot → vmtoolsd.exe, VBoxService.exe, VBoxTray.exe, qemu-ga.exe, prl_cc.exe, prl_tools.exe · FindWindow('VBoxTrayToolWndClass') · NtQuerySystemInformation(SystemProcessInformation) · EnumProcesses"),
    ("Sanal disk ve aygıt model dizilerinin eşleştirilmesi.",
     "IOCTL_STORAGE_QUERY_PROPERTY → 'VBOX HARDDISK' / 'QEMU HARDDISK' / 'VMware Virtual disk' / 'VBOX CD-ROM' · virtio-blk 'virtio' · GPU: 'VMware SVGA II' / 'VirtualBox Graphics Adapter' · SMBIOS Model"),
    ("Zamanlama sezgileri: kum saati/tick sayımıyla sanal ortamın asimetrik gecikmesi.",
     "GetTickCount delta (Sleep 1sn → !=1000ms) · QueryPerformaceCounter zaman kayması · timeGetTime · Sleep+sonra toplam süre kontrolü (sandbox Sleep yamalarını yakalar)"),
    ("Anti-debug yoldaş kontrolleri (anti-VM araç setlerinde birlikte bulunur).",
     "IsDebuggerPresent · PEB.BeingDebugged / NtGlobalFlag · CheckRemoteDebuggerPresent · NtQueryInformationProcess(ProcessDebugPort/ProcessDebugObjectHandle) · NtSetInformationThread(HideFromDebugger) · OutputDebugString tuzağı"),
    ("Aracın kendi VM/bağlam karar dizileri (isimlendirme + davranış sezgileri).",
     "'vm detection' / 'anti-vm' / 'virtual machine detected' / 'is_vm' / 'detect_vm' / 'inside vm' — kod dallanma ve adlandırmaları (aracın kendi rapor kanalı)"),
    ("HWID/parmak izi birleşik kanalı ve değiştirme (spoof) tarafı.",
     "Volume/disk seri numarası · SMBIOS serial · MachineGuid · MAC · GPU kimliği — koruma tarafı bunları birleştirip skorlar, bypass tarafı (spoofer) sahteler"),
    ("Hypervisor çağrı/porte iletişim kanalları (kendi hipervizörünü kurma tarafı dahil).",
     "VMCALL/VMLAUNCH/VMRESUME talimatları · hypercall sayfası · vmport aygıtı · 0x5658 porta döngü — gizli hipervizör (stealth hypervisor) tabanlı anticheat'lerin omurgası"),
    ("Kaynak kodda geçen VM marka dizileri (yazılım/konfig katmanı sinyali).",
     "'vmware' / 'virtualbox' / 'qemu' / 'xen' / 'hyper-v' / 'parallels' / 'bochs' / 'innotek' dizgileri — aygıt adları, konfig ve yorumlarda"),
]


def main():
    universe = load_universe_v4()
    known = {}
    for r in json.load(open(os.path.join(DATA, "raw_known.json"), encoding="utf-8")):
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
        (rel if (fn in known_names or relevant(r, tg)) else irr).append(fn)
    print(f"ilgili: {len(rel)} | ilgisiz: {len(irr)}")

    findings = load_findings()
    print(f"Aşama 2 bulguları: {len(findings)} repo")

    # ============================ 1) firstscan.md ============================
    try:
        from gh_search import PHASES
        n_q1 = sum(len(qs) for qs in PHASES.values())
    except Exception:
        n_q1 = 90
    n_exp = sum(1 for _ in open(os.path.join(DATA, "expand_done.txt"), encoding="utf-8"))
    n_cs = sum(1 for _ in open(os.path.join(DATA, "codesearch_done.txt"), encoding="utf-8"))
    total_q = n_q1 + n_exp + n_cs
    print(f"sorgu: {n_q1} + {n_exp} + {n_cs} = {total_q}")

    # eski firstscan'in Ek bölümünü aynen koru
    old_fs = open(FS, encoding="utf-8").read()
    ek_start = old_fs.find("\n## Ek — Tur Sorguları")
    old_ek = old_fs[ek_start:].rstrip("\n") if ek_start >= 0 else ""

    L = []
    A = L.append
    A("# firstscan — Vn + Vn+2 + Vn+3 Derin Taraması / Tüm Envanter (2 Sıçrama + Kod-İçi Arama)")
    A("")
    A("> REPO_COLLECTION_AI — tur 1 + Vn derinleştirme + Vn+2 2. sıçrama + Vn+3 kod-içi arama keşfi birleşik ham envanter.")
    A("> Amaç: GitHub'ın arama API'i ile bulunabilen TÜM sanal makine tespit / engelleme / bypass /")
    A("> anticheat / evasion nişi repolarını tek yerde toplamak. Kuratörlük favorite.md ve")
    A("> virtualmachine_detect.md dosyalarında yapılır; bu dosya tam envanterdir.")
    A("")
    A(f"- **Benzersiz repo: {len(universe)}** (ham tarama: {total_q} sorgu, ~123.700 kayıt)")
    A("- 3. yüzey (Vn+3): **kod-içi imza araması** — GithubEater `gh_code_search` ile kaynak KODUNDA VM tespit")
    A("  imzası (VMXh, KVMKVMKVM, VBoxMouse.sys, 00:0C:29, ...) barındıran 1.466 yeni repo; metadata aramasının göremediği yüzey")
    A(f"- İlgili: **{len(rel)}** | Filtre adayı (ilgisiz): {len(irr)}")
    A(f"- Veri: GitHub Search API + Code Search API (GithubEater) | Toplama tarihi: {TODAY}")
    n1000, n100, n10, n0, nrec, lang_s = stats_of([universe[fn] for fn in rel])
    A(f"- İlgili havuz yıldız dağılımı: 1000+ : {n1000} | 100–999: {n100} | 10–99: {n10} | 0–9: {n0} | son 18 ay güncel: {nrec}")
    A(f"- Başlıca diller: {lang_s}")
    A("")
    A("**Satır formatı:** İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("## İçindekiler")
    A(f"1. İlgili envanter — yıldıza göre ({len(rel)})")
    A(f"2. Filtre adayları — ilişkisiz kayıtlar ({len(irr)})")
    A("Ek — Tur sorguları (tüm turlar)")
    A("")
    A(f"## 1) İlgili envanter — yıldıza göre — {len(rel)} repo")
    A("")
    idx = 0
    for fn in sorted(rel, key=lambda f: (universe[f].get("stargazers_count") or 0), reverse=True):
        idx += 1
        tg = tags_of(universe[fn])
        extra = "KOD-İÇİ KEŞİF" if universe[fn].get("origin") == "code_search_meta" else None
        A(entry(idx, universe[fn], tg, extra))
    A("")
    A(f"## 2) Filtre adayları — ilişkisiz kayıtlar — {len(irr)} repo")
    A("")
    A("*Aşağıdaki kayıtlar taramaya takıldı ama VM/anticheat/evasion bağlantısı taşımadığı için kuratörlük dışı bırakılmıştır (İLİŞİKSİZ etiketi).*")
    A("")
    for fn in sorted(irr, key=lambda f: (universe[f].get("stargazers_count") or 0), reverse=True):
        idx += 1
        A(entry(idx, universe[fn], tags_of(universe[fn]), "İLİŞİKSİZ (filtre adayı)"))
    A("")
    A("## Ek — Tur Sorguları (tekrarlanabilirlik)")
    A("")
    if old_ek:
        # eski Ek'in kendi başlığı hariç gövdesini koru
        body_ek = old_ek.split("## Ek — Tur Sorguları (tekrarlanabilirlik)", 1)[1].strip("\n")
        A(body_ek)
        A("")
    A(f"**Vn+3 turu (kod-içi arama, {N_CS_QUERIES} sorgu) — GithubEater gh_code_search:**")
    A("")
    A("- **imza ailesi:** `VMXh language:c` (1542 sonuç) | `VMXh language:c++` (1590) | `VMXh language:assembly` (492) | `VMwareVMware` (4616) | `KVMKVMKVM` (9728) | `XenVMMXenVMM` (4880) | `VBoxVBoxVBox` (1530) | `Microsoft Hv language:c` (252672) | `prl hyperv language:c` (4728)")
    A("- **port ailesi:** `0x5658 language:assembly` (403) | `0x5658 language:c` (28544) | `in VMXh language:assembly` (490)")
    A("- **talimat ailesi:** `rdtsc vmware language:c++` (160) | `sidt detection language:c` (227) | `sgdt vmware language:c` (4064)")
    A("- **artefakt ailesi:** `VBoxMouse.sys` (2368) | `VBoxGuest language:c` (10256) | `vmtoolsd language:c++` (274) | `VBoxService detect language:c++` (1020) | `qemu-ga language:c` (1284)")
    A("- **kayıt ailesi:** `VBoxDrv` | `vmtoolsd CurrentControlSet language:c` (23) | `System BIOS vmware language:c++` (131)")
    A("- **MAC ailesi:** `00:0C:29` (30272) | `00:50:56` (150016) | `08:00:27` (108800) | `00:15:5d` (7664)")
    A("- **donanım ailesi:** `GetSystemFirmwareTable vmware language:c` (102) | `VirtualBox DMI language:c` (6224)")
    A("- **kavram ailesi:** `anti-vm language:python` (1506) | `anti-vm language:c++` (294) | `vm detection language:rust` (51840) | `vm detection language:c#` (51588) | `anti-vm language:javascript` (274) | `vm detection language:ruby` (3176)")
    A("- Sonuç: +1.466 havuzda olmayan yeni repo (kod-arama yanıtındaki repo objesi yıldız içermez; gerçek metadata /repos üzerinden dolduruldu)")
    A("")
    with open(FS, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print(f"firstscan.md: {idx} satır")

    # ============================ 2) favorite.md ============================
    sel_rel = {fn: (universe[fn], tags_of(universe[fn])) for fn in rel}
    scored = sorted(rel, key=lambda fn: sel_rel[fn][0]["_score"], reverse=True)
    fav_names = set(known_names)
    zero_added = 0
    for fn in scored:
        if zero_added >= 130:
            break
        if (sel_rel[fn][0].get("stargazers_count") or 0) <= 3 and sel_rel[fn][0].get("description") and fn not in fav_names:
            fav_names.add(fn)
            zero_added += 1
    for fn in scored:
        if len(fav_names) >= 500:
            break
        fav_names.add(fn)
    sel_fav = {fn: sel_rel[fn] for fn in fav_names if fn in sel_rel}
    secs_fav = build_sections(sel_fav, known_names, {"top": 50, "zero": 130, "recent": 130})
    L = []
    A = L.append
    A("# favorite — En İyi 500 Seçki (Vn + Vn+2 + Vn+3 tam havuzdan)")
    A("")
    A("> REPO_COLLECTION_AI — 2 sıçramalı + kod-içi aramalı derin taramanın TÜM ilgili havuzundan skorlanarak seçilen en iyi 500 proje.")
    A("> Skor: yıldız + fork + VM/anticheat/evasion anahtar kelime yoğunluğu + aktivite + güncellik.")
    A("> Kaynak envanter: firstscan.md | Ana kuratörlük dosyası: virtualmachine_detect.md")
    A("")
    A(f"- **Toplam seçki: {len(fav_names)}** | Veri: GitHub Search + Code Search API | Tarih: {TODAY}")
    A(f"- Havuz: {len(universe)} benzersiz repo, {total_q} sorgu, ~123.700 ham kayıt (2 sıçrama + kod-içi arama)")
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
    print(f"favorite.md: {idx} satır")

    # ============================ 3) virtualmachine_detect.md v4 ============================
    v3 = open(VD, encoding="utf-8").read()
    i1 = v3.find("\n## 1)")
    ia = v3.find("\n## Ek A")
    ib = v3.find("\n## Ek B")
    body_v3 = v3[i1:ia].rstrip("\n")
    ek_a = v3[ia:ib].rstrip("\n")
    ek_b = v3[ib:].rstrip("\n")
    n_entries_v3 = len(re.findall(r"^- \*\*\d+\. ", body_v3, re.M))
    v3_names = set(u[len("https://github.com/"):] for u in re.findall(r"— (https://github\.com/[^ ]+) — ", body_v3))
    print(f"v3: {n_entries_v3} girdi, {len(v3_names)} benzersiz, metin {len(body_v3)} karakter")

    # --- bölüm 28: kod-arama keşfi girdileri (v3'te olmayan yeni) ---
    cs_new = [fn for fn in rel if universe[fn].get("origin") == "code_search_meta" and fn not in v3_names]
    cs_new.sort(key=lambda f: (universe[f].get("stargazers_count") or 0), reverse=True)
    picks = cs_new[:12]
    low = [fn for fn in cs_new if (universe[fn].get("stargazers_count") or 0) <= 3 and universe[fn].get("description")]
    for fn in low[:8]:
        if fn not in picks:
            picks.append(fn)
    print(f"bölüm 28: {len(picks)} yeni girdi")

    # --- bölüm 29: matris ---
    rows_matrix = []
    for r in findings:
        tech = r.get("techniques", {})
        counts = [0] * 17
        for fam_name, evs in tech.items():
            k = FAM_ORDER_NAMES.index(fam_name) if fam_name in FAM_ORDER_NAMES else None
            if k is not None:
                counts[k] = len(evs)
        rows_matrix.append((r, counts))
    rows_matrix.sort(key=lambda rc: (-sum(1 for c in rc[1] if c), -(rc[0].get("stars") or 0)))

    # --- üretim ---
    L = []
    A = L.append
    A("# virtualmachine_detect — VM Tespit / Engelleme / Bypass Kaynak Koleksiyonu (v4)")
    A("")
    A("> **REPO_COLLECTION_AI — bilgi kaynak toplama aşaması + AŞAMA 2 teknik çıkarımı (v4).**")
    A("> Amaç: VMware / VirtualBox / Hyper-V / QEMU-KVM / Xen / Parallels sanallaştırma katmanlarını")
    A("> Windows 7 / 10 / 11 misafirlerinde tespit eden, VM altında çalışmayı engelleyen (anticheat tarzı)")
    A("> ve tespiti atlatan (bypass) açık kaynak projeleri tek dosyada toplamak. Bu repolardan tüm VM")
    A("> tespit yöntemleri çıkarılır; nihai hedef 'en koruyucu' tespit/koruma projesi (bkz. guided.md).")
    A("")
    n28 = len(picks)
    A(f"- **Toplam girdi: {n_entries_v3} (v3'ten birebir korundu) + {n28} kod-arama keşfi = {n_entries_v3 + n28}**")
    A(f"- Tarama: {total_q} sorgu (2 sıçrama + GithubEater kod-içi imza araması), {len(universe)} benzersiz repo; tam envanter firstscan.md'de")
    A(f"- **Aşama 2 (kaynak kodu teknik çıkarımı): {len(findings)} repoda 17 yöntem ailesi imza taraması — bölüm 29 matrisi + bölüm 30 kataloğu**")
    vd_set = (set(v3_names) | set(picks)) & set(universe)
    n1000, n100, n10, n0, nrec, lang_s = stats_of([universe[fn] for fn in vd_set])
    A(f"- Yıldız dağılımı (dosyadaki projeler): 1000+ : {n1000} | 100–999: {n100} | 10–99: {n10} | 0–9 : {n0} | son 18 ay güncel: {nrec}")
    A(f"- Başlıca diller: {lang_s} | Veri: GitHub Search + Code Search API | Tarih: {TODAY}")
    A("")
    A("**Satır formatı:** İsim — repo — Yıldız | Son güncelleme | Dil | Özellik — kısa açıklama.")
    A("")
    A("**Özellik etiketleri:** EN ÇOK YILDIZLI (>=500 yıldız), SON GÜNCELLENMİŞ (son 18 ay), YILDIZ YOK/AZ (<=3), ANTICHEAT, VM BYPASS/ESCAPE, AI/ML, KAYNAK LİSTESİ, ARŞİV, FORK, KOD-İÇİ KEŞİF.")
    A("")
    A("## İçindekiler")
    A("1–27. V1 + Vn + Vn+2 seçimleri (değişmeden korunmuştur)")
    A(f"28. Kod-İçi Arama Keşfi — GithubEater imza sorguları ({n28})")
    A(f"29. AŞAMA 2 — Kaynak Kodu Teknik Çıkarım Matrisi ({len(findings)} repo × 17 aile)")
    A("30. AŞAMA 2 — VM Tespit Teknik Kataloğu (17 yöntem ailesi)")
    A("Ek A — Arama sorguları (tekrarlanabilirlik için)")
    A("Ek B — Notlar")
    A("")
    A("## Bölüm 1–27: V1 + Vn + Vn+2 seçimi (değişmeden korunmuştur)")
    A("")
    L.append(body_v3)
    A("")
    idx = n_entries_v3

    # ---- Bölüm 28 ----
    A(f"## 28) KOD-İÇİ ARAMA KEŞFİ — GithubEater İmza Sorguları — {len(picks)} proje")
    A("")
    A("*Vn+3: kaynak kodun İÇİNDE VM tespit imzası (VMXh, KVMKVMKVM, VBoxMouse.sys, 00:0C:29, ...) geçen repolar —")
    A("isim/açıklama/konu/README metadata aramasının göremediği üçüncü yüzey. 1.466 yeni repo keşfedildi;")
    A("aşağıda en göze çarpanları; tamamı firstscan.md'de (KOD-İÇİ KEŞİF etiketli).*")
    A("")
    for fn in picks:
        idx += 1
        A(entry(idx, universe[fn], tags_of(universe[fn]), "KOD-İÇİ KEŞİF"))
    A("")

    # ---- Bölüm 29: matris ----
    A(f"## 29) AŞAMA 2 — Kaynak Kodu Teknik Çıkarım Matrisi — {len(findings)} repo × 17 yöntem ailesi")
    A("")
    A(f"*Vn+3 (Aşama 2): {len(findings)} reponun kaynak kodu kota-dışı raw CDN kanalından indirilip (ağaç + imza motoru)")
    A("taranması. Hücre = o aileden yakalanan kanıt sayısı; · = hiç. Sıralama: yakalanan aile sayısına göre.*")
    A("")
    A("| Repo | Yıldız | " + " | ".join(f"F{i+1}" for i in range(17)) + " | Aile |")
    A("| --- | ---: | " + " | ".join("---:" for _ in range(17)) + " | ---: |")
    for r, counts in rows_matrix:
        cells = " | ".join(str(c) if c else "·" for c in counts)
        star = r.get("stars") or 0
        nfam = sum(1 for c in counts if c)
        A(f"| {r['repo']} | {star} | {cells} | {nfam} |")
    A("")
    A("**Aile anahtarı:** " + " · ".join(FAM_SHORT))
    A("")

    # ---- Bölüm 30: katalog ----
    A("## 30) AŞAMA 2 — VM Tespit Teknik Kataloğu — 17 Yöntem Ailesi")
    A("")
    A("*Her aile için: teknik açıklama → somut sinyaller (API/register/artefakt) → 62 repodan yakalanan")
    A("temsilî kanıt parçası (repo · dosya:satır) → aileyi barındıran önde gelen repolar.*")
    A("")
    # bulguları aile index'ine çevir — bölüm 30 için kanıt haritası
    fam_count = {}
    fam_evidence = {}
    for r, counts in rows_matrix:
        for k, c in enumerate(counts):
            if c:
                fam_count[k] = fam_count.get(k, 0) + 1
                for ev in (r.get("techniques", {}).get(FAM_ORDER_NAMES[k], []) or [])[:3]:
                    fam_evidence.setdefault(k, []).append((r["repo"], ev))
    for k, (desc, signals) in enumerate(FAM_SIGNALS):
        repos_k = [(r["repo"], sum(1 for c in counts if c), counts[k]) for r, counts in rows_matrix if counts[k]]
        top_k = sorted(repos_k, key=lambda x: -x[2])[:5]
        evs = fam_evidence.get(k, [])
        A(f"### F{k+1} — {FAM_SHORT[k].split(' ', 1)[1]}")
        A("")
        A(f"*{desc}*")
        A("")
        A(f"- **Sinyaller:** {signals}")
        if evs:
            A("- **Temsilî kanıtlar (Aşama 2 taraması):**")
            for repo, ev in evs[:3]:
                sn = (ev.get("snippet") or "").replace("|", "\\|")[:90]
                A(f"  - `{repo}` · `{ev.get('file')}:{ev.get('line')}` — `{sn}`")
        if top_k:
            A("- **Barındıran repolar (kanıt sayısı):** " + " · ".join(f"{rp} ({c})" for rp, _, c in top_k))
        A(f"- **Kapsam:** {fam_count.get(k, 0)} / {len(findings)} taranan repo")
        A("")

    # ---- Ek A (koru + ekle) ----
    A(ek_a)
    A("")
    A(f"**Vn+3 turu (v4, kod-içi arama) sorgu ailesi — {N_CS_QUERIES} imza sorgusu (GithubEater gh_code_search):**")
    A("")
    A("- **CPUID vendor imzaları:** `VMXh language:c` (1542) | `VMXh language:c++` (1590) | `VMXh language:assembly` (492) | `VMwareVMware` (4616) | `KVMKVMKVM` (9728) | `XenVMMXenVMM` (4880) | `VBoxVBoxVBox` (1530) | `Microsoft Hv language:c` (252672) | `prl hyperv language:c` (4728)")
    A("- **Port/talimat:** `0x5658 language:assembly` | `0x5658 language:c` | `in VMXh language:assembly` | `rdtsc vmware language:c++` | `sidt detection language:c` | `sgdt vmware language:c`")
    A("- **Artefakt/kayıt:** `VBoxMouse.sys` | `VBoxGuest language:c` | `vmtoolsd language:c++` | `VBoxService detect language:c++` | `qemu-ga language:c` | `VBoxDrv` | `vmtoolsd CurrentControlSet language:c` | `System BIOS vmware language:c++`")
    A("- **MAC önekleri:** `00:0C:29` | `00:50:56` | `08:00:27` | `00:15:5d`")
    A("- **Donanım/kavram:** `GetSystemFirmwareTable vmware language:c` | `VirtualBox DMI language:c` | `anti-vm language:python` | `anti-vm language:c++` | `vm detection language:rust` | `vm detection language:c#` | `anti-vm language:javascript` | `vm detection language:ruby`")
    A(f"- Sonuç: +1.466 havuzda olmayan yeni repo → toplam {len(universe)}; kod-arama yanıtındaki repo objesi yıldız içermediğinden gerçek metadata /repos uçlarından dolduruldu")
    A("")

    # ---- Ek B (koru + ekle) ----
    A(ek_b)
    A("")
    A(f"- **v4 (Vn+3 turu, {TODAY}):** GithubEater ile KOD-İÇİ imza araması (+1.466 yeni repo, havuz {len(universe)})")
    A(f"  ve AŞAMA 2 kaynak kodu teknik çıkarımı ({len(findings)} repo × 17 yöntem ailesi — bölüm 29 matrisi,")
    A("  bölüm 30 kataloğu). Dosyalar raw CDN (kota-dışı) kanalından indirildi; önceki 1.641 girdi birebir korundu.")
    A("- Dosya indirme kanalı: github.com/0xByteDeveloper/AI_TOOLS → GithubEater (kullanıcı kaynak önerisi).")
    A("")

    with open(VD, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print(f"virtualmachine_detect.md v4: {n_entries_v3} + {n28} = {idx} girdi")

    # ============================ 4) guided.md ============================
    g = open(GV, encoding="utf-8").read()
    g = g.replace("Oluşturma: 2026-12-09 | Güncelleme: 2026-12-09 (Vn + Vn+2 turları) | Durum: AŞAMA 1 + 2 SİÇRAMALI DERİN TARAMA TAMAMLANDI",
                  "Oluşturma: 2026-12-09 | Güncelleme: 2026-12-09 (Vn + Vn+2 + Vn+3 turları) | Durum: AŞAMA 1 TAMAMLANDI + AŞAMA 2 (KAYNAK KODU TEKNİK ÇIKARIMI) TAMAMLANDI")
    extra = f"""
## 15. Vn+3 Turu Raporu (4. Oturum — Kod-İçi Arama + Aşama 2 Teknik Çıkarımı)

Kullanıcı talimatı: "arama yaparken GithubEater'i de kullanabilirsin (tokenli tokensız); bilgi kaynak toplama aşamasındayız."
+ Aşama 2 emri (görev 14): kaynak kod seviyesinde teknik çıkarımı, 50 repo hedefi. Bu oturumda 10 iş yükü (J1–J10) kullanıldı.

- **Yeni yüzey — kod-içi arama:** GithubEater `gh_code_search` (0xByteDeveloper/AI_TOOLS) ile 35 imza sorgusu
  (VMXh, KVMKVMKVM, VBoxMouse.sys, 00:0C:29, anti-vm ...) → **+1.466 yeni repo** (metadata aramasının göremediği yüzey)
- Sonuç: **{len(universe)} benzersiz repo** (Vn+2: 59.210 → Vn+3: {len(universe)}), {total_q} sorgu toplam
- **Aşama 2 teknik çıkarımı:** {len(findings)} reponun kaynak kodu indirildi (ağaç + kota-dışı raw CDN, ~60 dosya/repo tavan) ve
  17 yöntem ailesi imza motoruyla tarandı → **{sum(1 for r, c in rows_matrix if sum(1 for x in c if x))} repoda en az bir aile kanıtlandı**;
  matris ve katalog virtualmachine_detect.md bölüm 29/30'da
- Öne çıkan: al-khaser (14 aile), arxhr007/Sandbox-Detection-Techniques (15), VMAware, pafish, GoDefender,
  HypervisorsDetection, VBoxHardenedLoader, qemu-anti-detection, nodirumurkulov/sandbox-artifact-detector (11 — kod-arama keşfi),
  kernelstub/Chimera (8), 9176324/Daat (7), sandboxie (6), HyperDbg (5)
- Zincir hedefi (50 repo) aşıldı: 50 planlı + 12 kod-arama keşfi eklendi = {len(findings)} repo işlendi
- Üretilen/güncellenen dosyalar: firstscan.md (tam envanter), favorite.md (en iyi 500, yeni havuzdan),
  virtualmachine_detect.md **v4** (1.641 girdi birebir korundu + {n28} kod-arama girdisi + bölüm 29 matrisi + bölüm 30 kataloğu), guided.md

## 16. Vn+3 İş Yükü Dökümü (J1–J10)

- J1 durum denetimi + GithubEater kurulumu (AI_TOOLS klonu; SKILL.md + GITHUB_LIMITS dersleri)
- J2 kod-içi arama keşfi: 35 imza sorgusu (+1.423 kayıt, code_search havuzu 10/dk pacing)
- J3 yeni repoların gerçek metadata doldurulması (1.466 /repos çağrısı — kod-arama yanıtında yıldız yok)
- J4 Aşama 2 seçim (efsane zinciri + skor) ve kaynak kod indirme (ağaç + kota-dışı raw CDN, 62 dosya/sn)
- J5 imza motoru taraması — tur 1 (50 repo, 17 aile)
- J6 tarayıcı iyileştirmesi (FirmwareTable/driver-loader anahtarları, marka ailesi) + verimsiz repoların yeniden taranması
- J7 kod-arama keşfinden 12 alan-uyumlu adayın ek işlenmesi (62 repo toplam)
- J8 firstscan.md + favorite.md yeniden üretimi ({len(universe)} havuz)
- J9 virtualmachine_detect.md v4 (1.641 korunur + bölümler 28/29/30)
- J10 guided.md güncellemesi + son doğrulama (token sızıntısı, sayı tutarlılığı, önek bütünlüğü)

## 17. Sonraki Oturum İçin İlk Emir (en güncel)

AŞAMA 3 — koruma motoru taslağı ('en koruyucu' projeye geçiş hazırlığı):
1. Bölüm 30 kataloğundaki 17 aileden **çoklu sinyal skorlama motoru** şeması: her aile → kanıt kanalı + ağırlık;
   toplam skor eşiği → "sanal makine tespit edildi — çalışma engellendi" kararı (al-khaser'in kataloğu + VMAware'in
   C++ kütüphane mimarisi birleşimi).
2. Yanlış-pozitif analizi: hangi aileler tek başına kesin (CPUID vendor, MAC öneki) hangileri skor katkısı verir
   (zamanlama, süreç listesi); fiziksel ana makinede yatay test matrisi taslağı.
3. Bypass tarafının saldırı yüzeyi haritası: HardenedLoader / qemu-anti-detection / spoofer'lar hangi sinyalleri
   nasıl atlatıyor (bölüm 29'daki F3/F5/F6/F15 sütunları) → savunmada birincil kanalların seçimi.
4. Hedef çıktı: Aşama 4 'en koruyucu' tespit/koruma projesinin modüler mimari şeması (guided.md'e kaydet).
"""
    if "## 15. Vn+3 Turu Raporu" not in g:
        g = g.rstrip("\n") + "\n" + extra
    with open(GV, "w", encoding="utf-8") as f:
        f.write(g + "\n")
    print("guided.md guncellendi")


if __name__ == "__main__":
    main()
