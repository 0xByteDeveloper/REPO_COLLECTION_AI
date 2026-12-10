# Batch-3 İstatistikleri — Toplu İndirme + Analiz

Üretim: 2026-12-09 23:21 (oturum 8) | Evren: 187.533 benzersiz repo | Kuyruk: 2.000 (P2_antidebug 2.000)

## İndirme
- **İndirildi: 1.804 tarball (3.024 MB — 11,8 dk, 4 paralel iş parçacığı)**
- Atlandı: 196 (>25 MB / boş / err) — disk %64 zirvesi (%80 kuralına sadık)
- Kesintisiz checkpoint: download_state.json (history.1 + batch 3)

## Analiz (tek tek tarama)
- **Yeni taranan: 1.804 tarball** (14,3 dk, 4 paralel süreç)
- **Birikimli tarama: 5.330 repo** (batch-1: 1.727 + batch-2: 1.799 + batch-3: 1.804)
- Teknik ailesi: 64 (aynı spektrum; antidebug kuyruğu mevcut aileleri güçlendirdi)
- Zirvedeki aileler (birikimli): iat_patch 1.443, mutex_guid_name 1.063,
  debugger_process_names 1.053, function_hooking 822, parent_process_check 759,
  singleton 703, emulation_bypass 691, unhooking 625, named_mutex 619,
  memory_write_patch 602

## DEV'e aktarım
- Batch-3 antidebug kuyruğu olduğu için yeni teknik AİLESİ çıkmadı; batch-2'de
  entegre edilen 18 AD vektörü (DEBUGFLAGS, INT2D taraması, QPC zamanlama,
  ThreadHideFromDebugger öz-koruması) bu partinin zirvelerini zaten kapsıyor.
  Frekans artışları (debugger_process_names 528→1.053, parent_process 488→759)
  vektör ağırlıklarının doğru seçimini doğruluyor — vektör seti değişmedi.

Sonraki adım: Batch-4 (`python3 scripts/batch_download.py --limit 2000 --batch 4` +
`python3 scripts/analyze_batch.py --batch 4`) — sıradaki katman P3_hwid (6.318 repo);
analiz edilen batch-3 tarball'ları temizlendi, disk %34.
