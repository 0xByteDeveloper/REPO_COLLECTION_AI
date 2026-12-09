# virtualmachine_detect — Canlı İlerleme

> Bu dosya otomatik yazılır (push_loop.sh) — elle değiştirmeyin.
> GitHub push ritmi: ~10 dakikada bir. Parti sürücüsü: parti_loop.sh.

## Şu anki durum  (güncelleme: 2026-12-09 23:32:45)

| Alan | Değer |
| --- | --- |
| Havuz | 60.676 repo (firstscan.md) |
| İşlenen repo | 12966 / 60.676 |
| Seçim penceresi | 14000 (bu zincir koşusu) |
| Bulgulu repo | 4428 |
| Hata (boş/silinmiş) | 5 |
| Korunan kaynak | 62.2 MB (%80 disk kuralı) |
| DEV metrik motoru | 103 |
| Son repo | wzkres/pve-ddns-client |
| Son koşu zamanı | 2026-12-09 23:32:42 |

## Zincir

1. parti1_batch.py (indir + 17 aile imza motoru + kanıt kalıcılığı)
2. feed_dev.py → DEV/src/metrics/generated_signatures.h (besleme)
3. g++ derleme + 8/8 duman testi (Linux kanalı)
4. sync_push.sh → bu repo

## Oturum günlüğü

- D1: Parti 1 (2000 repo) — 48 metrik iskeleti + besleme kanıtı
- D2: 12 Windows kanalı (WMI/RSMB/RSDT/NtQSI/VMXh-SEH/GetAdaptersInfo/IOCTL_STORAGE/
  snapshot/GetUserNameA/NtQueryDirectoryObject/PnP-ACPI/services) → 101 metrik;
  Parti 2 bitti; Windows CI YEŞİL (MSVC+MASM, Azure koşucu VM yakalandı).
- D3 (bu oturum): DUVAR v2 — VMP 3.x runtime kazıması (xiangu) → katmanlı zırh
  (integrity core, anti-debug core, geç-ölüm zehri, kapı) 15/15 test; FP katmanı:
  Hyper-V kök-partisyon istisnası + JSON katı-geçerli + --audit FP matrisi → 102 metrik;
  Parti 3 koşuyor; kullanıcı emri: TEK OTURUMDA 4+ PART (3→4→5→6, →12000/60676).
