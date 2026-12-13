# multiclient_guard / DEV — 3 Modlu C++ Koruma Aracı (mcg)

> REPO_COLLECTION_AI → `multiclient_guard/DEV`
> Kaynak evren: **187.532 repo** (multiclient_guard veri seti) + vm_favorite.md altın 500 seçkisi
> (al-khaser, Docker-OSX, ...). Toplu indirme + analiz hattı (`ANALYSIS/`) bu projeyi besler.
> Konsept kaynakları: **i4MConsoleLoader** (PE manual map — dosyayı açmadan bellek görünümü)
> ve MVP_GOD_SSS_TIER_SIMULATOR_UI'nin UI'suz, konsol hali.

## 3 Mod

| Mod | Ne yapar |
|---|---|
| **1 — Bizim engelleyicimiz** | Exe'miz bir oyun gibi davranır; **tüm çalışan metrikler** konsolda + `mcg_debug.log`'da listelenir. **9 metrik grubu**: (A) VM taraması 36 vektör; (B) anti-debug 22 vektör (IsDebuggerPresent, PEB, NtQIP DebugPort/DebugObject/DebugFlags, DR kayıtları, INT3+INT2D taraması, CloseHandle/OutputDebugString hileleri, debugger süreç/pencere taraması, ebeveyn, QPC zamanlama, ThreadHideFromDebugger, **kernel-debugger sorgusu 0x63**, **VEH+INT3 gezintisi**, **CPUID gecikmesi**); (B2) **hook taraması** — inline hook bayt analizi (E9/EB/FF25/CC), hotpatch, **IAT thunk sahiplik denetimi**, disk ntdll ↔ bellek farkı (unhook), .text CRC32; (B3) **ortam** — ebeveyn süreç doğrulama, WTS oturum sayısı, aynı-exe kopya sayısı, kernel anticheat sürücü servisleri (EAC/BattlEye/Vanguard/FACEIT); (B4) **enjeksiyon** — thread başlangıç adresi denetimi, bilinmeyen modül, AppInit_DLLs, FindWindow araç taraması; (B5) **DERİN ANTİCHEAT — 19 vektör (oturum-9)**: LFH FrontEndHeap, ProcessHeap ForceFlags, KUSER_SHARED_DATA KdDebuggerEnabled (0x7FFE0000+0x2D4), EFLAGS.TF+VEH TrapFlag, NtYieldExecution, IsProcessInJob, SeDebugPrivilege, handle koruması, WUDF debugger, GetProcessWriteWatch, NtQueryObject DebugObject, ModuleBounds API kanca, PAGE_GUARD bellek kesme, AntiDump, NtSystemDebugControl, Wine, VirtualPC CPUID, HyperV enlightenments; (B6) **ANTİ-DİSASSEMBLY GUARD — 5 sinyal (oturum-10)**: opak koşul önermeleri (xor+jcc+çöp E8/E9/EB/CC desync tuzağı), EB 00/EB FE baytları, E8/E9 zincir (chunk-chain), call reg dinamik hedef yoğunluğu, UD2 tuzakları — kendi .text imajı GERÇEK baytlarla taranır (Linux ELF /proc/self/exe, Windows PE section); mod 3'te hedefin X section'larında adresli findings üretir; (C) HWID 8 bileşen SHA-256; (D) multiclient engelleyici 7 mekanizma. İkinci örnek simülasyonu: `--second` → **BLOKLANDI** (çıkış kodu 2). |
| **2 — Process incelemesi** | Çalışan herhangi bir multiclient process'i inceler: PID/oturum/modüller, koruma DLL'leri, debugger, hedef exe'nin IAT'ında CreateMutex/OpenMutex importları, belleğindeki mutex adayları, VM/anti-debug byte izleri → **"multiclient koruması VAR MI?" kararı**. |
| **3 — Korumalı exe/dll çözümü** | Dosyayı **AÇMADAN**: Windows yükleyicisinin yapacağı **bellek haritası** (section'lar VA düzeyinde, i4M PEManualMapper eşdeğeri), import/IAT slot adresleri, TLS callback'leri (çalıştırılmaz — rapor), string + opcode madenciliği (cpuid `0F A2`, rdtsc `0F 31`, SIDT/SGDT, `VMXh`, port `0x5658`), **koruma tespiti** ve **somut adresli bypass planı**. `--emu` ile **Unicorn** üzerinde stack'li koşu: CreateMutexW → GetLastError → ExitProcess akışı emüle edilir; `--bypass` modunda guard'ın koruması **etkisiz** görünümü doğrulanır (ExitProcess(0)). |

## Derleme

```bash
# Linux (geliştirme; metrikler SIM statüsü ile akar)
./build_linux.sh                     # -> build/mcg

# Windows (GERÇEK ölçüm; VS x64 Native Tools)
build_windows.bat                    # -> build\mcg.exe
#   veya CMake + MSVC/MinGW: cmake -B build && cmake --build build
```

Python tarafı (yalnız `--emu` için): `pip install unicorn`

## Kullanım

```bash
./build/mcg --mode 1 --app MyGame                  # oyun gibi; tüm metrikler
./build/mcg --mode 1 --app MyGame --second         # ikinci örnek → ENGELLENİR (exit 2)
./build/mcg --mode 2 --pid 4712                    # PID'li hedef incelemesi
./build/mcg --mode 2 --name GameClient --demo      # hedef yoksa simülasyon
./build/mcg --mode 3 --file hedef.exe              # statik bellek görünümü + bypass planı
./build/mcg --mode 3 --file hedef.exe --emu        # + Unicorn koşusu (koruma engeller)
./build/mcg --mode 3 --file hedef.exe --emu --bypass  # + koruma etkisiz doğrulaması
python3 tools/make_test_pe.py                      # "korumalı" sentetik test PE'si üret
```

## Kaynak kod haritası

```
DEV/
├── include/mg/mgcommon.h      # Metric/Registry (metrik defteri), logger, SHA-256
├── include/mg/checks.h        # tüm modüllerin API'leri
├── src/main.cpp               # CLI + rapor + mcg_debug.log
├── src/core/vm_detect.cpp     # 36 vektörlü VMware/VBox/Hyper-V/KVM algılayıcı
├── src/core/anti_debug.cpp    # 22 vektörlü anti-debug seti (batch-2/8 beslemesi)
├── src/core/anticheat_deep.cpp # oturum-9: 19 vektör derin anticheat (al-khaser + top-30 repo madenciligi)
├── src/core/disasm_guard.cpp  # oturum-10: anti-disasm (opak önerme/EB00/E8 zincir/call reg/UD2)
├── src/core/hook_scan.cpp     # batch-8: inline hook + hotpatch + IAT + unhook + CRC (4 aile: 1112+278+173+56 repo)
├── src/core/env_check.cpp     # batch-8: ebeveyn/oturum/kopya sayısı (3 aile: 214+12+64 repo)
├── src/core/inject_guard.cpp  # batch-8: thread-start + modül + AppInit + FindWindow (2 aile: 64+47 repo)
├── src/core/hwid.cpp          # HWID bileşenleri + SHA-256 bileşim
├── src/core/multiclient.cpp   # 7 mekanizmalı engelleyici (mod 1)
├── src/core/process_inspect.cpp # mod 2: hedef process metrikleri
├── src/core/pe_file.cpp       # mod 3 statik: bellek haritası + koruma tespiti + bypass planı
├── src/core/emu_preview.cpp   # mod 3 dinamik: .mgemu planı + unicorn aracı köprüsü
├── tools/unicorn_preview.py   # Unicorn motoru (stack, TEB/PEB, semantik API stub'ları)
├── tools/make_test_pe.py      # "multiclient korumalı" test PE üreteci
├── build_linux.sh / build_windows.bat / CMakeLists.txt
```

## VM algılayıcı vektör aileleri (mod 1/2 çekirdeği)

CPUID (hypervisor bit, `0x40000000` imzası: VMwareVMware / Microsoft Hv / KVMKVMKVM /
VBoxVBoxVBox / XenVMMXenVMM / TCGTCGTCGTCG, marka stringi, CPUID gecikme = VM-exit ölçümü,
invariant TSC) · VMware backdoor (0x5658 / VMXh / RPCI / VMCI) · kayıt defteri (BIOS, CPU adı,
VMware Tools, VBox Additions, servisler, PCI VEN_15AD/80EE, disk enum, SVGA, Uninstall, VMnet)
· SMBIOS (RSMB tablo, `VMware-` seri, `56 4d` UUID) · dosya/süreç (vmtoolsd.exe, sürücüler,
Prefetch, HGFS) · ağ (MAC OUI 00:0C:29/00:50:56/00:05:69/08:00:27/00:1C:14/52:54:00,
vmxnet/PCNet/82545EM) · disk (IOCTL model) · WMI (6 sorgu) · zamanlama (TSC drift, Sleep drift)
· tablo kayıtları (SIDT/STR). Karar: ağırlıklı skor ≥ 60 → VM TESPİT EDİLDİ.

## Öğrenme döngüsü

`ANALYSIS/knowledge_base.json` + `ANALYSIS/learnings.md` ← 187k repo evreninden indirilen
her tarball TEK TEK taranır (`scripts/batch_download.py`, `scripts/analyze_batch.py`;
imza tablosu: VM/anti-debug/HWID/multiclient/bypass, ~60 teknik). En sık teknikler bu DEV
modüllerinin öncelik sırasını belirler. Hedef: 187.530 benzersiz reponun tamamının
yöntem/algoritma/kod öğreniminin bu projeye aktarılması.

## Not

Windows dışı derlemede platform metrikleri deterministik **VMware-guest simülasyonu** ile
akar (statü `SIM`); Windows derlemesinde aynı vektörler GERÇEK ölçür (registry/WMI/IOCTL/
CPUID intrinsics). Mod 3'ün PE parser + Unicorn motoru her platformda GERÇEK çalışır
(hedef dosyanın baytları üzerinden).

## Canlı doğrulama + ekran görüntüleri (2026-12-09)

Beş uçtan uca test `build/mcg` ile çalıştırıldı; terminal çıktıları `screenshots/` altında
PNG kanıt olarak saklanır, tam metrik dökümü `mcg_debug.log`'dadır:

| SS | Test | Gözlenen sonuç |
|---|---|---|
| `screenshots/mod1_normal.png` | `--mode 1 --app MyGame` | İZİN VERİLDİ (exit 0) — VM skor 294/31 isabet, tüm metrik tabloları listelendi |
| `screenshots/mod1_second.png` | `--mode 1 --app MyGame --second` | **BLOKLANDI** (exit 2) — 7 engelleyici mekanizma nedeniyle |
| `screenshots/mod2_demo.png` | `--mode 2 --name GameClient --demo` | Hedef metrikleri + "Korunan Mevcut" kararı |
| `screenshots/mod3_emu.png` | `--mode 3 --file hedef.exe --emu --steps 4000` | Unicorn koşusu: CreateMutexW→ERROR_ALREADY_EXISTS(183)→ExitProcess(2) — **koruma ÇALIŞTI** |
| `screenshots/mod3_bypass.png` | `--mode 3 --file hedef.exe --emu --bypass` | CreateMutexW→yeni handle, GetLastError=0→ExitProcess(0) — **koruma ETKİSİZ** |

### v2.0 doğrulama (oturum-11, 2026-12-13)

| SS | Test | Gözlenen sonuç |
|---|---|---|
| `screenshots/v2_selftest.png` | `--selftest` | **26/26 PASS** (SHA-256, CRC32, JSON, kural, karar, imza, rapor, config, self-guard) |
| `screenshots/v2_mode1.png` | `--mode 1 --app MyGame` | Tüm metrikler + SSS karar kartı (SIM) |
| `screenshots/v2_mode2.png` | `--mode 2 --all` | Süreç taraması + sıralama (0 aday: sandbox'ta guard yok) |
| `screenshots/v2_mode3.png` | `--mode 3 --file test.exe --emu` | CreateMutexW → ERROR_ALREADY_EXISTS → ExitProcess(2): **koruma ÇALIŞTI** |
| `screenshots/v2_sigscan.png` | `--sigscan build/mcg` | E9/EB/INT3/UD2/UPX adayları |
| `screenshots/v2_coverage.png` | `verify_coverage.py` | **80/80 aile kanıtlı** |

Ayrıca: ASAN+UBSAN derlemesi temiz (selftest 26/26, mod 1 hatasız);
`tests/run_all.sh` uçtan uca regresyon geçti.

Unicorn koşusunun bellek görünümü bölümü yazmaçları (RAX/RCX/RDX/R8/RIP/RSP), stack ilk 16
bayt, section hexdump'ları ve `TEB->BeingDebugged=0` değerini raporlar — "dosyayı açmadan
process belleği nasıl görünürdü" hedefinin doğrudan gösterimi.

## v2.0 — GOD SSS TIER MVP katmanı (oturum-11)

v2.0, aynı çekirdeğin üzerine **karar, rapor, imza, öz-bütünlük, yapılandırma ve
çekirdek** katmanlarını ekler. Amaç: "algılar"dan "karar verir, kanıtlar, raporlar,
kendini korur" seviyesine çıkmak.

| Katman | Dosya | Ne sağlar |
|---|---|---|
| Kural motoru | `src/core/rule_engine.cpp` | Gömülü + harici JSON kural paketi, ağırlıklı SSS kararı (C..SSS), güven |
| Rapor | `src/core/report.cpp` | JSON / Markdown / HTML / CSV + IOC dışa aktarımı |
| İmza tarayıcı | `src/core/sig_scan.cpp` | YARA-lite bayt imzaları; dosya + kendi bellek taraması |
| Entropi | `src/core/pe_file.cpp` | Section Shannon entropisi (>=7.2 → packer/şifre adayı) |
| Çekirdek API | `src/core/pe_file.cpp` | Zw*/Ps*/Mm*/Ob*/Ke* kullanımı (driver baypas aracı) |
| Hedef bellek | `src/core/process_inspect.cpp` | `--all` süreç sıralama + hedef bellekte mutex/koruma izi |
| Öz-bütünlük | `src/core/self_guard.cpp` | `.text` CRC32 tabanı, tamper, debugger/ptrace, `--watch` |
| Yapılandırma | `src/core/config.cpp` | `mcg.conf` + `MCG_*` env + CLI önceliği |
| Çekirdek köprüsü | `src/core/kernel_bridge.cpp`, `driver/mcgdrv.c` | `\\.\MCGGuard` IOCTL, süreç telemetri sürücüsü kaynağı |
| Testler | `src/core/selftest.cpp`, `tests/run_all.sh` | 26 birim testi + uçtan uca regresyon |

### Yeni kullanım

```bash
./build/mcg --selftest                                  # 26/26 test
./build/mcg --mode 1 --app MyGame \
    --report rapor.json --html rapor.html --md rapor.md --csv ioc.csv
./build/mcg --mode 1 --app MyGame --rules rules/mcg_rules.json   # 49 harici kural
./build/mcg --mode 3 --file hedef.exe --emu --bypass
./build/mcg --sigscan dosya.exe                          # bayt imza taraması
./build/mcg --coverage                                   # 80 aile <-> modül haritası
./build/mcg --config mcg.conf.example
./build/mcg --mode 1 --watch                             # öz-bütünlük watchdog
```

Çıkış kodları: `0` temiz/izin, `2` ikinci örnek engellendi, `3` imza adayı,
`4` tamper tespiti, `1` kullanım hatası.

### Düzeltmeler

- **SHA-256 K[28] sabiti** düzeltildi (`0xc6e00bf8` → `0xc6e00bf3`); HWID bileşimi
  artık standart SHA-256 ile hesaplanıyor (`sha256("abc")` vektör testi geçiyor).
- `hexs()` büyük harf üretir; imza derleyici en az 1 sabit bayt kabul eder.

### SSS tamamlanma denetimi

`docs/MVP_CHECKLIST.md`: 30 kalemde **TAM 24, KISMİ 5, YOK 3** (ağırlıklı ~%88).
Kilit açık uçlar: Windows gerçek donanım ölçümü, sürücü imza/yükleme testi, CI.


## HARDCORE_EAT — 187K evren canlı satır analizi (oturum-12)

`HARDCORE/` klasörü, GithubEater MOD-14 (gh_hardcore.py, AI_TOOLS commit 7480b94) ile **178,315 repo / 2,105,724,301 satır kaynak kodun canlı analizinden** üretildi (codeload kanalı, 0 API puanı):

- `HARDCORE/technique_matrix.tsv` + `hardcore_report.json` — 57 ailenin ölçülmüş dağılımı (hangi teknik kaç repoda)
- `HARDCORE/top_repos.tsv` — en yüksek puanlı kaynaklar (kendi projemize katacak repolar)
- `HARDCORE/MCG_LAB/` — sentez: ALGORITMA_KATALOGU.md + harvest/ (atıflı gerçek kodlar) + src/ (ölçülmüş C++ mimari iskeleti)

COVERAGE.md 'repo sayısı' sütunu bu ölçümle güncellenmiştir (uydurma sayı yok).
