# virtualmachine_detect — Canlı İlerleme

> Bu dosya otomatik yazılır (push_loop.sh) — elle değiştirmeyin.
> GitHub push ritmi: ~10 dakikada bir. Parti sürücüsü: parti_loop.sh.

## Şu anki durum  (güncelleme: 2026-12-10 11:54:40)

| Alan | Değer |
| --- | --- |
| Havuz | 60.676 repo (firstscan.md) |
| İşlenen repo | 21822 / 60.676 |
| Seçim penceresi | 22000 (bu zincir koşusu) |
| Bulgulu repo | 8012 |
| Hata (boş/silinmiş) | 4 |
| Korunan kaynak | 93.3 MB (%80 disk kuralı) |
| DEV metrik motoru | ? |
| Son repo | vmware-archive/vcenter-event-broker-appliance |
| Son koşu zamanı | 2026-12-10 11:54:38 |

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
- D3: DUVAR v2 — VMP 3.x runtime kazıması (xiangu) → katmanlı zırh; FP katmanı → 103 metrik.
- D9 (bu oturum): MOD 4 VM_REALPC_controlmanager D5-1..6 (üç katman yama motoru + x1
  panel + skor paneli + konuk-ölçüm + SSN çözümü) + LIVESTEP FAZ 3 sembol katmanı
  (funcs/sym/bt/apilog); CI Azure kanıtı yeşil; 9-parti zinciri (10'dan itibaren).
