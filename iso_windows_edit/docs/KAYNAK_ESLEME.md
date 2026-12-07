# KAYNAK EŞLEME — Hangi Repodan Hangi Algoritma Alındı

> "GitHub'da bulduğumuz tüm projeleri tek projede birleştir" talebinin dürüst dökümü.
> IWX her projeden üç şeyden birini alır: **ALGORİTMA** (yeniden yazıldı), **VERİ** (gömüldü,
> lisans notuyla), **ADAPTER** (kuruluysa çağrılır). Hiçbir repodan kod satır satır
> yapıştırılmadı — lisans çakışması ve bakım çöküşü için (bkz. MIMARI.md).

## A. Gömülü veri (data/)

| IWX veri tabanı | Kaynak repo | Lisans | Ne alındı |
|---|---|---|---|
| domains_spy/extra/update (347+399+538) | [crazy-max/WindowsSpyBlocker](https://github.com/crazy-max/WindowsSpyBlocker) | MIT | Ham hosts listeleri indirildi, JSON'a çevrildi, liste içi tekrarlar ayıklandı |
| domains_thirdparty (28) | IWX kürasyonu + [EXLOUD](https://github.com/exlouddev) araç belgeleri + resmî dokümanlar | — | NVIDIA/VS/Office/Edge/Google uçları, risk etiketli |
| services.json (38) | [farag2/Sophia-Script-for-Windows](https://github.com/farag2/Sophia-Script-for-Windows) (MIT), [Atlas-OS/Atlas](https://github.com/Atlas-OS/Atlas) (GPL-3, belge), WSB | — | Servis envanteri + risk notları (yeniden yazıldı) |
| tasks.json (27) | WSB, Sophia, EXLOUD | — | Görev listesi |
| registry.json (92) | Sophia (MIT), O&O ShutUp10++ (belge), [Raphire/Win11Debloat](https://github.com/Raphire/Win11Debloat), [memstechtips/winhance](https://github.com/memstechtips/winhance), resmî Edge/Chrome/VS policy dokümanları | — | Politika matrisi + offline kovan eşlemesi (özgün derleme) |
| appx.json (41+6 korunan) | Win11Debloat, Sophia | — | Söküm listesi + koruma seti |
| fingerprints.json (9) | Atlas, [meetrevision/playbooks](https://github.com/meetrevision/playbooks), [ntdevlabs/tiny11builder](https://github.com/ntdevlabs/tiny11builder), [Ameliorated-LLC](https://github.com/Ameliorated-LLC), Ghost Spectre (imza), [WinLove](https://github.com/nik73667/winlove) | — | Parmak izi işaretleri (özgün tarama mantığı) |

## B. Algoritma (yeniden yazıldı)

| Kabiliyet | İlham kaynakları | IWX'deki hali |
|---|---|---|
| ISO ayıklama + imaj keşfi | 7-Zip, xorriso, [ntdevlabs/tiny11builder](https://github.com/ntdevlabs/tiny11builder) akışı | `core/iso.py` + `cpp/src/iso.cpp` (7z/xorriso + DISM/wimlib otomatik seçim) |
| Offline kovan okuma | [msuhanov/regipy](https://github.com/msuhanov/regipy) (kütüphane olarak), VanillaWindowsRegistryHives diff fikri | `core/collectors.py > HiveView` |
| Telemetri servis kapatma + geri-açılma engeli | Sophia, Atlas, O&O | `apply/kill_switch.py` (Start=4 + ACL DENY + şablonlu servis döngüsü) |
| Politika uygulama (online/offline) | Sophia, Win11Debloat, privacy.sexy script üretim fikri | `apply/harden.py` (.reg + reg add + offline plan) |
| hosts üretimi | WSB hosts formatı | `gen/hosts.py` (kapsam + caution filtresi) |
| Güvenlik duvarı kuralları | WSB firewall (IP bazlı), Spybot Anti-Beacon | `gen/firewall.py` (exe bazlı + çözümlenmiş IP) |
| Appx söküm | Win11Debloat, Sophia | `apply/debloat.py` (korunan set + provision temizliği) |
| Update kilidi (WaaSMedic dahil) | Sophia, forum bilgisi, WSB update listesi | `apply/update_block.py` (3 kuşak kilit) |
| Editli ISO tespiti | OS fingerprinting pratiği + distro belgeleri | `audit/fingerprints.py` (ağırlıklı marker skor) |
| Skorlu denetim raporu | privatezilla/Bloatynosy denetim fikri | `core/report.py` (tek dosya HTML + JSON) |

### v0.2 eklenen algoritmalar (x1 eksik kapanışı — bkz. EKSIK_ANALIZ.md)

| Kabiliyet | Kaynak | IWX'deki hali |
|---|---|---|
| Perf toggle'ları | [Atlas-OS/Atlas](https://github.com/Atlas-OS/Atlas) (GPL-3, belge), Revi docs, MS | `data/perf.json` + `cpp apply_gen.cpp` + `apply/perf` |
| "Ölçmeden tweak yok" | [FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations](https://github.com/FR33THYFR33THY/Debunking-Custom-ISOS-And-Windows-Optimizations) | perf.json notu + verify ölçüm döngüsü |
| DISM offline paket sökümü | MSMG Toolkit, NTLite, tiny11builder | `dism_offline_block` (paket/capability/feature/ResetBase) |
| ESD→WIM + ISO üretimi | UUP dump hattı, wimlib, Winhance/WIMUtil | `cpp/src/iso.cpp` (esd_to_wim/capture/rebuild) |
| simplewall kuralları | [henrypp/simplewall](https://github.com/henrypp/simplewall) XML formatı | `gen simplewall` |
| DNS filtre aboneliği | [hagezi/dns-blocklists](https://github.com/hagezi/dns-blocklists) formatı | `gen adguard` (AdGuard Home/pi-hole) |
| AME playbook | [Ameliorated-LLC/privacy_plus](https://github.com/Ameliorated-LLC/privacy_plus) biçimi | `gen playbook` (insan-okur JSON) |
| tshark doğrulama | F.3 özgün katma değer iddiası | `cpp/src/verify.cpp` (DNS+SNI → 4 sınıf + beyaz liste) |
| Regresyon tespiti | [ntdog/sysdelta](https://github.com/ntdog/sysdelta) (MIT) fikri | `verify delta` (snapshot→diff) |
| svchost atıf | **kullanıcı gözlemi** + MS Q&A 2577226 (oca.telemetry svchost vakası) + tenforums BITS vakası | `data/svchost.json` + audit svchost-ağ + monitor net |
| WU geri açma vektörleri | **kullanıcı gözlemi** + MS Q&A 3154697/4119490 (WaaSMedicSvc), superuser 1705378 (UpdateOrchestrator), tenforums 179827 (ACL), tomshardware (iki konum Start=4) | `data/wu_watchdog.json` + `gen watchdog` + `monitor wuwatch` |
| Kernel/ETW denetimi | **kullanıcı gözlemi** + MS Learn ETW/Autologger + CKCL vakaları | `data/drivers.json` + audit kernel-etw + `monitor etw` |
| Vanilla değer diff | [AndrewRathbun/VanillaWindowsRegistryHives](https://github.com/AndrewRathbun/VanillaWindowsRegistryHives) | `data/vanilla.json` + audit vanilla-diff |
| Tiny7/100MB araştırması | windowsforum Tiny7 (XenoPanther, 69 MB PoC), reddit 88.4 MB, Windows ThinPC (Embedded Standard 7) | `docs/PERF_VE_RAM.md` bölüm 2 |
| RAM kıstığı yöntemleri | Atlas işbirlikçisi açıklaması (bileşen+servis+registry soyutma), MS muo/raporları | `perf.json` RAM sütunu + PERF_VE_RAM.md bölüm 1 |

## C. Adapter (kuruluysa orkestrasyona girer)

| Araç | Ne zaman devreye girer |
|---|---|
| NTLite | Derin offline bileşen silmesi istenirse; IWX ISO'yu hazırlayıp NTLite'a verir |
| MSMG Toolkit / WinReducer / Dism++ | Aynı: algılanır, boru hattına önerilir |
| Winhance (WIMUtil) | ISO üretim adımı |
| Sophia Script | Canlı ince ayar alternatifi |
| Win11Debloat | Hızlı temizlik alternatifi |
| WindowsSpyBlocker | hosts/güvenlik duvarı listelerinin canlı tutulması |
| O&O ShutUp10++ | Denetim/ikinci görüş + kolay geri alma |
| wimlib-imagex / 7-Zip / xorriso | Linux ISO hattının omurgası (`tools/image-audit.sh`) |
| regipy | HiveView'in kovan okuyucusu |
| DISM | Windows'taki offline uygulama/taşıma |

`python3 -m isowx integrations` → makinendeki kurulumları listeler.

## D. Neden "yapıştırma" değil? (teknik gerekçe)

1. **Lisans:** MIT+GPL-3.0+PolyForm+kapalı kaynak tek repoda birleşemez; IWX MIT kalır.
2. **Dil:** Go (WSB), C# (NTLite benzeri), PowerShell (Sophia), Python (regipy) — tek çalışma
   zamanı olamaz.
3. **Bakım:** 90 repodan 20'si arşivde; yapıştırılmış kod güncellenemez. IWX'in veri
   tabanı tek dosya JSON — bir satır eklemek yeter.
4. **Güven:** Yapıştırılmış kod okunamaz; IWX'in her satırı tek dil, tek stil, test kapsamında
   (17 test) — "ne yaptığını bilmediğin kodu çalıştırma" ilkesi.
