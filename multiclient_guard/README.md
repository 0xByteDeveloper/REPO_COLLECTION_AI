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

## Canlı doğrulama (oturum-9 yenileme: 2026-12-10, commit c2a208f)

| Test | Komut | Sonuç |
|---|---|---|
| Mod 1 ilk örnek | `mcg --mode 1 --app MyGame` | exit 0 — İZİN; **8 metrik grubu**: VM 36 vektör/31 isabet skor 294, anti-debug 22, hook (inline=2 iat=1 ntdll_fark=37), ortam (ayni_exe=2 + anticheat sürücü servisleri), enjeksiyon (thread=1 modul=1), **B5 DERIN ANTICHEAT 0/19 (yeni)**, HWID, 7 mekanizmalı engelleyici |
| Mod 1 ikinci örnek | `mcg --mode 1 --app MyGame --second` | exit 2 — **BLOKLANDI** (mutex/event/paylaşımlı bellek/pencere/dosya kilidi/HWID sayacı) |
| Mod 2 inceleme | `mcg --mode 2 --name GameGuard --demo` | skor 43 — **EVET, koruma kanıtları** (mutex importları + koruma DLL + GameGuard E9 kancası + oturum) |
| Mod 3 Unicorn | `mcg --mode 3 --file hedef.exe --emu` | CreateMutexW→ERROR_ALREADY_EXISTS(183)→**ExitProcess(2): koruma ÇALIŞTI** |
| Mod 3 bypass | `mcg --mode 3 --file hedef.exe --emu --bypass` | CreateMutexW→yeni handle→**ExitProcess(0): koruma ETKİSİZ** |

Kanıt: `DEV/screenshots/` (**6 terminal ekran görüntüsü** — 5 mod testi + özet tablosu) +
`DEV/mcg_debug.log` (**1513 satır**, 8 grubun tüm metrik dökümü).

## Oturum-9: algoritma madenciliği + derin anticheat (eksik kapatma)

Kullanıcı eleştirisine yanıt — "algoritma ve yöntemler açısından hâlâ eksik var":

| Çalışma | Çıktı |
|---|---|
| `scripts/mine_algorithms.py` | En zengin 30 repo yeniden indirildi; **23 algoritma ailesi / 171 gerçek kod dosyası** çıkarıldı (`ANALYSIS/algorithm_library.md` + `algorithm_snippets.md`) |
| `DEV/src/core/anticheat_deep.cpp` | **19 yeni vektör**: LFH FrontEndHeap, ProcessHeap ForceFlags, KUSER_SHARED_DATA KdDebugger (0x7FFE0000+0x2D4), EFLAGS.TF+VEH TrapFlag, NtYieldExecution, ProcessJob, SeDebugPrivilege, SetHandleInformation koruma, WUDF debugger, GetProcessWriteWatch, NtQueryObject DebugObject, ModuleBounds API kanca, PAGE_GUARD bellek kesme, AntiDump (MZ silme + SizeOfImage), NtSystemDebugControl, UEF, Wine, VirtualPC CPUID, HyperV enlightenments |
| `env_check.cpp` | **EN.SVC.ANTICHEAT_DRIVERS**: kernel anticheat sürücü servis taraması (EAC/BattlEye/Vanguard/FACEIT/XIGNCODE) — P5 katmanı beslemesi |
| `pe_file.cpp` | **anti_disasm taramaları**: opaque-jz/jnz (74 02 75 02), jmp-self (EB FE), jmp-short-chain (EB 02) |
| İmza tablosu (`analyze_batch.py`) | **64 → 79 aile**; Part-12'de yeni aileler gerçek repolarda sayıldı: page_guard=71, se_debug=47, process_job=33, nt_yield=19, lfh=15, trap_flag=15, anti_dump=14 repo |

Toplu öğrenme: **12 parti / 17.490 repo tarandı** (`ANALYSIS/`); hedef 187.533 (%9.3).
Döngü: her part ~2000 repo (disk %80 kuralı) → tek tek analiz → C++ besleme → push.
