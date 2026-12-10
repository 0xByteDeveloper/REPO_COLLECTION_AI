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

## Canlı doğrulama (oturum-8 yenileme: 2026-12-10, commit a3d4921)

| Test | Komut | Sonuç |
|---|---|---|
| Mod 1 ilk örnek | `mcg --mode 1 --app MyGame` | exit 0 — İZİN; **7 metrik grubu**: VM 36 vektör/31 isabet skor 294, anti-debug 22 vektör, **hook: inline=2 iat=1 ntdll_fark=37**, **ortam: ayni_exe=2**, **enjeksiyon: thread=1 modul=1**, HWID, 7 mekanizmalı engelleyici |
| Mod 1 ikinci örnek | `mcg --mode 1 --app MyGame --second` | exit 2 — **BLOKLANDI** (mutex/event/paylaşımlı bellek/pencere/dosya kilidi/HWID sayacı) |
| Mod 2 inceleme | `mcg --mode 2 --name GameGuard --demo` | skor 43 — **EVET, koruma kanıtları** (mutex importları + koruma DLL + **GameGuard E9 kancası** + oturum) |
| Mod 3 Unicorn | `mcg --mode 3 --file hedef.exe --emu` | CreateMutexW→ERROR_ALREADY_EXISTS(183)→**ExitProcess(2): koruma ÇALIŞTI** |
| Mod 3 bypass | `mcg --mode 3 --file hedef.exe --emu --bypass` | CreateMutexW→yeni handle→**ExitProcess(0): koruma ETKİSİZ** |

Kanıt: `DEV/screenshots/` (**6 terminal ekran görüntüsü** — 5 mod testi + özet tablosu) +
`DEV/mcg_debug.log` (**977 satır**, 7 grubun tüm metrik dökümü).

Oturum-8 algoritma beslemesi (kullanıcı tespiti üzerine eksik kapatma):

| Yeni modül | Kapatılan aile (repo sayısı) |
|---|---|
| `hook_scan.cpp` | iat_patch (1112), function_hooking (278), unhooking (173), memory_write_patch (56) |
| `env_check.cpp` | parent_process_check (214), process_enumeration (64), session_terminal (12) |
| `inject_guard.cpp` | injection (64), findwindow_scan (47) |
| `anti_debug.cpp` +3 | seh_vectored (30), anti_anti_debug (28), emulation_bypass (83) |
| `process_inspect.cpp` | hedef taraflı function_hooking + session_terminal vektörleri (mod 2) |

Toplu öğrenme: **10 parti / 13.923+ repo tarandı** (`ANALYSIS/`); hedef 187.533.

