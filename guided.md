# guided - multiclient_guard Gorev Dosyasi (REPO_COLLECTION_AI)

> Bu dosya "ne yaptik / ne yapacagiz" kaydidir. Koleksiyonun kendisi: `multiclient_guard.md` (187.532 repo). Ilk taramanin dondurulmus hali: `firstscan.md`.
> Hedef repo: https://github.com/0xByteDeveloper/REPO_COLLECTION_AI (main branch)

## 1) Gorevin tanimi

- **Kontrat:** Anticheat'lardan, multiclient engelleme projelerinden ve multiclient/anticheat bypass projelerinden (hepsi dahil) olabildigince fazla repoyu cekip tum yontemleri ogrenmek.
- **Nihai hedef:** Ogrenilen tum yontemlerle dunyanin en koruyucu multiclient guard projesini insa etmek.
- **Olcu:** ~500k'ya yakin proje cekimi (olcekleme plani bolum 5).
- **Oturum is yuku:** oturum 1: 10 is; oturum 2: 2 is (is11 firstscan + is12 Vn+Vn+1); oturum 3: SINIRSIZ dongu talimati - "indir -> analiz et -> isle" mantigiyla is13-18 arasi kesintisiz calisma (bu dosya 2-c); oturum 4: kendi-kendini-donguye-alma talimati - "sonraki oturumun isini bu oturumda yap" (bu dosya 2-d); oturum 5: ayni dongunun DEVAM TURU - is22 code search + is24-28 + yazar repolari AYNI OTURUMDA alindi (bu dosya 2-e); oturum 6: 10 DAKIKALIK PUSH DONGUSU - kullanicinin talimati "her 10 dakikada bir githubdaki projeyi guncelle pushla": PLAN is1-36 tamamlama + push altyapisi parcalama cozumu + is37-40 hacim turlari (bu dosya 2-f).

## 2) Oturum 1 - yapilanlar (is1-is10)

| Is | Kapsam | Sorgu | Durum |
|---|---|---|---|
| is1 | multiclient + multiboxing + tek-istem terimleri | 11 | tamam |
| is2 | anticheat cekirdegi + yildiz dilimleri (stars:0..>1000) | 13 | tamam |
| is3 | anticheat bypass / evasion (kdmapper, BYOVD, battleye, EAC...) | 13 | tamam |
| is4 | hwid / donanim parmak izi / spoofer | 8 | tamam |
| is5 | anti-debug / anti-tamper / vm & sandbox tespiti | 13 | tamam |
| is6 | oyuna ozel anticheat (minecraft, roblox, cs2, valorant, rust, gta...) | 13 | tamam |
| is7 | AI/ML destekli tespit (aimbot detection, neural anticheat...) | 6 | tamam |
| is8 | tazelik pencereleri (pushed:>= tarih, sifir yildiz uzun kuyruk) | 7 | tamam |
| is9 | genisletme terimleri (alt account, smurf, heartbeat, movement check...) | 11 | tamam |
| is10 | analiz + multiclient_guard.md + JSON uretimi | - | tamam |

**Toplam: 95 sorgu -> 17.246 benzersiz repo** (alan-ilgili kuratasyon: 11.141; AI/ML isaretli: 1.762).

**Uretilen dosyalar:**
- `multiclient_guard.md` - katalog: en cok yildizlilar (top 60), yildizsiz-ama-ise-yarayan (skorlu), en son guncellenenler + AI destekliler, kategori kategori ham tam liste (17.246 satir kayit), istatistik + sorgu kapsam tablosu.
- `multiclient_guard_data.json` - ham veri seti (repolar + eslestikleri sorgular; sonraki isler icin).
- `scripts/fetch_repos.py` - checkpoint'li fetch pipeline (state.json ile kaldigi yerden devam eder).
- `scripts/build_md.py` - katalog uretici (alan filtresi: pozitif/negatif regex).

**Teknik notlar:**
- GitHub Search API: oturumlu 30 istek/dk; sorgu basina 1000 sonuc ust siniri -> buyuk kategoriler `stars:` ve `pushed:` dilimleriyle parcalandi (anticheat=3911, anti-cheat=5704, hwid=5154, spoofer=18222, multi-client=19403 eslesme evreni).
- Token yalnizca `GH_TOKEN` ortam degiskeninden okunur; uretilen hicbir dosyaya yazilmaz.
- Kategoriler sorgu provenansindan turetir; kuratore bolumlerde alan-ilgililigi regex'i uygulanir (ham liste bolum 4'te filtresiz durur).

## 2-b) Oturum 2 - dev arastirma (is11-is12, 2 is)

| Is | Kapsam | Sorgu | Durum |
|---|---|---|---|
| is11 | `firstscan.md` aktarimi: ilk taramanin (17.246 repo / 95 sorgu) dondurulmus snapshot'u. 17.246 repo `multiclient_guard.md` icinde aynen kaldi (ham veri korunur, katalog buyur) | - | tamam |
| is12 | dev arastirma Vn+Vn+1 (sonraki turlar onden alindi): job10 cheat/trainer/aimbot/esp/injector evreni + job11 dil dilimleri (language caprazlari) + job12 topic tam dilimleme + ceyrek pencereleri | 62 | tamam |

**Sonuc: 62 yeni sorgu -> 14.625 eslesme cekildi -> 11.342 repo ILK KEZ kesfedildi. Katalog 17.246 -> 28.588 benzersiz repo** (alan-ilgili kuratore: 11.141 -> 19.346; AI/ML isaretli: 1.762 -> 3.473; sorgu: 95 -> 157).

**is12 sorgu turlari (fetch_repos.py PLAN job 10-12):**
- **job10 - Vn turu (25 sorgu):** game cheat (6.840 eslesme), game cheat pushed:>=2025-06, cheat trainer (3.273), game trainer, cheat engine (2.948), aimbot (11.436 eslesme / 1.000 cekildi), aimbot stars:1..100, aimbot pushed:>=2025 (8.676), wallhack (2.640), triggerbot, ragebot, esp hack, cheat injector, dll injector (2.433), undetected cheat, internal/external cheat, hack client (5.126), hacked client, game hack (16.978 eslesme evreni), game hacking pushed:>=2024, cheat detection, anti hack (1.186), radar hack.
- **job11 - Vn+1 turu (24 sorgu):** anticheat/anti-cheat x language:C++/C#/Java/Python/Rust/Go/Kotlin/JavaScript + aimbot language:C++/Python + cheat language:Rust/Go + hwid language:C#/C++/Rust + vm detection language:Rust/C++ + multiboxing language:C#/Python.
- **job12 - Vn+1 turu (13 sorgu):** topic:game-hacking (540), topic:game-cheat, topic:cheat-engine, topic:game-security, topic:aimbot, topic:hwid-spoofer, topic:cheating, topic:anticheat pushed:>=2024 + ceyrek pencereleri (anticheat 2024 + 2025H1, hwid 2024-2025H1, multiboxing 2024-2025H1, anti-cheat 2025 stars:1..50).

**Ilk kez kesilen onemli yontem kaynaklari (is12 kesifleri):**
- `cheat-engine/cheat-engine` (19.616 yildiz, Pascal): memory scanner/editor + debugger + trainer yapimi - bellek arama/duzenlemenin de facto araci.
- `dyang886/Game-Cheats-Manager` (17.327): tek-oyuncu hile paket yoneticisi - hile dagitim ekosistemi.
- `dsasmblr/game-hacking` (5.666): video oyunu tersine muhendisligi tutorial/tool kaynagi.
- `R3nzTheCodeGOD/R3nzSkin` (4.823): LoL skin changer - oyun-ici asset yukleme istismari.
- `danielkrupinski/Osiris` (3.938): CS2 external hack, Panorama GUI.
- `imadr/Unity-game-hacking` (3.500): Unity (IL2CPP/Mono) oyun hileciligi rehberi.
- `korcankaraokcu/PINCE` (3.164): GDB tabanli Linux memory scanner (Cheat Engine benzeri).
- `DarthTon/Xenos` (2.720): Windows dll injector (manual mapping).
- AI tarafi (yeni dogan kategori - "AI-agent anticheat"): `roufulhikam/mls-network-plugin` (163): KillAura/Aim Assist icin **sinir agi tespiti**; `AdityaaaTiwari/ANVIL` (5): AI kod ajanlarinin test-gaming'ini yakalayan anticheat; `Benyahya7/ai-cheat-engine` (0, cok yeni): AI ajanli memory scanner; `J-M-NG/LLM-cheating-arena` (0): LLM benchmark hile arenasi.

**Uretilen/guncellenen dosyalar (oturum 2):**
- `firstscan.md` - ilk taramanin dondurulmus snapshot'u (is11; 19.506 satir; bir daha guncellenmez).
- `multiclient_guard.md` - 28.588 repolu yeni katalog (yeni bolum 4.5 "Cheat / Trainer / Aimbot / Injector" kategorisi: 9.906 repo; toplam ham liste buyudu).
- `multiclient_guard_data.json` - 157 sorguluk ham veri seti.
- `scripts/make_firstscan.py` (is11 uretici), `scripts/analyze_new.py` (is12 analizi: ilk-kez-kesilen repolar).

## 2-c) Oturum 3 - SINIRSIZ DONGU (is13-is18)

Kullanici talimati: "Sinirsiz sure calisabilirsin, zaman limitin yok; indir -> analiz et -> isle mantigi dongusunu kur, bitene kadar devam et." Dongu bu oturumda 4 fetch turu + analiz + katalog/guided yenileme + push olarak kesintisiz calisti (checkpoint'li: state.json kaldigi yerden devam eder).

| Is | Kapsam | Sorgu | Durum |
|---|---|---|---|
| is13 | oyun bazli evrenler: gta mod menu / gta5, fivem (cheat+anticheat), pubg, apex, fortnite, valorant, csgo/cs2, rust, tarkov, dayz, arma, r6, overwatch, battlefield, warzone, roblox exploit/executor/script, minecraft hack/cheat client, tf2, palworld | 26 | tamam |
| is14 | koruma markalari + ban evasion: themida, enigma, code virtualizer, integrity check, anti-re, injection detection, nprotect, xigncode3, denuvo, faceit, byfron, ricochet, mhyprot, esea, vanguard, ban evasion, hwid ban/bypass, unban | 19 | tamam |
| is15 | yildiz uzun kuyrugu: game cheat stars:0/1..10/11..100/101..1000, aimbot stars:0, mod menu, script hub, game injector, spoofer stars dilimleri, hwid/anticheat/anti-cheat stars:0, multi-client stars:0, esp stars:0 | 18 | tamam |
| is16 | ceyrek pencereleri: game cheat / aimbot / anti-cheat / anticheat / hwid / spoofer / multiboxing / multiclient 2020-2026 tarih bantlari | 20 | tamam |
| is17 | dil caprazlari (game cheat language:C++/C#/Python/Java/JS/Lua + mod menu C++) + external pattern (valorant/apex/pubg) + eft + topic:hwid + tazelik turlari | 16 | tamam |
| is18 | mega kuyruk: game hack stars dilimleri + 2020-2023 tarih bantlari + roblox exploit/script stars:0 + hack client stars:0 | 10 | tamam |

**Sonuc: 109 yeni sorgu -> 25.584 eslesme cekildi -> 18.186 repo ILK KEZ kesfedildi. Katalog 28.588 -> 46.774 benzersiz repo** (alan-ilgili kuratore: 19.346 -> 28.686; AI isaretli: 3.473 -> 4.313; sorgu: 157 -> 266). Dongu toplami: 3 oturum / 266 sorgu / 46.774 tekil repo; firstscan.md (17.246) dokunulmadan korundu; kalan hedef ~453k.

**Buyuk evrenler kesfedildi (500k yolunun anahtarlari):** roblox script=21.746 eslesme, roblox script stars:0=18.895, mod menu=13.650, script hub=14.795, game hack stars:0=12.924, spoofer stars:0=12.236, esp stars:0=305.509 (ISPANYOLCA gurultusu - kuratorda filtrelenir), code virtualizer=10.201, aimbot stars:0=9.515, vanguard=7.839, game cheat stars:0=5.138.

**Oturum 3 kesifleri (onemli):**
- `hyperlight-dev/hyperlight` (4.849, Rust): hafif VMM - mikro-VM izolasyonu; M4/M6 icin izolasyon teknigi.
- `ossec/ossec-hids` (5.077): host tabanli saldiri tespiti - rootkit tespiti M5/M6 ilgisidir.
- `beelzebub-labs/beelzebub` (2.289, Go): AI destekli deception/honeypot runtime - M8 icin yeni fikir.
- `Agent-Threat-Rule/agent-threat-rules` (449): AI ajan guvenligi acik tespit-kural standarti.
- `raphw/byte-buddy` (6.904, Java): runtime kod uretimi - JVM icindeki hile enjeksiyonunun temel mekanigi (tespit tarafinin anlamasi gerek).
- Trend: GTA 6 mod menu'leri (M0 Mod Menu), Krunker script'leri (MODIE), MCP guvenlik gateway'leri (mcpx) - hile ekosistemi 2026'da hala genisliyor.
- Gurultu dersi: "injection detection" (sqlmap/commix/tplmap - web guvenligi), "code virtualizer" (10.201) ve "vanguard" (7.839) gibi marka/isim sorgulari alan-disi kayit cekti; bunlar bolum 4 ham listede durur, kuratore bolumlerde DOMRE/NEG regex'i filtreler. Ileride boyle sorgulara ek anahtar kelime eslik ettirilir (orn. "injection detection game").

## 2-d) Oturum 4 - KENDI-KENDINI DONGUYE ALMA (is19-is23)

Kullanici talimati: "sonraki oturumdaki ve oturumlardaki isi bu oturumda yap, donguye al kendini" (gelecek oturumlarin isi onden alindi). Cekim oturumsuz API ile yapildi (10 istek/dk); GH_TOKEN ortam degiskeni sandbox yenilenince kayboldu (token hicbir dosyaya yazilmadigi icin yalnizca ortam degiskeninde yasiyordu) -> fetch/analiz/katalog TAM, push adimi token bekliyor.

| Is | Kapsam | Sorgu | Durum |
|---|---|---|---|
| is19 | roblox script evreni TAM dilimleme: stars (0/1..10/11..100/101..1000/1000+), dil (Lua/JS/Python/C#/C++/HTML), ceyrek 2020-2026, Lua+tazelik, executor stars/ceyrek, exploit stars/ceyrek, roblox hack/cheat/scripts/bypass | 34 | tamam |
| is20 | mod menu + script hub + game hack kalan dilimleri: stars dilimleri, 2018-2026 ceyrekler, dil caprazlari (C++/C#/Python/Java/JS/Lua/C), game hack stars:0 sort=updated | 32 | tamam |
| is21 | oyun bazli ikinci dalga: league of legends/lol, dbd, sea of thieves, hypixel, minecraft anticheat stars dilimleri + language:Java, roblox anticheat dilimleri, krunker, growtopia, among us, csgo/cs2/pubg/apex/fortnite/valorant/rust/tarkov tazelik pencereleri, gta 5 mod menu | 30 | tamam |
| is22 | code search API ile readme bazli keif | - | bekliyor (token gerektirir) |
| is23 | uzun kuyruk 2. dalga: marka bypass pencereleri (battleye/eac/vanguard/faceit/valorant), hwid spoofer dilimleri, aimbot stars kuyrugu, triggerbot/wallhack/esp stars:0, dll injector stars:0, manual mapper, kernel cheat/driver, DMA (dma cheat/pcileech), arduino aimbot, overlay'ler, memory hack, kernel anticheat, cheat table, offset dumper, undetected tazelik | 30 | tamam |

**Sonuc: 126 yeni sorgu -> 33.952 eslesme kaydi cekildi -> 15.163 repo ILK KEZ kesfedildi. Katalog 46.774 -> 61.937 benzersiz repo** (alan-ilgili kuratore: 28.686 -> 32.221; AI isaretli: 4.313 -> 4.856; sorgu: 266 -> 392). Dongu toplami: 4 oturum / 392 sorgu / 61.937 tekil repo; firstscan.md (17.246) dokunulmadan korundu; kalan hedef ~438k.

**Oturum 4 kesifleri - DMA donanim hile saldiri ailesi (M6 icin kritik yeni katman):**
- `ufrisk/pcileech` (8.029, C): DMA saldiri yazilimi - PCIe uzerinden **fiziksel bellek erisimi**; yazilim katmanindan goremeyen saldiri yuzeyi.
- `ufrisk/pcileech-fpga` (1.876, Verilog): FPGA ile DMA taklit karti; `ekknod/pcileech-wifi` (794): kablosuz kart emulasyonu; `Silverr12/DMA-CFW-Guide` (1.063): ozellestirilmis DMA firmware rehberi -> donanim parmak izi sahteciligi burada ogrenilir.
- `DarthTon/Blackbone` (5.530, C++): Windows memory hacking kutuphanesi; `btbd/smap` (835): DLL scatter manual mapper (injector tespit imzalarinin kaynagi).
- `carmaa/inception` (1.604): fiziksel bellek manipulasyonu; `EquiFox/KsDumper` (1.061): kernel alaniyla process dumper; `n1nj4sec/memoropy` (781): ctypes ile Win/Linux/macOS bellek arama/duzenleme; `DFHack/dfhack` (2.071): oyun-ici bellek modifikasyon klasigi.
- AI tarafi: Aimmy v2 + Nezur (YOLOv8 Roblox AI aimbot executor), roblox-ai-studio (LLM asset uretimi) - AI-agent hile ekosistemi buyuyor.
- Ders: DMA ailesi = "harici donanim hilesi" kategorisi; guard'in M6 katmanina donanim kokenli sinyaller (PCIe cihaz kimligi, DMA kaynakli kernel davranis izleri) eklenmeli.

**Evren buyuklukleri olculdu (500k yolu):** roblox script stars:0=18.896, roblox scripts=18.011, roblox script stars:0 pushed:>=2024=16.129, game hack stars:0=12.925, script hub stars:0=12.457, roblox script pushed:>=2026=10.695, mod menu stars:0=10.480, script hub pushed:>=2025=9.452, esp cheat=3.646, wallhack stars:0=2.204.

**Push durumu:** oturum 4'un 4 ciktisi (multiclient_guard.md, guided.md, multiclient_guard_data.json) lokal olarak hazir; token yeniden saglaninca `GH_TOKEN=<token> python3 scripts/push_github.py` tek adimda push eder. firstscan.md dondurulmustur, push edilmez.


## 2-e) Oturum 5 - DONGU DEVAM TURU (is22 + is24-is28)

Talimat ayni: "sonraki oturumdaki isi bu oturumda yap" - oturum 4'un planladigi is22 (code search) ve is24-28 AYNI OTURUMDA alindi ve islandi. Cekimler oturumsuz API ile (search 10 istek/dk; code search ayri 10 istek/dk). Kullanici bu oturumda yeni token gonderdi ancak API 401 Bad credentials dondurdu (token iptal/sure bitmis olmali) -> fetch etkilenmez, push yine bekliyor.

| Is | Kapsam | Sorgu | Durum |
|---|---|---|---|
| is22 | code search API README keifi (fetch_code.py): alan terimi README'sinde gecen repolar; anticheat/multiclient/cheat/hwid/bypass/kdmapper/dma/kernel/cheat engine/memory hack/spoofer/sandbox/anti-debug... filename:README.md; yeni repolar /repos detay API ile zenginlestirildi (temel kayit garantisi: detay cekilemese bile repo kaydi yazilir) | 60 | tamam |
| is24 | esp/overlay/external evreni dilimleme: esp cheat stars/ceyrek dilimleri, wallhack/triggerbot/radar kuyruklari, external/overlay/imgui/indirect-hook anahtarlari | 35 | tamam |
| is25 | roblox script + script hub kuyrugunun kalan ceyrek caprazlari (stars:0 x 2022-2026 bantlari, sort=updated varyantlari, dil caprazlari) | 23 | tamam |
| is26 | oyun bazli ucuncu dalga + topic tam taramalari (topic:fivem/roblox/minecraft/game-cheating/anticheat-bypass...) + yazar (users) repolari | 33 | tamam |
| is27 | yeni evren anahtarlari: hvh, loader, config, macro/recoil, streamproof, combo... | 27 | tamam |
| is28 | koruma markalari long-tail (hackshield/punkbuster/fairfight/equ8/moss/anybrain/ace/sentinel/battleye...) + dil/ceyrek kalintilari + USERS 2. dalga (ekknod, ufrisk, btbd, n1nj4sec, dsasmblr, R3nzTheCodeGOD, carmaa, DarthTon, dyang886...) | 41 | tamam |

**Sonuc: 219 yeni sorgu -> 39.382 eslesme kaydi cekildi -> 23.099 repo ILK KEZ kesfedildi. Katalog 61.937 -> 85.036 benzersiz repo** (alan-ilgili kuratasyon: 32.221 -> 38.132; AI isaretli: 4.856 -> 6.645; sorgu: 392 -> 611; multiclient_guard.md 91.438 satir). Dongu toplami: 5 oturum / 611 sorgu / 85.036 tekil repo; firstscan.md (17.246) dokunulmadan korundu; kalan hedef ~415k.

**Oturum 5 kesifleri (onemli):**
- `mrexodia/TitanHide` (2.987, C): kernel-hiding surucusu (anti-anti-rootkit) - hook detection gizleme; M5/M6 icin kritik kaynak.
- Hypervisor gizlenme ailesi: `DarthTon/HyperBone` (954, VT-x hook'lu minimal debugger), `changeofpace/VivienneVMM` (837, stealth debugging framework), `crvvdev/MasterHide` (564, SSDT/hypervisor hook rootkit) -> M4/M6'ya hypervisor kaynakli sinyaller eklenecek.
- `phra/PEzor` (2.152, C): shellcode/PE packer - packer tespiti dersi (M5 integrity).
- `scanmem/scanmem` (1.945, C): Linux memory scanner (PINCE'in kardesi); `GoldHEN/GoldHEN` (3.464): PS4 homebrew enabler - konsol tarafindaki hile yuzeyi.
- `miscusi-peek/cheatengine-mcp-bridge` (1.905, Lua): AI ajanlari MCP ile Cheat Engine'e baglar - **AI-agent hile ekosistemi somutlasken** (M7 referansi).
- `R3nzTheCodeGOD/R3nzSkin` (4.823): LoL skin changer (asset butenlik dersi M5).
- Yeni yildizsiz dalga (2026-12-09 push'lu): the-finals-helper, cs2-external-cheatt, robrun-cheat, tarkov/pubg/anno/skyrim cheat loader'lari - guncel saldiri yuzeyi canli ornekleri.
- DMA ailesi (oturum 4 kefi) is22 code search ile derinlesti: pcileech README dunyasi yeni DMA repolarini getirdi.
- Code search dersi: README'sinde "cheat/hack" gecen genel repolar (awesome listeler, mongodb vb.) ham listeye duser; kuratasyon bolumlerinde DOMRE/NEG regex filtresi temizler. Eslesme sayilari kod-eslesmesi sayisidir (12.5M gibi degerler repo sayisi DEGILDIR).

**Push durumu:** kullanicinin bu oturumda gonderdigi token API'den 401 BadCredentials dondurdu (revize edilmis olmali). 3 cikti (multiclient_guard.md, guided.md, multiclient_guard_data.json) lokal hazir; GECERLI token gelince `GH_TOKEN=<token> python3 scripts/push_github.py` push eder.

## 2-f) Oturum 6 - 10 DAKIKALIK PUSH DONGUSU + PLAN 1-36 TAMAMLAMA

Talimat: dongu devam ("indir -> analiz et -> isle") + "her 10 dakikada bir githubdaki projeyi guncelle pushla". Kullanici tokeni yeniden gonderdi; bu kez GECERLI (oturum 5'in 401'i geciciymis) -> oturum 4/5'in bekleyen push'lari cozuldu.

| Adim | Kapsam | Durum |
|---|---|---|
| push altyapisi | 53MB veri JSON'u Contents API (422) ve Blobs API (422) sinirlarini asti -> veri seti PARCALAMA cozumu: `data_shards/multiclient_guard_data_part01-03.json` (her ~25MB) + manifest (GitHub'da `multiclient_guard_data.json` adini alir). `push_all.py`: degismeyen dosyalari blob-sha karsilastirmasiyla atlar -> 10 dk'lik push dongusu verimli | tamam |
| is25/26/29/30/31/36 kalani | 13 buyuk sorgu (trainer stars:0 ceyrek/yil bantlari 23-29 bin eslesme, bypass stars:0 pushed:>=2025 21.148, roblox script stars:0 pushed:>=2026 9.165, mod menu/script hub/spoofer/cheat menu pushed:>=2026...) -> PLAN is1-36 TAMAMEN bitti (780 state kaydi) | tamam |
| katalog derlemesi | oturum 5 sonunda cekilmis ama DERLENMEMIS is29-36 dosyalari (153 sorgu) + oturum 6'nin 13 sorgusu islendi -> build_md | tamam |

**Sonuc: katalog 85.036 -> 187.532 benzersiz repo (+102.496)** (alan-ilgili kuratasyon: 38.132 -> 68.403; AI isaretli: 6.645 -> 10.625; sorgu: 611 -> 862; multiclient_guard.md 196.193 satir / 32,9MB). Dongu toplami: 6 oturum / 862 sorgu / 187.532 tekil repo; firstscan.md (17.246) dokunulmadan korundu; kalan hedef ~313k.

**is37-40 hacim turlari (oturum 6'un ikinci yarisi):** arka plan fetch (checkpoint'li) + her ~10 dakikada bir derle/parcala/push cadence'i ile calisti. hack evreni ceyrekleri (2025-2026): her dilim 31-71k eslesme; esp stars:0 yillik dilimler 9-127k; dil caprazlari (hack stars:0 language:Java = 40.233). 68+29 sorgu is37-40 icin islendi; oturum 6 toplaminda 251 sorgu dosyasi islendi ve 102.496 repo ilk kez kesfedildi.

**Oturum 6 evren olcumleri (500k yolu):** hack stars:0 = 875.125 eslesme, esp stars:0 = 305.509, trainer stars:0 = 266.245, trainer pushed:>=2025 = 199.087, hack pushed:>=2024 = 548.045, alt account README code-search = 1,9M, mod menu README = 1,55M. Bu dev evrenlerin ceyrek/yil/dil dilimleri is37-40'in yakitidir.

**Push durumu:** tum teslimatlar GitHub'ta (multiclient_guard.md 32,9MB, guided.md, manifest + 4 veri parcasi). Bundan sonraki her dongu turu sonunda `push_all.py` calisir (10 dk ritmi).

## 3) Yontem haritasi (hangi repodan ne ogreniyoruz)

### 3.1 Multiclient engelleme (savunma - bizim cekirdek alanimiz)
- Tek istem kilidi: named mutex / dosya kilidi / tek-instance kilit deseni (`singleton` kategorisi) + sunucu tarafinda oturum token'i (tek token = tek istemci).
- Coklu hesap / alt hesap tespiti: `alt account detection`, `smurf detection` sorgulari (92 eslesme).
- Sunucu-authoritative mimari: TShock (2926 yildiz, Terraria) - server-side characters + anticheat.
- Synchronized multi-client state: microsoft/agent-host-protocol (506) - oturum senkronizasyonu (AI agent oturumlari; ayni desen bizim guard'imize uyarlanir).
- Tespit sinyalleri: ayni HWID'den coklu oturum, ayni makineden coklu istemci process imzasi, socket/davranis desenleri.

### 3.2 Anticheat motorlari (tespit yontemleri)
- Grim (1823, Java): fully async, predictive movement simulation - 99.99% antikb; movement check'ler.
- intave (384): kurumsal performans odakli anticheat; Negativity (246), WatchNeko (25, 170+ check: Killaura/AimBot/Reach/Scaffold), Little-Anti-Cheat (302, Source games).
- donnaskiez/ac (690): **kernel mode anti cheat** (C++); UltimateAntiCheat (661): usermode sistem.
- AntiCheat-Testing-Framework (825): herhangi bir anticheat'i test etme cercevesi (savunma test yontemi!).
- VAC kaynak kodu (826): Valve'in imza-tabanli yakalama sistemi (disassembly'den cikarilmis).

### 3.3 Bypass / evasion (saldiri yuzeyi - savunmayi tasarlamak icin MUTLAKA ogrenilir)
- kdmapper (3256): iqvw64e.sys Intel surucusu suistimali ile **imzasiz surucuyu bellege manuel map** etme -> kernel yuklemesi atlatma.
- HEVD (3131) + BYOVD (1042): vurunabilir surucu suistimali (Bring Your Own Vulnerable Driver) arastirmasi.
- qemu-anti-detection (1746): QEMU'yi gizleyip mhyprot/EAC/nProtect/VMProtect/Themida tespitlerini atlatma.
- EACBypass-CR3ReadyDrv (261): undetected EAC bypass kurulum surucusu; 64KernelDriverCleaner (235): surucu temizleme.
- VAC-Bypass (661) + Loader (511): imza/ban atlatma.
- CheckPlease (932): PowerShell/Python/Go/Ruby/C sandbox evasion modulleri.
- Karar: guard tasariminda bu yuzeylerin her biri icin karsi-olkcu konuslandirilir (bkz. bolum 4 M6).

### 3.4 HWID / donanim parmak izi (kimliklendirme - multiclient tespitinin bel kemiği)
- Fingerprint tarafimiz: creepjs (2567, cihaz+browser parmak izi), clientjs (2228, saf JS device fingerprint), SilentSniffer (5827, de-anonymization cercevesi), fpscanner (806, bot detection fingerprint).
- Spoofer tarafimiz (saldirt): HWID spoofer ailesi (hwid spoofer sorgusu 1113 eslesme) - disk serial/MAC/SMBIOS/MachineGuid sahteciligi.
- Ders: guclu parmak izi = birden cok bagimsiz kaynak (disk+MAC+SMBIOS+OS yapi taslari+davranis); tek kaynak = tek spoofer ile devrilir.

### 3.5 VM / sandbox / emulator tespiti
- al-khaser (7207): VM/emulation/debugger/sandbox tespit teknikleri kataloğu (CUDA).
- VMAware (1547): state-of-the-art VM detection kutuphanesi; antivmdetection (784), VBoxCloak (427), VmwareHardenedLoader (2437, anti-anti-vm).
- safe-exam-browser-bypass (405): SEB icin VM + display tespiti atlatma (sinav guvenligi = multiclient benzeri senaryo).
- Ders: VM tespiti zayif sinyaller (CPUID, RDTSC timing, registry, MAC OUI) uzerinden; ancak anti-anti-VM repolari da izlenmeli cunku saldiran ayni sinyalleri sahteler.

### 3.6 Anti-debug / anti-tamper
- ScyllaHide (4415, anti-anti-debugger), HyperDbg (4251, native debugging), HyperHide (1683, hipervisor tabanli anti-anti-debug).
- IOSSecuritySuite (2758, iOS anti-tamper Swift), talsec/Free-RASP (523, mobile RASP).
- NoVmp (2242) + VMProtect-devirtualization (1560): VMProtect korumasini kirarken kullanilan yontemler -> korumamizi buna gore sertlestiririz.
- ZygiskFrida (1099): Frida gadget enjeksiyonuyla anti-tamper atlatma (Android).

### 3.7 Multiboxing (coklu istemci acma araclari - engellenecek yuzey)
- D2rLoader (154) + MythosLoader (148): Diablo 2 Resurrected tek PC'de birden cok istemci acma.
- WowOpenBox (84): WoW multiboxing; nicotine (52) + EVE-X-Preview (40): EVE Online multiboxing.
- SpellFire (40): WoW hacking cercevesi; gtautofarmer (25): Growtopia coklu instance.
- Ders: multibox acarisini engellemek icin mutex/isim boru kilidi + process imza + oturum token baglama kombinasyonu sart (bolum 4 M1).

### 3.8 AI/ML destekli tespit (yeni nesil)
- sunone_aimbot (1072): AI tabanli aimbot (C++/Python, YOLO) - **saldirt tarafi**: tespit icin once saldirinin nasil calistigini ogrenmek gerekir.
- waldo-vision/optical.flow.demo (526): optik akis + ML ile hile tespiti.
- OculusAI (1, cok yeni): Minecraft icin **sinir agi anticheat** (Paper & Folia) - tam da kullanici isteginin "AI ile yapilmis kaliteli proje" ornegi.
- WatchNeko (25): 170+ tespitli Minecraft anticheat (Killaura/AimBot/Reach/Scaffold).
- Charlatano (663): JVM hileleri - tespit tarafinin Java davranis izlerini anlamak icin.
- hookprobe (56, cok yeni): "Free AI that blocks hackers" - AI destekli otomatik savunma.

### 3.9 Cheat evreni (is12 dev arastirma - saldiri araclari katalogu)
- Cheat Engine (19.616) + PINCE (3.164, Linux karsiligi): memory scanner/editor + debugger. Ders: modding ve hilecilik ayni araci kullanir -> bellek erisim gorunumu (read/write izleme) guard'in M5-M6 katmanina eklenmeli.
- Osiris (3.938): CS2 external hile (bellek okuma + overlay GUI); Xenos (2.720): dll injector, manual map -> injector imzasi ve manual-map kaliplari M6 icin tespit pratiği.
- R3nzSkin (4.823): skin changer -> oyun-ici asset bütünlugu kontrolu (M5 integrity check dersi).
- Unity-game-hacking (3.500): IL2CPP/Mono yuzeyleri -> managed runtime'larda tarama korumasi.
- Game-Cheats-Manager (17.327) + dsasmblr/game-hacking (5.666): hile dagitim/egitim ekosistemi -> tehdit istihbarati kaynagi.
- AI-agent anticheat dali (mls-network-plugin, ANVIL, ai-cheat-engine, LLM-cheating-arena): tespit tarafinin yeni siniri - M7 modulu icin dogrudan referans.

## 4) Bizim projenin mimarisi - "en koruyucu multiclient guard" (yapilacak)

Her modul, katalogdaki kategorilerden beslenir:

| Modul | Gorev | Yontem kaynagi |
|---|---|---|
| M1 Istem kilidi | named mutex + dosya kilidi + process imza; multibox loader'larini engelleme | 3.1, 3.7 (D2R/WowOpenBox tersine muhendislik) |
| M2 Oturum tokeni + heartbeat | sunucu-authoritative tek-token-tek-istemci; heartbeat kaybi = coklu istemci sinyali | TShock, agent-host-protocol, heartbeat anticheat sorgulari |
| M3 Donanim+davranis parmak izi | disk serial+MAC+SMBIOS+MachineGuid+davranis; ayni parmak izinden coklu oturum = multiclient | creepjs, clientjs, SilentSniffer; spoofer kataloguna karsi cok-kaynak tasarim |
| M4 VM/sandbox/emulator tespiti | CPUID, RDTSC, MAC OUI, registry; qemu-anti-detection'in sahteledigi sinyalleri capraz dogrulama | al-khaser, VMAware, antivmdetection |
| M5 Anti-debug/anti-tamper | IsDebuggerPresent+PEB+hipervisor tespiti+integrity check; ScyllaHide/HyperHide karsi onlemleri | ScyllaHide, HyperDbg, IOSSecuritySuite, talsec |
| M6 Kernel guvenlik katmani | imzali surucu + surucu yukleme izleme; kdmapper/BYOVD suistimaline karsi | donnaskiez/ac, kdmapper, HEVD, BYOVD, 64KernelDriverCleaner |
| M7 ML anomali motoru | aimbot/killaura davranis anomalisi; istatistiksel hareket analizi; optik akis | Grim (movement sim), waldo-vision, OculusAI, WatchNeko |
| M8 Yanit politikasi | kademeli: uyari/kick/ban; sunucu dogrulamasi; HWID bazli ban (spoofer'a karsi davranis onugu) | hwid katalogu, ban evasion dersleri |

On derece: once M1+M2+M3 (sunucu tarafinda multiclient engelleme cekirdegi), sonra M4-M6 (istemci sertlestirme), en son M7-M8 (akillı katman).

## 5) 500k olcekleme plani (matematik ve yol)

**Gozlem:** oturum 1: 95 sorgu -> 17.246 repo; oturum 2: +62 -> 28.588; oturum 3: +109 -> 46.774; oturum 4: +126 -> 61.937; oturum 5: +219 -> 85.036; oturum 6: +251 -> 187.532. Kalan ~313k icin dev evrenlerin (hack stars:0 pushed:>=2020 = 737k, esp stars:0 2026 = 127k...) ceyrek x dil x yildiz caprazlari acilir (is41-44).

**API gercekleri:**
- Oturumlu: 30 istek/dk -> 43.200 istek/gun; sayfa basina 100 repo -> teorik ~4.3M kayit/gun tarama (dedupe sonrasi ~1-2M tekil).
- Sorgu basina ust sinir 1000 sonuc -> 500k tekil repo = ~500 tam-derinlik sorgu dilimi x 10 sayfa = ~50.000 istek = ~28 saat saf API = **~21 oturum (oturum basina 10 is x ~8 dk)**.

**Dilimleme anahtarlari (sorgu caprazlari):**
- `stars:` bantlari (0-10, 11-100, 101-1000, 1000+) x `pushed:` ceyrek pencereleri (3'er aylik) x `language:` (C++, C#, Java, Python, Rust, C, JS...) x `topic:` (anticheat, game-hacking, cheat-detection...).
- Yeni evren anahtar kelime bankasi: cheat, trainer, aimbot, esp, wallhack, injector, undetected, internal, external, kernel driver, mapper, spoof, ban evasion, radar, roblox, minecraft, cs2, valorant, fortnite, gta, rust, apex, eac, battleye, vanguard, faceit, byfron, vac, gameguard, xigncode3, nprotect, themida, vmprotect, enigma, denuvo...
- Ileri duzey: GitHub Code Search API (readme/kod icinde anticheat ibaresi gecen repo keifi) + users (yuksek katkili guvenlik gelistiricilerinin tum repolari).

**Sonraki oturum isleri (hazir tasarim):**
- is11-18: TAMAMLANDI (oturum 2: is11 firstscan + is12 62 sorgu / 11.342 yeni repo; oturum 3: is13-18 109 sorgu / 18.186 yeni repo)
- is19-21 + is23: TAMAMLANDI (oturum 4: 126 sorgu / 15.163 yeni repo)
- is22 + is24-28: TAMAMLANDI (oturum 5: 219 sorgu / 23.099 yeni repo; code search oturumsuz calisti)
- is29-31 + is34-36: TAMAMLANDI (oturum 6: 13 kalan sorgu + oturum 5'in derlenmemis dosyalari -> katalog 139.209)
- is37-40: TAMAMLANDI (oturum 6: hack/esp/trainer/cheat/injector/undetected/bypass/mod menu/script hub/roblox/game hack yil-ceyrek-dil dilimleri + dil caprazlari 2. dalga -> katalog 187.532)
- is41: md katalog parcalama hazirligi (md 33MB; 500k'da ~90MB olacak -> Contents API siniri asilmadan md_shards/ tasarimi) + aimbot/wallhack/triggerbot/esp yildiz-yil kalan dilimleri
- is42: yeni evren anahtarları 3. dalga (script executor, gameguard, anti recoil, macro/logitech, byfron, hvh, offset, sig scan...)
- is43: code search 2. dalga (yeni anahtar bankasi filename:README.md) + users 3. dalga
- is44+: dev evrenlerin ceyrek x dil caprazlari (hack/esp/trainer stars:0 language:X x yil bantlari) - dongu protokolu her turda: fetch -> analiz -> katalog/guided yenile -> push_all (10 dk ritmi)

**Devat komutu (dongu, her tur):**
```
cd /home/z/my-project/scripts
GH_TOKEN=<token> python3 fetch_repos.py 480 37 38 39 40   # yeni is numaralari
GH_TOKEN=<token> python3 build_md.py                      # katalogu tazele
GH_TOKEN=<token> python3 shard_data.py                     # veri parcalarini tazele
GH_TOKEN=<token> python3 push_all.py                       # 10 dk'lik push ritmi
```
Token hicbir zaman dosyalara yazilmaz; yalnizca ortam degiskeni.

## 6) Durum ve notlar

- Oturum 1 (10/10 is): 95 sorgu / 17.246 repo ile ilk tarama yapildi; katalog + veri seti + gorev kaydi uretildi ve push edildi.
- Oturum 2 (2/2 is): is11 firstscan.md snapshot aktarimi + is12 dev arastirma (Vn+Vn+1: 62 sorgu / 11.342 yeni repo); toplam 157 sorgu / 28.588 repo. Dordu dosya REPO_COLLECTION_AI'ye push edildi: multiclient_guard.md, firstscan.md, guided.md, multiclient_guard_data.json.
- Oturum 3 (sinirsiz dongu, is13-18): 109 sorgu / 18.186 yeni repo; toplam 266 sorgu / 46.774 repo. Ayni 4 dosya tekrar push edildi.
- Oturum 4 (kendi-kendini-donguye-alma, is19-23): 126 sorgu / 15.163 yeni repo; toplam 392 sorgu / 61.937 repo. Cekim oturumsuz API ile (token sandbox yenilenince kayboldu) -> PUSH BEKLIYOR.
- Oturum 5 (dongu devam turu, is22+is24-28): 219 sorgu / 23.099 yeni repo; toplam 611 sorgu / 85.036 repo (alan-ilgili 38.132; AI isaretli 6.645). Kullanicinin yeni gonderdigi token 401 dondurdu -> PUSH YINE BEKLIYOR: 3 dosya lokal hazir.
- Oturum 6 (10 dakikalik push dongusu, PLAN 1-40 tamamlama): token yeniden gecerli geldi -> tum bekleyen push'lar gonderildi; buyuk JSON (53-110MB) Contents+Blobs API sinirlarini asti -> veri seti data_shards/ parcalari + manifest olarak push edilir (push_all.py; degismeyen dosya blob-sha ile atlanir). Katalog 85.036 -> 187.532 repo (862 sorgu; alan-ilgili 68.403; AI isaretli 10.625). Dongu boyunca ~12 cadence push'u yapildi (~10 dk'da bir).
- Oturum 7 (yapi degisikligi + DEV dogusu): repo yeniden yaplandirildi — data_shards/ -> multiclient_guard/data_shards/; firstscan/guided/multiclient_guard.md klasore tasindi (tek commit ed2cef9); kokeki 149KB data.json kopyasi silinip yerine parca-indeksi (manifest) kondu. **multiclient_guard/DEV C++ projesi kuruldu** (3 mod; asagiya bkz. bolum 8). Toplu indirme+analiz hatti basladi: Batch-1 = 1.727 repo tarball'i (4,4GB; 2.000-lik kuyruğun tamamı, disk %67 — %80 kuralına sadık). ANALYSIS/knowledge_base.json + learnings.md uretildi. Test PE uretici + Unicorn emu dogrulandi (koruma engelledi/bypass etkisiz senaryolari).
- Oturum 8 (batch-2 dongusu + DEV beslemesi): sandbox yenilenince batch_download.py/analyze_batch.py kayboldu — **oturum-8 motoru olarak yeniden insa edildi** (ayni CLI: `--limit/--batch`; evren 187.533 benzersiz). Batch-2 = kuyruk 2.000 (P1 kalan vmdetect 920 + P2 antidebug 1.080) -> **1.799 tarball (3.775MB, 12,5dk, 4 is parcacigi) + 201 atlanan; disk %73 (%80 kuralina sadik)**. Analiz: **1.799 yeni tarama, birikimli 3.526, 64 teknik ailesi** (antidebug agirlikli yeni zirveler: debugger_process_names 528, parent_process_check 488, emulation_bypass 452, hw_bp 245, int3_int2d 230). DEV beslendi: anti_debug 15->**18 vektor** (+AD.NTQIP.DEBUGFLAGS, +AD.SCAN.INT2D_PAIRS, +AD.TIMING.QPC_DELTA, +AD.PROTECT.HIDE_THREAD oz-koruma), hwid MAC gercek GetAdaptersAddresses olcumune gecti; build dogrulandi (--mode 1 18 AD vektoru akar; --second exit 2). Analiz edilen batch-2 tarball'lari temizlendi (batch-1 altin 573 ornegi tutuldu) -> batch-3 icin disk acildi. Oturum-8 push'lari tek commit ile gonderildi (ANALYSIS 4 dosya + DEV 3 dosya + guided.md; push_tree.py; commit ae72ba6). **Batch-3 de ayni oturumda tamamlandi: 1.804 tarball (3.024MB, 11,8dk) + 196 atlanan (2.000 x P2_antidebug); analiz 1.804 yeni tarama, birikimli 5.330; yeni teknik ailesi cikmadi (antidebug zirveleri batch-2 entegrasyonunda zaten kapsaniyor).** Batch-3 push'u ANALYSIS 4 dosya ile gonderildi. Not: sandbox'ta Bash cagrilari arasi `export GH_TOKEN` KALICI DEGIL — token her komutta satir-ici verilmeli (oturum-8'de yanlis 401 teshhisinin nedeni buydu).
- Etik cerceve: koleksiyon **savunma amacli** arastirmadir; bypass repolari saldiri yuzeyini anlamak icin kataloglanir, kullanilmaz.
- Hicbir dosyada token/anahtar bulunmaz; sızıntı kontrolu yapildi (`github_pat` aramasi = 0 sonuc).

## 7) Dosya haritasi

| Dosya | Icerik |
|---|---|
| `multiclient_guard.md` | Ana katalog (187.532 repo; kuratasyon + ham liste + istatistik; 6 oturum birlesik) |
| `firstscan.md` | Ilk taramanin dondurulmus snapshot'u (17.246 repo; is11; guncellenmez) |
| `multiclient_guard_data.json` | Ham veri seti (862 sorgu; lokal tam kopya 110MB; GitHub'da kucuk MANIFEST olarak durur) |
| `data_shards/multiclient_guard_data_part01-04.json` | Veri seti parcalari (her ~25MB; GitHub dosya boyut siniri nedeniyle parcali push) |
| `guided.md` | Bu dosya: gorev, yontem haritasi, mimari, olcekleme plani |
| `scripts/fetch_repos.py` | Fetch pipeline (job 1-28 plani, checkpoint; 5xx yeniden-denetim oturum 4'te eklendi) |
| `scripts/build_md.py` | Katalog uretici (11 kategori; cheat kategorisi oturum 2'de eklendi) |
| `scripts/make_firstscan.py` | firstscan.md snapshot uretici (is11; bir kez calistirilir) |
| `scripts/analyze_new.py` | Oturum 2 ilk-kez-kesilen analizi (is12) |
| `scripts/analyze_v3.py` | Oturum 3 ilk-kez-kesilen analizi (is13-18; meta.job tabanli) |
| `scripts/analyze_v4.py` | Oturum 4 ilk-kez-kesilen analizi (is19-23; meta.job tabanli) |
| `scripts/analyze_v5.py` | Oturum 5 ilk-kez-kesilen analizi (is22+is24-28; meta.job tabanli) |
| `scripts/fetch_code.py` | is22 code search pipeline (README bazli keif; oturumsuz 10 istek/dk) |
| `scripts/fetch_users.py` | Yazar (users) repolari cekici (is26/is28 parcalari) |
| `scripts/update_guided.py` / `update_guided3.py` / `update_guided4.py` | guided.md kontrollu guncelleyicileri |
| `scripts/push_all.py` | 10 dk'lik push dongusu (md+guided+manifest+parcalar; degismeyen dosya blob-sha ile atlanir) |
| `scripts/shard_data.py` | Veri setini ~25MB parcalara bolen betik |
| `scripts/analyze_v6.py` / `analyze_v6_final.py` | Oturum 6 ilk-kez-kesilen analizi (final: jobs 29-40) |
| `scripts/restructure_repo.py` | Oturum 7: klasor yeniden-yapilandirma commit'i (data_shards -> multiclient_guard) |
| `scripts/batch_download.py` | Oturum 7: toptan repo tarball indirici (oncelik katmanlari P0-P7; disk %80 bekcisi; kalici state) |
| `scripts/analyze_batch.py` | Oturum 7: tarball tarayici (~60 teknik imzasi -> knowledge_base.json + learnings.md) |
| `scripts/push_tree.py` | Oturum 7: Git Data API ile tek-commit cok-dosya push edici (blobs+tree+commit+ref) |
| `multiclient_guard/DEV/**` | 3 modlu C++ projesi (bkz. bolum 8) |
| `multiclient_guard/ANALYSIS/**` | Toplu analiz ciktilari (knowledge_base.json, learnings.md, batch istatistikleri) |
| `scripts/data/raw/*.json` | Sorgu-basina ham sonuclar (862 dosya) |
| `scripts/data/state.json` | Checkpoint (865 sorgu kaydi) |

## 8) multiclient_guard/DEV — 3 modlu C++ projemiz (Oturum 7)

**Konum:** `multiclient_guard/DEV` (repo icinde; lokal ayna `download/multiclient_guard/DEV`). Kaynak konsept: i4MConsoleLoader (PE manual map) + MVP_GOD_SSS_TIER_SIMULATOR_UI'nin UI'suz hali.

**MODLAR:**
1. *Kendi multiclient engelleyicimiz* — oyun gibi davranir; 36 vektorlu VMware algilayici + 18 vektorlu anti-debug (batch-2 beslemesi) + HWID(SHA-256; gercek MAC) + 7 mekanizmali engelleyici; TUM metrikler konsol + mcg_debug.log'da listelenir; `--second` ile engelleme davranisi (exit 2).
2. *Calisan process incelemesi* — hedefte koruma DLL'leri, mutex importlari/adaylari, VM byte izleri, debugger -> "koruma VAR MI?" karari.
3. *Korumali exe/dll cozumu* — dosyayi ACMADAN bellek haritasi (i4M esdegeri) + IAT slot adresleri + TLS callback raporu + opcode imza taramasi (cpuid/rdtsc/SIDT/VMXh/0x5658) + somut adresli BYPASS PLANI + `--emu` Unicorn koşusu (stack+TEB/PEB+semantik API stub'lari): normal modda koruma ExitProcess(2) ile engeller; `--bypass` modunda CreateMutexW stub'i yeni handle doner -> koruma etkisiz (ExitProcess(0)) — dogrulanmis demo.

**Ogrenme hatti (kullanici dongu talimati):** ~2.000'er repo in (depolama %80'ine kadar) -> TEK TEK analiz -> knowledge_base -> DEV'i besle -> sonraki ~2.000... ta ki 187.530 benzersiz reponun tamami projeye aktarilana kadar. Batch-1 tamamlandi (1.727 tarball/4,4GB; kalan 273 = >25MB veya bos repo). **Batch-2 tamamlandi (1.799 tarball/3.775MB + 201 atlanan; birikimli tarama 3.526; DEV anti_debug 18 vektor).** Sonraki batch: `python3 scripts/batch_download.py --limit 2000 --batch 3` + `python3 scripts/analyze_batch.py --batch 3` (analiz edilen tarball'lar temizlenerek alan acilir; batch-1 altin 573 ornek tutulur; state dosyalari kaldigimiz yerden devam eder).

## Oturum-9 (Part 12-13 + algoritma madenciligi + derin anticheat)

Kullanici elestirisi: "tum modlari kontrol ettim hala daha eksik var algoritma ve yontemler acisindan" -> **algoritma madenciligi** kuruldu (mine_algorithms.py): en zengin 30 repo yeniden indirildi, 23 algoritma ailesi / 171 gercek kod dosyasi cikarildi (ANALYSIS/algorithm_library.md + algorithm_snippets.md). Kaynak repolar: al-khaser (55 teknik), MNS-System (54), keyauth (51), CloudCrucible (50), khaleesi, EternitySpoofer...

**DEV C++ beslemesi (oturum-9):**
- `anticheat_deep.cpp` YENI MODUL — 19 vektor: LFH FrontEndHeap, ProcessHeap ForceFlags, KUSER_SHARED_DATA KdDebuggerEnabled (0x7FFE0000+0x2D4), EFLAGS.TF+VEH TrapFlag, NtYieldExecution dongusu, IsProcessInJob, SeDebugPrivilege, SetHandleInformation(PROTECT_FROM_CLOSE), WudfIsAnyDebuggerPresent, GetProcessWriteWatch, NtQueryObject(AllTypes) DebugObject, ModuleBounds API kanca kontrolu, PAGE_GUARD bellek kesme, AntiDump (MZ baslik + SizeOfImage), NtSystemDebugControl, UEF, Wine (wine_get_version), VirtualPC CPUID 0x40000005, HyperV enlightenments (0x40000003).
- `env_check.cpp` — EN.SVC.ANTICHEAT_DRIVERS: kernel anticheat surucu servis taramasi (EasyAntiCheat/BattlEye/Vanguard/FACEIT/XIGNCODE/mhyprot/ACE) — P5_anticheat katmani beslemesi.
- `pe_file.cpp` — anti_disasm taramalari: opaque-jz/jnz (74 02 75 02), jmp-self (EB FE), jmp-short-chain (EB 02).
- Imza tablosu (analyze_batch.py) 64 -> **79 aile** (15 yeni: lfh, page_guard, module_bounds, ntquery_object, nt_yield, process_job, se_debug, handle_protection, trap_flag, wudf, write_watch, anti_dump, anti_disasm, wine, virtualpc).

**Part-12 (P5_anticheat):** 1.760 tarball (3.285MB, 16,4dk) + 240 atlanan; analiz yeni=1.760, birikimli **17.490**; yeni aileler gercek repolarda bulundu: page_guard=71, se_debug=47, process_job=33, nt_yield=19, lfh=15, trap_flag=15, anti_dump=14, handle_protection=11, write_watch=11, wine=8 repo.

**Part-13 (P5_anticheat):** 1.773 tarball (2.649MB, 12,6dk) + 227 atlanan; analiz suruyor.

**Canli testler (oturum-9):** 5/5 gecti — Mod1 exit0 (B5 DERIN ANTICHEAT 0/19 temiz gorunur) / exit2 (7 mekanizma), Mod2 skor43, Mod3 emu koruma calisti (ExitProcess 2), Mod3 bypass etkisiz (ExitProcess 0). 6 SS push edildi (commit c2a208f); mcg_debug.log 1.513 satir. Analiz edilen tarball'lar temizlendi (3,29GB ferah). Push daemon ~10 dk'da bir otomatik commit atiyor (94de6cae, 47226e5, 8277c48, 89ea844...).
