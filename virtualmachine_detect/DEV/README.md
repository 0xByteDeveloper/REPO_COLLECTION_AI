# DEV — vmd: "en koruyucu" sanal makine tesbit/duvar/kırıcı/gerçek-PC süitinin çekirdeği

> REPO_COLLECTION_AI / virtualmachine_detect / DEV — ProjectGuided.md'de tanımlı 4 yetenekli
> süitin C++ gerçeklemesi. D2/D3: motor + 17 aile + **103 metrik** + 12 Windows kanalı + DUVAR v2 + FP katmanı +
> duvar + sertleştirme; parti döngüsü (60.676 repo) her partide büyütür.

## Modlar ve durum

| Mod | Yetenek | Durum |
| --- | --- | --- |
| 1 — ALGILAYICI | sanal makine metrikleri (al-khaser ×5+ hedef) | **103 metrik / 17 aile** (D3); hedef: her parti +yeni imza |
| 2 — DUVAR | VM'de çalışmayı engelleme (2.1 DLL / 2.2 EXE) | wall + harden (ObfString + SelfCheck) + iki kabuk |
| 3 — KIRICI | korumalı exe/dll etkisizleştirme (MVP_GOD + i4M) | dizin hazırlanmıştır (D6) |
| 4 — VM_REALPC | sanal makineyi gerçek PC gösterme (CMx) | ProjectGuided.md Madde 4 planı (D7) |

## Yapı

```
DEV/
├── include/vmd/          platform/types/metric/engine/wall/report/harden
├── src/
│   ├── engine/           skor motoru (aile tavanları + çapraz doğrulama + tamper teşhisi)
│   ├── metrics/          17 aile: cpuid, io_port, timing, descriptor, registry, firmware,
│   │                     mac, artifacts, processes, disk, kernel, sandbox, generated,
│   │                     wmi, thermal, hypercall, net + D2 kanal blokları:
│   │                     family_d2firmware (RSMB/SMBIOS çözümleyici + RSDT/FIRM ACPI),
│   │                     family_d2wmi (COM/Wbem + PnP + süreç/kullanıcı/thermal),
│   │                     family_d2sysinfo (NtQSI + VMXh-SEH + NtQueryDirectoryObject +
│   │                     IOCTL_STORAGE + GetAdaptersInfo + konteyner/steal-time)
│   ├── metrics/vmd_backdoor_x64.asm   MASM x64: VMware backdoor probu (MSVC CI)
│   ├── wall/             yaptırım: Refuse / SilentExit / Delayed / Trap
│   ├── harden/           VMP ilhamlı: derleme-anı sabit şifreleme + imaj bütünlüğü
│   └── dispatch/         exe_main.cpp (vmd_scan CLI) + dll_main.cpp (vmd_guard.dll)
└── tests/                motor duman testi (>=101 eşiği; 103 metrik) + host_inject.cpp (2.1 provası)
```

## D2 — 12 Windows kanalı (guided.md §20)

| # | Kanal | Dosya | Linux eşleniği |
| --- | --- | --- | --- |
| 1 | WMI COM sorguları (ComputerSystem/BIOS/BaseBoard/DiskDrive/NIC/Video) | family_d2wmi.cpp | /sys/class/dmi, /sys/block, /sys/class/net |
| 2 | Win32_PnPEntity ACPI HID (QEMU0002/VMW0001) | family_d2wmi.cpp | /sys/bus/acpi/devices/*/hid |
| 3 | GetSystemFirmwareTable RSMB (ham SMBIOS çözümleme) | family_d2firmware.cpp | /sys/firmware/dmi/tables/DMI |
| 4 | RSDT/FIRM + ACPI tablo OEM imzaları | family_d2firmware.cpp | /sys/firmware/acpi/tables/* |
| 5 | NtQuerySystemInformation(SystemKernelDebuggerInformation) | family_d2sysinfo.cpp | — (Windows) |
| 6 | GetAdaptersInfo (NIC tanım + DHCP) | family_d2sysinfo.cpp | /proc/modules sürücüleri |
| 7 | IOCTL_STORAGE_QUERY_PROPERTY (bus tipi + seri) | family_d2sysinfo.cpp | /sys/block vd*/vendor |
| 8 | süreç anlık görüntüsü + parti beslemeli süreç listesi | family_d2wmi.cpp | /proc/*/comm |
| 9 | GetUserNameA — bilinen VM kullanıcıları | family_d2wmi.cpp | $USER/getpwuid |
| 10 | NtQueryDirectoryObject — Hyper-V/vmci/vbox adları | family_d2sysinfo.cpp | /sys/bus/vmbus, /dev/vmci |
| 11 | VMXh backdoor — port 0x5658 SEH (MASM x64) | family_d2sysinfo.cpp + .asm | — (Windows) |
| 12 | Win32_Service + thermal/batarya varlığı | family_d2wmi.cpp | /proc/modules, /sys/class/thermal |

Ek çapraz kanallar: konteyner/docker, CPU steal time, virtio aygıtları,
paylaşılan klasörler, hipervizör modülleri, cpuinfo bayrağı.


## DUVAR v2 — katmanlı zırh (D3; kaynak: VMP 3.x runtime kazıması)

`src/wall/wall2.cpp` — VMProtect runtime'ından (xiangu/universalObfusPublicSrc,
görev D3-WALL-ANALYZE) dosya:satır kanıtlı taşınan katmanlar:

| Katman | Teknik | VMP kaynağı |
| --- | --- | --- |
| A. Integrity Core | CRC bölge tablosu + tablonun self-CRC'si + rastgele pencere boyu | intel.cc:21444-21513 |
| A. Tembel örnekleme | her kapıda 1 rastgele bölge doğrulaması (amortize) | intel.cc:9366-9428 |
| A. Açılış tam tarama | bölge tablosu + self-CRC tek geçişte | loader.cc:1910-1935 |
| B. Anti-Debug | PEB doğrudan GS/FS okuma (API yok) | core.cc:759-765 |
| B. Anti-Debug | NtQIP ProcessDebugPort(0x7)/DebugObjectHandle(0x1e) | core.cc:785-801 |
| B. Anti-Debug | CloseHandle(0xDEADC0DE) hilesi (SEH) | loader.cc:2427-2440 |
| B. Anti-Debug | 0xCC (INT3) giriş taraması — kritik fonksiyonlar | loader.cc:2113-2127 |
| B. Anti-Debug | Linux: TracerPid harf-harf parse + SIGTRAP yutma testi | core.cc:407-443 |
| C. Geç-ölüm zehri | ihlalde mesaj yok; kapı çağrıları doğal hatalarla başarısız | intel.cc:9366 (dönüş-adr. zehri deseni) |
| D. Kapı | motor kararı + zırh oyları; karar zamana yayılır | — |

Davranış: temiz konakta hiçbir iz yoktur; VM/tamper'da yaptırım sessiz ve
rastgele-zamanlıdır. `WallV2::gate()` her export çağrısında rastgele bir katman
örnekler — tek yama noktası yoktur.

## Derleme

- **Windows (birincil):** `cmake -B build && cmake --build build --config Release`
  (MSVC/clang-cl/MinGW; hedef Win7/10/11 x64; MSVC → MASM backdoor + WMI/iphlpapi
  kütüphaneleri otomatik bağlanır). CI: `.github/workflows/vmd-windows.yml`.
- **Linux (geliştirme doğrulaması):** `g++ -std=c++17 -Iinclude src/engine/*.cpp src/metrics/*.cpp src/wall/*.cpp src/harden/*.cpp src/dispatch/exe_main.cpp -o /tmp/vmd_scan`
  — metrikler canlı kanallardan koşar (CPUID, /sys DMI, /proc, PCI...).

## Çalıştırma

```
vmd_scan            # tablo raporu (aile: metrik: kanıt)
vmd_scan --json     # makine-okur JSON (maske beslemesi/Madde-4 testleri için)
vmd_scan --wall     # 2.2: VM kararı → sessiz çıkış (EXE kılığı)
vmd_scan --wall2    # D3: DUVAR v2 — katmanlı zırh (aşağıda) + sessiz yaptırım
```

`vmd_guard.dll` (2.1): herhangi bir sürece inject/yükle — ilk export çağrısında (DllMain
hafif tutulur — loader-lock kuralı) karar koşar; VM ise exportlar "doğal" hata döner
(`VMD_GateIsDown()`=1), süreç asla öldürülmez. **CI kanıtı** (Azure VM, gerçek koşum):
`tests/host_inject.cpp` → vmd_host.exe NATİF konak LoadLibrary → `VMD_Check=2, VMD_GateIsDown=1`
→ "DLL VM'de yüklendi, kapı KAPALI, karar verildi, süreç YAŞAR".

## Besleme protokolü (Parti döngüsü — 60.676 repo)

1. `scripts/parti1_batch.py` repoları tek tek indirir/analiz eder (kota-dışı raw kanal);
   `scripts/parti_loop.sh` partileri zincirler (parti bitince otomatik sonraki 2000'lik).
2. Bulgular jsonl'e düşer; `scripts/feed_dev.py` güvenilir yeni imzaları
   `src/metrics/generated_signatures.h`'ye yazar (aile → sabit listeleri).
3. Aile dosyası imza tablosunu include eder → metrik havuzu büyür; ProjectGuided.md
   parti defterine satır düşer. 60.676/60.676 tamamlanana dek yinelenir.
4. `scripts/push_loop.sh` ~10 dakikada bir GitHub'a push eder (PROGRESS.md durumla).

## Kanıt ilkesi

Her metrik, kaynağını (repo) kanıt kaydında taşır (`Evidence::source`). Sabitler yalnızca
bölüm 30 kataloğunda gerçek kod kanıtı olan yerlerden alınır; parti bulguları yeni
sabitleri aynı disiplinle ekler.
