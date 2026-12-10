# Batch-7 İstatistikleri — Toplu İndirme + Analiz

Üretim: 2026-12-10 (oturum 9) | Evren: 187.533 benzersiz repo | Kuyruk: 2.000 (P3_hwid)

## İndirme
- **İndirilen: 1.648 tarball (3.111 MB — 12,9 dk)** — tamamı gerçek yeni repo
- Atlanan: 352 (>25 MB / boş / err) | Disk zirvesi %67

## Analiz (tek tek tarama)
- **Yeni taranan: 1.648** (14,7 dk, 4 paralel süreç)
- **Birikimli tarama: 8.707 repo** (batch-1 1.727 + batch-2 1.799 + batch-3 1.804 +
  batch-6 1.729 + batch-7 1.648)
- Teknik ailesi: 64 — HWID aileleri güçlendi (birikimli zirve: hwid_composite, mac_address,
  disk_serial, hwid_smbios_board, volume_serial, machine_guid)

Sonraki adım: batch-8 (P3_hwid kalanı ~2.970 → ardından P4_multiclient/multiboxing
katmanı). Taranan tarball'lar diskten temizlendi; kuyruk fix v2 sayesinde artık
**hiçbir repo iki kez indirilmiyor**.
