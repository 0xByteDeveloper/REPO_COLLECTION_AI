# IWX MEGA REPO COLLECTION — Istatistikler

Uretim: 2026-12-08 03:28:25 | Kaynak: GitHub Search API | Depo: REPO_COLLECTION_AI/iso_windows_edit

## Genel

| Metrik | Deger |
|---|---|
| Toplam benzersiz repo | **306,872** |
| Taranan chunk dosyasi | 4 |
| 2024+ itibariyla aktif (push) | 250,494 (81.6%) |
| Arsivlenmis | 3,666 (1.2%) |
| Bozuk satir (atlandi) | 0 |

## Kategori dagilimi (icerik bazli, bir repo birden fazla kategoride olabilir)

| Kategori | Repo sayisi |
|---|---|
| diger | 83,363 |
| kernel-driver-etw | 78,197 |
| windows-general | 67,341 |
| network-analysis | 56,375 |
| optimization | 40,756 |
| security-hardening | 26,894 |
| iso-imaging | 22,882 |
| privacy | 15,195 |
| telemetry | 12,645 |
| hosts-dns | 12,302 |
| google | 11,077 |
| amd-intel | 7,878 |
| debloat | 7,510 |
| scheduled-tasks | 7,001 |
| firewall | 6,828 |
| apps-telemetry | 6,133 |
| powershell | 5,762 |
| registry-gpo | 4,350 |
| office | 1,902 |
| admin-tools | 1,805 |
| nvidia | 1,311 |
| services-svchost | 1,079 |
| update-control | 525 |
| vs-vscode | 459 |
| edge-browser | 59 |

## Yildiz dagilimi

| Aralik | Repo sayisi |
|---|---|
| 0 yildiz | 226,548 |
| 1-9 | 68,037 |
| 10-99 | 9,398 |
| 100-999 | 2,338 |
| 1k-10k | 484 |
| 10k+ | 67 |

## En yaygin diller (ilk 20)

| Dil | Repo sayisi |
|---|---|
| bilinmiyor | 81,009 |
| Python | 62,261 |
| JavaScript | 21,337 |
| HTML | 19,792 |
| TypeScript | 15,290 |
| C++ | 12,415 |
| C# | 11,645 |
| Java | 9,622 |
| C | 9,293 |
| Jupyter Notebook | 8,583 |
| PowerShell | 8,487 |
| Shell | 7,545 |
| Rust | 6,984 |
| Go | 5,851 |
| PHP | 3,659 |
| Batchfile | 2,834 |
| CSS | 2,754 |
| Kotlin | 1,970 |
| Swift | 1,645 |
| Lua | 1,579 |## FAZ-5 derin kod analizi (iz_deep.py) — 2026-12-08

| Metrik | Deger |
|---|---|
| S-tier kuyruk (skor >=30) | **64,465** |
| Taranan repo (OK) | **60,284** |
| Olu/aşiri buyuk (404, >21MB tarball) | 4,323 |
| Taranan satir | **345,343,735** |
| Tespit (provenance'li) | **2,054,877** |
| Konsensus tavanlari | DiagTrack 677 repo · dmwappushservice 503 · wuauserv 498 |

izleyiciFinder DB v2.0.0 uretimi: **928 servis · 1,540 gorev · 1,662+ registry ·
63 ETW · 255 surucu · 12,049 alan adi · 900 appx · 44 surec**

## x4 KATMAN — kimlik avi (GDID) + reklam + gizlilik + port (2026-12-08)

FAZ-5 sonrasi kritik metrik duzeltmesi: `good` alani dizge olarak kalınca demo
karsilastirmasi 1,600+ kayit defteri bulgusunu sessizce TEMIZ saniyordu.
`get_long_any` (dizge/sayi polimorf) ile duzeltildi:

- **`bul --demo` (vanilla Windows): 5,345 kan emici** (3,493 degil — durust metrik)
- `bul --temiz`: **0 kan emici · 100/100 (TUM KAN EMICILER KAPALI)**

Yeni katmanlar: **6 kimlik bilgisi** (GDID/Reklam Kimligi, MachineGuid, SQM ID,
UserAssist, Insider, ProductId) + **11 port bilgisi** (7680 DoSvc P2P, 3544
Teredo, 5355 LLMNR, 1900 SSDP, 5357 WSD, 137 NetBIOS, 5228 Google FCM...) +
registry `cat` etiketleri (kimlik/reklam/gizlilik — 37+ anahtar: AdvertisingInfo,
CloudContent 4'lusu, SubscribedContent slotlari, Spotlight, BingSearch, Cortana,
ActivityFeed, Recall/WindowsAI, Copilot, OnlineSpeech, ink/text toplama,
Start_TrackProgs, WiFi Sense, konum).

Re-scan maratoni TAMAMLANDI: bulgu uretmis **10,745 repo** yeni motorla (x4 +
lazy parser + onarim) yeniden tarandi — 578M satir, 3.5M tespit.
x4 konsensus zirveleri: AdvertisingInfo 1,425 repo · SystemPaneSuggestions 1,086 ·
DisableWindowsConsumerFeatures 1,041 · SilentInstalledApps 1,020 ·
TailoredExperiences 971 · BingSearch 881 · AllowCortana 867 · ActivityFeed 839.
DB final: **1,885 registry (40 kimlik/reklam/gizlilik etiketli) · 38 port (27 topluluk konsensusu)**.
`bul --demo` **5,320 kan emici** · `bul --temiz` **0 kan emici · 100/100**.

## x5 KATMAN — baslangic + WMI gizli abonelikler + adli depolar (2026-12-09)

Kullanici kapsam denetimi ("baslatıcı, svchost, portlar, GDID ve benzerleri
hepsi dahil mi?") uzerine uc gizli yuzey daha kapandi:

- **Baslangic katmani (db.startup, 8 curated + derin hasat)**: Run/RunOnce
  anahtarlari (HKLM+HKCU+Wow6432Node), baslangic klasorleri, Winlogon
  hijack denetimi (Shell/Userinit). Vanilla'da OneDrive + Edge prelaunch +
  Edge updater + Teams x2 girisleri YAKALANDI (onceki motor hicbirini
  gormuyordu). DB disi girisler canli sistemde SUHELI raporlanir
  (Autoruns etkisi).
- **WMI kalici olay abonelikleri (db.wmi, 5 sinif)**: __EventFilter,
  __FilterToConsumerBinding, CommandLineEventConsumer (komut calistirir —
  APT favorisi, severity 9), ActiveScriptEventConsumer + SCM referansi.
  Gorev Yoneticisi'nde gorunmeyen gizli kanal.
- **Adli depolar (identifiers 6 -> 11)**: Amcache.hve, ShimCache,
  ActivitiesCache.db, SRUM, Prefetch — "kapat" dugmesi olmayan telemetri
  birikim depolari (where:file ile dosya-duzeyi varlik kontrolu).
- **Ag (netmon x5)**: MS/Google IP aileleri (13.107.* vortex, 52.113/114.*
  Teams, 157.55/56.*, 20.190/191.* WNS, 142.250.*/172.217.*/216.58.*/74.125.*
  Google) — ham IP'ler artik "BILINMEYEN" degil sahiplik etiketli.

**x5'te yakalanan motor hatasi**: `Json::get_bool` JSON `true` tipini
okumuyordu — prefix eslesmesi (MicrosoftEdgeAutoLaunch_*) sessizce basarisiz
olup giris "DB disi" saniliyordu. Tip-polimorf duzeltme yapildi.

DB v2.1.0 uretimi: **928 servis · 1,540 gorev · 1,885 registry · 63 ETW ·
255 surucu · 12,049 alan adi · 900 appx · 44 surec · 11 kimlik · 38 port ·
5 WMI sinifi · 8 baslangic girisi**

`bul --demo` (vanilla): **5,329 kan emici / 0-100** ·
`bul --temiz`: **0 kan emici / 100-100 (TUM KAN EMICILER KAPALI)**

Tier-2 maratonu (score>=10, 153,255 repo) x5 motoruyla yeniden basladi:
103,331 repo kaldi, 10 saatlik budget, her part 5,000 repo (her satir).
