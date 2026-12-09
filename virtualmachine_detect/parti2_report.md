# Parti 2 Raporu — repo 2001-4000 + D2 emri (12 Windows kanalı, ≥100 metrik)

> REPO_COLLECTION_AI — virtualmachine_detect — Aşama D2. Kullanıcı emri: partiler aynı oturumda zincirlenir (oturum kapanmaz), ~10 dakikada bir GitHub push. Bu oturumda D2 kodlama + Parti-2 koşusu aynı anda yürüdü.

- **Parti-2 durumu:** devam ediyor (parti_loop sürücüsü ile) | işlenen: 1399/2000 (toplam 3399/60.676) | hata: 21 | bulgulu repo: 602
- **İndirilen:** ~128.2 MB (kota-dışı raw CDN) | analiz: 1378 repo

### Parti-2 segment istatistikleri

| Aile | Bulgu repo sayısı |
| --- | --- |
| HWID/parmak izi değiştirme (spoof tarafı) | 320 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 251 |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 241 |
| Süreç/pencere sayımı | 203 |
| VM/korumalı bölge karakter dizileri | 118 |
| SMBIOS/DMI/WMI donanım sorguları | 111 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 107 |
| Sanal disk/BIOS model dizileri | 92 |
| RDTSC zamanlama taraması | 64 |
| CPUID hypervisor yaprağı (0x40000000-03) | 57 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 44 |
| Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS) | 34 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 31 |
| CPUID vendor imzaları (VMwareVMware/KVMKVMKVM/XenVMM/VBox/Microsoft Hv/prl hyperv) | 28 |
| Sanal sürücü/dosya artefaktları | 18 |
| MAC adresi önekleri (sanal kart imzaları) | 17 |
| I/O port kapısı (VMXh / 0x5658 VMware backdoor) | 10 |

**En zengin parti-2 repoları:** `Doseuser/AntiVMd0se` (15), `ZanderChang/anti-sandbox` (13), `zhihuiyuze/OpenHuizeBox` (12), `samarpreetxd/Malware-Crypter` (12), `navahc09/IICPC-AntiCheat-System` (12), `Anhdeface/fdebug` (12), `The1975z/ANTICHEAT_FIVEM` (11), `GertzDenis/VM-Detection-` (11), `wexter5/Anti-Cheat` (10), `vipmaycom/AntiCheat-detection` (10)

### D2 — 12 Windows kanalının gerçeklemesi (guided.md §20 → DEV kodu)

| # | Kanal | DEV gerçeklemesi | Parti-2 bulgusu kanıtı (repo · dosya:satır) |
| --- | --- | --- | --- |
| 1 | WMI COM (ComputerSystem/BIOS/BaseBoard/DiskDrive/NIC/Video) | `family_d2wmi.cpp` WmiSession (COM) | ZanderChang/anti-sandbox `anti-sandbox.cpp:309` (SELECT Win32_ComputerSystem) |
| 2 | Win32_PnPEntity ACPI HID | `family_d2wmi.cpp` wmi2.pnp.acpi_hid | lauw70/node-vm-detection `src/pafish/main.c:210` (DSDT VBOX__) |
| 3 | GetSystemFirmwareTable RSMB → ham SMBIOS çözümleme | `family_d2firmware.cpp` parse_smbios() tip 0/1/2/3 | splintersfury vektör 6 (parti-1) + Leksa667 `AntiDBG.cpp:991` |
| 4 | RSDT/FIRM ACPI OEM imzaları | `family_d2firmware.cpp` fw2.rsdt/fw2.firm_table | Leksa667 `AntiDBG.cpp:991` (HARDWARE\ACPI\DSDT\VBOX__) |
| 5 | NtQSI SystemKernelDebuggerInformation | `family_d2sysinfo.cpp` sys2.ntqsi.debugger | al-khaser (parti-1 kanıt listesi) |
| 6 | GetAdaptersInfo NIC tanımları | `family_d2sysinfo.cpp` sys2.adapters.info | ZanderChang `anti-sandbox.cpp:267-269` (MAC OUI yorumları) |
| 7 | IOCTL_STORAGE_QUERY_PROPERTY bus/seri | `family_d2sysinfo.cpp` sys2.storage.query/serial | vgk vektör 8 (parti-1) |
| 8 | CreateToolhelp32Snapshot süreçler | `family_d2wmi.cpp` wmi2.process.vm + parti listesi | ZanderChang `anti-sandbox.cpp:359` (Toolhelp32Snapshot) |
| 9 | GetUserNameA bilinen kullanıcılar | `family_d2wmi.cpp` wmi2.username.vm | pafish (parti-1) |
| 10 | NtQueryDirectoryObject Hyper-V nesneleri | `family_d2sysinfo.cpp` sys2.objectdir.hyperv | al-khaser HyperV.cpp (parti-1) |
| 11 | VMXh backdoor 0x5658 SEH + MASM x64 | `family_d2sysinfo.cpp` + `vmd_backdoor_x64.asm` | ZanderChang `anti-sandbox.cpp:712-716` (EAX=0x564D5868, EBX=VMXh) |
| 12 | Win32_Service + thermal/batarya | `family_d2wmi.cpp` wmi2.service.vm/thermal/battery | Leksa667 `AntiDBG.cpp:990` (Services\VBoxGuest) |

**Ek çapraz kanallar** (aynı oturumda): konteyner/docker, CPU steal time (/proc/stat),
virtio aygıtları, paylaşılan klasörler, hipervizör modülleri, cpuinfo bayrağı çapraz
doğrulaması, guest-agent dosyaları, ölü-VM yük dengesi → **101 metrik / 17 aile**.

### Canlı koşumlar (iki platformda da doğrulandı — bu oturum)

**Linux geliştirme kutusu:** 8/8 duman testi; karar VIRTUAL_MACHINE, skor 0.780, 9 aile
kanıtı (kutu zaten KVM konteyneri: virtio blok + virtio_net + kataShared/virtiofs +
.dockerenv + cpuinfo bayrağı + thermal/batarya yokluğu + süreç sayısı 13...).

**Windows (GitHub Actions koşucusu — Azure VM):** `vmd-windows-build` iş akışı YEŞİL:
MSVC x64 + MASM derleme, **Windows'ta 8/8 test**, 101 metrik koştu → karar VIRTUAL_MACHINE,
skor 0.560, 6 aile kanıtı. D2 kanallarının gerçek Windows kanıtları:
- `Win32_ComputerSystem.Model = "Virtual Machine"` (WMI COM kanalı)
- `Win32_VideoController.Name = "Microsoft Hyper-V Video"`, `Hyper-V Network Adapter`
- SMBIOS: ürün `"Virtual Machine"`, BIOS `"Hyper-V UEFI Release v4.1"` (RSMB çözümleyici)
- CPUID `"Microsoft Hv"`, TR=0x0040, thermal=0, batarya yok, uptime < 30 dk

Windows derleme doğrulaması (§20-3 madde 3) böylece kapandı: MSVC x64 + `vmd_backdoor_x64.asm`
(MASM: VMXh backdoor + sidt/sgdt/sldt/str) + WMI/iphlpapi kütüphane bağları CI'da kanıtlı.

### Zincir sürücüler (kullanıcı emri: oturum kapanmaz)

- `parti_loop.sh` — parti bitince otomatik sonraki 2000'lik: parti N bitince
  feed_dev.py + g++ derleme + 8/8 test + GitHub push zinciri koşar.
- `push_loop.sh` — ~10 dakikada bir PROGRESS.md + kod push (uzak ilerlediyse
  fetch+rebase ile uyum).
- Windows derleme doğrulaması: `.github/workflows/vmd-windows.yml`
  (ilammy/msvc-dev-cmd + Ninja; MSVC x64 + MASM backdoor + WMI/iphlpapi bağları).


### Besleme döngüsü (kanıtlanmış, parti başına)

```
parti_loop.sh: parti1_batch.py (indir+analiz)  →  findings.jsonl
   →  feed_dev.py  →  generated_signatures.h  →  g++ + 8/8 test
   →  sync_push.sh --with-data (GitHub: kod + bulgu verisi)
```
