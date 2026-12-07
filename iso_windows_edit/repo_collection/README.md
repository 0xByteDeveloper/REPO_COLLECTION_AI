# IWX MEGA REPO COLLECTION

**Gorev:** Windows / Microsoft / Google ve benzeri her turdeki "kan emiciyi" (telemetri,
svchost servisleri, kernel suruculeri, zamanlanmis gorevler, kayit defteri, wireshark
gozlemleri, nvidia/visual studio/edge telemetrileri...) kapatma yontemlerini iceren
repo koleksiyonu. Nihai hedef: GOD SSS TIER MVP PROGRAM (tum kan emicileri kapatan kontrolcu).

## Anlik Durum

| Metrik | Deger |
|---|---|
| Koleksiyondaki benzersiz repo | **96,000** |
| Crawler istegi (GitHub Search API) | 1,232 |
| Tarama suresi (bu oturum) | 1 sa 40 dk |
| Chunk dosyasi | 1 x ~100.000 kayit (jsonl.gz) |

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
| diger | 53,191 |
| windows-general | 18,409 |
| privacy | 9,843 |
| telemetry | 9,332 |
| debloat | 7,257 |
| google | 5,250 |
| security-hardening | 4,710 |
| optimization | 4,681 |
| kernel-driver-etw | 4,648 |
| apps-telemetry | 2,665 |
| hosts-dns | 2,437 |
| iso-imaging | 2,318 |
| powershell | 1,750 |
| amd-intel | 1,709 |
| admin-tools | 1,520 |
| firewall | 1,422 |
| office | 782 |
| network-analysis | 686 |
| registry-gpo | 572 |
| nvidia | 350 |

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

*0xByteDeveloper / REPO_COLLECTION_AI / iso_windows_edit — otomatik uretim:* 2026-12-07 21:31