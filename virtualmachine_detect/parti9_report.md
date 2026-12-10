# Parti 9 Raporu (repo 16001-18000) — Zincir Devam

> Durum: FINAL — işlenen toplam 18035/60.676, Parti-9 dilim bulgulu repo 991 (ara okuma)

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 18035 / 60.676 |
| Parti-9 dilim işlenen | 2035 |
| Parti-4 bulgulu repo | 991 |
| Aile kapsamı (bulgulu) | 17 |
| Korunan kaynak | 0.0 MB (%80 disk kuralı) |
| Son repo | jdbirdwell/afl |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 663 |
| HWID/parmak izi değiştirme (spoof tarafı) | 304 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 253 |
| Sanal disk/BIOS model dizileri | 177 |
| VM/korumalı bölge karakter dizileri | 122 |
| Süreç/pencere sayımı | 105 |
| CPUID hypervisor yaprağı (0x40000000-03) | 89 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 81 |

### En zengin repolar (≥5 aile)

| Repo | Aile sayısı |
| --- | --- |
| Parad0x141/Valkyrie | 5 |
| seifreed/r2inspect | 9 |
| nccgroup/Winpayloads | 5 |
| gamozolabs/applepie | 10 |
| antropos17/Aegis | 5 |
| YuanNeoMax/YuanGuardHV-SVM-Stealth-Hypervisor | 8 |
| AmoghRG/VT-x-Hypervisor | 7 |
| vvswift/Agent-Loader | 5 |
| zer0crypt02/Wasp-Hive | 6 |
| fluffybunnies-h4x/Obscurize | 12 |
| kaizer1308/reverse-slap | 7 |
| Air14/airhv | 7 |
| zxd1994/vt-debuuger | 10 |
| Amr-Khaled-Ahmed/assembly-re-malware-lab | 7 |
| LloydLabs/wsb-detect | 5 |

### Parti 9 (zincirin 7. partı bu oturumda — ZENGİN dilim)

Bulgulu repo: +970 (5247→**6217** kümülatif) — bu oturumun en verimli segmenti.
İmza büyümesi: registry 75→80, files 63→65, mac 20→22, disk 74→83, wmi 38→44.
Zincir: besleme+derleme+test+push otomatik; Parti 10 kendiliğinden başladı (hedef 20000).
Oturum toplamı: 7 part = 12.000 repo (6000→18000; %29,7 havuz).
### CI durumu (D3 sonrası): tüm adımlar YEŞİL
MSVC derleme + test + vmd_scan + DUVAR v2 wall2 kanıtı + vmd_guard.dll NATİF konak inject
provası + PowerShell/.NET konak varyantı — hepsi geçer (Azure koşucuda).

### Zincir (tek oturumda 4+ part emri sürüyor)

Parti 3 bitti → Parti 4 bu rapor → Parti 5-6 zincirde. PROGRESS.md kümülatif bulgu
sayar artık; push_loop ~10 dk'da bir iter.

### D5 kuyruğu

1. Parti 5-6+ zinciri (otomatik, 60.676'ya dek).
2. Mod 3: mod3_livestep/ uygulaması (Faz 1: map/görüntüle → Faz 2: koş/edit → Faz 3: tam process).
3. Mod 4: VMRealPC.cpp 3 katman (D5-1..D5-6 planı brifte).

