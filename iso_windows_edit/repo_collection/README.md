# IWX MEGA REPO COLLECTION

**Gorev:** Windows / Microsoft / Google ve benzeri her turdeki "kan emiciyi" (telemetri,
svchost servisleri, kernel suruculeri, zamanlanmis gorevler, kayit defteri, wireshark
gozlemleri, nvidia/visual studio/edge telemetrileri...) kapatma yontemlerini iceren
repo koleksiyonu. Nihai hedef: GOD SSS TIER MVP PROGRAM (tum kan emicileri kapatan kontrolcu).

## Anlik Durum

| Metrik | Deger |
|---|---|
| Koleksiyondaki benzersiz repo | **263,872** |
| Crawler istegi (GitHub Search API) | 1,946 |
| Tarama suresi (bu oturum) | 2 sa 32 dk |
| Chunk dosyasi | 3 x ~100.000 kayit (jsonl.gz) |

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
| diger | 83,212 |
| windows-general | 65,487 |
| kernel-driver-etw | 43,851 |
| optimization | 37,452 |
| network-analysis | 34,204 |
| iso-imaging | 22,225 |
| security-hardening | 19,218 |
| privacy | 13,390 |
| hosts-dns | 12,212 |
| telemetry | 12,066 |
| google | 10,244 |
| debloat | 7,482 |
| scheduled-tasks | 7,000 |
| firewall | 5,928 |
| amd-intel | 5,705 |
| apps-telemetry | 5,549 |
| powershell | 5,517 |
| registry-gpo | 4,300 |
| admin-tools | 1,801 |
| office | 1,745 |

## Koleksiyonu Buyutmek (devam ettirme)

`tools/iwx_crawl.py` kendi makinenizde calistirilabilir:

```bash
export GH_TOKEN=github_pat_XXXX   # sizin tokeniniz
mkdir -p data/repos/{raw,state}
python3 tools/iwx_crawl.py             # kaldigi yerden devam eder
```

Token repoda DEGILDIR; kendi tokeninizi verin. Durdurmak icin
`data/repos/state/STOP` dosyasini olusturun.

---

*0xByteDeveloper / REPO_COLLECTION_AI / iso_windows_edit — otomatik uretim:* 2026-12-08 02:31