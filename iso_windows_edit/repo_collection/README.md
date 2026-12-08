# IWX MEGA REPO COLLECTION

**Gorev:** Windows / Microsoft / Google ve benzeri her turdeki "kan emiciyi" (telemetri,
svchost servisleri, kernel suruculeri, zamanlanmis gorevler, kayit defteri, wireshark
gozlemleri, nvidia/visual studio/edge telemetrileri...) kapatma yontemlerini iceren
repo koleksiyonu. Nihai hedef: GOD SSS TIER MVP PROGRAM (tum kan emicileri kapatan kontrolcu).

## Anlik Durum

| Metrik | Deger |
|---|---|
| Koleksiyondaki benzersiz repo | **306,872** |
| Crawler istegi (GitHub Search API) | 2,635 |
| Tarama suresi (bu oturum) | 3 sa 29 dk |
| Chunk dosyasi | 4 x ~100.000 kayit (jsonl.gz) |

Ayrinti: [STATS.md](STATS.md) | En iyiler: [TOP_REPOS.md](TOP_REPOS.md)

## Metodoloji

- GitHub Search API (`/search/repositories`), token ile 30 istek/dk, `per_page=100`.
- Sorgu basi 1000 sonuc siniri asilan temalar `created:` tarih dilimlemesi ile
  yil -> ceyrek -> ay -> yarim-ay -> hafta seviyesinde bolunerek numaralandirilir.
- 3 faz: (A) gorev sorgulari — kanonik arac adlari + anahtar kelimeler (267 sorgu),
  (B) uretici/ekosistem topic taramalari, (C) hacim taramasi (topic:windows, in:name...).
- Kayitlar `id` bazli tekillestirilir; forklar haric tutulur (`fork:false`).

## Veri Formatı (data/chunk_*.jsonl.gz)

Her satir bir repo (UTF-8 JSON, gzip):

```json
{"id":123456, "r":"owner/repo", "d":"aciklama", "s":42, "f":7, "l":"C++",
 "t":["telemetry","windows"], "p":"2026-01-15", "a":false}
```

`id` GitHub repo ID | `r` tam ad | `d` aciklama | `s` yildiz | `f` fork |
`l` dil | `t` topic'ler | `p` son push tarihi | `a` arsivli mi

## Kategoriler (icerik bazli ilk %d)

| Kategori | Repo sayisi |
|---|---|
| diger | 83,363 |
| kernel-driver-etw | 78,197 |
| windows-general | 67,341 |
| network-analysis | 56,375 |
| optimization | 40,756 |
| security-hardening | 26,894 |
| iso-imaging | 22,882 |
| privacy | 15,195 |
| telemetry | 12,645 |
| hosts-dns | 12,302 |
| google | 11,077 |
| amd-intel | 7,878 |
| debloat | 7,510 |
| scheduled-tasks | 7,001 |
| firewall | 6,828 |
| apps-telemetry | 6,133 |
| powershell | 5,762 |
| registry-gpo | 4,350 |
| office | 1,902 |
| admin-tools | 1,805 |

## Koleksiyonu Buyutmek (devam ettirme)

`tools/iwx_crawl.py` kendi makinenizde calistirilabilir:

```bash
export GH_TOKEN=< kendi tokenin >   # sizin tokeniniz
mkdir -p data/repos/{raw,state}
python3 tools/iwx_crawl.py             # kaldigi yerden devam eder
```

Token repoda DEGILDIR; kendi tokeninizi verin. Durdurmak icin
`data/repos/state/STOP` dosyasini olusturun.

---

*0xByteDeveloper / REPO_COLLECTION_AI / iso_windows_edit — otomatik uretim:* 2026-12-08 03:28
## IWX izleyiciFinder Analiz Hatti (Faz 1-4)

Koleksiyon, izleyiciFinder bilgi bankasini besler (`../izleyiciFinder/data/izleyici_db.json`):

```
tools/iz_pipeline.py phase1   # chunk'lar -> 25 kategori adaylari (top_candidates.json)
tools/iz_pipeline.py phase2   # aday repolarin README'leri (API, resume'li) -> data/izleyici/readme/
tools/iz_hosts.py             # gercek hosts/blocklist dosyalari (raw, API'siz, 16 is parcacigi) -> data/izleyici/hosts/
tools/iz_pipeline.py phase4   # IOC cikarimi (servis/gorev/reg/driver/domain) -> data/izleyici/ioc.json
tools/db_enrich.py            # (izleyiciFinder/tools/) IOC'leri DB'ye gurultusuz birlestirir
```

Yapilan analiz: 1.570 README + 14 gercek blocklist (StevenBlack, badmojr 1Hosts,
hagezi, WindowsSpyBlocker spy/extra/update, Mozilla-Blockler, uBlock-combo,
LG-TV blocklist) -> +43 marka-filtreli telemetri ucu (`domains.hosts_derived`).
Ayrinti: `../yontemler.md` bolum 12.
