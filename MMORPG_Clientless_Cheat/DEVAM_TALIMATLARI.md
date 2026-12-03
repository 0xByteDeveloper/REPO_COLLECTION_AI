# Devam Talimatları — Loop Mühendisliği v15

## Durum (2026-12-02 18:20 UTC — Oturum 15 sonu)

| Metrik | Oturum 6 sonu | Oturum 7 sonu |
|--------|---------------|----------------|
| Katalog | 26.892 | **32.480** (+5.588!) |
| Sahne (oyun) | 148 | **220** (72 yeni) |
| Oyun DB kaydı | 146 | **312** |
| Elle-analiz notu | 350 | **459** |
| Dosya-düzeyi analiz | 73 depo | **89 depo** |
| Topic crawl | yok | **+18.035** (61+107 topic, 2 dalga) |
| Fork ağı | yok | **+4.407** |

## Oturum 9: EVREN GENİŞLEMESİ (kullanıcı: "daha çok mmorpg ve cheati clientlessi var")
1. **+59 MMORPG sahnesi** (DB 312→371): keşfedilmemiş KMMO + batı emu devleri (Wildstar/CoH/EQ/DAoC/Dofus/Toontown/MXO) + mobil (L2M/Odin/BDM/ROM/L2W) + CN (Zhengtu/Asktao/JX3)
2. **Sahne crawl** (472 sorgu) → +2.542 | **Clientless crawl İLK KEZ generic** (39 sorgu) → +1.988
3. **Filelevel-3** (+120 depo): PUBGM bypass seti, Aptitude AI-aimbot sızıntısı, BasilClient, GrowProxy
4. **Dev keşifler**: March7thAssistant (13k⭐), veloren, mxo-hd (MXO emu!), OsrsBot, OpenSpeedy (21k⭐), Akebi-GC, nocom exploit
5. KATALOG **40.216** | 280 sahne | hile/bot temalı özgün **10.056**

## Oturum 15: TERİM-EVRENİ (kullanıcı düzeltmesi)
1. **KULLANICI TESPİTİ**: oyun adı geçmeyen cheat/hack/bot repo'ları (milyonlarca) oyun-çaplı taramayla kaçırılıyordu → KOMBİ-4: oyun çapası YOK
2. **Kombi-4 mimarisi**: 30 topic + 45 terim × 2 yıldız bandı (indie/popular) = 216 sorgu; 10-sayfa sayfalama (1000/sorgu) + yıl dilimleme; 65 sorgu → **+26.454 kayıt (tek oturum rekoru!)**; **~150 sorgu kombi4_state.json'da bekliyor** — `python3 scripts/kombi4_crawler.py --max-minutes 40`
3. **Büyük topic'ler**: roblox +3.114, exploit +2.801, macro +1.997, game-hacking +537
4. **FL9 → 1.346 depo**: sunone-aimbot-2 (AI aimbot 348 dosya), D3D12 wallhack (driver-seviye), Wii U injector, Palworld UE4SS trainer
5. **Kanon notları**: Osiris, SunOner AI aimbot, NatroMacro (2.5k⭐), PCILeech DMA firmware, anomalia (MMO trafik analizi)
6. **Gürültü filtresi doğrulandı**: pentest/ESP8266 popülerleri otomatik ayıklanıyor

## Oturum 14: GLOBAL EVREN (tüm ülkeler)
1. **Sahne dalga 4 (GLOBAL)**: +67 oyun → 536: CN (传奇/诛仙/天刀/DNF), KR (Night Crows/MIR4/L2R/SoloLeveling), RU (Allods 150 repo!), VN (Võ Lâm/Ngọc Rồng), SEA (PointBlank/RF PH), LATAM (Tibia BR), P2E (Axie/Gala/Sunflower), browser (Travian/OGame/FoE), mobil (FGO/SW/Arknights/AzurLane/HoYo ailesi), TR (Zula/KO World)
2. **Sandbox reset dayanıklılığı**: ham veri parçalı yedekten geri birleştirildi — kalıcı hafıza protokolü ÇALIŞTI
3. **Kombi-3 GLOBAL**: +959 (1.857/2.680; ~820 sorgu bekliyor); yeni oyunlar-önce önceliği eklendi
4. **FL8 → 1.180 depo**: SLA-Cheeto (Solo Leveling:ARISE!), libmem (game-hacking kütüphanesi), AC internal 262 dosya
5. **Sahne patlamaları**: Wurm +234!, Warspear +139, Uma Musume +44, Princess Connect +39, Azur Lane +34 (ALAS ailesi), Arknights CN (Airtest/frida/bypass), JX3
6. **Nadir keşifler**: DMA FPGA oyun-hackleme (donanım hilesi!), FFXIPort teleport, MIR4-PacketEncryption, Ronin ShulkerDupe (P2E dupe), Etervale (PT yeniden-yazımı)

## Oturum 13: EVREN DOLDURMA
1. **Sahne dalga 3**: +55 oyun → 469: Meridian 59 (ilk grafik MMORPG), Helbreath, PSO, CN klasikleri (JX3/梦幻西游/征途), mobil KMMO (L2M/Odin/MU Origin), RSPS/RuneLite, Pokemon GO, Haxball, Kahoot/Blooket okul sahnesi, AÇIK KAYNAK MMO'lar (Ryzom Core!), TR nostaljik (Ferentus!)
2. **Kombi-3 devam**: +2.065 (1.119/2.070 sorgu; ~950 bekliyor — `python3 scripts/kombi3_crawler.py --max-minutes 40`)
3. **FL7 → 1.013 depo TOPLAM (1.000 bariyeri!)**: amigo-baboso (CE bypass, 214 dosya), BDO runtime RE, Growtopia exodia, CT2Trainer
4. **Sahne patlamaları**: FFXI Windower (+148/sorgu — dupefind!), D2 solo-lobby + ruin-farm, Fortnite offset ekosistemi (FortUpdater/NeoPackets packet-replay!), Pokemon GO 134, Ryzom 123 repo
5. **Clientless keşifleri**: metin2-tr-clientless (TR!), wow-farmbot 3.3.5a HEADLESS, LineageW AnkuLua
6. Ham veri yedeği artık PARÇALI (64MB > 50MB GitHub limiti)

## Oturum 12: KOMBİ-3 TERİM MATRİSİ TURU 2
1. **EMPİRK BULGU #2**: Farklı OYUN adları OR ile birleşince GitHub search 0 döndürüyor! (aynı oyunun terimleri OK) → tek-oyun sorguları + çok kelimeli oyunlar TIRNAKLI ("knight online")
2. **KOMBI-3 v2**: 20 terim (undetected/koxp/hile/dupe/injector/bypass/trainer/offset/exploit/wallhack/esp/cheatengine/memory hack/packet/clientless/aimbot/fishbot/farmbot/macro/script) × 414 oyun = 2.070 sorgu; 593 tamamlandı (+3.857), **1.477 sorgu kombi3_state.json'da bekliyor — direkt `python3 scripts/kombi3_crawler.py --max-minutes 40` ile devam**
3. **FL6** (199 depo): Xbox JTAG/RGH Aurora trainer paketi, PS4 HEN PPSA (697 dosya), PCSX2, MLBB themaphack, kakhook (Linux hile!), Gunbound CheatMatrix
4. **Sahne patlamaları**: Roblox exploit (Parvus hub, offset guides, internal atlas), FiveM (redENGINE executor+spoofer, HUNK-AC), Wizard101 Deimos
5. **SPAM UYARISI**: FIVEM-Cheat-Lua-Executor-dupe şablonu ~20 kopya hesap — muhtemel malware ağı, katalogda İŞARETLİ (kullanıcıya bilgi!)
6. Konsol hattı açıldı: Xbox JTAG/RGH + PS4 HEN + PCSX2

## Oturum 11: KOMBİ BATCH 2 + SAHNE DALGA 2
1. **UA DERSİ**: GitHub API requests'in default UA'sını 403'lüyor → browser UA + X-GitHub-Api-Version başlıkları ŞART (kombi2_crawler + cheat_filelevel yamalı)
2. **Sahne dalga 2**: +43 (Legend of Mir, CPPS, Habbo, MIR4, EFT/Rust/DayZ, HoYo, Minecraft...) → 414 oyun
3. **Kombi-2**: 370 oyun kuyruğu — packed 3-oyun/sorgu + deep clientless/packet; +785 görüldü, **kombı2_state.json'da kaldığı yerden devam eder** (pack'lerin 3/4'ü bekliyor!)
4. **FL5**: qemu-patched (anti-tespit QEMU), GunZ kaynak sızıntısı, metin2-playerbots (4.367 dosya), PS4 offset listesi
5. **Yeni sahne devleri**: Genshin 984, Habbo 424, Minecraft 373 repo; MC paket ekosistemi (MC-Replay/rex/Packet-ID-Reference)
6. Donanım hile trendi: RPi kamera triggerbot, 2-PC colorbot, QEMU — tespit-dışı mimari

## Oturum 10: OR/AND KOMBİNASYON MOTORU (kullanıcı: "yıldız değil bağımsız keşfedilmemişler de var")
1. **Sözdizimi**: OR kolları birleşir (empirik test), stars:<80 + fork:false + best-match (sort kullanma!)
2. **Kombi crawler**: 114 sorgu oyun×hile-term matrisi → +5.790; medyan 1 yıldız, 4.263 repo 0-10 yıldız
3. **FL4**: 149 depo → CS-GO-HackClient (1.161 dosya), AndUEChams, kiocode-base, C4USMultiHack (Metin2 self-leak), Pro-CS2_DMA
4. **Clientless**: WMulti (WoW), fisk_ware, GranadoEspada emulator, wiz_packets, captain (FFXI), Unscrambler (FFXIV)
5. **Sandbox reset hasarı**: github_raw silindi → analyze.py'ye KAYIT-UNION yaması (38.047 depo geri yüklendi); ham veri artık her kapanışta reverseall'a yedekleniyor
6. Notlar: 594 → 645

## Oturum 8: FORK'LAR AYIKLANDI, TAM HİLELER ÖNE ÇIKTI (kullanıcı: "forklar değil tam hileler lazım")
1. **Fork ayrımı**: katalogda is_fork + fork_parent alanı, power'da -8 fork cezası → 4.373 kopya işaretlendi, 28.107+ ÖZGÜN
2. **HİLE CRAWL** (186 sorgu): oyun-özgü hile/bot/koxp + cheat-mühendisliği (injector/offset/DMA/kernel) + TR sahnesi → +10.472
3. **Hile kanıtı** (80 depo dosya-düzeyi): GuidedHacking-Injector, UE5CEDumper, R3nzSkin, WatchNeko, MecchaChameleon
4. **Dev keşifler**: VAC kaynak sızıntısı, Valthrun, DEADCELL, AXION, Fortnite-External, Apex SDK, lunar (YOLO aimbot), Bengü (TR), 0xVe1L/the-lab (TR WoW)
5. HİLE temalı ÖZGÜN repo: **5.281** | TR sahne: **419**

## Ek Süre Kapanışı (01:16)
- Topic-2: UPDATED sıralaması + oyun-specific topic'ler (trinitycore, grasscutter, rps, ffxi-server...) +2.978
- Oturum toplamı: +22.442 ham kayıt; 459 not; els-packet-sniffer, HNice, Timeline AS2+AS3, SWG:ANH bağımsız implementasyonu

## Oturum 7'de Yapılanlar (kullanıcı itirazı: "milyonlarca repo var, derinlemesine ara!")
1. **TOPIC CRAWL** (yeni yöntem): GitHub topic aramaları (server-emulator, mmorpg-bot, aimbot, wallhack, memory-hacking...) 61 topic × 1000 repo → +15.057
2. **FORK AĞLARI**: EFSANE/GÜÇLÜ depoların fork'ları → +4.407 (silinmiş cheat src'lerin hayatta kalan kopyaları)
3. **Oyun DB 146→312**: +166 oyun (CN: 传奇/天龙八部/诛仙/魔域/征途; KR: Elsword/Closers/PangYa; klasikler: SWG/CoH/MXO/Wildstar/DAoC/RuneScape/Habbo/Club Penguin; mobil: Genshin/HSR/ZZZ/Pokemon GO)
4. **Web tur-12** (67 sorgu): Gitee API anonim kapalı → web keşfi, 192 GitHub deposu çekildi
5. **69 yeni sahne açıldı**: Genshin 975, Albion 722, RuneScape 630, Mabinogi 519, Habbo 424, LOM 373, SWG 252, WAR 237, DAoC 235, Roblox 227, Elsword 200, Minecraft 214, Wildstar 149...

## Öne Çıkan Yeni Keşifler
- **sakura-rs** — Genshin sunucusu RUST ile (Grasscutter'ın kardeşi)
- **AvalonEmu** — Albion'ın Photon protokolü + **DiffieHellmanCrypto.cs** + opcode-stubs.json
- **Suprcode/Crystal + Zircon** — LOM2/LOM3 RESMİ açık kaynak (Crypto.cs/Packet.cs)
- **swgemu/Core3** — 36.198 dosya! SWG'nin 20 yıllık çekirdeği
- **mabipacade** — Mabinogi SessionRecorder (paket kayıt) + Crypto
- **2003scape/rsc-server** — RuneScape Classic (2001-2003!) emülatörü
- **KiwiNet** — Path of Exile 0.x sunucusu; **ProjectWAR** — Warhammer emülatörü
- **KalOnline-Clientless-Bot** — Kal'da clientless örnek; **oryxbot** — Albion off-box navigasyon
- **Luna (AS2) vs Houdini (AS3)** — Club Penguin protokol evrimi
- **FreeSO** — The Sims Online'ın tam istemci yeniden yazımı

## Bitmeyenler (backlog — yeni mesajda "devam")
1. Topic crawl 2. dalga: 61 topic'in STARS-değil-UPDATED sıralaması + yeni topic'ler (russia-mmo, anime-game...)
2. Elle-notlar 421→500 (Genshin 975 / Mabinogi 519 / Habbo 424 sahneri hâlâ notsuz zengin)
3. Dosya-düzeyi 89→120 depo (Core3 36k dosya içindeki opcode dizileri, FreeSO, rsmod)
4. Gitee: token'lı erişim denenmeli (kullanıcıdan token istenebilir)
5. 312 oyunluk DB'de henüz aranılmamış yeni oyunlar için repo taraması (crawler havuzu yeniden kurulmalı)
6. Codeberg/GitLab taraması (alternatif platformlar)
7. CPHoldem/diğer topic'lerde "stars<10 ama protokol-zengini" gizli taşlar (filelevel ile)

## Dosyalar (download/ + GitHub 0xByteDeveloper/ReverseALL)
- MMORPG_Clientless_Cheat_Source_Catalog.md (32.134 repo, 217 sahne)
- MMORPG_Clientless_Cheat_Source_Catalog.xlsx (421 Analiz Notu)
- MMORPG_Clientless_Cheat_Arastirma_Raporu.docx (9/9, 16 sayfa)
- aktivite_zaman_serisi.png
