# multiclient_guard / DEV — 3 Modlu C++ Koruma Aracı (mcg)

> REPO_COLLECTION_AI → `multiclient_guard/DEV`
> Kaynak evren: **187.532 repo** (multiclient_guard veri seti) + vm_favorite.md altın 500 seçkisi
> (al-khaser, Docker-OSX, ...). Toplu indirme + analiz hattı (`ANALYSIS/`) bu projeyi besler.
> Konsept kaynakları: **i4MConsoleLoader** (PE manual map — dosyayı açmadan bellek görünümü)
> ve MVP_GOD_SSS_TIER_SIMULATOR_UI'nin UI'suz, konsol hali.

## 3 Mod

| Mod | Ne yapar |
|---|---|
| **1 — Bizim engelleyicimiz** | Exe'miz bir oyun gibi davranır; **tüm çalışan metrikler** konsolda + `mcg_debug.log`'da listelenir. VM taraması (36 vektör), anti-debug (18 vektör: IsDebuggerPresent, PEB, NtQIP DebugPort/DebugObject/**DebugFlags**, DR kayıtları, INT3+**INT2D taraması**, CloseHandle/OutputDebugString hileleri, debugger süreç/pencere taraması, ebeveyn süreç, **QPC zamanlama**, **ThreadHideFromDebugger öz-koruması**), HWID (SHA-256 bileşim; MAC artık GetAdaptersAddresses ile gerçek) ve multiclient engelleyici (7 mekanizma: Global mutex, event, shared-memory örnek tablosu, dosya kilidi, pencere sınıfı, oturum, per-HWID sayaç). İkinci örnek simülasyonu: `--second` → **BLOKLANDI** (çıkış kodu 2). |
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
├── src/core/anti_debug.cpp    # 18 vektörlü anti-debug seti (batch-2 beslemesi)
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

Unicorn koşusunun bellek görünümü bölümü yazmaçları (RAX/RCX/RDX/R8/RIP/RSP), stack ilk 16
bayt, section hexdump'ları ve `TEB->BeingDebugged=0` değerini raporlar — "dosyayı açmadan
process belleği nasıl görünürdü" hedefinin doğrudan gösterimi.
