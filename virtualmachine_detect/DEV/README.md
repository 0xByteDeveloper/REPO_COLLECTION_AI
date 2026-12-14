# DEV — vmd: "en koruyucu" sanal makine tesbit/duvar/kırıcı/gerçek-PC süitinin çekirdeği

> REPO_COLLECTION_AI / virtualmachine_detect / DEV — ProjectGuided.md'de tanımlı 4 yetenekli
> süitin C++ gerçeklemesi. D2/D3: motor + 17 aile + DUVAR v2 + FP katmanı + D13: imza-metrik
> yükseltmesi + D18: **yanlış-pozitif temizliği + x3 entegrasyonu + GOD MOD** (306 ölçülmüş
> metrik — hepsi vetted; al-khaser ×5 hedefi ASILDI) +
> duvar + sertleştirme; D5: **Mod 4 VM_REALPC_controlmanager** (3 katman yama motoru + x1 paneli);
> parti döngüsü (60.676 repo) her partide büyütür.

## Modlar ve durum

| Mod | Yetenek | Durum |
| --- | --- | --- |
| 1 — ALGILAYICI | sanal makine metrikleri (al-khaser ×5+ hedef) | **D18: 306 ölçülmüş metrik / 16 aile** (imza-metrik yükseltmesi + FP temizliği: her imza vetted — her-PC/konak-tarafı/prose girdiler elendi; sayı parti havuzuyla canlı büyür) |
| 2 — DUVAR | VM'de çalışmayı engelleme (2.1 DLL / 2.2 EXE) | wall + wall2 (VMP kazımalı zırh) + iki kabuk; CI kanıtlı |
| 3 — KIRICI | korumalı exe/dll etkisizleştirme (MVP_GOD + i4M) | `../livestep/` ÇALIŞIR durumda (map/edit/run/mem2/cont + PDBX + bt) |
| 4 — VM_REALPC | sanal makineyi gerçek PC gösterme (CMx) | **D5-1..6 uygulandı** (aşağıda) |
| **GOD MOD** | MVP GOD SSS+ TIER — azami duruş | `vmd_scan --god` (aşağıda) |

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
└── tests/                motor duman testi (>=250 eşiği — D13 5× al-khaser; D18 sonrası 306 ölçüldü) + host_inject.cpp (2.1 provası)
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

## Mod 4 — VM_REALPC_controlmanager

D12 (çoklu-değer BIOS pili): `guestfix_build_regshell_multi` — tek NtOpenKey +
5×NtSetValueKey + NtClose tek uyanışta; `shellprov` çoklu provayı da basar
(COKLU DEGER KABUK KANITI). GERÇEK BULGU: 5 değerli kabukta js disp8 menzili
aşılır → `js rel32` (0F 88) uzun formu (derleyici çözümü) — yorumlayıcı da
öğrendi. (D5-1..6; kaynak: CMx1x2_v3.25_PRO kazıması)

`vmd_realpc` — VMware'deki Windows'u tüm metriklerden geçen gerçek-PC'ye dönüştüren
3 katmanlı yama motoru + x1 VM paneli. Kaynak desenler dosya:satır kanıtlı taşındı
(vmxgate3.cpp + ControlManagerUI.cpp + BENIOKU v318-325):

| Katman | Ne | Dosya | Kaynak kanıt |
| --- | --- | --- | --- |
| **1 — .vmx yaması** | SMBIOS.reflectHost, statik MAC, uuid.bios, useNamedFile...; idempotent plan + `.vmdbackup` + geri alma + denetim | `src/mod4/vmxpatch_text.cpp` (taşınabilir — Linux test kapsamı) | uiGuestOsName:2192-2258 ayrıştırma deyimi |
| **2 — RAM yaması v2** | motor zinciri (SeDebug→vmx→.vmem→RPM/WPM→4-düzey yürüyüş); **SMBIOS Type 1 GERÇEK alan yaması** (EPS çözümle → yapı yürü → dize tablosu → eş-uzunluk yazım: üretici/ürün/seri); kovan UTF-16 dize yaması (RAM-geneli VMware dizeleri → konak değerleri); KSD (PML4[495]); ACPI OEM; tarama-yama-doğrula | `src/mod4/vmrealpc.cpp` | vmxgate3.cpp:998-1676, 2574-2604 |
| **3 — Vekil-in-guest v2** | EPROCESS imza taraması → vmtoolsd DTB → .text mağarası (PTE Exec/RW doğrulamalı) → KTRAP_FRAME (Rip@+0x168, CS=0x33/SS=0x2B, syscall 0F05@rip-2) → RIP'e 8-bayt hizalı TEK atomik yazım → **ntdll export + SSN çözümü** + **kayıt-yama kabuğu** (NtOpenKey→NtSetValueKey REG_SZ→NtClose; RIP-göreli gömülü UTF-16 veri; yığın paritesi; ret = özgün dönüş) — objdump disasm kanıtlı | `src/mod4/guestfix.cpp` + `src/mod4/shellbuild.cpp` (taşınabilir) | UI:930-983, 1783-1790; vmxgate3.cpp:1779-1839 |
| **x1 paneli** | VM envanteri (vmrun -T ws list + inventory.vmls + .vmx birleştirme) + güç fiilleri (▶/⏸/⏵/⏻g/⏻h/⟳/⏲/⏲) + 50sn vmrun asılma sınırı | `src/dispatch/realpc_main.cpp` | uiVmRefresh:2260-2341, fiil eşlemesi:3204-3207 |
| **D5-5 skor paneli** | katman denetimi + RAM ölçümü → GECTI/KALDI tablosu + `TUM METRIKLER GECTI` satırı | `vmrealpc.cpp` (score_render) | ui.html kalıbı |

Komutlar:
```
vmd_realpc inv                    # x1: envanter + güç fiilleri (Windows)
vmd_realpc power <verb> <vmx>      # start|suspend|resume|shutdown|stophard|reset|pause|unpause
vmd_realpc vmxpatch <vmx> [mac]    # Katman 1 (--dry = plan)
vmd_realpc rollback <vmx>          # D5-6 geri alma
vmd_realpc audit <vmx>             # D5-6 denetim tablosu
vmd_realpc rampatch <vmx>          # Katman 2 v2 (SMBIOS T1 alan + kovan dizeleri + KSD + ACPI)
vmd_realpc guestfix [proc]         # Katman 3 (vmtoolsd vekili)
vmd_realpc ssn [proc]               # vekil ntdll export + Nt* SSN cozum tablosu
vmd_realpc metrics <vmx>           # D5-5 skor paneli
vmd_realpc shellprov               # D11-a: kabuk koşum provası (taşınabilir)
vmd_realpc gmeasure                # D11-c: wmic/reg tam ölçüm bataryası (fikstür provası)
vmd_realpc selftest                # taşınabilir katman-1 testleri (Linux CI kapsamı)
```

Kanal→katman haritası (hangi metrik kanalı hangi katmandan kapanır):
SMBIOS→1+2+3 · CPUID→1 · MAC→1+2+3 · registry→3 · dosya→3 · ACPI→2 · KUSER_SHARED_DATA→2.

## D13 — imza-metrik yükseltmesi (al-khaser ×5 hedefi aşıldı)

`src/metrics/family_generated.cpp` — parti besleme havuzunun her bulgusu
KENDİ metrik kimliğine yükseltildi (al-khaser ölçüm deseni: her anahtar/dosya/
MAC/disk denetimi ayrı TEKNİKTİR). D18 sonrası net sayılar aşağıda — kanal
önbelleği: N imza tek sistem sorgusuna iner. Sayı canlıdır: her parti yeni
bulgularla büyür (60k havuz tamamlandı — ölçüm: 24.4K kalan havuz da tüketildi).
WMI kanalı tek-tek zaten D2 wmi ailesinde koşar.

## D18 — yanlış-pozitif temizliği + x3 entegrasyonu + GOD MOD

**Kullanıcı emri:** "tüm repoları tarayıp algoritmaları ana projeye eklerken arada
false pozitif şeyleri kaldıracağız ama EMİN olarak sileceksin — işe yarayanı silmeyeceksin."

Denetim 3 katmanda yapıldı (ölçümler `vmd_scan --json` + feed_dev.py çıktısından):

1. **generated_signatures.h yeniden üretildi (güçlendirilmiş feed_dev.py D18):**
   eski tablo 409 imza-metriği taşıyordu; büyük kısmı FP/ölü yük olduğu ölçüldü:
   - **her-PC anahtarları** (HKLM\SYSTEM, SOFTWARE\Microsoft\Cryptography,
     MachineGuid, CentralProcessor, DEVICEMAP\Scsi ebeveyni, Disk\Enum,
     MultifunctionAdapter, ACPI ebeveynleri...) — her gerçek Windows'ta var → FP;
   - **konak-tarafı sinyalleri** (vmci/vmnet/vmx86/VBoxDrv/VBoxUSB/vmswitch
     anahtarları, SOFTWARE\VMware, SOFTWARE\Oracle\VirtualBox ebeveyni,
     SOFTWARE\Microsoft\Hyper-V, VmwareAutostartService + vmswitch.sys/vmwp.exe/
     vmconnect.exe/VBoxManage.exe/vmrun.exe/vmplayer.exe dosyaları) — VMware/VBox/
     Hyper-V **KURAN** gerçek PC'lerde bulunur, misafirde değil → tespit yönü ters;
   - **prose/günlük artıkları** ("VBOX__) ... OK", "isnt done automatically yet",
     "auf BIOS-Version", "...\DeviceGuard\..." gibi kazıma gürültüsü) — anahtar değil;
   - **kesik/ölü girdiler** ("VBo", "VMToo", "VBoxM", değer-adı anahtar sanan
     SystemBiosVersion girdileri) — asla eşleşmezdi;
   - **gerçek-vendor MAC OUI'leri** (Cisco 00:00:0C, Realtek 00:E0:4C, Supermicro
     00:30:48, Alfa 00:D0:7C) ve şaka MAC'leri (C0:FF:EE, AA:BB:CC, FF:FF:FF) —
     gerçek donanımda FP → vettli OUI izin listesi (QEMU/VMware×3/Hyper-V/VBox/
     Xen×2/Parallels);
   - **dokümantasyon-prose disk modelleri** ("virtio disk is present", "VMware disk
     transfers", "virtio disktir"...) → vettli model listesi;
   - **ölü önek hatası düzeltildi:** "HKLM\..." önekli girdiler RegOpenKeyExA(HKLM,...)
     altında asla eşleşmezdi — üretimde önek soyuldu (HKLM-göreli) + probe'da savunmacı
     soyma eklendi → tablodaki her anahtar artık GERÇEKTEN çalışıyor;
   - **registry ≥2 ayrı repo doğrulaması** şart oldu (tek-repo gürültüsü girmez).
   Sonuç: registry 101→17, dosya 91→55, MAC 34→9, disk 164→15, vendor 9→7, WMI 62→37
   (gerçek sınıflar) — **tümü vetted**.
2. **Kanonik aileler de aynı disipline girdi:** kServiceKeys'ten konak-tarafı
   anahtarlar çıkarıldı; yerine pafish-kanonu MİSAFİR anahtarları eklendi
   (VMTools/VBoxService hizmetleri, "VMware, Inc.\VMware Tools",
   "Virtual Machine\Guest\Parameters", "VirtualBox Guest Additions").
   artifacts/processes ailelerinden konak-tarafı dosya/süreçler temizlendi
   (vmci.sys, vmnet*.sys, vmnat, vmnetdhcp, vmware-vmx). `generated` ailesi ağırlık
   tablosuna **confirm=2** ile alındı (tek imza vuruşu aileyi saydırmaz — FP direnci).
3. **x3 (firstscan) ana koda entegre edildi:** fra-sm/captainhook hasadından
   VirtualPC misafir hizmetleri (vpcbus/vpcuhub/vpc-s3/msvmmouf) `regc.vpc[*]`
   metrikleri olarak eklendi (kaynak atfı: firstscan:fra-sm/captainhook). Teknik-matris
   kapsam denetimi: firstscan'ın 21 teknik ailesinin tümü motor ailelerinde karşılıklı
   (vm_strings→17 aile, cpuid_vendor→cpuid, hook_bypass→wall2/breaker, vmx_patch→mod4...).

**Net etki (ölçülmüş):** 512 → **306 metrik** (−206 FP/ölü, +83 kanonik imza-metrik
yükseltmesi: regc.svc/pafish/vpc/bios, proc.name, mac.oui, disk.mark, disk.virtio_mod,
art.file — her biri GERÇEK denetim, al-khaser sayım deseni). Test eşiği ≥250 geçerli;
skor/karar bu Linux konteynerinde değişmedi (0.780 VIRTUAL_MACHINE, 9 aile kanıtı) —
tespit kalitesi FP şişmesinden arındı, gerçek PC'lerde (Hyper-V/VBS + VMware kurulu)
sahte aile kanıtı üretme zinciri koptu.

**İkinci savunma hattı:** family_generated.cpp'de çalışma-zamanı FP bekçisi —
besleme herhangi bir gerilemeyle FP desenli girdi getirirse metrik KAYDA GİRMEZ.

**Bonus düzeltme (ölçümle yakalandı):** `--json` çıktısında id/family kaçışlanmıyordu —
"SYSTEM\CurrentControlSet" gibi kimlikler geçersiz `\C` escape üretiyordu;
esc() artık id/family'ye de uygulanıyor + test_engine'de regresyon denetimi var.

## Mod 4 D11 — derin iş üçlüsü (canlı-VM doğrulama kanalları)

**D11-a — kabuğun canlı-VM doğrulaması (vmtoolsd vekilinde koşum provası):**
`src/mod4/shellrun.cpp` — katı mini-x64 yorumlayıcı + sahte NT çekirdeği. RIP-hijack'ten
uyanan vmtoolsd thread'inin yerine geçen KOMUT-SEVİYESİ yürütme: kabuk baytları
yönerge-yönerge koşar (beyaz liste dışı tek bayt = prova hatası), `0F 05` syscall'ları
SSN ile eşleştirilir, argümanlar Windows x64 syscall ABI'den (r10/rdx/r8/r9/[rsp+0x28]/[rsp+0x30])
okunur. Kanıt: NtOpenKey→NtSetValueKey→NtClose sırası + UTF-16'dan çözülen yol/değer/veri +
ret=özgün dönüş adresi + yığın paritesi + rbx/rbp korunumu. Linux+MSVC+MinGW koşar.

> **Prova gerçek bir hata yakaladı:** eski kabukta `48 83 EC B8` (sub rsp,0xB8) — imm8
> İŞARET-uzatılır (0xB8=-72 → rsp 72 bayt ARTAR, yerel alan ÇAĞIRAN yığınına taşardı!).
> Düzeltme: `48 81 EC B8 00 00 00` (imm32 formu — shellbuild.cpp). Bayt-deseni testleri
> bunu göremezdi; komut-seviyesi koşum gördü. Yorumlayıcı ayrıca REX bit eşlemesindeki
> hatayı da yüzeye çıkardı (R bit2'dir — bit1 X'tir) — düzeltildi.

**D11-b — PDBX/PDBless motor taşınması (gerçek sembol çözümü):** `../livestep/engine/format/pdb.cpp`
— MVP_GOD PDBX çekirdeğinin odaklı taşıması: MSF 7.00 konteyneri (süperblok + akış
dizini) + bilgi akışı (GUID/age) + modül akışları (S_GPROC32) + globals (S_PUB32) →
seg/off → VA → sembol. `pdb <file.pdb>` yüklenince `sym`/`bt`/`apilog` GERÇEK adlarla
çözer (kanıt korpusu: test32.exe + sentetik test32.pdb → `sym 0x401000 = Topla`,
`sym 0x401012 = Deneme+0x2`); pdbless katman PDB yokken aynen sürer (13/13 denetim).

**D12 — çoklu-değer BIOS pili (tek uyanış, tam BIOS maskesi):**
`guestfix_build_regshell_multi` (shellbuild.cpp) — tek NtOpenKey + 5×NtSetValueKey
+ NtClose = 7 syscall; `vmd_realpc shellprov` çoklu provayı da basar: 5 değerin
adı+verisi çözülür, parite/korunum/özgün dönüş korunur, hata yolunda pil hiç
başlamaz (temiz çıkış). GERÇEK BULGU: 5 değerli kabukta js disp8 menzili aşılır
(+289 > int8 127) → x86-64 uzun formu **js rel32 (0F 88)** — derleyicilerin
gerçek çözümü; mini-yorumlayıcı yeni formu öğrendi; livestep `vmtoolsd multi`
Unicorn'da TUM BIYOS DEGERLERI GECTI kapanışı üretir (31/31 kanıt).

**D11-c — metrics panelinin wmic/reg tam ölçüm satırları:** `src/mod4/gmeasure.cpp` —
D5-2'nin 4 sondalık ölçümü 20 sondalık tam bataryaya büyüdü: BIOS (reg 4 sonda + wmic
SerialNumber/ReleaseDate) · CS Manufacturer/Model · CSProduct Vendor/Name/UUID ·
Baseboard · MemoryChip · DiskDrive · MAC (getmac + NetAdapter) · kalıntı sondaları
(Services.vm*, VMware Tools anahtarı, sürücüler). Her çıktı taşınabilir ayrıştırıcıdan
geçer (reg: REG_SZ son sütunu; wmic: son değer satırı) → skor paneline katman-etiketli
MetricRow. Varlık sondaları: kalıntı yok = GEÇTİ. VMware MAC OUI (00:0C:29) dahil
desen kümesi; Dell Inc. hedef değer YANLIŞ-POZİTİF sayılmaz (düzeltme kaydı).

## Derleme

- **Windows (birincil):** `cmake -B build && cmake --build build --config Release`
  (MSVC/clang-cl/MinGW; hedef Win7/10/11 x64; MSVC → MASM backdoor + WMI/iphlpapi
  kütüphaneleri otomatik bağlanır). CI: `.github/workflows/vmd-windows.yml`.
- **Linux (geliştirme doğrulaması):** `g++ -std=c++17 -Iinclude src/engine/*.cpp src/metrics/*.cpp src/wall/*.cpp src/harden/*.cpp src/dispatch/exe_main.cpp -o /tmp/vmd_scan`
  — metrikler canlı kanallardan koşar (CPUID, /sys DMI, /proc, PCI...).

## Çalıştırma

```
vmd_scan            # tablo raporu (aile: metrik: kanıt)
vmd_scan --json     # makine-okur JSON (maske beslemesi/Madde-4 testleri için; D18: kaçışlama düzeltildi)
vmd_scan --wall     # 2.2: VM kararı → sessiz çıkış (EXE kılığı)
vmd_scan --wall2    # D3: DUVAR v2 — katmanlı zırh (aşağıda) + sessiz yaptırım
vmd_scan --audit    # D3: FP matrisi (aile bazlı yanlış-pozitif risk denetimi)
vmd_scan --god      # MVP GOD SSS+ TIER — GOD MOD: audit+duvar2+harden doğrulama
                     #   + 4-mod durum paneli; VM kararında sessiz yaptırım
```

### GOD MOD (MVP GOD SSS+ TIER)

`--god` tek komutla azami duruşu açar: Mod-1 algılayıcı tam koşar → FP matrisi
basılır → DUVAR v2 kurulur (bölge tablosu + self-CRC + antidebug) → integrity/
antidebug/yaptırım durum paneli + SelfCheck doğrulaması → 4-mod durum özeti.
VM kararında yaptırım sessizdir (geç-ölüm zehri zamana yayılır — VMP deseni).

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

## HARDCORE_EAT sentezi — VM_DETECT_LAB (2026-12-13)

`hardcore_vm_detect/` alt ağacı, GithubEater MOD-14 (gh_hardcore.py) VM_DETEKT
temasıyla **virtualmachine_detect.md havuzunun tamamının (1.665 repo)** canlı
analizinden üretildi: codeload kanalı (0 API puanı) → satır satır sayım →
21 aile teknik matrisi → atıflı gerçek kod hasadı → çalışır src/ iskeleti.

- `hardcore_vm_detect/VM_DETECT_LAB/` — sentez projesi (docs/ALGORITMA_KATALOGU.md ·
  harvest/ atıflı hasat · src/ vmdetect-engine-lab zinciri)
- `hardcore_vm_detect/technique_matrix.tsv` — hangi teknik kaç repoda (ölçümden)
- `hardcore_vm_detect/top_repos.tsv` — puan sıralaması (km851/amd-svm-hv 792.5 …)
- `hardcore_vm_detect/hardcore_report.json` — BENCH değerlerinin tek kaynağı

### HARDCORE_EAT × FIRSTSCAN — firstscan.md kalan havuz (MOD-14)

`hardcore_firstscan/` alt ağacı, GithubEater MOD-14 (gh_hardcore.py) FIRSTSCAN
koşusunun çıktısıdır: firstscan.md tam evreni 60.7K benzersiz repo; bunun
36.3K'i parti zinciri + hardcore_vm_detect koşusu tarafından öncece işlendi —
kalan 24.4K repo codeload kanalıyla (0 API puanı) indirilip satır satır
analiz edildi (0 repo yeniden indirilmedi).

| Metrik | Ölçüm (hardcore_report.json) |
| --- | --- |
| İşlenen | 24.4K repo (23.7K canlı, %97.2) |
| Satır | 577.7M satır kaynak kod |
| Kod | 21.39 GB · 1.7M kod dosyası |
| İndirme | 48.54 GB tarball · 0 API puanı |
| Snippet | 9.9K atıflı hasat |

- `hardcore_firstscan/FIRSTSCAN_LAB/` — sentez projesi (docs/ALGORITMA_KATALOGU.md
  752 satır · harvest/ atıflı gerçek kodlar · src/ vmdetect→engine→lab zinciri)
- `hardcore_firstscan/technique_matrix.tsv` — hangi teknik kaç repoda (ölçümden):
  vm_strings 5393 repo, mac_oui 746 repo, cpuid_vendor 1271 repo, disk_bios 1913 repo, smbios_wmi 1807 repo, file_artifact 951 repo, hwid_fp 1415 repo, binary_ops 3050 repo
- `hardcore_firstscan/top_repos.tsv` — puan sıralaması (hamter-spx/attireformatic 936.0 · konstantinosa/vmaware 874.5 · roadmvn/c-full-offensive-course 751.5 · rf-peixoto/studies 736.5 · steven42121/flightgear_ctf 705.0)
- `hardcore_firstscan/hardcore_report.json` — BENCH değerlerinin tek kaynağı

  (elle sayı YASAK; bkz. GithubEater/BENCHMARKS.md)
