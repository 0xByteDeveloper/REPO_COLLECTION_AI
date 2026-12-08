# MMORPG Clientless & Cheat — GitHub Arama Kılavuzu (KLAVUZ)

> **Amaç:** GitHub'da MMORPG hile/bot/istismar ekosistemini tüm dillerde ve tüm kategorilerde sistematik olarak taramak; `CODE AND/OR` kombinasyonlarıyla 1.000.000 repo hedefine ulaşmak.
> **Kapsam:** "Fulle evrende daha çok oyun var, ve clientless + cheat + farmbot + hack var" — tüm MMORPG'ler, tüm diller, tüm istismar aileleri.
> **Durum (oturum-22):** katalog 157.609+ repo — 15 dil, 16 kategori, hedefin %15.8'i.

---

## 1. Diller (Dil Bazlı Arama Terimleri)

Her dilin kendi MMORPG hile jargonu vardır. Aşağıdaki tablo crawler'larımızın (kombi6/kombi7) kullandığı tam terimleri listeler.

### 🇰🇷 Korece (KR)
| Terim | Anlam | Not |
|-------|-------|-----|
| `매크로` | makro | evrensel bot terimi |
| `지멕` | 지-맥 (ZiaMac?) | MapleStory bot jargonu |
| `핵` | hack | tek karakter, en yaygın |
| `자동사냥` | otomatik av (auto hunt) | farmbot karşılığı |
| `게임핵` | oyun hilesi | |
| `사냥봇` | av botu | |
| `버그 악용` | bug istismarı | |
| `아이템 복사` | eşya kopyalama (dupe) | |
| `골드 복사` | altın kopyalama (gold dupe) | |
| `복사 버그` | kopyalama bug'ı | |
| `게임 버그` | oyun bug'ı | |
| Oyun adları | `리니지`(Lineage), `메이플스토리`(MapleStory), `검은사막`(Black Desert), `로스트아크`(Lost Ark), `서든어택`(Sudden Attack), `아이온`(Aion), `블레이드앤소울`(BnS), `마영전`(BnS KR), `사이퍼즈`(Closers), `엘소드`(Elsword), `그랜드체이스`(Grand Chase), `리니지2M`, `천애명월도`(Moonlight Sculptor KR) | oyun+hile AND ikilileri: `리니지 매크로`, `검은사막 매크로`, `메이플 매크로`, `서든어택 핵` |

### 🇨🇳 Çince (CN)
| Terim | Anlam |
|-------|-------|
| `外挂` | hile (cheat) — en yaygın |
| `挂机` | AFK/bot (idle bot) |
| `脱机` | clientless (istemcisiz) |
| `脱机挂` | clientless hile |
| `辅助` | asistan (assist/cheat tool) |
| `私服` | özel sunucu (private server) |
| `打金` | altın farming (gold farming) |
| `刷金` | altın farmer'ı |
| `搬砖` | grinding/farm işçiliği |
| `封包` | paket (packet) |
| `封包分析` | paket analizi |
| `透视` | wallhack (X-ray) |
| `自瞄` | aimbot |
| `秒杀` | tek-vuruş öldürme |
| `无敌` | ölümsüzlük (god mode) |
| `多开` | çoklu-istemci (multi-boxing) |
| `破解` | crack |
| `修改器` | editör (memory editor) |
| `游戏脚本` | oyun scripti |
| `加速` | hız hilesi (speedhack) |
| `外挂开发` | hile geliştirme |
| `无限刷` | sonsuz farm |
| `刷钱` | para farm |
| `无限金币` | sonsuz altın |
| `复制 bug` | dupe bug |
| `漏洞利用` | exploit |
| `游戏漏洞` | oyun açığı |
| `远程代码执行` | RCE (uzaktan kod yürütme) |
| `远程执行` | uzaktan yürütme |
| Oyun adları | `梦幻西游`(Fantasy Journey), `大话西游`, `问道`, `诛仙`, `完美世界`(PW), `剑网3`(JX3), `天龙八部`, `征途`, `热血传奇`(Legend of Mir), `传奇`, `传世`, `天涯明月刀`, `逆水寒`, `魔域`, `地下城与勇士`(DNF CN), `龙之谷`, `冒险岛`(Maple CN), `QQ飞车`, `神武`, `剑灵`, `石器时代`, `仙境传说`(RO CN), `九阴真经`, `笑傲江湖`, `天下3`, `天谕`, `蜀门`, `武林外传`, `御龙在天`, `斗战神` |

### 🇯🇵 Japonca (JP)
| Terim | Anlam |
|-------|-------|
| `チート` | hile (cheat) |
| `チートツール` | hile aracı |
| `オートハンティング` | otomatik av |
| `自動狩り` | otomatik avlanma |
| `無限` | sonsuz (infinite) |
| `バグ 利用` | bug istismarı |
| `アイテム 複製` | eşya kopyalama (dupe) |
| `増殖 バグ` | çoğaltma bug'ı |
| `無限 金` | sonsuz para |
| `ゲーム バグ` | oyun bug'ı |
| `ログレス` | Logres less |
| `信長の野望online` | Nobunaga's Ambition Online |
| `大航海時代` | Uncharted Waters |
| `ラグナロク` | Ragnarok Online |
| `メイプルストーリー` | MapleStory JP |
| `マビノギ` | Mabinogi |
| `アラド戦記` | Arad (DNF JP) |
| `ファンタシースター` | Phantasy Star |
| `ドラゴンクエストX` | DQX |
| İkililer | `FF チート`, `メイプル チート`, `ラグナロク チート`, `アラド チート`, `マビノギ チート` |

### 🇷🇺 Rusça (RU)
| Terim | Anlam |
|-------|-------|
| `чит` | hile (cheat) |
| `читы` | hileler (çoğul) |
| `бот` | bot |
| `боты` | botlar |
| `чит для` | ...için hile (genitive: "hile şu oyun için") |
| `чит на` | ...üzerine hile |
| `бот для` / `бот на` | bot için/üzerine |
| `читы для` / `боты для` | hileler/botlar için |
| `качать чит` | hile indir |
| `накрутка` | boost/dolandırma (boosting) |
| `дюп` | dupe |
| `дюп предметов` | eşya dupe |
| `багоюз` | bug istismarı |
| `чит эксплойт` | cheat exploit |
| `баг игра` | oyun bug'ı |
| `бесконечное золото` | sonsuz altın |
| `удаленное выполнение` | uzaktan yürütme (RCE) |
| Oyun adları | `аллоды`(Allods), `идеальный мир`(Perfect World RU), `lineage ru`, `rfонлайн`, `драконы`, `королевство`, `спарта`, `демоны`, `джаггернаут`, `арейна` |

### 🇻🇳 Vietnamca (VI)
| Terim | Anlam |
|-------|-------|
| `tool auto` | otomatik araç (bot) |
| `tool hack` | hile aracı |
| `hack game` | oyun hilesi |
| `hack đồ` | eşya hack |
| `auto farm` | otomatik farm |
| Oyun adları | `võ lâm`(Võ Lâm Truyền Kỳ), `ngọc rồng`(Ngoc Rong), `cửu long`(Cửu Long), `kiếm thế`(Kiếm Thế), `kiếm tiên`(Kiếm Tiên), `zumba` |

### 🇹🇷 Türkçe (TR)
| Terim | Anlam |
|-------|-------|
| `hile` | hile |
| `koxp` | Knight Online hile jargonu (köken: eski KO hile programı) |
| `knight online koxp` | KO + koxp AND ikilisi |
| `metin2 hile` / `metin2 bot` | Metin2 hile/bot |
| `çoklu istemci` | çoklu-istemci (multi-boxing) |

### 🇹🇭 Tayland dili (TH) — oturum-22
| Terim | Anlam |
|-------|-------|
| `บอท เกม` | oyun botu |
| `แฮ็ก เกม` | oyun hack'i |
| `มาโคร เกม` | oyun makrosu |
| `บอท เกมออนไลน์` | online oyun botu |
| `โปรแกรม บอท` | bot programı |
| `โกง เกม` | oyun hilesi (casual hile) |
| `มิว ออนไลน์ บอท` | MU Online botu |
| `แร็ค บอท` | RAK botu |

### 🇸🇦 Arapça (AR) — oturum-22
| Terim | Anlam |
|-------|-------|
| `هاك لعبة` | oyun hack'i |
| `هاك ألعاب` | oyunlar hack'i |
| `بوت لعبة` | oyun botu |
| `غش لعبة` | oyun hilesi (casual) |
| `برنامج هاك` | hack programı |
| `خدع الألعاب` | oyun hileleri |
| `شفرات الألعاب` | oyun şifreleri (cheat codes) |
| `سيرفر خاص` | özel sunucu (private server) |

### 🇮🇩 Endonezce (ID) — oturum-22
| Terim | Anlam |
|-------|-------|
| `bot game` | oyun botu |
| `cheat game` | oyun hilesi |
| `hack game online` | online oyun hack'i |
| `auto hunting` | otomatik av |
| `cheat engine` | Cheat Engine (memory editör — SEA sahnesinde evrensel) |
| `top up bug` | yükleme bug'ı (diamond/gold dupe'nin SEA formu!) |
| `npc hack` | NPC hack'i |
| `script auto` | auto script |

### 🇪🇸 İspanyolca (ES) — oturum-22
| Terim | Anlam |
|-------|-------|
| `hack de juegos` | oyunlar hack'i |
| `bot para juego` | oyun için bot |
| `trampa juego` | oyun hilesi |
| `cheat mmorpg` | mmorpg hilesi |
| `hack mmorpg` | mmorpg hack'i |
| `bug de juego` | oyun bug'ı |
| `servidor privado mmorpg` | özel mmorpg sunucusu |

### 🇧🇷 Portekizce (PT-BR) — oturum-22
| Terim | Anlam |
|-------|-------|
| `hack de jogo` | oyun hack'i |
| `bot para jogo` | oyun için bot |
| `hack online jogo` | online oyun hack'i |
| `bug de jogo` | oyun bug'ı |
| `trapaça jogo` | oyun hilesi |
| `servidor privado brasileiro` | Brezilya özel sunucusu |

### 🇵🇱 Lehçe (PL) — oturum-22
| Terim | Anlam |
|-------|-------|
| `bot do gry` | oyun botu |
| `hack do gry` | oyun hack'i |
| `czity do gry` | oyun hileleri (czit = cheat'in yazımı) |
| `program do botów` | bot programı |
| `prywatny serwer gry` | özel oyun sunucusu |
| `własny serwer gry` | kendi oyun sunucun |

### 🇩🇪 Almanca (DE) — oturum-22
| Terim | Anlam |
|-------|-------|
| `bot für spiel` | oyun için bot |
| `hack für spiel` | oyun için hack |
| `cheat engine spiel` | oyun için Cheat Engine |
| `privat server spiel` | özel oyun sunucusu |
| `mmorpg bot deutsch` | Almanca mmorpg botu |

### 🇫🇷 Fransızca (FR) — oturum-22
| Terim | Anlam |
|-------|-------|
| `bot de jeu` | oyun botu |
| `hack de jeu` | oyun hack'i |
| `cheat mmorpg français` | Fransızca mmorpg hilesi |
| `serveur privé jeu` | özel oyun sunucusu (Dofus/Tankarie sahnesi) |
| `duplication d'objet` | **eşya dupe'si (FR dupe jargonu!)** |
| `bug de jeu` | oyun bug'ı |
| `triche jeu` | oyun hilesi |

### 🇬🇧 İngilizce (EN) — Batı MMO Sahnesi
| Terim | Not |
|-------|-----|
| `clientless`, `clientless bot`, `clientless language:cpp` | başlıca kategorimiz |
| `packet bot`, `opcode dump`, `packet editor`, `socket bot` | ağ katmanı istismarı |
| `farmbot`, `farm bot`, `gold farm bot`, `auto farm` | farmbot kategorisi |
| `game bot`, `mmo bot`, `bot engine` | genel bot |
| `game hack`, `mmo hack`, `game cheat`, `mmo cheat` | hile kategorisi |
| `aimbot`, `wallhack`, `speedhack` | FPS kökenli ama MMO'da da |
| `dupe`, `item dupe`, `gold dupe`, `dupe exploit` | dupe kategorisi |
| `game exploit`, `mmo exploit`, `server exploit` | exploit kategorisi |
| `bug abuse`, `duplication glitch`, `infinite gold`, `money glitch`, `xp glitch` | bug/glitch kategorisi |
| `rce`, `rce exploit`, `rce poc`, `remote code execution`, `game rce`, `rce server`, `rce cve`, `0day poc`, `cve poc`, `game server exploit` | **RCE kategorisi (X1)** |
| `hackshield bypass`, `xigncode bypass`, `themida bypass` | anti-cheat atlatma |
| Bot platform adları | `dreambot`, `runemate`, `tribot`, `epicbot`, `honorbuddy`, `rebornbuddy`, `mmominion`, `lazy macros`, `weakauras`, `showeq`, `macroquest`, `easyuo`, `razor uo`, `injection uo`, `tera toolbox`, `tera proxy`, `swgemu` |

---

## 2. Kategoriler (Repo Sınıflandırma Şeması)

Katalogdaki her repo şu kategorilerden birine işlenir (analyze motoru):

| # | Kategori | Anahtar terimler (örnek) | Typical repo |
|---|----------|--------------------------|--------------|
| 1 | **Clientless** | `脱机`, `clientless`, `脱机挂`, `packet bot`, `opcode` | istemci olmadan sunucu protokolünü konuşan bot'lar (Lineage/Mir ekosistemi) |
| 2 | **Farmbot** | `挂机`, `자동사냥`, `auto farm`, `farmbot`, `gold farm`, `打金`, `搬砖`, `刷金` | kaynak toplama bot'ları |
| 3 | **Cheat (görsel/oyun-içi)** | `外挂`, `cheat`, `透视` (wallhack), `自瞄` (aimbot), `秒杀`, `无敌`, `speedhack` | memory-edit tabanlı oyun-içi hileler |
| 4 | **Dupe** | `dupe`, `item dupe`, `gold dupe`, `复制`, `아이템 복사`, `дюп`, `増殖` | eşya/para kopyalama istismarları |
| 5 | **Exploit** | `exploit`, `漏洞利用`, `чит эксплойт`, `mmo exploit` | genel istismar araçları |
| 6 | **Bug/Glitch** | `bug abuse`, `glitch`, `버그 악용`, `バグ 利用`, `xp glitch` | bug istismarı |
| 7 | **RCE** | `rce`, `remote code execution`, `远程代码执行`, `удаленное выполнение` | **X1** — oyun sunucularında uzaktan kod yürütme |
| 8 | **Private server** | `私服`, `server emulator`, `swgemu` | özgün sunucu yeniden yazımları |
| 9 | **Anti-cheat bypass** | `hackshield bypass`, `xigncode bypass`, `themida bypass` | koruma atlatma |
| 10 | **Injector/Tooling** | `dll inject`, `injector`, `pattern scan`, `修改器` | hile altyapı araçları |
| 11 | **Packet tools** | `packet editor`, `opcode dump`, `socket bot`, `packet tool`, `封包分析` | ağ katmanı araçları (oturum-22) |
| 12 | **Memory edit** | `cheat engine table`, `ct file`, `pointer scan`, `mem write`, `memory editor` | CE tabanlı düzenleme (oturum-22) |
| 13 | **Multi-box / Macro** | `multibox`, `multi box`, `macro recorder`, `auto clicker`, `autoit`, `autohotkey`, `多开` | çoklu istemci + makro otomasyonu (oturum-22) |
| 14 | **Web/Browser** | `swf hack`, `flash game hack`, `as3 bot`, `html5 game hack`, `browser game cheat`, `websocket bot` | tarayıcı MMORPG ekosistemi (oturum-22) |
| 15 | **Account tools** | `combo list`, `account checker`, `credential stuffer`, `crack game account` | hesap araçları (oturum-22) |
| 16 | **Griefing/Speed** | `speed hack`, `teleport hack`, `noclip`, `fly hack`, `esp`, `radar hack`, `maphack` | hareket/ESP istismarları (oturum-22) |

## 2B. Web & Browser Platformları (SWF, AS3, HTML5, JS, Java) — oturum-22

Kullanıcı talimatı: "web (swf, html, browser, as3, js, java...) pc hepsi için tüm MMORPGler". Bu blok tarayıcı-tabanlı MMORPG'leri ve Flash/Java istemcilerini kapsar:

| Platform | Arama kalıpları | Ekosistem |
|----------|-----------------|-----------|
| **SWF/Flash** | `swf hack`, `swf cheat`, `swf edit`, `swf exploit`, `flash game hack`, `flash mmorpg`, `flash mmo` | Flash oyunlarda SWF dosyası decompile/edit edilerek hile yazılır (Dofus, Transformice, eski Habbo) |
| **AS3** | `actionscript mmo`, `as3 bot`, `as3 cheat`, `as3 socket`, `actionscript game hack` | ActionScript 3 ile yazılmış istemciler; AMF3 protokolü |
| **HTML5/JS** | `html5 mmorpg`, `html5 mmo`, `html5 game hack`, `javascript mmo bot`, `node mmo server`, `websocket mmo`, `websocket bot`, `canvas game cheat`, `webgl game hack` | modern tarayıcı MMO'ları; WebSocket sniffing + Node sunucuları |
| **Java** | `java mmorpg`, `java mmo`, `java game server`, `java mmo server`, `java game hack`, `applet game` | Java istemcili MMO'lar (RuneScape klasikleri, eski tarayıcı oyunları) |
| **Browser retro** | `habbo retro`, `habbo emulator`, `retro habbo`, `dofus retro`, `club penguin rewritten`, `cp private server`, `panfu`, `transformice` | Habbo/Club Penguin/Dofus retro sunucu ekosistemi — GitHub'da çok aktif |

## 2C. Metin2-Ailesi (SF/Root/Packer) RCE & Dupe — oturum-22

Kullanıcı talimatı: "özellikle metin2 gibi mmorpglerdeki rce ler ve dupeler". Metin2 priv-server (SF = özel sunucu) dünyası Türkçe/Almanca/Rusça ekosistemdir; "root" = VPS, "pack" = packer:

```
metin2 dupe     metin2 rce      metin2 exploit   metin2 hack      metin2 cheat
metin2 macro    metin2 packet   metin2 root      metin2 source    metin2 core
metin2 sf       mt2 source      mt2 files        sf source        root server files
flyff dupe      flyff exploit   flyff rce        silkroad dupe    silkroad exploit
silkroad rce    cabal dupe      cabal exploit    cabal rce        mu online dupe
knight online dupe              knight online exploit            knight online rce
lineage dupe    lineage exploit lineage rce      perfect world dupe
kal online dupe                 4story dupe      last chaos exploit
hackshield root                 hackshield game  sf packer       mt2 packer
lua hack game                   vhost game       vhost mmo
```

> **Bulgu (oturum-22):** `root server files` tek başına +299 repo getirdi — Metin2/root/sf ekosistemi GitHub'da tahminin ötesinde büyük. `browser mmorpg` +286, `browser game hack` +221.

---


## 2D. Oturum-23 Blokları (Vn+Vn+1 çift-yoğunluk)

Kullanıcı talimatı: "bu turda Vn ve Vn+1'in işini yap — dolu dolu 2 job yükü". Bu oturumda 3 paralel crawler çalıştı:

| Blok | İçerik | Sonuç |
|------|--------|-------|
| **K9-G (CN-derin)** | CN oyun×hile ikilileri (梦幻西游 修改器, 天龙八部 封包, 传奇 透视...), CN cheat-engine jargonu (游戏修改器, 游戏透视, 封包拦截, 封包解密), CN SF terimleri (服务端 源码, 传奇服务端...) | +594 G bloğu içinde |
| **K9-R (retro/packet derin)** | habbo retro (arcturus, nitro, plus emulator...), club penguin (cpps, legacy...), packet editor (wpe pro, packet inject, opcode sniffer...), websocket/AS3 (amf3, swf decompile...), dofus/transformice derin | +2.817 toplam (122 sorgu) |
| **K9a (CN genişletme)** | 36 yeni CN oyunu (天涯明月刀, 逆水寒, 古剑奇谭ol, 石器时代, 千年, 红月...), pinyin transliterasyonları (waigua, guaji, tuoji...), packet/MITM (sendpacket, packet forge, raw socket bot, ssl strip...), browser tool'ları (tampermonkey, userscript, greasyfork, phaser, pixi, cocos...) | +1.840 depo |
| **K6b** | Faz D CODE imzaları (aimbot yolo +160, dupe exploit +180, packet editor cpp +180, injector dll +60) + Faz A band (game hack/cheat s0..1, s2..9 → 1000'er) | devam ediyor |

### Gitee (CN mirror) notu
Gitee API anonim çağrılarda BOŞ dönüyor (python/lua gibi genel sorgular bile 0) — `access_token` parametresi `kombi9_cn_retro_deep.py` içinde `GITEE_TOKEN` ortam değişkeni ile hazır; token bulununca CN ekosistemi oradan da taranacak. Şimdilik CN taraması GitHub `repo search` üzerinden yapılıyor.

## 3. CODE AND/OR Kombinasyon Stratejisi

GitHub Search API'de `search/code` endpoint'i AND'i boşlukla destekler; OR için `OR` operatörü kullanılabilir: `"clientless" OR "packet bot"` gibi. Dil filtresi `language:cpp` ile verilir.

### 3.1 CODE AND kalıpları (yüksek isabet)
```
clientless language:cpp        clientless language:csharp     clientless language:python
packet bot language:cpp        packet bot language:python
opcode dump language:cpp       socket bot mmo
farmbot language:python        mmo bot language:go            mmo bot language:rust
aimbot yolo language:python    game hack language:cpp
dupe exploit game              packet editor game language:cpp
injector dll game language:cpp
```

### 3.2 CODE OR kalıpları (geniş tarama)
```
clientless OR "packet bot" OR "opcode dump"
"farm bot" OR farmbot OR "auto farm"
rce OR "remote code execution" OR "rce exploit"
dupe OR "item dupe" OR "gold dupe" OR "duplication glitch"
```
> Not: OR kalıpları `search/repositories` (repo arama) tarafında daha güvenilir çalışır; `search/code`'da çok geniş OR'lar gürültü üretir. Crawler'larımız bu yüzden önce tek-terim CODE + dil filtresi, sonra repo-search'te AND ikilileri stratejisini kullanır.

### 3.3 REPO SEARCH AND ikilileri (oyun × hile matrisi)
```
리니지 매크로    검은사막 매크로    메이플 핵      서든어택 핵
梦幻西游 外挂    问道 外挂         诛仙 外挂      天龙八部 辅助
征途 外挂      热血传奇 外挂      冒险岛 外挂     龙之谷 外挂
ラグナロク チート  マビノギ チート   アラド チート
чит для (oyun adı ile)           бот на (oyun adı ile)
knight online koxp               metin2 hile
wow clientless                   perfect world bot
```

### 3.4 Star-band matrisi (Faz A)
Her terim 6 yıldız bandında ayrı ayrı taranır (GitHub'ın 1000 sonuç limitini aşmak için):
```
terim stars:0..1 fork:false     terim stars:2..9 fork:false
terim stars:10..49 fork:false    terim stars:50..199 fork:false
terim stars:200..799 fork:false  terim stars:800..100000 fork:false
```

---

## 4. Rate-limit kuralları (pratik)
- `search/code`: 10 istek/dk (secondary limit) — 6.5sn uyku
- `search/repositories`: 30/dk (authenticated) — 2.4sn uyku
- `core API` (repo kartı çekme): 5000/saat
- 403 gelirse `x-ratelimit-reset` başlığına göre bekle (min 30sn, max 120sn)

## 5. Crawler mimarisi özeti
| Script | Görev | State dosyası |
|--------|-------|----------------|
| `kombi6_multilang_crawler.py` | Faz A (terim×bant matrisi), Faz B (oyun adları G:), Faz C (ikililer P:), Faz D (CODE imzaları CODE|), Faz E (batı MMO'ları) | `kombi6_state.json` |
| `kombi7_code_or.py` | CODE arama motoru: tek-terim + dil filtreleri (5 dil), dilli terimler filtresiz; dupe/RCE paketleri | `kombi7_state.json` |
| `kombi8_web_rce_dupe.py` | **oturum-22:** W (web/browser: swf, as3, html5, js, java, retro), M (Metin2-ailesi dupe/rce + root/sf/packer), X (8 yeni dil: TH/AR/ID/ES/PT/PL/DE/FR), P (PC teknik: CE tabloları, multibox, macro, packet, account) | `kombi8_state.json` |
| `analyze_stream.py` | artımlı analiz: ham kartlar → filtre (MMORPG_EVIDENCE, HARD_NOISE) → skor → catalog.json | `.stream_offset` |

## 6. Kalan kuyruk (oturum-21 başı itibarıyla)
- **K7 RCE paketi (13 sorgu)** — X1'in cevabı: `rce`, `rce exploit`, `rce poc`, `remote code execution`, `game rce`, `rce server`, `rce cve`, `0day poc`, `cve poc` (+ `language:` varyantları) + CN `远程代码执行` + RU `удаленное выполнение`
- **K7 EN teknik**: kalan ~55 sorgu (`clientless language:*` varyantları, `packet bot`, `opcode dump`...)
- **K6 Faz A**: 120 band slotu (terim × 6 bant matrisi kalanı)
- **K6 Faz D**: `game hack language:cpp` (403'te takılmıştı) + kalan 4 imza

---

*Kılavuz oturum-21'de yazıldı; crawler state'leri ilerledikçe bu dosya güncellenir.*
