# LOOP MÜHENDİSLİĞİ TALİMATLARI (OTOMATİK GÖREV)

> Bu dosya cron job / yeni iterasyondaki agent tarafından okunur.
> AMAÇ: MMORPG clientless/cheat kaynak derin araştırması — 10 saat API bütçesiyle loop.

## DURUM MAKİNESİ

- Başlangıç: 2026-12-01T02:01:33Z — BİTİŞ (deadline): 2026-12-01T11:41:33Z (580 dk bütçe)
- Kalan süreyi HESAPLA: `python3 /home/z/my-project/scripts/loop_state.py` (deadline aşılırsa YENİ GÖREV ÜRETME, final raporu güncelle ve dur)
- Her iterasyon başında: (1) saat kontrol, (2) crawler durum kontrol, (3) sıradaki fazı çalıştır, (4) push, (5) yeni görev listesi yaz.

## FAZ SIRASI (her iterasyonda sıradaki eksik fazı çalıştır)

1. [x] FAZ-A: GitHub repo taraması — `nohup python3 -u scripts/crawler.py search --max-minutes 55 > research/data/crawler_repos.log 2>&1 &`
2. [x] FAZ-B: Web araması (82 sorgu) — `nohup python3 -u scripts/external_search.py web --max-minutes 45 > research/data/external_web.log 2>&1 &`
3. [ ] FAZ-C: GitHub kod araması — `python3 scripts/crawler.py codesearch --max-minutes 40`
4. [ ] FAZ-D: GitLab taraması — `python3 scripts/external_search.py gitlab --max-minutes 25`
5. [ ] FAZ-E: Codeberg taraması — `python3 scripts/external_search.py codeberg --max-minutes 15`
6. [ ] FAZ-F: Derinleştirme — tier1 oyunlarda yıldız/fork/freshness bazlı repo detay çekimi (core API: `repos/{owner}/{repo}`, `contributors`, `languages`, `releases`)
7. [ ] FAZ-G: Analiz + skorlama + filtreleme (gürültü temizliği: lineage→data-lineage, conquer→fatihtürk vb.) — `python3 scripts/analyze.py`
8. [ ] FAZ-H: Katalog MD üretimi — `python3 scripts/generate_catalog.py` (oyun bazlı bölüm + güç puanı)
9. [ ] FAZ-I: DOCX + XLSX üretimi — `python3 scripts/generate_docx.py` + `python3 scripts/generate_xlsx.py`
10. [ ] FAZ-J: Görsel doğrulama + push
11. [ ] FAZ-K: Yeni varyasyon sorguları (keşfedilen terimlerle genişletme: her oyun için "opcode", "packet", "clientless", "injector", "proxy")
12. [ ] FAZ-L: Final rapor + özet + push

## PUSH PROTOKOLÜ

```bash
cd /home/z/my-project/reverseall
cp -r ../research/data/* research_data/ 2>/dev/null || mkdir -p research_data && cp -r ../research/data/* research_data/
cp ../download/*.md ../download/*.docx ../download/*.xlsx . 2>/dev/null
git add -A && git commit -m "loop-iter-N: <faz özeti>" && git push origin main
```

Not: `research/data/github_raw/` .gitignore'da — ham JSONL'ler boyut büyük olabilir; sadece STATE + özet veriler pushlanır. Ham veriyi de pushla ama 50MB altında tut.

## GÜÇ PUANI FORMÜLÜ (0-100)

```
stars_skor    = min(stars / 200, 25)                    # max 25
fork_skor     = min(forks / 80, 15)                     # max 15
tazelik_skor  = gün bazlı: <180g=15, <365g=12, <730g=8, <1460g=4, diğer=1  # max 15
boyut_skor    = min(log10(size_kb+1) * 6, 15)           # max 15 (kod hacmi)
ilgililik     = anahtar kelime eşleşmesi: clientless=15, bot=12, hack/cheat=10,
                emulator=10, private server=8, packet=8 (desc+name+topics)   # max 15
aktiflik      = issues>0 ve push <365g → +5, yoksa 0    # max 5
dil_ceza      = Python/C#/C++/Java → +0, HTML only → -5, farkli → -3
gurultu_ceza  = data-lineage, conquer(word), world(kitap) vb. → -50 (elden doğrulanacak)
TOPLAM = clamp(0, 100)
```

Sınıflar: 80+ = EFSANE, 60-79 = GÜÇLÜ, 40-59 = ORTA, 20-39 = ZAYIF, <20 = GÜRÜLTÜ/İLGİSİZ

## WORKLOG FORMATI

Her iterasyonda `WORKLOG.md` dosyasına ekle: `## [iter-N] 2026-12-01T03:00Z — FAZ-X: açıklama (+sayılar)`

## KURALLAR

- Deadline'a 60 dk kala: yeni tarama BAŞLATMA, mevcut taramaları bitir + raporlaştır.
- Crawler loglarında 3 kez üst üste aynı hata: fazı atla, backlog'a yaz.
- GitHub push hata alırsa: 2 kez dene, sonra `research/` altına yedek bırak.
- Tüm çıktılar Türkçe. Dosya adları İngilizce kalabilir.
