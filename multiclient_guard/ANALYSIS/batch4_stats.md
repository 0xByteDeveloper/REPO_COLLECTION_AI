# Batch-4 İstatistikleri — Toplu İndirme + Analiz

Üretim: 2026-12-09 (oturum 9) | Evren: 187.533 benzersiz repo | Kuyruk hedefi: 2.000

## İndirme
- **İndirilen: 1.402 tarball (2.536+ MB)** — disk koruması %78 sınırında temiz duruş
- Atlanan: 143+ (>25 MB / boş / err)

## Kuyruk hatası (tespit edildi ve DÜZELTİLDİ)
Batch-4 geçişinde önceki partilerin indirme kayıtları `history`'ye taşınmıyordu; bu
yüzden batch-4 kuyruğu **batch-1'de zaten indirilip taranmış 1.402 repoyu yeniden
indirdi** (diskteki 1.977 tgz'nin tamamı `analysis_state.json`'daki 5.330 taranmış
kayıtla eşleşti — yeni repo sayısı **0**).

**Düzeltme (scripts/batch_download.py):**
1. `done` seti artık `analysis_state.json`'daki taranmış repolarla birleşiyor
   (batch-2/3 kayıtları kaybolmuş olsa bile tekrar indirme imkânsız);
2. yeni parti başlarken önceki partinin kaydı otomatik `history[N]`'ye taşınıyor.

Bunun üzerine taranmış tarball'lar diskten temizlendi (disk %77 → %35) ve
**batch-5 düzeltilmiş kuyrukla başlatıldı**: `islenen=8.894` (5.330 taranmış +
önceki partiler), kuyruk = 2.000 **gerçekten yeni** repo.

## Analiz
- Yeni taranan: 0 (yukarıdaki kuyruk hatası nedeniyle) — birikimli tarama: 5.330 repo
- Teknik ailesi: 64 (değişiklik yok)

Sonraki adım: batch-5 (2.000 yeni P2_antidebug katmanı repo) + `analyze_batch.py --batch 5`
→ batch-6 P3_hwid katmanına geçiş.
