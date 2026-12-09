# Parti 4 Raporu (repo 6001-8000) + D4 Turu

> Durum: FINAL — işlenen toplam 8070/60.676, Parti-4 dilim bulgulu repo 137 (ara okuma)

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 8070 / 60.676 |
| Parti-4 dilim işlenen | 2070 |
| Parti-4 bulgulu repo | 137 |
| Aile kapsamı (bulgulu) | 14 |
| Korunan kaynak | 0.0 MB (%80 disk kuralı) |
| Son repo | TimelifeCzy/Shell_Protect |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| HWID/parmak izi değiştirme (spoof tarafı) | 94 |
| Sanal disk/BIOS model dizileri | 45 |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 38 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 22 |
| Süreç/pencere sayımı | 11 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 8 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 7 |
| VM/korumalı bölge karakter dizileri | 5 |

### En zengin repolar (≥5 aile)

| Repo | Aile sayısı |
| --- | --- |
| stephenshenry99-pixel/Arc-Anticheat | 6 |
| experienceds/phxpanel-spoofer-analysis | 7 |

### D4 — Mod 3/4 kaynak analizi + tasarım brifleri (bu oturum)

- **Mod 3 (kırıcı):** MVP_GOD_SSS_TIER_SIMULATOR_UI (98 MB) çözümlendi — engine/
  (mapper+sim K0-K10+emulate Unicorn) UI'den TAMAMEN bağımsız; engine/main.cpp'te hazır
  ama derlenmeyen konsol CLI keşfedildi. i4MConsoleLoader (PEManualMapper+InstanceManager)
  REPL+edit-undo desenleri çıkarıldı. → `mod3_livestep_brief.md` (D5: map→mem→edit→run REPL).
- **Mod 4 (VM_REALPC):** CMx1x2_v3.25_PRO çözümlendi — vmxgate3.cpp (agentless .vmem
  okuma/YAZMA, KTRAP taraması, vekil C2 = konukta Nt* çağrısı) + ControlManagerUI (x1/x2/x3,
  vmrun güç kontrolü) + BENIOKU v318-325 dersleri → 3 katmanlı plan (.vmx ayar → RAM yaması →
  vekil kalıcı) → `mod4_vmrealpc_brief.md`.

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

