# EKSİK ANALİZ — v0.1 → v0.2 Kapsam Denetimi

> Görev x1: "tüm algoritmaları almamışsın, eksikler var kontrol et."
> Haklısın — v0.1'de DEV_Arastirma.md Bölüm F.3 tablosundaki algoritmaların
> bir kısmı yoktu. Aşağıdaki tablo her kabiliyeti denetler ve v0.2'de nerede
> olduğunu gösterir. **14 madde eksikti, 14'ü de tamamlandı** (+ C++ motoru + web GUI).

## Durum tablosu

| # | Kabiliyet | Kaynak repo/belge | v0.1 | v0.2 — nerede |
|---|---|---|---|---|
| 1 | Perf toggle'ları (VBS, mitigasyon, FTH, MMAgent...) | Atlas-OS/Atlas (GPL-3, belge), Revi, MS | **YOK** | `data/perf.json` (21 tweak) + `cpp/src/apply_gen.cpp > perf_block` + `PERF_VE_RAM.md` |
| 2 | DISM offline paket/capability/feature sökümü | MSMG Toolkit, NTLite, tiny11builder | **YOK** (yalnız appx online) | `apply_gen.cpp > dism_offline_block` (get/remove paket, appx offline, /ResetBase) |
| 3 | ESD↔WIM dönüşümü | UUP dump hattı, wimlib | **YOK** | `cpp/src/iso.cpp > esd_to_wim` (wimlib-imagex export --compress=LZX) |
| 4 | WIM capture + ISO yeniden üretim | Winhance/WIMUtil, oscdimg | **YOK** | `iso.cpp > capture_wim + rebuild_iso` (xorriso/oscdimg) |
| 5 | autounattend.xml üretimi/enjeksiyonu | yol haritası v0.3'tü | **YOK** | `apply_gen.cpp > unattend_xml` + `python -m isowx gen unattend` |
| 6 | simplewall XML kuralları | F.2 net-shield spec'i | **YOK** | `apply_gen.cpp > simplewall_xml` |
| 7 | AdGuard Home/DNS filtre aboneliği | hagezi/dns-blocklists formatı | **YOK** | `apply_gen.cpp > adguard_filter` (\|\|domain^ biçimi) |
| 8 | AME Wizard playbook biçimi | Ameliorated-LLC/privacy_plus | **YOK** | `apply_gen.cpp > ame_playbook` (insan-okur JSON) |
| 9 | verify döngüsü (tshark → sınıflandır) | F.3 "GitHub'da olmayan parça" iddiası | **YOK** | `cpp/src/verify.cpp > tshark_verify` (DNS+SNI çıkar, 4 sınıfa ayır, beyaz liste) |
| 10 | sysdelta regresyon tespiti | sysdelta (72★) | **YOK** | `verify.cpp > sysdelta` (snapshot→diff→"X geri açılmış") |
| 11 | svchost ağ atıfı + servis eşlemesi | kullanıcının gözlemi + MS Q&A vakaları | **YOK** | `data/svchost.json` (10 eşleme + tuzaklar) + `audit.cpp > audit_svchost_net` + `monitor.cpp > net_snapshot` |
| 12 | Update geri açma vektörleri + watchdog | WaaSMedicSvc vakaları, superuser/tenforums | kısmi (ACL vardı) | `data/wu_watchdog.json` (5 vektör + karşı önlem) + `apply_gen.cpp > watchdog_ps1` + `monitor.cpp > wu_watchdog_loop` |
| 13 | Kernel/ETW denetimi | MS ETW dokümanı, CKCL | **YOK** | `data/drivers.json` (7 kayıt) + `audit.cpp > audit_drivers` + `monitor.cpp > etw_audit` |
| 14 | Vanilla diff | VanillaWindowsRegistryHives | yalnız fikir | `data/vanilla.json` (10 referans değer) + `audit.cpp > audit_vanilla_diff` |
| 15 | Edge katmanı | MSEdgeRedirect + Edge policy | kısmi (hosts) | Edge policy seti registry.json'da (5 anahtar) + firewall --include-edge |
| 16 | RAM/performans analizi + RAM kıstığı yöntemleri | x3 görevi | **YOK** | `PERF_VE_RAM.md` + perf.json ram kazanç sütunu |
| 17 | Recall/Copilot/Widgets/NCSI/LLMNR | MS policy CSP, x3.3 | **YOK** | registry.json'a 10 yeni politika |
| 18 | BITS'i update hattına bağlama | tenforums vakası | **YOK** | services.json update tier + svchost eşleme |
| 19 | Tüm programın C++'a çevrilmesi + gömülü web GUI | x2 görevi | Python idi | `cpp/` — 11 kaynak dosya, tek ikili `iwx`, gömülü dashboard, `http://127.0.0.1:<boş port>/` |
| 20 | PowerShell dökümünü C++ okuma | canlı denetim | Python collectors | `cpp/src/views.cpp > JsonDumpView + LiveView` (netstat/tasklist/reg çözümleyici) |

## Neden "yapıştırma" değil, algoritma aktarımı? (tekrar, kısa)

20+ repo; diller PS/C#/Go/Rust/Python karışık; GPL-3.0 bulaşıcı; 20'si arşivde.
IWX her projeden **algoritmayı** (yeniden yazılmış haliyle), **veriyi** (lisans
notuyla gömülü), **adapter'ı** (kuruluysa çağrılan) alır. Satır yapıştırma yok —
ama algoritma düzeyinde kapsam şimdi tam (bkz. KAYNAK_ESLEME.md).

## Doğrulama

```bash
# C++ motoru (önerilen — her şey içinde)
cpp/iwx selfcheck                    # 1585 kayıt doğrulanır
cpp/iwx list perf | head             # 21 perf tweak
cpp/iwx list svchost                 # svchost çözüm tablosu
cpp/iwx list watchdog                # geri açma vektörleri
cpp/iwx demo                         # vanilla vs editli skorları
cpp/iwx gui                          # http://127.0.0.1:<boş port>/

# Python referansı (aynı veri tabanı)
python3 -m isowx selfcheck           # 17 test geçer
python3 -m isowx list perf
python3 -m isowx gen playbook -o iwx-playbook.ame.json
```
