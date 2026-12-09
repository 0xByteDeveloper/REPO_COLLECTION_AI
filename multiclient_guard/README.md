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

## Canlı doğrulama (2026-12-09, commit 01b9e89)

| Test | Komut | Sonuç |
|---|---|---|
| Mod 1 ilk örnek | `mcg --mode 1 --app MyGame` | exit 0 — İZİN; 36 VM vektöründen 31 isabet, skor 294 |
| Mod 1 ikinci örnek | `mcg --mode 1 --app MyGame --second` | exit 2 — **BLOKLANDI** (mutex/event/paylaşımlı bellek/pencere/dosya kilidi/HWID sayacı) |
| Mod 2 inceleme | `mcg --mode 2 --name GameClient --demo` | "Korunan Mevcut" kararı + hedef metrikleri |
| Mod 3 Unicorn | `mcg --mode 3 --file hedef.exe --emu` | CreateMutexW→ERROR_ALREADY_EXISTS(183)→**ExitProcess(2): koruma ÇALIŞTI** |
| Mod 3 bypass | `mcg --mode 3 --file hedef.exe --emu --bypass` | CreateMutexW→yeni handle→**ExitProcess(0): koruma ETKİSİZ** |

Kanıt: `DEV/screenshots/` (5 terminal ekran görüntüsü) + `DEV/mcg_debug.log` (445 satır, tüm modların
metrik dökümü). Toplu öğrenme: 3 parti / **5.330 repo** tarandı (`ANALYSIS/`).

