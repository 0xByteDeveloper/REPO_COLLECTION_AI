# Batch-5 İstatistikleri — Toplu İndirme + Analiz

Üretim: 2026-12-10 (oturum 9) | Evren: 187.533 benzersiz repo | Kuyruk: 2.000 (P2_antidebug)

## İndirme
- **İndirilen: 1.804 tarball (3.312 MB — 12,6 dk)**
- Atlanan: 196 (>25 MB / boş / err)

## Kuyruk hatası sürdü — kök neden bulundu (fix v2)
Batch-4 düzeltmesi ("scanned anahtarlarını done setine ekle") format uyumsuzluğu
nedeniyle **işlevsizdi**: `analyze_state.scanned` anahtarları `owner__repo.tgz`
(dosya adı), kuyruk uzayı ise `owner/repo` (full_name). İki küme hiç kesişmediği için
batch-5 kuyruğu, **batch-2/3'te indirilip taranmış 1.804 repoyu yeniden indirdi**
(1804/1804 disk dosyası scanned kayıtlarıyla eşleşti — yeni repo: 0).

**Fix v2 (scripts/batch_download.py):** birleşim artık scanned kayıtlarının
**`repo` (owner/repo) alanı** üzerinden yapılıyor → kuyruk gerçekten taranmamış
repolardan seçiliyor. Doğrulama: batch-6 kuyruğu `islenen=5.961` gösterdi ve
**P3_hwid katmanından 1.601 yeni repo + P2 kalanı 399** aldı — öncelik katmanı
ilk kez ilerledi (önceki partiler hep P1/P2'de takılı kalmıştı).

## Analiz
- Yeni taranan: 0 (kuyruk hatası) — birikimli tarama: 5.330 repo, 64 teknik ailesi
- Tarball'lar diskten temizlendi (disk %69 → %35; state kayıtları korundu)

Sonraki adım: batch-6 (2.000 yeni: P3_hwid 1.601 + P2 399) + `analyze_batch.py --batch 6`
→ HWID teknik aileleri (hwid_fingerprint, machine_guid, disk_serial…) knowledge base'e
girecek; DEV `hwid.cpp` beslenecek.
