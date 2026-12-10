# Batch-1 İstatistikleri — Toplu İndirme + Analiz

Üretim: 2026-12-09 21:03 | Evren: 187.532 kayıt / 187.530 benzersiz repo (862 sorgu)

## İndirme
- Kuyruk: 2.000 repo (tamamı işlendi; disk %80 kuralı aşılmadı — bitişte %67)
- **İndirildi: 1727 tarball** (4405 MB)
- Atlandı: 273 (>25MB veya boş repo)

| Öncelik katmanı | Repo |
|---|---|
| P0_vm_favorite | 421 |
| P1_vmdetect | 1306 |
| P2_antidebug | 0 |
| P3_hwid | 0 |
| P4_multiclient | 0 |
| P5_anticheat | 0 |
| P6_bypass | 0 |
| P7_other | 0 |

Atlanma nedenleri: too-big=272, err=1

## Analiz (tek tek tarama)
- Taranan: 1727 repo tarball'ı (tar+gzip akışı; kaynak+doc dosyaları)
- Teknik sayıları → ANALYSIS/learnings.md tablosu; bilgi tabanı → knowledge_base.json
- En zengin repolar (VM tespiti): al-khaser(55), hooxbox(46), open-vm-tools(38), Sandbox-Detection-Techniques(36), HyperDbg(33), VMAware(32), vmaware-rs(31), PafishX(31), pafish(26)

## DEV'e aktarım
Öncelik sırası knowledge_base'e göre: iat_patch(1112) → singleton(319) → hooking(278) → smbios_strings(263) → mutex_guid(259) → parent_process(214) → mac(188)/disk_serial(182)/cpu_id(158) → vm_drivers(144) → hardware_bp(115) → smbios_fw(114) → sidt(106) → rdtsc(102) → registry_vmware(100)...

Sonraki adım: Batch-2 (`python3 scripts/batch_download.py --limit 2000 --batch 2`) — 185.530 repo daha bekliyor.
