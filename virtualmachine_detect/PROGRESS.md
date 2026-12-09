# virtualmachine_detect — Canlı İlerleme

> Bu dosya otomatik yazılır (push_loop.sh) — elle değiştirmeyin.
> GitHub push ritmi: ~10 dakikada bir. Parti sürücüsü: parti_loop.sh.

## Şu anki durum  (güncelleme: 2026-12-09 17:31:01)

| Alan | Değer |
| --- | --- |
| Havuz | 60.676 repo (firstscan.md) |
| İşlenen repo | 4378 / 60.676 |
| Seçim penceresi | 6000 (bu zincir koşusu) |
| Bulgulu repo | 85 |
| Hata (boş/silinmiş) | 0 |
| Korunan kaynak | 0.6 MB (%80 disk kuralı) |
| DEV metrik motoru | Linux x64 |
| Son repo | Y45hK1r0l4/Face-Anti-Spoofing-System |
| Son koşu zamanı | 2026-12-09 17:30:59 |

## Zincir

1. parti1_batch.py (indir + 17 aile imza motoru + kanıt kalıcılığı)
2. feed_dev.py → DEV/src/metrics/generated_signatures.h (besleme)
3. g++ derleme + 8/8 duman testi (Linux kanalı)
4. sync_push.sh → bu repo

## Oturum günlüğü

- D1: Parti 1 (2000 repo) — 48 metrik iskeleti + besleme kanıtı
- D2: 12 Windows kanalı (WMI/RSMB/RSDT/NtQSI/VMXh-SEH/GetAdaptersInfo/IOCTL_STORAGE/
  snapshot/GetUserNameA/NtQueryDirectoryObject/PnP-ACPI/services) → 101 metrik;
  Parti 2 koşuyor; Windows CI iş akışı eklendi.
