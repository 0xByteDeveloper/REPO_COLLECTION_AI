# multiclient_guard

REPO_COLLECTION_AI — multiclient / anticheat / VM tespiti / anti-debug / HWID / bypass evreninin
ana koleksiyon klasörü.

## Dizin yapısı

| Dosya / Klasör | Açıklama |
|---|---|
| `multiclient_guard.md` | Ana katalog: satır satır repo kayıtları (isim, repo, yıldız, dil, güncelleme, özellik etiketleri) |
| `firstscan.md` | İlk taramanın donmuş anlık görüntüsü — **asla değiştirilmez** |
| `guided.md` | Görev planı + otomasyon döngüsü komutları + oturum kayıtları |
| `multiclient_guard_data.json` | 110MB ana veri setinin **indeksi** (sayımlar + parça SHA'ları) |
| `data_shards/` | Ana veri setinin 4 parçası (part01..part04; sırayla birleştirilir) |
| `DEV/` | C++ ana projesi — 3 modlu multiclient guard (bkz. `DEV/README.md`) |
| `ANALYSIS/` | Toplu repo indirme + analiz hatlarının çıktıları (knowledge base) |

## Veri seti ölçeği

~187.532 kayıt / ~187.530 benzersiz repo; ~392 sorgu; kategoriler: cheat / bypass / anticheat /
hwid / multiclient / antidebug / vmdetect / game / multiboxing / ai / singleton.

## DEV — 3 mod

1. **Kendimiz bir oyun gibi davranan multiclient engelleyicimiz** — tüm metrikler debug logda listelenir.
2. **Çalışan herhangi bir multiclient process incelemesi** — koruması var mı, tüm metrikleri listele.
3. **Korumalı exe/dll statik + Unicorn emülasyon önizlemesi** — dosyayı çalıştırmadan process belleği
   nasıl görünürdü görünümü; korumayı etkisiz hale getirme planı (tespit dahil).

Ayrıntılar: `DEV/README.md` — kaynak konsept: i4MConsoleLoader (PE manual map, çalıştırmadan bellek görünümü).
