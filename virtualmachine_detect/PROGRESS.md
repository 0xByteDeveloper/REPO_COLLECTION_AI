# virtualmachine_detect — Canlı İlerleme

> Bu dosya otomatik yazılır (push_loop.sh) — elle değiştirmeyin.
> GitHub push ritmi: ~10 dakikada bir. Parti sürücüsü: parti_loop.sh.

## Şu anki durum  (güncelleme: 2026-12-09 16:26:58)

| Alan | Değer |
| --- | --- |
| Havuz | 60.676 repo (firstscan.md) |
| İşlenen repo | 2391 / 60.676 |
| Seçim penceresi | 4000 (bu zincir koşusu) |
| Bulgulu repo | 142 |
| Hata (boş/silinmiş) | 20 |
| Korunan kaynak | 2.0 MB (%80 disk kuralı) |
| DEV metrik motoru | ? |
| Son repo | jordelmir/Elysium-Vanguard-Sentinel-Audit |
| Son koşu zamanı | 2026-12-09 16:26:57 |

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
