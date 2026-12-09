# Batch-2 İstatistikleri — Toplu İndirme + Analiz

Üretim: 2026-12-09 22:51 (oturum 8) | Evren: 187.533 benzersiz repo | Kuyruk: 2.000
Öncelik katmanları: P1_vmdetect (kalan) 920 + P2_antidebug 1.080

## İndirme
- **İndirildi: 1.799 tarball (3.775 MB — 12,5 dk, 4 paralel iş parçacığı)**
- Atlandı: 201 (>25 MB / boş repo / err) — disk %73'te kaldı (%80 kuralına sadık)
- Kesintisiz checkpoint: scripts/data/download_state.json (history.1 + batch 2)

## Analiz (tek tek tarama)
- **Yeni taranan: 1.799 tarball** (~19 dk, 4 paralel süreç; tar+gzip akışı, kaynak+doc)
- Birikimli taranan: **3.526** (batch-1: 1.727 + batch-2: 1.799)
- Teknik ailesi: **64** | Motor: oturum-8 imza seti (63 imza ailesi; 18 hata kaydı muaf)
- Batch-2 ağırlığı antidebug olduğu için yeni zirveler: debugger_process_names 528,
  parent_process_check 488, emulation_bypass 452, hardware_breakpoints 245,
  int3_int2d_scan 230, is_debugger_present 195, ntqip 191, timing_anti_debug 176,
  peb_being_debugged 159, anti_anti_debug 156, tls_callbacks 129

## DEV'e aktarım (bu oturumda UYGULANDI)
- `anti_debug.cpp`: 15 → **18 vektör** — yeni: AD.NTQIP.DEBUGFLAGS (ProcessDebugFlags),
  AD.SCAN.INT2D_PAIRS (CD 02 taraması), AD.TIMING.QPC_DELTA (QueryPerformanceCounter),
  AD.PROTECT.HIDE_THREAD (ThreadHideFromDebugger öz-koruması)
- `hwid.cpp`: HW.NIC.MAC artık GetAdaptersAddresses ile GERÇEK ölçüm (önce: "n/a")
- Derleme doğrulandı (build_linux.sh): `--mode 1` → 18 AD vektörü akıyor; `--second` → exit 2

Sonraki adım: Batch-3 (`python3 scripts/batch_download.py --limit 2000 --batch 3` +
`python3 scripts/analyze_batch.py --batch 3`) — analiz edilen batch-2 tarball'ları
temizlenerek batch-3 için disk alanı açıldı (batch-1 altın örnek 573 adet tutuldu).
