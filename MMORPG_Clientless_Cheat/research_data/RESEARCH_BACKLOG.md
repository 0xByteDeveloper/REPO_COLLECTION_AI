# RESEARCH BACKLOG — Sonraki İterasyonlar İçin Görev Havuzu

> Loop'un her iterasyonunda buradan sıradaki görev alınır. Tamamlananın üstüne ✅ işaret konur.

## Bekleyen Görevler

1. [ ] **FAZ-K1: Kod araması** — `python3 scripts/crawler.py codesearch --max-minutes 40` (130 sorgu, tier1 oyunlarda opcode/packet/injector kanıtı)
2. [ ] **FAZ-K2: Varyasyon 2. dalga** — `python3 scripts/crawler.py search` (expand_queries.py ile eklenen 456 sorgu; opcode/trainer/multihack/fishbot desenleri)
3. [ ] **FAZ-K3: Derin repo analizi** — EFSANE+GÜÇLÜ depoların README/lisans/dil kırılımı (core API, günde 5000 istek bütçesi var)
4. [ ] **FAZ-K4: Türkçe forum keşfi** — web arama: "metin2 hack source indir github", "knight online source paylaşımları" vb. (TR sahnesi için)
5. [x] ~~FAZ-K5: Gitee~~ — Erişilemez: API bu IP'den tüm sorgulara boş döner (bölgesel engel). Codeberg de 429'da. Alternatif: proxy üzerinden ya da daha sonra.
6. [ ] **FAZ-K6: Awesome-list madenciliği** — "awesome game hacking" repolarındaki linklerin toplu doğrulanması
7. [ ] **FAZ-K7: Efsane depo vitrini** — EFSANE/GÜÇLÜ depolar için kısa elle-analiz notları (katalog MD'ye "Neden önemli" sütunu)
8. [ ] **FAZ-K8: Zaman serisi** — pushed_at verisinden yıllara göre aktivite grafiği (matplotlib, DOCX'e gömme)

## Zaman Bütçesi Durumu

- Başlangıç: 2026-12-01T02:01:33Z
- Deadline (10s): 2026-12-01T11:41:33Z
- Kalan dakika: `python3 -c "import json,time; s=json.load(open('research/data/STATE.json')); print(int((s['deadline_ts']-time.time())/60))"`

## Kotalar

- GitHub search: 30/dk (crawler otomatik koruyor)
- GitHub core: 5000/sa (fetch_missed.py 0.8s/istek ≈ 4500/sa üstünde değil)
- z-ai web search: ölçülü kullan (2 sn arayla)

## Push Protokolü

```bash
cd /home/z/my-project/reverseall
cp -r ../research/data/{STATE.json,games_db.json,catalog.json,game_summary.json,search_state.json} research_data/
cp ../download/*.md ../download/*.xlsx ../download/*.docx . 2>/dev/null
git add -A && git commit -m "loop-iter-N: <özet>" && git push origin main
```

## OTURUM 3 SONRASI BACKLOG (2026-12-01 16:30 UTC)
1. [ ] Wave8 kalan 337 sorgu — `python3 scripts/crawler.py search --max-minutes 45` (resume destekli)
2. [ ] Kod araması kalan 29 sorgu — secondary limit 1+ saat sonrası: `python3 scripts/crawler.py codesearch --max-minutes 30`
3. [ ] Asya takma ad seti (Çince/Korece): 天堂/征途/冒险岛 Korece MU alias'ları — en yüksek getiri vadeden sonraki adım
4. [ ] Elle-analiz notlarını 75→150'ye çıkarma (özellikle Genshin/FFXIV/PoE yeni top sahneleri)
5. [ ] z-ai web_search servisi düştü — toontown/gtps odaklı web turu sonraya
6. [x] MU Online derinleme (114→514+ ✓), Growtopia/Toontown/Wizard101 ilk kez haritandı ✓

## OTURUM 4 SONRASI BACKLOG (2026-12-01 20:36 UTC)
1. [ ] Kod araması kalan 9 sorgu — secondary limit sonrası: `python3 scripts/crawler.py codesearch --max-minutes 20`
2. [ ] Korece sahne derinleştirme (리니지M, 메이플M mobil varyantlar) + Japonca (FF11, PSO2BB, リネージュ)
3. [ ] Gitee API yeniden dene (bölgesel engel kalkmış olabilir) — 传奇/奇迹MU sahneleri Gitee'de çok daha zengin
4. [ ] Elle-analiz notları 103→150 (Mir Crystal/Carbon türevleri, DFO 451 depo, MapleStory 574 depo taraması)
5. [ ] EFSANE 5 / GÜÇLÜ 67 sınıfındaki depoların dosya-düzeyi incelemesi (opcode tabloları, packet handler'lar)
6. [x] Asya genişlemesi ✓ (Legend of Mir 370, DFO 451, TLBB 33, Yulgang 12, JX3 11)
7. [x] analyze.py normalize-onarımı ✓ (ham item'lar artık doğru skorlanıyor — katalog dürüst 26.635)

## OTURUM 5 SONRASI BACKLOG (2026-12-01 21:40 UTC)
1. [ ] Kod araması kalan ~40 sorgu — secondary limit oturum boyunca açılmadı
2. [ ] Gitee API token'lı erişim (传奇/奇迹MU sahneleri Gitee'de çok zengin)
3. [ ] Elle-notlar 161→200 (FFXI 253 depo, JP sahneleri)
4. [ ] Dosya-düzeyi analiz: 12→65 depo (GÜÇLÜ sınıfın tamamı)
5. [ ] MHF/DQX/MoE JP forum kaynakları (hâlâ 0-4 repo)
6. [x] FFXI sahnesi açıldı: 253 repo ✓
7. [x] PSO BB: 32 repo ✓
8. [x] Zayıf sahneler canlandı: Priston 16, GF 7 ✓

## OTURUM 6 SONRASI BACKLOG (2026-12-02 00:15 UTC)
1. [ ] Elle-notlar 287→350 (EQ 269 + PSO2 336 — yeni fırsat alanı)
2. [ ] Dosya-düzeyi 56→80 depo (EQEmu/Polaris/Erupe ekosistemi)
3. [ ] Gitee API token (传奇/奇迹MU)
4. [ ] MoE/Crimson Stone JP forum (hâlâ 0)
5. [ ] DQX derin JP tarama (5 repo)
6. [ ] KartRider/CrossFire genişletme (2'şer)
7. [x] Kod araması 328/328 BITTI ✓
8. [x] MHF 20, EQ 269, PSO2 336 açıldı ✓

## OTURUM 7 SONRASI BACKLOG (2026-12-02 01:15 UTC)
1. [ ] Topic crawl 2. dalga (UPDATED sıralaması + yeni topic'ler)
2. [ ] Notlar 421→500 (Genshin/Mabinogi/Habbo notsuz)
3. [ ] Filelevel 89→120 (Core3 opcode, FreeSO, rsmod)
4. [ ] Gitee token'lı deneme
5. [ ] 312 oyun DB taraması (crawler havuzu yenile)
6. [ ] Codeberg/GitLab
