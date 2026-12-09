# Parti 1 Raporu — İlk ~2000 repo indirme + tek-tek analiz + besleme

> REPO_COLLECTION_AI — virtualmachine_detect — Aşama D1/Parti 1. ProjectGuided.md Madde 1.1'in ilk döngüsü: seçim → indirme (kota-dışı raw CDN) → 17-aile imza motoru + derin okuma → DEV C++ projesine besleme.

- **Parti durumu:** tamamlandı | işlenen: 2000/2000 seçim | hata: 28 | bulgulu repo: 825
- **Disk kuralı:** kalıcı kaynak bütçesi 6.4 GB (boş alanın %80'i); kullanılan: 13.0 MB

## Parti özeti (veri: parti1_findings.jsonl)

- İşlenen repo: **1972** (hata: 28, bulgulu: 825 (%41))
- Taranan dosya: 17,879 | İndirilen: 107.8 MB | Kaynağı korunan dosya: 1421
- Aile kapsamı: 17/17

### Aile dağılımı (kaç repoda o aileden kanıt var)

- VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen): 529
- HWID/parmak izi değiştirme (spoof tarafı): 359
- Zamanlama sezgileri (GetTickCount/QPC/Sleep): 249
- Sanal disk/BIOS model dizileri: 202
- VM/korumalı bölge karakter dizileri: 193
- Süreç/pencere sayımı: 144
- Anti-debug yoldaşları (IsDebuggerPresent/NtQIP): 97
- SMBIOS/DMI/WMI donanım sorguları: 88
- Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS): 84
- CPUID hypervisor yaprağı (0x40000000-03): 81
- RDTSC zamanlama taraması: 78
- Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall): 63
- Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR): 53
- MAC adresi önekleri (sanal kart imzaları): 40
- CPUID vendor imzaları (VMwareVMware/KVMKVMKVM/XenVMM/VBox/Microsoft Hv/prl hyperv): 36
- Sanal sürücü/dosya artefaktları: 32
- I/O port kapısı (VMXh / 0x5658 VMware backdoor): 22

### En zengin repolar (aile sayısına göre)

- **arxhr007/Sandbox-Detection-Techniques** (39★): 16 aile
- **x3ucher/hooxbox** (8★): 15 aile
- **ohtox/PafishX** (1★): 15 aile
- **ayoubfaouzi/al-khaser** (7207★): 15 aile
- **HalfTimeOfLife/GhidraMAT** (4★): 14 aile
- **SherbekjonDev/vmdetect** (0★): 13 aile
- **Leksa667/AntiDBG-Technique-Anti-DebugAnti-Reverse-Engineering-System** (28★): 12 aile
- **lauw70/node-vm-detection** (1★): 11 aile
- **a0rtega/pafish** (3947★): 11 aile
- **AmenHermano144/Anti-cheat-Kernel-Driver** (3★): 11 aile
- **splintersfury/kernel-vm-detection-techniques-by-drivers** (4★): 10 aile
- **qusamulab/kagura** (57★): 10 aile

### Aile başına örnek kanıt (ilk 2)

- **CPUID vendor imzaları (VMwareVMware/KVMKVMKVM/XenVMM/VBox/Microsoft Hv/prl hyperv)** — ayoubfaouzi/al-khaser:
  - `README.md:307` — - "KVMKVMKVM\0\0\0"	(KVM)
  - `README.md:308` — - "Microsoft Hv"(Microsoft Hyper-V or Windows Virtual P
- **CPUID hypervisor yaprağı (0x40000000-03)** — ayoubfaouzi/al-khaser:
  - `README.md:306` — - Hypervisor vendor using (EAX=0x40000000)
- **RDTSC zamanlama taraması** — ayoubfaouzi/al-khaser:
  - `README.md:125` — - RDTSC (with CPUID to force a VM Exit)
  - `README.md:126` — - RDTSC (Locky version with GetProcessHeap & Cl
- **Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS)** — ayoubfaouzi/al-khaser:
  - `README.md:160` — - HARDWARE\\Description\\System (SystemBiosVersion) (VBOX)
  - `README.md:161` — - HARDWARE\\Description\\System (SystemBiosVersion) (QEMU)
- **SMBIOS/DMI/WMI donanım sorguları** — ayoubfaouzi/al-khaser:
  - `README.md:281` — - SELECT * FROM Win32_Bios (SerialNumber) (GENERIC)
  - `README.md:282` — - SELECT * FROM Win32_PnPEntity (DeviceId) (VBOX)
- **Sanal sürücü/dosya artefaktları** — ayoubfaouzi/al-khaser:
  - `README.md:186` — - "system32\\drivers\\VBoxMouse.sys"
  - `README.md:187` — - "system32\\drivers\\VBoxGuest.sys"
- **Sanal disk/BIOS model dizileri** — ayoubfaouzi/al-khaser:
  - `README.md:170` — - HARDWARE\\ACPI\\DSDT\\VBOX__ (VBOX)
  - `README.md:171` — - HARDWARE\\ACPI\\FADT\\VBOX__ (VBOX)
- **Zamanlama sezgileri (GetTickCount/QPC/Sleep)** — ayoubfaouzi/al-khaser:
  - `README.md:129` — leep and check if time was accelerated (GetTickCount)
  - `al-khaser/AntiDebug/ModuleBoundsHookCheck.cpp:18` — ntry GetThreadTimes GetThreadUILanguage GetTickCount GetTickCount64 GetTimeFormatA GetTime
- **Anti-debug yoldaşları (IsDebuggerPresent/NtQIP)** — ayoubfaouzi/al-khaser:
  - `README.md:77` — - IsDebuggerPresent
  - `README.md:78` — - CheckRemoteDebuggerPresent
- **VM/korumalı bölge karakter dizileri** — ayoubfaouzi/al-khaser:
  - `README.md:14` — - [Anti-VM](#antivm)
  - `README.md:38` — VMWARE           (VMware detection)
- **HWID/parmak izi değiştirme (spoof tarafı)** — ayoubfaouzi/al-khaser:
  - `README.md:281` — - SELECT * FROM Win32_Bios (SerialNumber) (GENERIC)
- **VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen)** — ayoubfaouzi/al-khaser:
  - `README.md:37` — VBOX             (VirtualBox detection)
  - `README.md:38` — VMWARE           (VMware detection)
- **Süreç/pencere sayımı** — ayoubfaouzi/al-khaser:
  - `al-khaser/AntiDebug/NtQuerySystemInformation_SystemKernelDebuggerInformation.h:3` — BOOL NtQuerySystemInformation_SystemKernelDebuggerInformation();
  - `al-khaser/AntiDebug/NtQuerySystemInformation_SystemKernelDebuggerInformation.cpp:3` — #include "NtQuerySystemInformation_SystemKernelDebuggerInformation.h"
- **Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR)** — ayoubfaouzi/al-khaser:
  - `al-khaser/Shared/Utils.cpp:884` — UCHAR idtr[6];
  - `al-khaser/Shared/Utils.cpp:887` — // sidt instruction stores the contents of the
- **MAC adresi önekleri (sanal kart imzaları)** — ayoubfaouzi/al-khaser:
  - `al-khaser/AntiVM/VMWare.cpp:144` — { _T("\x00\x05\x69"), _T("00:05:69") }, // VMWare, Inc.
  - `al-khaser/AntiVM/VMWare.cpp:145` — { _T("\x00\x0C\x29"), _T("00:0c:29") }, // VMWare, Inc.
- **Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall)** — firecracker-microvm/firecracker:
  - `src/vmm/src/arch/x86_64/generated/hyperv_tlfs.rs:20` — pub const HV_X64_MSR_HYPERCALL: u32 = 0x40000001;
  - `src/vmm/src/arch/x86_64/generated/hyperv_tlfs.rs:78` — pub const HV_X64_MSR_HYPERCALL_ENABLE: u32 = 0x1;
- **I/O port kapısı (VMXh / 0x5658 VMware backdoor)** — HyperDbg/HyperDbg:
  - `hyperdbg/hyperhv/code/vmm/vmx/CrossVmexits.c:21` — VmxHandleXsetbv(VIRTUAL_MACHINE_STATE * VCpu
  - `hyperdbg/hyperhv/code/vmm/vmx/CrossVmexits.c:53` — VmxHandleVmxPreemptionTimerVmexit(VIRTUAL_MA

### Bu oturumda derin okumadan öğrenilen ve DEV'e BESLENEN yeni teknikler

| # | Yeni teknik | Kanıt repo (dosya) | DEV'te yeri |
| --- | --- | --- | --- |
| 1 | CPUID vendor imza tablosu +24 yeni imza (bhyve/ACRN/QNX/NVMM/HAXM/Unisys/LMHS/KGT/TDX/LKVM/Apple VZ...) — 12 bayt padding dahil | NotRequiem/VMAware `src/vmaware.hpp` brand_table | `family_cpuid.cpp` kHypervisorSigs |
| 2 | VMware MAC OUI 00:1C:14 | pafish `pafish__vmware.c` vmware_mac() | `family_mac.cpp` kOuis |
| 3 | Sleep-patch eşiği: Sleep(500)→dt<=450 ms = yamalı (sandbox) | pafish `pafish__utils.c` | `family_timing.cpp` sleep_drift |
| 4 | Taze-açılış eşiği: GetTickCount < 0xAFE74 (720564 ms) | pafish `pafish__utils.c` | `family_sandbox.cpp` uptime |
| 5 | Yol imzaları (SAMPLE/VIRUS/SANDBOX) modül yolunda | pafish `pafish__gensandbox.c` gensandbox_path() | `family_sandbox.cpp` module_path |
| 6 | VMware cihaz tanıtıcıları: \\.\HGFS, \\.\vmci CreateFile ile açılır | pafish `pafish__vmware.c` vmware_devices() | `family_artifacts.cpp` device_handles |
| 7 | SYSTEM\ControlSet001\Control\SystemInformation → SystemManufacturer/Product "VMWARE" | al-khaser `AntiVM/VMWare.cpp` vmware_reg_key_value() | `family_registry.cpp` kBiosProbes |
| 8 | Hyper-V çekirdek nesneleri: \Driver→VMBusHID/vmbus/vmgid/HyperVideo; \GLOBAL??→VMBUS#/VDRVROOT/VmGenerationCounter | al-khaser `AntiVM/HyperV.cpp` | `family_kernel.cpp` hyperv_driver_objects (D2) |
| 9 | Registry DefaultTTL=64 Windows'ta Linux izi | SherbekjonDev/vmdetect `vmdetect.py` check_ttl() | `family_registry.cpp` default_ttl |
| 10 | Uyku titreşim varyansı: 20×1ms, var>8 ms² → VM-exit tepecikleri | SherbekjonDev/vmdetect check_sleep_jitter() | `family_timing.cpp` sleep_jitter |
| 11 | CPU döngü kısıtı: 2M toplamı >200 ms → kısıtlı VM | SherbekjonDev/vmdetect check_cpu_loop() | `family_timing.cpp` cpu_loop_throttle |
| 12 | ACPI donanım-ID kanalı: ACPI\QEMU0002 (GED), ACPI\VMW0001 | splintersfury/kernel-vm-detection... README vektör 5 | `family_artifacts.cpp` acpi_hardware_ids |
| 13 | SMBIOS tip 0/1/2/3 maske tarifleri (VM_REALPC için hazır değerler) | splintersfury README vektör 6 | Madde-4 maske planına devredildi |

**D2 kodlama kuyruğu (kanıtı olan, kodu D2'de yazılacak kanallar):** WMI (Win32_BIOS SerialNumber
"VMware" — pafish wmi_check_row), Win32_PnPEntity ACPI sorgusu (vgk vektör 5), GetSystemFirmwareTable
RSMB/RSDT (VMP deseni), NtQuerySystemInformation(KernelDebugger), SEH'li VMXh backdoor `in` (al-khaser
vmware_io_port), GetAdaptersInfo MAC, GetTickCount64 uptime, IOCTL_STORAGE_QUERY_PROPERTY disk,
CreateToolhelp32Snapshot süreçler, GetUserNameA.

### vgk.sys 13 vektör dökümü (anti-cheat sınıfından kanıt — DEV'in hedef rakibi)
CPUID bit / PCI vendor+subsystem ID / ACPI OEM ID / ACPI GED (QEMU0002) / SMBIOS tip 0-3 /
OVMF imzası / disk-storage kimlik / WMI sensör sınıfları / QEMU cihaz-adı dizeleri /
kayıt-servis anahtarları / RDTSC vmexit analizi / MAC OUI. (Kaynak: parti1 kanıtı yukarıda.)
Bunlar DEV motorunda aile bazında karşılığını bulur; 5× al-khaser hedefine doğru
D1 sonu itibarıyla 48 çalışan metrik (al-khaser ~40'a karşı) — her parti ~20-60 yeni metrik ekler.


### Besleme döngüsü mekaniği (kanıtlanmış)

```
parti1_batch.py (indir+analiz)  →  data/parti1_findings.jsonl
       →  feed_dev.py  →  DEV/src/metrics/generated_signatures.h
       →  family_generated.cpp (6 veri-eşlikli metrik) + elle kazıma (13 teknik)
       →  g++ derleme + canlı koşum: 48 metrik, motor karar üretir
```

Aynı döngü Parti 2..N için aynen yinelenir (hedef 60.676/60.676).
