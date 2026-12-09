# Parti 3 Raporu (repo 4001-6000) + D3 Turu

> Durum: FINAL — işlenen toplam 6009/60.676, Parti-3 dilim bulgulu repo 607 (ara okuma)

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 6009 / 60.676 |
| Parti-3 dilim işlenen | 2009 |
| Parti-3 bulgulu repo | 607 |
| Aile kapsamı (bulgulu) | 17 |
| Korunan kaynak | 0.0 MB (%80 disk kuralı) |
| Son repo | Bleachh/Test |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 301 |
| HWID/parmak izi değiştirme (spoof tarafı) | 279 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 142 |
| VM/korumalı bölge karakter dizileri | 96 |
| Sanal disk/BIOS model dizileri | 92 |
| Süreç/pencere sayımı | 82 |
| CPUID hypervisor yaprağı (0x40000000-03) | 65 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 51 |

### En zengin repolar (≥5 aile)

| Repo | Aile sayısı |
| --- | --- |
| vira-run/FalseProphetVM | 11 |
| ryanfigueredo/python-vm-detection-tool | 7 |
| hrh2/vm-detection | 6 |
| manuaishika/vm-detector | 10 |
| aur3lius-marcu5/REVA-X-Sentinel | 6 |
| Enfuir/unified-realtime-analytics | 13 |
| bappisinsane/hypervisor-assisted-ai-malware-unpacker | 5 |
| Dashlane04/malware-analysis-framework | 6 |
| sayborok/verdict | 6 |
| codedevdev/irontrace | 5 |
| InfernalVoooid/Anonify | 9 |
| gkydev/antivm-crackme | 5 |
| vk-candpython/windows-resilience-research | 8 |
| TaxMachine/VMSpoofer | 5 |
| EobanZ/Anti-Cheat_Bachelor | 9 |

### D3 — DUVAR v2 + FP katmanı (bu oturum; kaynak: xiangu/universalObfusPublicSrc)

VMProtect 3.x TAM kaynak kodu (21 MB) indirildi + kazındı (görev D3-WALL-ANALYZE) →
`src/wall/wall2.cpp` katmanlı zırh, her teknik dosya:satır kanıtlı:

| Katman | Teknik | VMP kaynağı (kanıt) |
| --- | --- | --- |
| A | CRC bölge tablosu + tablonun self-CRC'si + rastgele pencere boyu | core/intel.cc:21444-21513 |
| A | Tembel örnekleme: her kapıda 1 rastgele bölge | core/intel.cc:9366-9428 |
| A | Açılış tam tarama | runtime/loader.cc:1910-1935 |
| B | PEB doğrudan GS/FS okuma (API'siz BeingDebugged) | runtime/core.cc:759-765 |
| B | NtQIP ProcessDebugPort(0x7)/DebugObjectHandle(0x1e) | runtime/core.cc:785-801 |
| B | CloseHandle(0xDEADC0DE) hilesi (izole SEH yardımcısı) | runtime/loader.cc:2427-2440 |
| B | 0xCC (INT3) giriş taraması — kritik fonksiyon gövdeleri | runtime/loader.cc:2113-2127 |
| B | Linux: TracerPid harf-harf parse + SIGTRAP yutma testi | runtime/core.cc:407-443 |
| C | Geç-ölüm zehri: mesajsız, kapı çağrılarına yayılmış doğal başarısızlık | core/intel.cc:9366 (dönüş-adr. zehri deseni) |
| D | Kapı: motor kararı + zırh oyları — karar zamana yayılır | (bizim tasarım) |

Mühendislik dersleri (CI'da kanıtlandı):
1. MSVC C2712: `__try` unwinding gerektiren fonksiyonda olamaz → SEH izole yardımcıya.
2. DllMain loader-lock: ağır tarama orada yasak (0xC0000409 fail-fast) → karar
   `std::call_once` ile ilk dış sorguya ertelendi (VMP loader deseni).
3. MSVC semboller dışa kapalı: `__declspec(dllexport)` şart (entry-point hatası).

**FP katmanı:** Hyper-V kök-partisyon istisnası (VMP core.cc:271-281 deseni —
0x40000003.**EBX** bit0; EAX değil) → `cpuid.hyperv_root_partition` metrik + motor
istisnası: hipervizör-bit tek aile kanıtıysa VM kararı düşürülür (VBS/Hyper-V
sunucu konakta yanlış-pozitif savunması) + `ScanReport::fp_note` + `--audit` FP
matrisi + JSON katı-geçerli kaçışlar → **103 metrik / 17 aile**.

**Yeni Parti-3 teknik kazıması:** `wmi2.sensor_classes_empty` — QEMU yamasının
kapatamadığı delik (zhaodice/qemu-anti-detection 'Flaws'): Win32_Fan +
VoltageProbe + CacheMemory + TemperatureProbe DÖRDÜ birden boş → zayıf, çapraz
doğrulanan VM ipucu.

### Windows CI (Azure koşucu = gerçek VM) — D3 kanıtları

- `vmd_scan --wall2`: rapor basılır → DUVAR sessiz çıkış 0 ("VM kararı alındı ve
  yaptırım sessizce uygulandı") — erişilemez duvarın Azure VM'de kanıtı.
- `vmd_guard.dll` inject provası (PowerShell LoadLibrary = konak süreç): DllMain
  artık hafif (loader-lock kuralı), ilk `VMD_GateIsDown()` çağrısında ertelenmiş
  karar koşar → kapı = 1 (VM), `VMD_Check` = 2 (VIRTUAL_MACHINE), süreç yaşar.

### Zincir (kullanıcı emri: tek oturumda 4+ part, ~10 dk'da bir push)

`parti_loop.sh` parti bitince otomatik: sonraki 2000'lik dilim + feed_dev.py besleme +
g++ derleme + test + push. `push_loop.sh` ~10 dakikada bir PROGRESS.md + kod iter.
Bu oturum hedefi: Parti 3 → 4 → 5 → 6 zinciri (→ 12.000/60.676).

### D4 kuyruğu

1. Parti 4-6+ zinciri (otomatik).
2. Mod 3 ön-analiz: MVP_GOD_SSS_TIER_SIMULATOR_UI + i4MConsoleLoader (livestep).
3. Mod 4 ön-analiz: CMx1x2_v3.25_PRO (VMware otomasyon cihazı → VM_REALPC_controlmanager).

