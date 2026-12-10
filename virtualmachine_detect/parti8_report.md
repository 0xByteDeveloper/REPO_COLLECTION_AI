# Parti 8 Raporu (repo 14001-16000) — Zincir Devam

> Durum: FINAL — işlenen toplam 16005/60.676, Parti-8 dilim bulgulu repo 328 (ara okuma)

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 16005 / 60.676 |
| Parti-8 dilim işlenen | 2005 |
| Parti-4 bulgulu repo | 328 |
| Aile kapsamı (bulgulu) | 17 |
| Korunan kaynak | 0.0 MB (%80 disk kuralı) |
| Son repo | chuckmorris420/GTAV-DMA |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 210 |
| HWID/parmak izi değiştirme (spoof tarafı) | 113 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 86 |
| Sanal disk/BIOS model dizileri | 63 |
| VM/korumalı bölge karakter dizileri | 41 |
| Süreç/pencere sayımı | 39 |
| CPUID hypervisor yaprağı (0x40000000-03) | 31 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 23 |

### En zengin repolar (≥5 aile)

| Repo | Aile sayısı |
| --- | --- |
| avpatel/kvmtool | 6 |
| SaierMe/piv | 5 |
| vmware-labs/hci-benchmark-appliance | 5 |
| CirqueiraDev/InfoStealer-Research | 7 |
| TideSec/GoBypassAV | 6 |
| CAPESandbox/CAPEsolo | 7 |
| MohamedMostafa010/ExeRay | 9 |
| Ape-xCV/Nika-Read-Only | 7 |
| NovusTechnologyCo/Nexus-Sentinel | 5 |
| sophiedacat/reversing | 5 |
| Tyleraltight/SafeExamBrowser_bypass | 9 |
| KelvinMsft/kHypervisor | 7 |
| herrbimmer/IDEmu | 5 |
| AlicanAkyol/sems | 9 |
| SinaXhpm/Echoes | 7 |

### Parti 8 (zincirin 6. partı bu oturumda)

İmza büyümesi: registry 74→75, mac 19→20, disk 72→74; kümülatif bulgulu repo
4923→**5247**. Zincir: besleme+derleme+test+push otomatik; Parti 9 kendiliğinden başladı
(hedef 18000). Oturum toplamı: 6 part = 10.000 repo (6000→16000; %26,4 havuz).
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

