# download/ — Teslim Dosyaları (REPO_COLLECTION_AI · virtualmachine_detect)

> Bu klasördeki dosyalar kullanıcıya teslim edilen nihai çıktılardır. Oluşturma: 2026-12-09 —
> son güncelleme: 2026-12-13 (D11-D16 turu).

## Kılavuz ve envanter (önceki turlar)

| Dosya | İçerik |
| --- | --- |
| `ProjectGuided.md` | DEV projesinin birincil kılavuzu: 4 madde analizi + referans araç çıkarımları + oturum planı + **Parti Defteri** (D1..D16 + partiler) |
| `virtualmachine_detect.md` | v4 kuratörlük: 1.661 girdi + bölüm 29 matrisi (62 repo × 17 aile) + bölüm 30 teknik kataloğu |
| `firstscan.md` | 60.666 kayıtlık tam envanter |
| `favorite.md` | en iyi 500 seçki |
| `guided.md` | yol haritası + tur raporları (D1..D11-D16) |

## Parti döngüsü raporları

`parti1_report.md` .. `parti15_report.md` — her 2.000 repoluk dilim için: işlenen sayı,
bulgulu repo, aile dağılımı, zengin repolar, paralel derin iş özeti. Üretim: `scripts/build_parti_report.py`.

**Durum (2026-12-13):** 30.000+/60.676 işlenen; kümülatif bulgulu **12.006+**; 17/17 aile;
parti zinciri (parti_loop.sh) + 10-dakikalık push ritmi (push_loop.sh) kesintisiz.

## DEV C++ projesi — dört modülün tümü çalışır durumda

`DEV/` — "en koruyucu" süit (ayrıntılar `DEV/README.md`):

- **Mod 1 — ALGILAYICI**: **443 metrik / 17 aile** (Linux; Windows 278) — al-khaser'in
  **5 katı hedefi AŞILDI** (D13 imza-metrik yükseltmesi: parti havuzunun her bulgusu
  kendi metriği; sayı havuzla canlı büyür)
- **Mod 2 — DUVAR**: v1 kipler (Refuse/SilentExit/Delayed/Trap) + **DUVAR v2** (VMP 3.x
  kazıması: Integrity Core CRC + Anti-Debug Core [PEB/NtQIP/CloseHandle/0xCC/TracerPid/
  SIGTRAP/HWBP-DR/çekirdek-KD] + geç-ölüm zehri + kapı-zamanı-yayma)
- **Mod 2.1/2.2 — kabuklar**: vmd_guard.dll (DLL inject — CI Azure'da NATİF konak kanıtlı)
  + vmd_scan.exe (2.2); host_inject provası
- **Mod 3 — KIRICI**: `../livestep/` — dosyayı AÇMADAN process-belleği görünümü + edit/undo +
  Unicorn koşu + koşu-SONRASI bellek + pdbless/PDBX semboller (gerçek adlarla) +
  **vmtoolsd vekilinde TAM-ISA kabuk koşumu** (D11-a DERİN, 31/31)
- **Mod 4 — VM_REALPC_controlmanager**: Katman 1 .vmx (idempotent plan + geri alma + denetim) +
  Katman 2 RAM (SMBIOS T1 gerçek alan yaması + kovan UTF-16 dize yaması + KSD PML4 + ACPI OEM) +
  Katman 3 vekil (EPROCESS→vmtoolsd DTB→.text mağara→KTRAP→RIP atomik yazım; canlı SSN çözümü;
  BIOS PİLİ gerçek dağıtımı — D14 `biosbattery`) + x1 güç paneli + D5-5 skor paneli +
  20 sondalık wmic/reg ölçüm bataryası (D11-c gmeasure)
- `tests/test_engine.cpp` — duman testi 48/48; her parti otomatik derler + koşar

## livestep (Mod 3 aracı)

`livestep/` — MVP_GOD motoru UI'sız: load→mem/disasm→edit/undo→run→mem2→funcs/sym/bt/apilog→pdb
+ `vmtoolsd [multi|fail]` (canlı-VM kabuk koşumu kanıtı — Unicorn TAM-ISA + NT syscall çekirdeği
+ sanal kovan; 31/31). Kalıcı CI hattı: `.github/workflows/vmd-livestep.yml` (ubuntu).

Derleme (geliştirme kutusu):
```
cd DEV && g++ -std=c++17 -Iinclude -o build/vmd_scan src/dispatch/exe_main.cpp \
  src/engine/*.cpp src/metrics/*.cpp src/wall/*.cpp src/harden/*.cpp
./build/vmd_scan            # rapor; --json makine çıktısı; --wall2 duvar davranışı
```
