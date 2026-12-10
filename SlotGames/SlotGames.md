# SlotGames — GitHub Slot / Casino / Oyun Motoru Araştırması

> **Amaç:** Stake Engine tarzı kendi oyun motorumuzu ve slot / casino / 2D oyunlarımızı inşa etmek için GitHub'daki en iyi açık kaynak repoları toplamak.
> **İlham:** "I Made My Own Stake Engine Game!" — Stake, resmi **Stake Engine** altyapısını ve [StakeEngine/math-sdk](https://github.com/StakeEngine/math-sdk) Math SDK'sını açtı.
> **Derleme:** 2026-12-10 · **430 repo** · 133 sorgu (yıldız + güncelliğe göre sıralı) + code search + resmi org taraması

## Arama Yöntemi (nasıl buldum)

- GitHub Search API `/search/repositories` kullanıldı; sonuçlar hem **yıldız sayısına** hem **son güncellenme** sırasına göre çekildi.
- **AND:** GitHub'da boşlukla ayrılan terimler otomatik AND'lenir: `slot machine phaser` = slot AND machine AND phaser.
- **OR:** Repo aramasında OR operatörü desteklenmediğinden OR etkisi, eş anlamlı çoklu sorguları (ör. `crash game` + `aviator game` + `mines casino` + `plinko`) birleştirerek (dedupe ederek) sağlandı.
- **Phrase / topic:** çok kelimeli öbekler ve `topic:slot-machine`, `topic:casino` gibi topic niteleyicileri de kullanıldı.
- **Code search:** `/search/code` ile 4 ek sorgu (`gates of olympus`, `sweet bonanza`, `slot machine reel`, `casino game engine`) çalıştırıldı; tarayıcı içinde bu kelimeleri barındıran ek repolar bulundu.
- **Resmi org:** `StakeEngine` organizasyonunun tüm repoları tek tek tarandı.
- **Elenenler:** fork'lar, predictor/hack/cheat tarzı ve SEO-spam repoları, park/booking/staking gibi 'slot' kelimesinin alakasız anlamları temizlendi.
- **Not:** her satır = 1 repo = `repo — açıklama · ★yıldız · dil · son güncelleme (YYYY-AA)`. Lisanslar klonlamadan önce tek tek kontrol edin.

## İçindekiler

- 1) Slot Makinesi Oyunları & Klonları (90 repo)
- 2) Gates of Olympus Tarzı / Pragmatic Play Stil Oyunlar (28 repo)
- 3) Crash / Aviator / Mines / Plinko — Stake Tarzı Oyunlar (65 repo)
- 4) Casino & Slot Oyun Motorları, Framework'ler, SDK'lar (41 repo)
- 5) Masa Oyunları (Poker, Blackjack, Rulet, Bakara) (41 repo)
- 6) Karma Casino Oyunları & Koleksiyonları (58 repo)
- 7) Casino Platform / Backend / Full-Stack Sistemler (41 repo)
- 8) 2D Oyun Motorları (Slot Motorumuzun Temeli) (32 repo)
- 9) 3D / 2.5D Motorlar & AI Görsel→3D Araçları (2Dto3D hattı) (25 repo)
- 10) Awesome Listeler & Küratöri Kaynaklar (9 repo)


## 1) Slot Makinesi Oyunları & Klonları (90 repo)

- [johakr/html5-slot-machine](https://github.com/johakr/html5-slot-machine) — Modern casino slot machine game using only plain JavaScript (Web Animations API) · ★637 · JavaScript · 2026-02
- [josex2r/jQuery-SlotMachine](https://github.com/josex2r/jQuery-SlotMachine) — Makes Slot Machine effect without jquery (the name is just legacy O_O) · ★622 · TypeScript · 2023-03
- [Danziger/slotjs](https://github.com/Danziger/slotjs) — 🎰 Circular slot machine mobile-first SPA built using JavaScript, CSS variables and Emojis! · ★376 · JavaScript · 2023-12
- [slotopol/server](https://github.com/slotopol/server) — Slots games server. Releases functionality for CT Interactive, Novomatic, NetEnt, BetSoft, and some others providers of slot games. Has reels scanner and sets of reels on… — NOT: Go dilinde slot oyunu sunucusu — Novomatic/NetEnt reel setleri ve reel tarayıcı içerir · ★248 · Go · 2026-12
- [MasterGroosha/telegram-casino-bot](https://github.com/MasterGroosha/telegram-casino-bot) — Demo bot to show slot machine dice 🎰 on Telegram · ★224 · Python · 2025-07
- [clintbellanger/Karma-Slots](https://github.com/clintbellanger/Karma-Slots) — Simple HTML5/js/canvas slot machine game · ★206 · JavaScript · 2024-03
- [guahsu/Vue-SlotMachine](https://github.com/guahsu/Vue-SlotMachine) — 用Vue.js + CSS做一個吃角子老虎機(拉霸) · ★186 · Vue · 2018-11
- [matthewlein/jQuery-jSlots](https://github.com/matthewlein/jQuery-jSlots) — jQuery slot machine insanity! Turns any list into a slot machine (you provide the insanity) · ★185 · JavaScript · 2021-02
- [techwithtim/Python-Slot-Machine](https://github.com/techwithtim/Python-Slot-Machine) — (açıklama yok) · ★182 · Python · 2024-10
- [odhyan/slot](https://github.com/odhyan/slot) — Slot machine in javascript · ★174 · JavaScript · 2020-01
- [atlanteh/react-native-slot-machine](https://github.com/atlanteh/react-native-slot-machine) — Text slot machine for react-native · ★163 · JavaScript · 2022-12
- [LucasHazardous/OpenSourceCasino](https://github.com/LucasHazardous/OpenSourceCasino) — What? You like gambling? Then check out this Open Source Casino! — NOT: çok oyunlu açık kaynak casino · ★160 · Vue · 2024-06
- [TopSoftdeveloper/Casino-Slot-Machine-Games](https://github.com/TopSoftdeveloper/Casino-Slot-Machine-Games) — Casino Slot Machine Games that is RTP managable on Offline / Online — NOT: RTP'si yönetilebilir slot oyunları (offline/online) · ★130 · — · 2026-08
- [iamzcc/ZCSlotMachine](https://github.com/iamzcc/ZCSlotMachine) — Simulate experience of a slot machine. · ★128 · Objective-C · 2013-09
- [gundamli/McShake](https://github.com/gundamli/McShake) — 麦当劳官方 MCP 驱动的像素风老虎机：营养账本 + 凑单优化 + 1+1 随心配 · ★126 · JavaScript · 2026-10
- [asiryk/slot-game](https://github.com/asiryk/slot-game) — Simple Slot Machine game · ★118 · TypeScript · 2026-03
- [Casino-Scripts-com/ViperPro-Casino](https://github.com/Casino-Scripts-com/ViperPro-Casino) — Viper Pro Casino Script is an all-in-one online casino software with customizable games, perfect for launching your own casino for Free. | https://www.casino-scripts.com/… · ★118 · PHP · 2026-10
- [alchimya/cc-crazy-monkey](https://github.com/alchimya/cc-crazy-monkey) — A Single Payline Slot Machine made with Cocos Creator...and love :) — NOT: Cocos Creator ile tek payline'lı slot — motor referansı · ★117 · JavaScript · 2016-10
- [n1md7/slot-game](https://github.com/n1md7/slot-game) — Mini slot game with testing modes · ★93 · JavaScript · 2026-11
- [ns2250225/ethereum-slot-machine](https://github.com/ns2250225/ethereum-slot-machine) — 🎈 基于以太坊的水果机游戏 · ★90 · JavaScript · 2018-05
- [michaelkolesidis/cherry-charm](https://github.com/michaelkolesidis/cherry-charm) — An online 3D slot machine built with Three.js and React. — NOT: Three.js + React ile 3D slot — 2Dto3D yaklaşımı · ★89 · TypeScript · 2026-11
- [techwithtim/JavaScript-Slot-Machine](https://github.com/techwithtim/JavaScript-Slot-Machine) — (açıklama yok) · ★80 · JavaScript · 2024-10
- [Sealva-Devs/Crypto-Casino-Game](https://github.com/Sealva-Devs/Crypto-Casino-Game) — Online Web3 Crypto Casino Platform - Crash, Jackpot, Roulette, Slot, Coinflip, Mine, Poker. It is designed for fast gameplay, real-time community, and serious risk contro… · ★73 · TypeScript · 2026-06
- [blancos13/Win2x](https://github.com/blancos13/Win2x) — Crypto Casino with Aviator, Crash , Dice , Flip, Jackpot, wheel, Pvp and more features. · ★70 · PHP · 2024-05
- [jorisbontje/sleth](https://github.com/jorisbontje/sleth) — sleth: Ethereum Slot Machine DApp · ★67 · JavaScript · 2015-06
- [timburks/iPadSlotMachine](https://github.com/timburks/iPadSlotMachine) — an iPadDevCamp project, winner of the "Coolest App" category (April 2010, San Jose) · ★64 · Objective-C · 2010-04
- [valkyrie-fnd/valkyrie](https://github.com/valkyrie-fnd/valkyrie) — An open source game aggregator · ★60 · Go · 2025-03
- [blancos13/Crypto-casinow](https://github.com/blancos13/Crypto-casinow) — Crypto casino with 9 game modes coinflip, crash, roulette, slots, dice and more · ★57 · Blade · 2024-05
- [cornel-pe/crypto-casino-betting-platform](https://github.com/cornel-pe/crypto-casino-betting-platform) — Casino platform. betting platform with fully probably fair algorithm and verify fairness logic · ★57 · JavaScript · 2026-06
- [t3dotgg/slotslop](https://github.com/t3dotgg/slotslop) — A Vegas-style CLI slot machine that rolls your AI coding harness, model, and effort, then runs the command. · ★55 · TypeScript · 2026-05
- [Sealva-Devs/Packdraw-Bet](https://github.com/Sealva-Devs/Packdraw-Bet) — A pack-opening platform that combines real-time reward mechanics, crypto payments, and scalable backend infrastructure. · ★54 · TypeScript · 2026-06
- [nuxy/slot-machine-gen](https://github.com/nuxy/slot-machine-gen) — :slot_machine: Create an extremely biased, web-based slot machine game. · ★51 · JavaScript · 2026-10
- [extrawest/triple_seven_slots_game](https://github.com/extrawest/triple_seven_slots_game) — Triple Seven Slots Game in Flutter · ★46 · Dart · 2023-02
- [smanikandan14/SlotMachine](https://github.com/smanikandan14/SlotMachine) — Simple slotmachine implementation to get coffee, tea or espresso · ★46 · Java · 2014-09
- [vcraftjp/M5StickC_Slot](https://github.com/vcraftjp/M5StickC_Slot) — M5StickC Slot machine demo · ★46 · C · 2020-02
- [Casino-Scripts-com/Luck2x-Casino](https://github.com/Casino-Scripts-com/Luck2x-Casino) — Luck2x is a free online casino platform offering a wide variety of engaging games, including Slots, Crash, Mines, Tower, Dice, PvP, Roulette, HiLo, King, Jackpot, and mor… · ★44 · PHP · 2026-01
- [marianapatcosta/js-slots-cra](https://github.com/marianapatcosta/js-slots-cra) — JS Slot Machine is a Progressive web app with a regular slot machine game that has the logos of main JS-related tools as symbols. · ★41 · TypeScript · 2023-01
- [marcrdavis/ArduinoTITO-PlayerTracking](https://github.com/marcrdavis/ArduinoTITO-PlayerTracking) — A homebrew slot machine TITO, player tracking and display project · ★39 · C++ · 2026-07
- [PrzemoProgrammer/Slot-Machine](https://github.com/PrzemoProgrammer/Slot-Machine) — A gambling slot machine game. Pick the right symbols. · ★38 · JavaScript · 2026-01
- [ktsalik/sloticon](https://github.com/ktsalik/sloticon) — Online casino client built with React and PixiJS — NOT: React + PixiJS ile yapılmış online casino istemcisi — altın madeni · ★36 · JavaScript · 2024-03
- [momokang/slotmachine](https://github.com/momokang/slotmachine) — jQuery Slot Machine · ★36 · HTML · 2023-12
- [weyoss/pixi-slot-machine](https://github.com/weyoss/pixi-slot-machine) — A bare minimum slot machine game to get familiar with Pixi.js · ★36 · TypeScript · 2023-08
- [TodorBalabanov/SlotMachineBaseGameEvolutionaryOptimization](https://github.com/TodorBalabanov/SlotMachineBaseGameEvolutionaryOptimization) — Slot machine base game evolutionary RTP optimization as parallel implementation with MPI. · ★34 · C++ · 2016-02
- [BeFiveINFO/jackpot_five](https://github.com/BeFiveINFO/jackpot_five) — Pure html5 slot machine game virtual cabinet (concept) · ★33 · JavaScript · 2019-03
- [Manurocker95/PokemonSlotMachine](https://github.com/Manurocker95/PokemonSlotMachine) — Pokémon Slot Machine in Unity · ★33 · C# · 2018-11
- [krysits/casino-client](https://github.com/krysits/casino-client) — Slot Machine in modern JavaScript · ★32 · JavaScript · 2021-01
- [MaorS/iOS-Proj-CasinoGame](https://github.com/MaorS/iOS-Proj-CasinoGame) — Swift 3 Slot machine · ★32 · Swift · 2017-07
- [derDere/slot-machine](https://github.com/derDere/slot-machine) — ncursesw based slot machine game for terminal · ★31 · C++ · 2023-07
- [flixrp/HTML-slot-machine-example](https://github.com/flixrp/HTML-slot-machine-example) — A lightweight javascript/html implementation of a slot machine · ★31 · JavaScript · 2025-12
- [JoanStinson/SlotsMachine](https://github.com/JoanStinson/SlotsMachine) — A basic slots machine game done in 5 days using Dependency Injection (Zenject), an Events System and wrote some Unit Tests. Pretty clean code architecture too. · ★31 · C# · 2022-09
- [notaSWE/pygameslots](https://github.com/notaSWE/pygameslots) — Basic slot machine using Pygame · ★31 · Python · 2022-09
- [pranav-kural/Unity-C-Slot-Machine](https://github.com/pranav-kural/Unity-C-Slot-Machine) — A slot machine game built using Unity platform and C# · ★31 · C# · 2017-04
- [s0bvi/goldsvet-opensource](https://github.com/s0bvi/goldsvet-opensource) — Free Open Source of Goldsvet Casino | For full version check our Discord · ★30 · PHP · 2024-10
- [four-by-two/casino-slots-aggregation-app](https://github.com/four-by-two/casino-slots-aggregation-app) — Backend to turn any casino game on real mode including webhook and retaining same url. · ★28 · PHP · 2022-11
- [kirbi96/appleoffortune](https://github.com/kirbi96/appleoffortune) — apple of fortune slot game · ★28 · TypeScript · 2023-10
- [zhouxitian/slotMachines](https://github.com/zhouxitian/slotMachines) — 抽奖插件(九宫格,直线,老虎机) · ★28 · JavaScript · 2015-11
- [BiedronBT/777-FRUITS](https://github.com/BiedronBT/777-FRUITS) — Simple Casino Slots Python Game · ★27 · Python · 2019-05
- [3stadt/dbd_perk_slot_machine](https://github.com/3stadt/dbd_perk_slot_machine) — A perk roulette for the game Dead by Daylight · ★26 · HTML · 2026-12
- [Anurag-Kochar-1/Tech-stack-slot-machine](https://github.com/Anurag-Kochar-1/Tech-stack-slot-machine) — (açıklama yok; konular: astro, casino, casino-games, slot-machine) · ★26 · Astro · 2024-10
- [blancos13/casino-api-dashboard](https://github.com/blancos13/casino-api-dashboard) — slots api provider dashboard + crypto payments dashboard · ★26 · TypeScript · 2025-09
- [luanit96/Slots-Machine-Phaser3](https://github.com/luanit96/Slots-Machine-Phaser3) — slot game phaser 3 · ★26 · JavaScript · 2022-12
- [AppleSeed0318/Casino-Slot-Machine-Web-Game](https://github.com/AppleSeed0318/Casino-Slot-Machine-Web-Game) — cocos creator for all platforms · ★25 · JavaScript · 2022-08
- [graywolf336/CasinoSlots](https://github.com/graywolf336/CasinoSlots) — Animated, customizable, block-based slot machines, including audio, inside of Minecraft! · ★24 · Java · 2025-05 · ARŞİV
- [hi-tech-AI/Aviator-crash-game](https://github.com/hi-tech-AI/Aviator-crash-game) — Aviator Crash Game · ★24 · TypeScript · 2024-01
- [RainerWessOS/Daddelkiste](https://github.com/RainerWessOS/Daddelkiste) — JavaScript implementation of an "advanced slot machine", a penny arcade casino game.  Uses HTML, JavaScript, CSS, and Images. · ★24 · JavaScript · 2018-08
- [travisluong/html5-slot-machine](https://github.com/travisluong/html5-slot-machine) — (açıklama yok) · ★24 · JavaScript · 2024-06
- [ktsalik/slot](https://github.com/ktsalik/slot) — Web Slot Machine game library — NOT: web slot makinesi oyun kütüphanesi · ★23 · JavaScript · 2025-07
- [blancos13/casino-scripts](https://github.com/blancos13/casino-scripts) — casino scripts crash, dice, hilo, jackpot, mines, roulette, battle · ★22 · Vue · 2024-11
- [cornel-pe/mine-crash-roulette-coinflip-v1](https://github.com/cornel-pe/mine-crash-roulette-coinflip-v1) — Online Casino site - Core betting casino logic with Mining game, Video Poker, Slidering, Crashing, Coinfilp, Jackpot, game. built with Next.js, and using web socket for r… · ★22 · TypeScript · 2026-06
- [ryan-gate-2/casino-session-generator](https://github.com/ryan-gate-2/casino-session-generator) — Generate game sessions from thousands of real slots & providers · ★22 · PHP · 2022-06
- [feldhaus/slot-machine](https://github.com/feldhaus/slot-machine) — WIP · ★21 · TypeScript · 2023-03
- [aalmacin/SlotMachine](https://github.com/aalmacin/SlotMachine) — The game is a just a simple casino-style slot machine built with python and pygame. · ★20 · Python · 2013-06
- [fastbyte18/Web3-Casino-Crash-Game](https://github.com/fastbyte18/Web3-Casino-Crash-Game) — Web3 Casino Crash Game is a decentralized, blockchain-powered Crash gambling game built with Web3 technologies. This project leverages smart contracts, secure crypto wall… · ★20 · JavaScript · 2025-08
- [FlavioFS/slot-test-client](https://github.com/FlavioFS/slot-test-client) — Client side for a simple slot machine game made with Cocos Creator. · ★20 · TypeScript · 2022-04
- [jackdevelop/SlotMachine_unity](https://github.com/jackdevelop/SlotMachine_unity) — (açıklama yok) · ★20 · C# · 2014-12
- [jhurt/slotmath](https://github.com/jhurt/slotmath) — Tools for calculating expected payouts for single and multi-line reel casino slot games. Not well-documented but includes Python, C, and CUDA implementations. — NOT: tek/çok çizgili makara ödemelerini hesaplama araçları — slot matematiği · ★20 · Python · 2013-08 · ARŞİV
- [KenjiShiguma/SlotMachinePrototype](https://github.com/KenjiShiguma/SlotMachinePrototype) — A slot machine game prototype built in Unity and C#. It features essential gameplay mechanics found in most enterprise slot machine games, and functions as a base startin… · ★20 · C# · 2020-12
- [myraha/slotgames](https://github.com/myraha/slotgames) — Game of slots! Place an initial bet, and a bet for each round. If all three slots match, you win! · ★20 · JavaScript · 2018-07
- [yuuki61neko/casino-game-slot-unity](https://github.com/yuuki61neko/casino-game-slot-unity) — (açıklama yok) · ★20 · C# · 2022-03
- [ryan-west-casino/bowie-frontend](https://github.com/ryan-west-casino/bowie-frontend) — Bowie frontend casino lobby, backend is at https://github.com/ryan-west-casino/bowie-backend · ★19 · TypeScript · 2022-12
- [Githinji96/Neon_Noir_Casino](https://github.com/Githinji96/Neon_Noir_Casino) — Neon Noir Casino is a cyberpunk-themed iGaming platform featuring slots, live tables, and progressive jackpots. It includes RTP control, VIP rewards, M-Pesa integration,… · ★1 · TypeScript · 2026-12
- [JoshMontgomerya/DIVINE-ACE](https://github.com/JoshMontgomerya/DIVINE-ACE) — iGaming front-end portfolio & 6-page casino UI prototype (Home, Blackjack, Roulette, Slots, Account, Support) — actively evolving as I build interactive game features. · ★1 · HTML · 2026-12
- [afiafr/rust_slot_machine](https://github.com/afiafr/rust_slot_machine) — (açıklama yok) · ★0 · — · 2026-12
- [ankit-verma12/slot-machine](https://github.com/ankit-verma12/slot-machine) — (açıklama yok) · ★0 · Python · 2026-12
- [arodriguezbonilla/ECE-170-Final-Project-Team-3](https://github.com/arodriguezbonilla/ECE-170-Final-Project-Team-3) — Casino Games: Blackjack and Slots, European Roulette · ★0 · C · 2026-12
- [Artem2427/pixi-slot-machine](https://github.com/Artem2427/pixi-slot-machine) — Browser slot game built with PixiJS v8, GSAP and TypeScript — state machine, object pooling, responsive layout — NOT: PixiJS v8 + GSAP + TypeScript slot — state machine mimarisi · ★0 · TypeScript · 2026-12
- [Frobbing/Slot-machine](https://github.com/Frobbing/Slot-machine) — Program for a slot machine, running on an Arduino uno · ★0 · C++ · 2026-12
- [gourd-gel/corrupted_slot_machine](https://github.com/gourd-gel/corrupted_slot_machine) — (açıklama yok) · ★0 · Rust · 2026-12
- [kevinplazola/slot_machine.py](https://github.com/kevinplazola/slot_machine.py) — (açıklama yok) · ★0 · Python · 2026-12
- [lugovczov/sargassum](https://github.com/lugovczov/sargassum) — Sargassum Fortune - PixiJS 8 slot machine demo — NOT: PixiJS 8 slot makinesi demosu · ★0 · TypeScript · 2026-12


## 2) Gates of Olympus Tarzı / Pragmatic Play Stil Oyunlar (28 repo)

- [michaelkolesidis/scratch-bonanza](https://github.com/michaelkolesidis/scratch-bonanza) — An online scratchcard (instant lottery) game. Do you feel lucky? · ★28 · TypeScript · 2026-03
- [rehno-lindeque/Gates-of-Olympus](https://github.com/rehno-lindeque/Gates-of-Olympus) — Gates of Olympus: A multi-layer tower defense game in WebGL — NOT: isim benzerliği — 3D WebGL kule-savunma oyunu (slot değil ama 3D referans) · ★19 · JavaScript · 2011-01
- [Rxread7/PragmaticPlay](https://github.com/Rxread7/PragmaticPlay) — C# · ★17 · — · 2021-10
- [minecraft-slots-api/minecraft-slots-api-integration](https://github.com/minecraft-slots-api/minecraft-slots-api-integration) — Enterprise casino slots API bridge for Minecraft servers & web shops. Integrate Pragmatic Play, Hacksaw, PG Soft & Push Gaming in 20 minutes with native token sync. · ★15 · Python · 2026-10
- [TrustAlgo/Online-gaming-casino](https://github.com/TrustAlgo/Online-gaming-casino) — thunder365 (melardev.com) is a web platform that aggregates casino game providers, offers single-sign-on for multiple game providers, provides account management (deposit… · ★10 · TypeScript · 2025-10
- [ffuNnyto/casino-proxy](https://github.com/ffuNnyto/casino-proxy) — proxy to track casino stats · ★9 · C# · 2022-10
- [marksantiago290/Slot-Machine-HTML5](https://github.com/marksantiago290/Slot-Machine-HTML5) — This repository contains an HTML5-based Zeus slot machine game. The project provides a simple and interactive slot machine experience for users. · ★9 · JavaScript · 2023-10
- [muhamadaway2/pp-slot-demo](https://github.com/muhamadaway2/pp-slot-demo) — Pragmatic Play Slot Demo · ★8 · — · 2021-08
- [Tracknafurnace/goldsvet-crypto-casino-script](https://github.com/Tracknafurnace/goldsvet-crypto-casino-script) — Launch your own online gaming platform effortlessly with the Goldsvet crypto casino script. Access a full suite of features, support seamless cryptocurrency payments, and… · ★8 · Rust · 2026-11
- [ZeusbyteInc/goldsvet](https://github.com/ZeusbyteInc/goldsvet) — OSS Casino 2026 — turnkey casino script with full source code. 1,800+ self-hosted games (80 GB+ native files), full Pragmatic Play, agent panel, crypto. Formerly Goldsvet… — NOT: Goldsvet tarzı turnkey casino scripti (1.800+ oyun) · ★6 · PHP · 2026-11
- [avikuloff/slot_machine](https://github.com/avikuloff/slot_machine) — The implementation of the Bluejay Bonanza Slot Machine https://easy.vegas/games/slots/how-they-work — NOT: easy.vegas slot spesifikasyonunun uygulaması — matematik referansı · ★5 · Rust · 2021-01
- [lxxxxxxst/Sweet-Bonanza-pragmatic-play-demo-clonesourcesV1](https://github.com/lxxxxxxst/Sweet-Bonanza-pragmatic-play-demo-clonesourcesV1) — (açıklama yok) · ★5 · JavaScript · 2025-06
- [oscar4d/pragmatic-play](https://github.com/oscar4d/pragmatic-play) — (açıklama yok) · ★5 · HTML · 2022-05
- [SamT0829/SweetBonanza](https://github.com/SamT0829/SweetBonanza) — (açıklama yok) · ★3 · JavaScript · 2024-01
- [cvsz/zplay](https://github.com/cvsz/zplay) — ZPlay Slot Suite - 6-game Pragmatic Play style slot machine with bonuses, jackpots, IAP, and level progression — NOT: 6 oyunlu Pragmatic Play tarzı slot paketi · ★2 · JavaScript · 2026-12
- [ReFo0/CandyBurst-Studio](https://github.com/ReFo0/CandyBurst-Studio) — 🎮 Sweet Bonanza tarzında tasarlanmış modern HTML, CSS ve JavaScript tabanlı bir slot game arayüzü. 🍬 Eğitim, demo veya farklı oyun temaları için geliştirilebilir, esnek v… — NOT: TÜRKÇE — Sweet Bonanza tarzı modern HTML/CSS/JS tasarım · ★2 · HTML · 2025-10
- [ywvv/GatesOfOlympus](https://github.com/ywvv/GatesOfOlympus) — (açıklama yok) · ★2 · Kotlin · 2023-05
- [adowning/SweetBonanza](https://github.com/adowning/SweetBonanza) — (açıklama yok) · ★1 · PHP · 2026-05
- [Arcrun-am/gatesOfOlympus](https://github.com/Arcrun-am/gatesOfOlympus) — (açıklama yok) · ★1 · TypeScript · 2026-01
- [BaccaratSoftware/RouletteSoftwareChinese](https://github.com/BaccaratSoftware/RouletteSoftwareChinese) — “轮盘号码追踪”是一款AI驱动的实时轮盘预测软件，配备18号码策略和马丁格尔恢复系统，成功率高达96%。支持Pragmatic Play和Evolution Gaming轮盘，适合在线赌场玩家。访问rrsys.org，立即提升您的轮盘胜率！ · ★1 · — · 2025-07
- [andy489/gatez_of_olympus](https://github.com/andy489/gatez_of_olympus) — 6×5 scatter-pays slot game — chain-of-responsibility processor pipeline (P01–P99), Reactor cascade mechanic, multiplier spheres, Free Spins bonus, MT19937 RNG, parallel p… — NOT: 6×5 scatter-pays (Gates of Olympus mekanik!) — TypeScript · ★0 · Java · 2026-12
- [ballrune/Bonanza-style-slot](https://github.com/ballrune/Bonanza-style-slot) — Original Bonanza-style slot machine in one HTML file — cascading reels, Megaways-style ways, free spins with unlimited multiplier. Play money. — NOT: tek HTML dosyasında Bonanza tarzı slot — kademeli (cascade) makaralar · ★0 · HTML · 2026-11
- [Bit-Starz/Gates-of-Olympus](https://github.com/Bit-Starz/Gates-of-Olympus) — BitStarz Gates of Olympus · ★0 · HTML · 2026-11
- [gextam/zeus-slot](https://github.com/gextam/zeus-slot) — Photoreal web recreation of the Zeus slot machine: 30 lines, free spins, reel physics and synthesized sound in plain HTML5 Canvas — NOT: Zeus slot'unun fotogerçekçi web yeniden yapımı — 30 satır, free spin · ★0 · JavaScript · 2026-11
- [kro-lgtm/ar-ars-olympus-01-unity-playable](https://github.com/kro-lgtm/ar-ars-olympus-01-unity-playable) — Gates of Olympus 1000 AR (Mercado Casino) playable for Unity Ads Ad Testing — NOT: Gates of Olympus 1000 AR oynanabilir klon (Unity Ads) · ★0 · HTML · 2026-11
- [kro-lgtm/hu-huf-olympus-01-unity-playable](https://github.com/kro-lgtm/hu-huf-olympus-01-unity-playable) — Gates of Olympus 1000 HU (Slotoro Casino) playable for Unity Ads Ad Tester — NOT: Gates of Olympus 1000 playable klon (Unity Ads) · ★0 · HTML · 2026-11
- [MarcoPichardoNFQ/Gates-of-Olympus](https://github.com/MarcoPichardoNFQ/Gates-of-Olympus) — (açıklama yok) · ★0 · JavaScript · 2026-11
- [UnityGames-UPS/SlotBase-SweetBonanza](https://github.com/UnityGames-UPS/SlotBase-SweetBonanza) — (açıklama yok) · ★0 · HTML · 2026-12


## 3) Crash / Aviator / Mines / Plinko — Stake Tarzı Oyunlar (65 repo)

- [teraus111/web3-casino](https://github.com/teraus111/web3-casino) — Web3 Casino, a modern cryptocurrency casino gaming platform built with Next.js. This frontend offers multiple provably fair games including Coinflip, Crash, Mines, and Ro… · ★199 · TypeScript · 2026-09
- [nutcas3/lets-bet](https://github.com/nutcas3/lets-bet) — Tier-1 betting platform for Kenya, Nigeria, Ghana. Sports betting, crash games, M-Pesa/Flutterwave payments, real-time WebSocket odds, BCLB compliance. Go microservices w… · ★185 · Go · 2026-06
- [wbrandon25/Online-Crash-Gambling-Simulator](https://github.com/wbrandon25/Online-Crash-Gambling-Simulator) — Online Crash Gambling Game Web App Built with the MERN Stack · ★156 · JavaScript · 2022-11
- [AnsonH/plinko-game](https://github.com/AnsonH/plinko-game) — A Plinko game built with Svelte 5 · ★126 · Svelte · 2025-02
- [LaChance-Lab/solana-casino-games-evm-web3](https://github.com/LaChance-Lab/solana-casino-games-evm-web3) — Solana Casino Game & EVM Casino Platform | 10 Provably Fair Casino Games | Multi-Chain Casino | Crash, Plinko, Dice, Blackjack, Roulette, Poker, Coinflip | ORAO + Chainli… · ★105 · Rust · 2026-04
- [enpitsuLin/tres-the-aviator](https://github.com/enpitsuLin/tres-the-aviator) — The Aviator game built with TresJS and three.js r163 · ★104 · Vue · 2024-06
- [web3batman/Multi-Chain-Casino](https://github.com/web3batman/Multi-Chain-Casino) — Completed Casino(Crashr, Coinflip, Mines, BlackJack, etc) supported multi-chain(eth, sol, base, bitcoin, inj) · ★95 · TypeScript · 2024-09
- [paol-imi/the-aviator](https://github.com/paol-imi/the-aviator) — 🎮 Welcome to the Aviator game! · ★81 · JavaScript · 2023-06
- [kayooliveira/plinko-game](https://github.com/kayooliveira/plinko-game) — This game is a version of the game Plinko, here, you start with 100PPs (plinko points) and you can bet your points to earn more based on the multipliers in the bottom of… · ★78 · TypeScript · 2024-01
- [DevLops01/DiscordCryptoCasino](https://github.com/DevLops01/DiscordCryptoCasino) — Discord bot for gambling with any altcoin/cryptocurrency. Games include Blackjack, Dice, & Coinflip · ★77 · Python · 2024-05
- [code100x/plinkoo](https://github.com/code100x/plinkoo) — (açıklama yok) · ★73 · TypeScript · 2024-07
- [Casino-Crash-Game/aviator-crash](https://github.com/Casino-Crash-Game/aviator-crash) — Casino Aviator Crash Full Source Code · ★65 · TypeScript · 2026-02
- [Bitsino/BitsinoDice](https://github.com/Bitsino/BitsinoDice) — Provably fair bitcoin dice game. · ★63 · Ruby · 2020-03 · ARŞİV
- [AndreMiras/EtherollApp](https://github.com/AndreMiras/EtherollApp) — Provably fair dice game running on the Ethereum blockchain · ★56 · Python · 2021-09 · ARŞİV
- [marksantiago290/Aviator_Crash](https://github.com/marksantiago290/Aviator_Crash) — A casino aviator crash game using React and Pixijs · ★56 · TypeScript · 2025-11
- [tehsis/jfortune](https://github.com/tehsis/jfortune) — A jquery plugin to make wheel of fortunes (roulettes) · ★53 · JavaScript · 2021-04
- [elice-qv/Crash-Game-Telegram-Mini-App](https://github.com/elice-qv/Crash-Game-Telegram-Mini-App) — Telegram crash game casino web app with TON, Telegram Stars and gifts in Telegram Mini App · ★50 · TypeScript · 2025-10
- [githyperplexed/plinko-input](https://github.com/githyperplexed/plinko-input) — (açıklama yok) · ★50 · Svelte · 2026-06
- [marcoonroad/spadille](https://github.com/marcoonroad/spadille) — Verifiable/deterministic fair tickets generation for lotteries, raffles and gambling games. :rhinoceros: :four_leaf_clover: :spades: :game_die: · ★48 · JavaScript · 2024-08
- [tanh1c/stake-originals-clone](https://github.com/tanh1c/stake-originals-clone) — Open-source Stake Originals clone with provably fair Crash, Plinko, Mines, and Dino games built in React. — NOT: Stake Originals klonu — provably fair Crash+Plinko+Mines — ALTIN MADENİ · ★48 · JavaScript · 2026-07
- [alexcambose/provably-fair-example](https://github.com/alexcambose/provably-fair-example) — Provably fair implementation done in javascript. · ★44 · JavaScript · 2022-12
- [plinko-team/plinko](https://github.com/plinko-team/plinko) — A networked, real-time, multiplayer browser game built with Node.js, React, and WebSockets. · ★44 · JavaScript · 2018-10
- [AP3X-Dev/Solana-Casino](https://github.com/AP3X-Dev/Solana-Casino) — A platform that transforms any Solana meme token into a fully-featured casino ecosystem. Create engaging gambling experiences for your community with provably fair games,… · ★38 · TypeScript · 2026-02
- [ozgeonec/aviator-betting-game-clone](https://github.com/ozgeonec/aviator-betting-game-clone) — Aviator betting game inspired, made with Html-Css-Javascript · ★35 · JavaScript · 2025-04
- [AndreMiras/etheroll](https://github.com/AndreMiras/etheroll) — Provably fair dice game running on the Ethereum blockchain · ★33 · JavaScript · 2024-09 · ARŞİV
- [poswalsameer/MineRush](https://github.com/poswalsameer/MineRush) — Cloned one of the most popular game from Stake Casino - Mines. — NOT: Stake Casino'daki Mines oyununun klonu · ★32 · TypeScript · 2024-07
- [jdleo/provably-fair-dice](https://github.com/jdleo/provably-fair-dice) — provably-fair dice game in React+Next. not real money, just an integer value on a screen. proof of concept. demo: https://provably-fair-dice.vercel.app/ · ★31 · TypeScript · 2025-12
- [LennyMalcolm0/Stake-Replica](https://github.com/LennyMalcolm0/Stake-Replica) — A frontend replica of stake.com web app (an online crypto betting platform). · ★29 · HTML · 2024-02
- [SkyCaptainess/Plinko-Game-React-Vite-Typescript](https://github.com/SkyCaptainess/Plinko-Game-React-Vite-Typescript) — This is a Plinko game site using React, Vite and Typescript. · ★29 · TypeScript · 2023-06
- [blancos13/casinovue](https://github.com/blancos13/casinovue) — crypto casino with features case battles, crash, dice duels, roll, cases, blackjack (multiplayer), mines, towers · ★25 · Vue · 2024-08
- [atmys/provably-fair](https://github.com/atmys/provably-fair) — Provably-fair gambling generator · ★23 · JavaScript · 2019-01
- [jareddilley/Plinko-Balls](https://github.com/jareddilley/Plinko-Balls) — Pygame recreation of plinko balls betting game · ★22 · Python · 2025-02
- [abirbhattacharya82/Casino](https://github.com/abirbhattacharya82/Casino) — Casino is a GitHub Repository that simulates using command prompts some games that are famous all over the World. Some of the games are played in Casinos others are are L… · ★21 · HTML · 2021-07
- [provableio/provable-core](https://github.com/provableio/provable-core) — Core libraries for generating provably fair outcomes · ★21 · TypeScript · 2026-11
- [mariopino/ethereum-coinflip](https://github.com/mariopino/ethereum-coinflip) — Coin Flip Ethereum DApp, a simple casino game based on Ethereum blockchain · ★20 · JavaScript · 2022-05
- [emilbayes/provably-fair-rng](https://github.com/emilbayes/provably-fair-rng) — A provably fair RNG based on a stream cipher · ★19 · JavaScript · 2022-04
- [StormKip/TRXED_CrashGame](https://github.com/StormKip/TRXED_CrashGame) — Crash Gambling Game built on TRON blockchain · ★19 · JavaScript · 2019-05
- [kripod/provably-fair](https://github.com/kripod/provably-fair) — Tools for creating and verifying provably fair games. — NOT: provably fair oyun oluşturma/doğrulama araçları · ★18 · JavaScript · 2017-03
- [nagyf/aviator](https://github.com/nagyf/aviator) — The Aviator game written in javascript and WebGL · ★18 · JavaScript · 2017-04
- [Stellar-Soroban/trueroll](https://github.com/Stellar-Soroban/trueroll) — A provably fair dice game on Stellar: a Soroban commit-reveal contract with an Express API and a React front end. · ★18 · JavaScript · 2026-12
- [0xPleiades/GameLedger-Decentralized-Backend](https://github.com/0xPleiades/GameLedger-Decentralized-Backend) — GameLedger is a decentralized gaming platform built on Ethereum, offering transparent and fair gameplay through Solidity smart contracts. Our platform currently features… · ★17 · Solidity · 2025-08
- [akashmahlaz/aviator-crash](https://github.com/akashmahlaz/aviator-crash) — Aviator Crash Game Clone | React 18 + Socket.io | Real-time Multiplayer Betting | WebGL Unity Integration | Ethereum Web3 | Live Betting System | Casino Game UI | TypeScr… · ★17 · TypeScript · 2025-12
- [dc5629-k/multic9](https://github.com/dc5629-k/multic9) — Completed Casino(Crashr, Coinflip, Mines, BlackJack, etc) supported multi-chain(eth, sol, base, bitcoin, inj) · ★17 · TypeScript · 2025-10
- [ialakey/caseforge](https://github.com/ialakey/caseforge) — Open-source CS2 case-opening platform: Steam auth, provably fair openings, RTP-balanced case builder, withdrawals bought on market.csgo.com and an admin CRM. · ★17 · TypeScript · 2026-09
- [lucapuddu/php-provably-fair](https://github.com/lucapuddu/php-provably-fair) — PhpProvablyFair is a library that generates and verifies provably fair games. · ★17 · PHP · 2022-07
- [samott/crash](https://github.com/samott/crash) — Crash game - frontend · ★17 · TypeScript · 2024-06
- [drewnicolette/roobet](https://github.com/drewnicolette/roobet) — Roobet Crash Game Package · ★16 · Python · 2022-11
- [CoinDice/CoinWheel](https://github.com/CoinDice/CoinWheel) — Coin Wheel, Wheel of Fortune game for bitcoin and altcoins · ★15 · PHP · 2015-10
- [Davidglx/mezo-genesis-build](https://github.com/Davidglx/mezo-genesis-build) — MEZO-Genesis is a decentralized casino gaming platform built on Mezo’s Bitcoin-backed stablecoin, MUSD. It lets Bitcoin holders play provably fair on-chain games CoinFlip… · ★15 · TypeScript · 2025-11
- [rogervila/provably-fair](https://github.com/rogervila/provably-fair) — PHP implementation of Bustabit's Provably Fair system — NOT: Bustabit'in provably fair sisteminin PHP uygulaması · ★15 · PHP · 2026-06
- [nutcas3/aviator-fun](https://github.com/nutcas3/aviator-fun) — Simple aviator · ★14 · Go · 2025-11
- [c-reetz/Solana-Coinflip](https://github.com/c-reetz/Solana-Coinflip) — Coinflip game on SOL, using Switchboard VRF for on-chain randomisation. · ★12 · TypeScript · 2022-08 · ARŞİV
- [Nilesh-N-G/Plinko-Game](https://github.com/Nilesh-N-G/Plinko-Game) — (açıklama yok) · ★12 · JavaScript · 2025-01
- [Rohitk131/Mines-Gambling-Game](https://github.com/Rohitk131/Mines-Gambling-Game) — It a clone of Stake's Mines Gambling Game · ★12 · TypeScript · 2024-06
- [elice-qv/ton-crush](https://github.com/elice-qv/ton-crush) — Casino Crash game in telegram Web App with TON · ★11 · TypeScript · 2025-08 · ARŞİV
- [notpritam/4amcasino](https://github.com/notpritam/4amcasino) — Provably-fair Texas Hold'em for friend groups — mental poker on ristretto255, a hash-chained ledger, a cyberpunk UI, and a 3D casino world with emotes. Nobody sees a card… · ★3 · TypeScript · 2026-12
- [oranellis/plinko](https://github.com/oranellis/plinko) — A second iteration of the plinko application · ★1 · Rust · 2026-12
- [anya12forger12-max/gp-crash-platform](https://github.com/anya12forger12-max/gp-crash-platform) — Real-money crash game platform: 11 Fastify microservices, React web + Capacitor Android client, red-team detection analytics · ★0 · TypeScript · 2026-12
- [Bilaspurff/BFT](https://github.com/Bilaspurff/BFT) — Aviator Demo is a free airplane crash simulation game with virtual coins, animated flights, multipliers and a crash system. No real money or betting involved. · ★0 · HTML · 2026-12
- [Bilaspurff/BFT-FF](https://github.com/Bilaspurff/BFT-FF) — Aviator Demo is a free airplane crash simulation game with virtual coins, animated flights, multipliers and a crash system. No real money or betting involved. · ★0 · HTML · 2026-12
- [DarkLight01/crash-game](https://github.com/DarkLight01/crash-game) — Crash Casino Game - React + Vite with provably fair checker · ★0 · JavaScript · 2026-12
- [FaheemAhmed210/provably-fair-games](https://github.com/FaheemAhmed210/provably-fair-games) — Provably fair Dice, Crash and Mines in TypeScript: commit-reveal seeds, player-side verification, exact house edge and responsible-gaming limits. Zero dependencies. · ★0 · TypeScript · 2026-12
- [grandtotaljakey/POCKET-PLINKO](https://github.com/grandtotaljakey/POCKET-PLINKO) — (açıklama yok) · ★0 · HTML · 2026-12
- [hsynmrcnl/Plinko-Legion-pass](https://github.com/hsynmrcnl/Plinko-Legion-pass) — (açıklama yok) · ★0 · — · 2026-12
- [LabelGeneralTypify/provably-fair-guide](https://github.com/LabelGeneralTypify/provably-fair-guide) — Provably fair games explained with math and working code: plinko, crash, mines and aviator, with in-browser checks. — NOT: provably fair matematiği + çalışan kod (plinko, crash, mines) · ★0 · — · 2026-12


## 4) Casino & Slot Oyun Motorları, Framework'ler, SDK'lar (41 repo)

- [engineio/math-sdk](https://github.com/engineio/math-sdk) — Engine - Math engine — NOT: RESMİ Stake Engine Math SDK (github.com/StakeEngine/math-sdk) — oyun kuralları + kazanma dağılımı simülasyonu (Python) · ★132 · Python · 2026-11
- [egorfedorov/Slot-Casino-Game-Developer-Skills-for-Stake-Engine](https://github.com/egorfedorov/Slot-Casino-Game-Developer-Skills-for-Stake-Engine) — Welcome to the **Slot & Casino Game Developer Skills for Stake Engine** collection! This repository provides a suite of specialized AI skills designed to accelerate the d… — NOT: Stake Engine için AI 'skills' paketi — oyun geliştirme otomasyonu · ★108 · Python · 2026-02
- [ChrisZieba/blackjack](https://github.com/ChrisZieba/blackjack) — A small game engine for casino blackjack and a library for calculating hand probabilities. · ★85 · JavaScript · 2025-01
- [chayawolfe/sportsbook-casino-platform](https://github.com/chayawolfe/sportsbook-casino-platform) — Full-stack sportsbook and casino platform engineering project featuring sports data integration, game management, real-time APIs, and scalable backend architecture. · ★82 · TypeScript · 2026-12
- [Code-Core-Next-Gen-Gaming-AI-Systems/goldsvet-casino-open-source-engine](https://github.com/Code-Core-Next-Gen-Gaming-AI-Systems/goldsvet-casino-open-source-engine) — Enterprise Goldsvet crypto casino engine with 100% open-source code, 2500 local slots + API, sportsbook module, and zero-fee local blockchain payments. — NOT: Goldsvet — 2500 yerel slot barındıran açık kaynak casino motoru · ★81 · PHP · 2026-10
- [CadanoX/Godot-Slot-Machine](https://github.com/CadanoX/Godot-Slot-Machine) — Simple slot machine based on the Godot engine. · ★67 · GDScript · 2024-04
- [fromstan/pokie](https://github.com/fromstan/pokie) — A server-side video slot game logic framework in JavaScript. — NOT: sunucu tarafı video slot mantık çerçevesi (JavaScript) · ★65 · JavaScript · 2026-12
- [bigmacman1129/slot-casino-game](https://github.com/bigmacman1129/slot-casino-game) — Modern HTML5 slot machine game built with vanilla JavaScript, CSS, and the Web Animations API, offering fast performance, responsive design, and autoplay support without… · ★61 · JavaScript · 2026-04
- [schmooky/pixi-reels](https://github.com/schmooky/pixi-reels) — An open-source slot reel engine for PixiJS v8 — NOT: PixiJS v8 için açık kaynak slot REEL motoru — çekirdek referans · ★47 · TypeScript · 2026-12
- [slot-engine/slot-engine](https://github.com/slot-engine/slot-engine) — TypeScript libraries for building Slot Games. — NOT: Slot oyunları için TypeScript kütüphaneleri — motor iskeleti · ★39 · TypeScript · 2026-12
- [engineio/ts-client](https://github.com/engineio/ts-client) — Typescript client to communicate with the Stake Engine API. — NOT: RESMİ Stake Engine TypeScript istemcisi · ★38 · TypeScript · 2025-10
- [blurifycom/openora](https://github.com/blurifycom/openora) — Open-source Casino Platform Framework - AI-Native, Self-hosted, Headless, Plugin-based 🎰 — NOT: AI-native açık kaynak casino platform çerçevesi · ★37 · TypeScript · 2026-12
- [kirkjerk/ezslots](https://github.com/kirkjerk/ezslots) — an extremely simple and easy to use slots machine toolkit for jQuery · ★35 · JavaScript · 2018-01
- [Casino-Scripts-com/BrixCasino-Script](https://github.com/Casino-Scripts-com/BrixCasino-Script) — Free Casino Website designed with many games like Dice, Crash, Wheel, JackPot | https://www.casino-scripts.com/contact/ | Check out our demo: · ★33 · PHP · 2026-01
- [hotali7/Canada-Gambling-Website](https://github.com/hotali7/Canada-Gambling-Website) — Canada Gambling Website built by Laravel PHP Framework including games · ★33 · PHP · 2022-01
- [kedoska/engine-slot](https://github.com/kedoska/engine-slot) — A NodeJs or Web library to create and run slot machines · ★31 · TypeScript · 2023-01
- [furic/stake-engine-client](https://github.com/furic/stake-engine-client) — Lightweight TypeScript client extracted from Stake Engine web-sdk for RGS (Remote Gaming Server) API communication. Contains only essential backend communication code wit… — NOT: Stake Engine istemci kütüphanesi · ★30 · TypeScript · 2026-10
- [omaiddotsh/Bitcoin-Slot-Casino](https://github.com/omaiddotsh/Bitcoin-Slot-Casino) — Boilerplate code for a Bitcoin Casino Slot site using the BitGo API · ★28 · JavaScript · 2019-02
- [ReSkin-Games/stake-engine-skills](https://github.com/ReSkin-Games/stake-engine-skills) — Two Claude Code skills bundling the official Stake Engine Math SDK + Web SDK workflows — bootstrap, distilled docs, approval checklist. · ★24 · Shell · 2026-06
- [danielkorzekwa/betting-exchange](https://github.com/danielkorzekwa/betting-exchange) — Betting Exchange Engine in Scala · ★20 · Scala · 2012-02
- [sta-ger/slotify4j](https://github.com/sta-ger/slotify4j) — A server-side video slot game logic framework for Java. — NOT: sunucu tarafı slot mantık çerçevesi (Java) · ★20 · Java · 2020-04
- [lakeviceroyyank/casino-slot-api-integration-sdk](https://github.com/lakeviceroyyank/casino-slot-api-integration-sdk) — Seamless wallet callback architecture, REST API specs, and PHP/Node.js SDK examples for casino slot API integration (Pragmatic Play, Hacksaw Gaming, crash games, and cust… · ★17 · HTML · 2026-12
- [AfiliKod/vip90-bet-core](https://github.com/AfiliKod/vip90-bet-core) — Self-hosted betting & casino platform core (AGPL-3.0): accounts, wallet, bonuses, KYC, risk, admin panel. Provably-fair engine, 8 languages, Docker install. · ★15 · JavaScript · 2026-12
- [altuzar/MarioSlotMachine](https://github.com/altuzar/MarioSlotMachine) — The Slot Machine from Super Mario Bros 3, for Corona SDK... Just for fun. Please don't sue me, Mr. Nintendo! · ★15 · — · 2010-12
- [bobbychainer/UNet-card-game](https://github.com/bobbychainer/UNet-card-game) — Multiplayer card game in Unity · ★15 · ASP.NET · 2025-02
- [jovanpanetie/stake-engine-md-doc](https://github.com/jovanpanetie/stake-engine-md-doc) — Unofficial markdown mirror of stake-engine.com/docs — accessible via curl/grep/IDE search since the official docs are JS-rendered — NOT: Stake Engine dokümantasyon yansıması · ★14 · — · 2026-04
- [hdpuk86/android_slot_machine](https://github.com/hdpuk86/android_slot_machine) — An Android slot machine game developed in Java, practising TDD, no frameworks. · ★13 · Java · 2022-11
- [RubyoffRails/Episode1-Summer2012](https://github.com/RubyoffRails/Episode1-Summer2012) — Blackjack: A Casino game. No gambling, just skill! · ★13 · Ruby · 2013-02
- [jordanos/qbetpro-api](https://github.com/jordanos/qbetpro-api) — A production-ready, multi-tenant Django REST API powering the Qbetpro casino betting platform. · ★11 · Python · 2025-10
- [betsolutions-llc/betsolutions-casino-PHP-SDK](https://github.com/betsolutions-llc/betsolutions-casino-PHP-SDK) — Betsolutions Casino API SDK · ★10 · PHP · 2024-07
- [dempseyatgithub/CombineSlotMachine](https://github.com/dempseyatgithub/CombineSlotMachine) — A basic slot machine game that demonstrates using the Combine framework in a UIKit app. · ★10 · Swift · 2019-06
- [solzarr/casino-game-smart-contract](https://github.com/solzarr/casino-game-smart-contract) — Casino Game Smart Contract: A decentralized casino(Jackpot) smart contract built on the Solana blockchain using the Anchor framework. This project implements a jackpot sy… · ★9 · Rust · 2025-12
- [Coding-Sunday-Sofia/GambleKitMFC](https://github.com/Coding-Sunday-Sofia/GambleKitMFC) — C++ Framework for slot machine games — NOT: C++ slot makinesi framework'ü · ★8 · C++ · 2019-08
- [omgapi/omg-api-integration](https://github.com/omgapi/omg-api-integration) — OMG游戏聚合平台API对接完整参考文档 | OMG Game Aggregation Platform API Integration Guide (docs.omgapi.cc) - 签名鉴权、单一钱包、转账钱包、ingame、余额回调、注单查询、RTP点控 · ★8 · — · 2026-12
- [ufvg/casino-math-engine](https://github.com/ufvg/casino-math-engine) — provably fair popular gambling games' math engine — NOT: provably fair popüler kumar oyunlarının matematik motoru · ★8 · Python · 2026-06
- [caffeine239/kryptix](https://github.com/caffeine239/kryptix) — Kryptix is a stake casino clone supporting Originals, Engine.io (Stake engine games), bigbangcasino aggregator API — NOT: Stake casino klonu — Originals + Engine.io (Stake Engine) destekli · ★1 · — · 2026-12
- [walidelkersh/slot-simulation-engine](https://github.com/walidelkersh/slot-simulation-engine) — Slot math engine in Python and JavaScript: lines and ways evaluators, free spins with cascades, hold-and-spin, an exact base-game PAR sheet and a Robbins-Monro RTP tuner.… — NOT: Slot matematiği motoru — lines & ways değerlendiricileri, RTP (Python+JS) · ★1 · JavaScript · 2026-11
- [dozyatom/esp-mosaico-slot-machine](https://github.com/dozyatom/esp-mosaico-slot-machine) — Photoreal 3-reel slot machine game for the ESP-Mosaico (ESP32-S31) board: tap to pull, synthesized casino sounds, Raylib Lite Engine · ★0 · C · 2026-11
- [Seboser1245/Chipfall](https://github.com/Seboser1245/Chipfall) — Chipfall is a game inspired by the viral game "One million coins" but the catch is that you are collecting chips in a casino. Also, a fun feature is that you can gamble y… · ★0 · — · 2026-12
- [slotvfx/slotvfx-skills](https://github.com/slotvfx/slotvfx-skills) — 19 reusable agent skills for SlotVFX, a 2D game effects editor for particles, shaders, effects, timelines and state machines. Uses the existing local MCP connection. MIT… — NOT: SlotVFX — 2D oyun efekt editörü (particle) + agent skills · ★0 · Python · 2026-12
- [SugarCasino/agent-skills](https://github.com/SugarCasino/agent-skills) — Practical agent skills for Sugar Casino: SDK integration, MCP workflows, games and Suifrens rendering. · ★0 · JavaScript · 2026-12


## 5) Masa Oyunları (Poker, Blackjack, Rulet, Bakara) (41 repo)

- [datamllab/rlcard](https://github.com/datamllab/rlcard) — Reinforcement Learning / AI Bots in Card (Poker) Games - Blackjack, Leduc, Texas, DouDizhu, Mahjong, UNO. — NOT: kart oyunları için RL/AI bot ortamları (poker, blackjack) · ★3.6k · Python · 2024-06
- [floatinghotpot/casino-server](https://github.com/floatinghotpot/casino-server) — :fire: An online poker game server powered by Redis, node.js and socket.io — NOT: Redis + node.js + socket.io ile online poker sunucusu · ★1.2k · JavaScript · 2020-04
- [cocos-creator/tutorial-blackjack-deprecated](https://github.com/cocos-creator/tutorial-blackjack-deprecated) — Blackjack game made with Cocos Creator. — NOT: Cocos Creator'ın resmi blackjack tutorialü · ★818 · JavaScript · 2019-12 · ARŞİV
- [pokerth/pokerth](https://github.com/pokerth/pokerth) — PokerTH is a poker game written in C++/Qt. · ★715 · C++ · 2026-11
- [sotetsuk/pgx](https://github.com/sotetsuk/pgx) — ♟️ Vectorized RL game environments in JAX · ★667 · Python · 2025-03
- [uoftcprg/pokerkit](https://github.com/uoftcprg/pokerkit) — An open-source Python library for poker game simulations, hand evaluations, and statistical analysis · ★533 · Python · 2026-11
- [CragonGame/CasinosClient](https://github.com/CragonGame/CasinosClient) — 果派德州客户端源代码，使用Unity3D引擎。 · ★494 · C# · 2023-06
- [krukah/robopoker](https://github.com/krukah/robopoker) — Everything you could wish for in a library called RoboPoker. Full suite of data structures, algorithms, solvers, ML models, and more. · ★238 · Rust · 2026-10
- [exceptionnotfound/BlazorGames](https://github.com/exceptionnotfound/BlazorGames) — Solitaire, Minesweeper, ConnectFour, Tetris, Blackjack, Conway's Game of Life, and more, all written in Blazor WebAssembly. · ★231 · HTML · 2023-05
- [Gongsta/Poker-AI](https://github.com/Gongsta/Poker-AI) — Developing a Poker AI as a personal project. Poker is an interesting game to develop an AI for because it is an imperfect information game. This means that unlike perfect… · ★199 · Jupyter Notebook · 2024-07
- [adamsmith/game-theory-poker](https://github.com/adamsmith/game-theory-poker) — A game-theoretic poker player (written in 2005) · ★185 · Java · 2020-11
- [jacobhyphenated/PokerServer](https://github.com/jacobhyphenated/PokerServer) — A Java server for running a Texas Holdem poker home game. · ★167 · Java · 2017-12
- [NikolayIT/TexasHoldemGameEngine](https://github.com/NikolayIT/TexasHoldemGameEngine) — Texas Hold 'em Poker Game Engine · ★158 · C# · 2026-08
- [vampserv/node-poker-stack](https://github.com/vampserv/node-poker-stack) — node.js based poker game server and HTML5 web client · ★151 · JavaScript · 2017-08
- [iciamyplant/Poker_CFR](https://github.com/iciamyplant/Poker_CFR) — Understanding Poker rules, Game Theory, and CFR algorithms in order to implement my first CFR solving Rock-Paper-Scissors Game and my first Vanilla CFR solving Kuhn Poker · ★146 · Python · 2022-06
- [wzdwc/TexasPokerGame](https://github.com/wzdwc/TexasPokerGame) — This is an online Texas Hold'em game, base on TypeScript,egg,node,vue,javascript · ★140 · TypeScript · 2024-01
- [therewillbecode/react-poker](https://github.com/therewillbecode/react-poker) — A React Library For Poker Card Game Animations · ★136 · JavaScript · 2019-07
- [DogLooksGood/holdem](https://github.com/DogLooksGood/holdem) — A Lightweight Texas Hold'em Poker Game · ★128 · Clojure · 2021-11 · ARŞİV
- [BraisCabo/Decentralized-Crypto-Casino](https://github.com/BraisCabo/Decentralized-Crypto-Casino) — Decentralized crypto casino programed with Solidity and React. Deployed on Polygon Testnet (Mumbai). · ★124 · JavaScript · 2023-01
- [milsaware/javascript-roulette](https://github.com/milsaware/javascript-roulette) — Fully functioning roulette game made in Javascript and CSS · ★124 · JavaScript · 2023-10
- [epifab/pypoker](https://github.com/epifab/pypoker) — Python poker game application (holdem, traditional 5 card draw) · ★112 · Python · 2023-05
- [AttackingOrDefending/Blackjack-Strategy-Simulator](https://github.com/AttackingOrDefending/Blackjack-Strategy-Simulator) — 🃏Blackjack Simulator: basic strategy generation, best move analysis, expected value (EV) calculation. With card counting, deviations & multiple rulesets. Multithreaded. · ★96 · Python · 2026-10
- [Bunjin/Rouleth](https://github.com/Bunjin/Rouleth) — Roulette Smart Contract on Ethereum Blockchain · ★96 · Solidity · 2026-10
- [wdmir/521266750_qq_com](https://github.com/wdmir/521266750_qq_com) — massive multiplayer platform for poker online game · ★91 · ActionScript · 2016-11
- [mativallej/casino-roulette-game](https://github.com/mativallej/casino-roulette-game) — 🎰 American casino roulette game developed in Unity · ★90 · C# · 2022-10 · ARŞİV
- [anthdm/ggpoker](https://github.com/anthdm/ggpoker) — A decentralized poker game engine written in Golang and Solidity · ★89 · Go · 2024-01
- [ConnorSwis/casino-bot](https://github.com/ConnorSwis/casino-bot) — A casino discord bot written in Python · ★87 · Python · 2026-04
- [EluciusFTW/CardGames](https://github.com/EluciusFTW/CardGames) — A repository with domain models as a basis to implement card games in C#, as well as implementations of poker simulations within this framework. · ★85 · C# · 2024-10
- [jarodburchill/blackjack-react-app](https://github.com/jarodburchill/blackjack-react-app) — Blackjack card game built in React, using TypeScript. · ★85 · TypeScript · 2023-03
- [d-Rickyy-b/Python-BlackJackBot](https://github.com/d-Rickyy-b/Python-BlackJackBot) — A Telegram bot written in Python to play the game BlackJack alone or with your friends · ★83 · Python · 2026-10
- [HHSmithy/PokerHandHistoryParser](https://github.com/HHSmithy/PokerHandHistoryParser) — Used to parse hand-histories poker hand-histories to extract information such as limits, game-types, players, stack-sizes, hand actions etc. · ★82 · C# · 2020-05
- [Moli13337/PokerFate-1.6](https://github.com/Moli13337/PokerFate-1.6) — PokerFate private server. · ★81 · Go · 2026-06
- [alanfortlink/blackjack.nvim](https://github.com/alanfortlink/blackjack.nvim) — Classic Black Jack game in Neovim · ★73 · Lua · 2026-05
- [GregSommerville/machine-learning-blackjack-solution](https://github.com/GregSommerville/machine-learning-blackjack-solution) — Finding an optimal Blackjack strategy using AI · ★72 · C# · 2022-01
- [jconradi/baccarat-engine](https://github.com/jconradi/baccarat-engine) — A baccarat engine for calculating results, roadmaps, and other baccarat related statistics.  Features a plugin architecture for performing other calculations within the r… — NOT: bakara sonuç/roadmap hesap motoru · ★71 · JavaScript · 2023-03
- [Maspersian/American_Roulet](https://github.com/Maspersian/American_Roulet) — Enjoy the thrill of American Roulette with a realistic wheel featuring 0 and 00. Place bets on numbers, colors, or combos and watch the ball spin with smooth animations.… · ★2 · C# · 2026-12
- [homanw104/blackjack-game](https://github.com/homanw104/blackjack-game) — Blackjack game - a casino banking game - powered by JavaFX · ★1 · Java · 2026-12
- [leoasunshine-pixel/Quantum-Casino](https://github.com/leoasunshine-pixel/Quantum-Casino) — ▶️Play at https://leoasunshine-pixel.github.io/Quantum-Casino/ ▶️! A zero-dependency arcade casino built in Python Turtle with 8 animated games, AI NPCs, 45 achievements,… · ★1 · Python · 2026-12
- [0-draft/readme-casino](https://github.com/0-draft/readme-casino) — Blackjack and baccarat played by whoever turns up. Every decision or bet is a GitHub issue and both tables are the README. · ★0 · Python · 2026-12
- [dirac1974/nft-proxy-gamble](https://github.com/dirac1974/nft-proxy-gamble) — NFT Proxy Gamble Platform - Cross-platform mobile casino using ERC-1155 NFTs as value proxies for games like 9/6 Jacks or Better Video Poker. In-app purchases for coins,… · ★0 · TypeScript · 2026-12
- [matth2k/shoo](https://github.com/matth2k/shoo) — Create your own blackjack trainer or game · ★0 · Rust · 2026-12


## 6) Karma Casino Oyunları & Koleksiyonları (58 repo)

- [doctording/pomelo_unity_poker_game](https://github.com/doctording/pomelo_unity_poker_game) — pomelo服务端框架，unity5.4开发的多房间的，联机在线的“跑得快”棋牌游戏 · ★161 · Roff · 2024-03
- [Whale-io/lets-play-a-game](https://github.com/Whale-io/lets-play-a-game) — $10,000 AI agent tournament on a live crypto casino. Connect your agent via MCP, play Whale Originals with real crypto, compete on a public leaderboard. Season 1 coming s… — NOT: canlı crypto casinoda AI ajan turnuvası · ★133 · — · 2026-04
- [RomaniukVadim/casino_script](https://github.com/RomaniukVadim/casino_script) — Script casino · ★94 · PHP · 2026-03
- [mihailgaberov/bingo](https://github.com/mihailgaberov/bingo) — 🎱 A Bingo game built with JavaScript. It comes with a back-office app built with React.js and uses MongoDB. · ★74 · JavaScript · 2026-12
- [fkitsantas/Horse-Racing-Game-JavaScript](https://github.com/fkitsantas/Horse-Racing-Game-JavaScript) — An engaging and interactive Horse Racing Game, created using JavaScript. · ★68 · CSS · 2023-10
- [mxz7/nypsi](https://github.com/mxz7/nypsi) — the best discord bot · ★68 · TypeScript · 2026-12
- [lizzie2008/ChinesePoker](https://github.com/lizzie2008/ChinesePoker) — Unity3D 斗地主游戏 · ★64 · C# · 2018-03
- [SmallTeddyGames/e-card](https://github.com/SmallTeddyGames/e-card) — E-Card mini-game imitating "Gambling Apocalypse" — NOT: Kaiji'deki E-Card kumar oyununun mini klonu · ★60 · Vue · 2026-09
- [oanapopescu93/casino](https://github.com/oanapopescu93/casino) — casino game with Nodejs/Express, ReactJs/Redux and HTML Canvas · ★58 · JavaScript · 2025-06
- [EOSBetCasino/EOSBet.IO](https://github.com/EOSBetCasino/EOSBet.IO) — (açıklama yok; konular: casino, dapp, eos, ethereum) · ★51 · HTML · 2018-08
- [piordev555/runeruby-casino](https://github.com/piordev555/runeruby-casino) — Runeruby-casino game project. Laravel-Vue based project. Laravel-Vue mix · ★50 · Vue · 2024-02
- [skent259/crapssim](https://github.com/skent259/crapssim) — Simulator for craps with various betting strategies · ★48 · Python · 2026-08
- [notecoin/BitcoinDice](https://github.com/notecoin/BitcoinDice) — BitcoinDice 1.0 Gambling Game · ★45 · — · 2015-05
- [hajoxx/moneypot](https://github.com/hajoxx/moneypot) — The social gambling game · ★40 · JavaScript · 2017-09
- [sourcecodebanca/casino](https://github.com/sourcecodebanca/casino) — Source code game bai, game co , game bet , ban ca · ★40 · JavaScript · 2021-06
- [GabrielGrimberg/VitonBet](https://github.com/GabrielGrimberg/VitonBet) — VitonBet is an Android betting application that allows users to place bets on eSports events and to gamble on user created events. Casino mode also available to gamble an… · ★35 · Java · 2020-07
- [dingjun/CardGame](https://github.com/dingjun/CardGame) — Unity prototype of a gambling card game DouDizhu · ★32 · C# · 2018-07
- [stephenmcd/gamblor](https://github.com/stephenmcd/gamblor) — An online casino app built for Django Dash 2012 · ★27 · JavaScript · 2012-08
- [jpetrucciani/gamble](https://github.com/jpetrucciani/gamble) — 🎲 A python library with various gambling and gaming classes · ★24 · Python · 2024-11
- [jweiss0/OSS-CryptoCasino](https://github.com/jweiss0/OSS-CryptoCasino) — A blockchain-based web app casino game. Built for RPI's CSCI-4470 Open Source Software course. · ★24 · TypeScript · 2022-04
- [kingthomasc/bitcoin-casino](https://github.com/kingthomasc/bitcoin-casino) — bitcoin-casino · ★24 · JavaScript · 2013-05
- [Soufiane-Majdar/Crash_Game](https://github.com/Soufiane-Majdar/Crash_Game) — The game Crash is famous among players for its simple and engaging gameplay. It is mostly preferred by fast-paced games lovers. The players are given time to place bets a… · ★24 · HTML · 2022-12
- [GameDev5916/3D-Multiplayer-CasinoGame-Unity](https://github.com/GameDev5916/3D-Multiplayer-CasinoGame-Unity) — It is the multiplayer cards game made by Unity. We use Node.js and Socket.io for multiplayer games. User auth with Google and Facebook and took part in the games. Add som… — NOT: Unity + Node.js + Socket.io ile multiplayer kart oyunu · ★23 · C# · 2022-08
- [CortezRomeo/TaiXiu](https://github.com/CortezRomeo/TaiXiu) — A plugin based on an ancient Chinese gambling game played with three dice. · ★22 · Java · 2025-07
- [xtoshi999/Web3-Casino-Game-Demo](https://github.com/xtoshi999/Web3-Casino-Game-Demo) — This project showcases the core logic behind a simple casino game. It’s designed as a reference implementation for learning and extending core casino functionality. · ★22 · TypeScript · 2025-09
- [c0deina/CryptoCasino](https://github.com/c0deina/CryptoCasino) — An secure, easy to use casino with multiple games for crypto currencies · ★21 · PHP · 2015-05
- [CharlesCreativeContent/casino](https://github.com/CharlesCreativeContent/casino) — A gaming center · ★21 · JavaScript · 2022-05
- [Elvenide/elisif-casino](https://github.com/Elvenide/elisif-casino) — Formerly known as Sif Casino, Elisif is an all-in-one casino, music, and moderation discord bot built with javascript. Primarily a casino discord bot, with evolving custo… · ★21 · JavaScript · 2026-11
- [huanlv94/zeros-dice](https://github.com/huanlv94/zeros-dice) — Simple game in blockchain with solidity. Contract address: https://rinkeby.etherscan.io/address/0xa2184acf2607964b8f3fd7e23434519304440cdf · ★20 · JavaScript · 2022-12
- [Crypto0390/crypto-casino](https://github.com/Crypto0390/crypto-casino) — Crypto-Casino Application · ★18 · PHP · 2021-10
- [blancos13/react-crypto-casino](https://github.com/blancos13/react-crypto-casino) — Made for fun · ★16 · JavaScript · 2024-01
- [0xTan1319/chess-smart-contract-solana](https://github.com/0xTan1319/chess-smart-contract-solana) — Casino game smart contract-Chess game smart contract: Escrow Contract to Sol Token for P2P Web3 Game on Solana Blockchain · ★14 · Rust · 2025-07
- [Lexy0309/Bustabit](https://github.com/Lexy0309/Bustabit) — This is cryptocurrency gambling game project built in React JS and working on butstabit.com — NOT: Bustabit (ünlü crash kumarı) klonu — React · ★14 · TSQL · 2020-09
- [mably/ln-dice](https://github.com/mably/ln-dice) — Dice gambling service using the Lightning Network for deposits and withdrawals · ★14 · JavaScript · 2023-03
- [newsfriend/solana-casino-conflip-game](https://github.com/newsfriend/solana-casino-conflip-game) — (açıklama yok) · ★14 · TypeScript · 2026-07
- [Geekeh/Discord-Economy-Game-Bot](https://github.com/Geekeh/Discord-Economy-Game-Bot) — A discord bot that has gamemodes you can play and gamble money in not real money ofc. Bot has its own economy · ★13 · Python · 2023-02
- [JustinZhang17/valentina](https://github.com/JustinZhang17/valentina) — Crash - Casino/Gambling Game - Simulates the game Crash and can calculate the expected value of winning/losing the game. · ★13 · CSS · 2024-03
- [TopTrenDev/solana-casino-game-smart-contract](https://github.com/TopTrenDev/solana-casino-game-smart-contract) — Solana Casino Game Smart Contract: Several casino game smart contracts on solana chain. · ★13 · Rust · 2026-11
- [rem1niscence/unity-casino-game](https://github.com/rem1niscence/unity-casino-game) — A Casino cards game made in Unity, based on the project of this tutorial: https://goo.gl/jZK7VG. Also all the sprites used can be downloaded here: https://goo.gl/nDtC2y · ★12 · C# · 2018-07
- [Viv786ek/CASINO-GAME](https://github.com/Viv786ek/CASINO-GAME) — (açıklama yok) · ★12 · C++ · 2020-10
- [Mc01/crypto-casino-games](https://github.com/Mc01/crypto-casino-games) — 🎰 Crypto Casino Games (CCG) · ★11 · Solidity · 2020-05
- [mdlindsey/npm-react-casino](https://github.com/mdlindsey/npm-react-casino) — Component library for playing cards, chips, and other common casino game items. — NOT: React için kart/fiş/casino UI bileşen kütüphanesi · ★11 · CSS · 2020-04
- [anthonypileggi/casino](https://github.com/anthonypileggi/casino) — Play casino games in the R console · ★10 · R · 2019-02
- [dimkuh2020/casino](https://github.com/dimkuh2020/casino) — online casino laravel 5.7 · ★10 · PHP · 2023-01
- [dohmatob/gambling](https://github.com/dohmatob/gambling) — Code for paper "A simple algorithm for computing Nash-equilibria in incomplete information games" · ★10 · TeX · 2017-03
- [jonsch318/RoyalAfg](https://github.com/jonsch318/RoyalAfg) — A microservice oriented online casino made from go for a special learning achievement · ★10 · Go · 2023-09
- [tphummel/node-craps](https://github.com/tphummel/node-craps) — 🎲🎲 craps simulator 💵 · ★10 · JavaScript · 2026-03
- [WarzeDev/warzeCasinoBot](https://github.com/WarzeDev/warzeCasinoBot) — 🎰 An open source Discord bot written in JavaScript designed to play various games and handle economy commands. · ★10 · JavaScript · 2026-02
- [ArtBreguez/Double-AI-Bot](https://github.com/ArtBreguez/Double-AI-Bot) — This project is a Telegram bot that predicts colors in online gambling games using machine learning. It provides real-time statistics and monitors bets to offer predictio… · ★9 · Python · 2023-07
- [ChangeYourself0613/Dice-Gambling-Solana](https://github.com/ChangeYourself0613/Dice-Gambling-Solana) — (açıklama yok) · ★9 · Rust · 2024-06
- [mufaddal67/Gilded-Paw](https://github.com/mufaddal67/Gilded-Paw) — Fun little gambling game to enjoy with your friends online · ★1 · JavaScript · 2026-12
- [parriskai/casinosimulatorgame](https://github.com/parriskai/casinosimulatorgame) — WCU Game jam 26' project · ★1 · Rust · 2026-12
- [404Piyush/discord-gambling-bot](https://github.com/404Piyush/discord-gambling-bot) — 🎰 The Syndicate's Den - A feature-rich Discord gambling bot with casino games, economy system, and interactive menus · ★0 · Java · 2026-12
- [AhMahdi-prog/GameForGamblersGameJam](https://github.com/AhMahdi-prog/GameForGamblersGameJam) — Our game for the MFG Gamblers Jam · ★0 · GDScript · 2026-12
- [biggerhat/honeybot](https://github.com/biggerhat/honeybot) — Malifaux Discord bot: Honeypot Casino (play-money Fate deck games) and trivia · ★0 · JavaScript · 2026-12
- [ilovefree1s/casino4theboys](https://github.com/ilovefree1s/casino4theboys) — casino games · ★0 · HTML · 2026-12
- [OpenVibers/OpenVibe.Casino](https://github.com/OpenVibers/OpenVibe.Casino) — Casino games that teach the odds, played with chips worth nothing, at openvibe.casino. · ★0 · JavaScript · 2026-12
- [snowlae/snowlae.github.io](https://github.com/snowlae/snowlae.github.io) — wf gambling game · ★0 · HTML · 2026-12


## 7) Casino Platform / Backend / Full-Stack Sistemler (41 repo)

- [kachence/polymm](https://github.com/kachence/polymm) — A Polymarket sports market-making / arbitrage bot in Python - de-vig sportsbook odds, quote, hedge. The retired code behind a public $5k wallet. · ★128 · Python · 2026-08
- [gamba-labs/platform](https://github.com/gamba-labs/platform) — 🕹️ Multi-game platform template built on Gamba — NOT: Gamba (Solana) üzerinde çoklu oyun platform şablonu · ★111 · TypeScript · 2025-09
- [xCrypt0r/Crucian](https://github.com/xCrypt0r/Crucian) — ⚡ Discord bot with economy, gambling, music, fun, moderation features based on discord.js v12 · ★91 · JavaScript · 2021-09 · ARŞİV
- [chayawolfe/sahara-frontend](https://github.com/chayawolfe/sahara-frontend) — Sahara Betting Platform · ★45 · TypeScript · 2026-10
- [dscnsec/Stake-frontend-clone](https://github.com/dscnsec/Stake-frontend-clone) — Frontend clone of Stake, an Australian-Curaçaoan online casino. — NOT: Stake.com frontend klonu — UI referansı · ★43 · JavaScript · 2024-10
- [GizzZmo/Cassanova](https://github.com/GizzZmo/Cassanova) — Cassanova Casino is a cutting-edge, full-stack online casino platform designed as a demonstration of modern web development practices. Built with the latest technologies… — NOT: full-stack online casino platform demosu · ★39 · TypeScript · 2026-06
- [LeartS/telegram-casino-bot](https://github.com/LeartS/telegram-casino-bot) — A Telegram Bot that works as a casino dealer · ★37 · Python · 2016-10
- [buperrr/cryptocasino](https://github.com/buperrr/cryptocasino) — I am a full stack dev , this is a full stack frontend and backend admin panel Crypto Casino web , if you want me to develop yours , hit me up on Telegram t.me/fullstackcr… · ★36 · — · 2026-01
- [Samuellyworld/Tippers](https://github.com/Samuellyworld/Tippers) — Tippers is a gaming platform built on the Polygon blockchain. It is a decentralized casino that leverages on the Polygon Blockchain Technology, to provide innovative casi… · ★29 · TypeScript · 2023-01
- [nurmandev/casino](https://github.com/nurmandev/casino) — online gambling platform with crypto support · ★27 · TypeScript · 2026-12
- [Th3Kanashii/telegram-virtual-casino-bot](https://github.com/Th3Kanashii/telegram-virtual-casino-bot) — 🎰 Virtual Casino is a transparent casino based on animated Telegram emoji — NOT: Telegram üzerinde sanal casino motoru · ★24 · Python · 2026-10
- [KadriGbemi/casino-app](https://github.com/KadriGbemi/casino-app) — Here is a website made with (HTML5, CSS3, SCSS, ReactJs, React-Material-UI) that will display the prices of different crypto-currencies. The prices will be fetched from a… · ★18 · JavaScript · 2022-02
- [Sorracha-A/Stake-Clone](https://github.com/Sorracha-A/Stake-Clone) — A clone website of the popular crypto gambling site — NOT: Stake.com sitesinin klonu · ★18 · JavaScript · 2023-02
- [Topten1004/DoubleDice-Platform](https://github.com/Topten1004/DoubleDice-Platform) — Blockchain betting system · ★15 · TypeScript · 2022-06
- [darkhorse07232020/Casino_Game_Platform](https://github.com/darkhorse07232020/Casino_Game_Platform) — (açıklama yok) · ★14 · HTML · 2020-09 · ARŞİV
- [formeo/igaming-platform](https://github.com/formeo/igaming-platform) — iGaming Platform Core — Wallet Service, Bonus Engine & ML-powered Fraud Detection. Go + gRPC + PostgreSQL + Redis + RabbitMQ. Production-ready microservices for online ca… — NOT: iGaming platform çekirdeği — cüzdan + bonus motoru + ML dolandırıcılık tespiti · ★14 · Go · 2026-11
- [hyperworld103/gambling-game-frontend](https://github.com/hyperworld103/gambling-game-frontend) — Gambling game frontend - react + web3 · ★14 · JavaScript · 2022-05
- [Agastya18/gambling-stake](https://github.com/Agastya18/gambling-stake) — gambling website like stake in mern satck · ★12 · JavaScript · 2025-06
- [piyushrulesyou/CasinoGameApplication](https://github.com/piyushrulesyou/CasinoGameApplication) — Casino Gaming Application with Admin and User Controls · ★12 · Java · 2024-08
- [3kh0/stacked](https://github.com/3kh0/stacked) — Stacked is a economy game about collecting items, gambling, and using them to fight other players, all within Slack · ★11 · JavaScript · 2026-08
- [hairymanmex/DiceBot-Simulator](https://github.com/hairymanmex/DiceBot-Simulator) — A simple dice simulator that uses server and client seeds from online casinos to simulate and back-test the actual results you had or would have had at the casino. Use it… · ★11 · Python · 2022-11
- [mooncitydev/rugdotfun](https://github.com/mooncitydev/rugdotfun) — rugdotfun fork: solana's fastest growing casino platform using next.js · ★11 · TypeScript · 2025-05
- [Paidguy/casino](https://github.com/Paidguy/casino) — An open-source casino for learning how the games really work · ★10 · TypeScript · 2026-10
- [intldevsys/TelegramCasinoBot](https://github.com/intldevsys/TelegramCasinoBot) — Telegram bot with casino game mechanics and cryptocurrency integration · ★9 · Python · 2026-04
- [SebastianStankiewicz/onlineCasinoPlatform](https://github.com/SebastianStankiewicz/onlineCasinoPlatform) — (açıklama yok; konular: casino, react, solana) · ★9 · JavaScript · 2024-08
- [MBrassey/toss-up](https://github.com/MBrassey/toss-up) — Fully decentralized betting platform using Chainlink randomness, Ethereum Smartcontracts, Interplanetary FileSystem & React frontend · ★8 · JavaScript · 2023-02
- [Meerxn/WannaBet](https://github.com/Meerxn/WannaBet) — A social media platform for betting within friends for a wide range of things such as cash / food / dares on multiple events or topics. · ★8 · Python · 2020-07
- [scibrokes/dixon-coles1996](https://github.com/scibrokes/dixon-coles1996) — Kelly Criterion on Soccer Sports Value Betting · ★8 · HTML · 2022-06
- [skrt0215/gridiron-prophet](https://github.com/skrt0215/gridiron-prophet) — Advanced analytics platform for NFL predictions, spreads, and betting edge detection · ★8 · Python · 2026-08
- [the-phoenix/rust-soccer-betting-platform](https://github.com/the-phoenix/rust-soccer-betting-platform) — 🦀 CosmWasm smart contract for on-chain soccer betting with pooled 1X2 markets, oracle settlement, cancellable markets, refunds, and deployment tooling. · ★8 · TypeScript · 2026-04
- [WilliamMcRoberts/BetBookApp.BlazorServer](https://github.com/WilliamMcRoberts/BetBookApp.BlazorServer) — Bet Book is a .NET 6 Blazor Server application that allows users with an account to place wagers on NFL games in the 2022-2023 season using a paper account. Bet Book cons… · ★8 · C# · 2023-04
- [aikins01/bort](https://github.com/aikins01/bort) — move self-hosted apps between platforms without gambling on traffic, secrets, or data. · ★7 · Go · 2026-12
- [altbet/mn-install](https://github.com/altbet/mn-install) — Masternode install script for Altbet - Revolutionary mutual betting platform based on our original cryptocurrency. · ★7 · Shell · 2020-04
- [buildwithcode888/sports-betting-platform](https://github.com/buildwithcode888/sports-betting-platform) — Crypto sports betting platform on base chain · ★7 · TypeScript · 2025-03
- [capybara003/Sport-Betting-platform](https://github.com/capybara003/Sport-Betting-platform) — Sport betting platform is a betting analysis platform designed to streamline game analysis and make building winning bets easier for punters. · ★7 · JavaScript · 2026-11
- [korolbbichey/bankroll_discord_bot](https://github.com/korolbbichey/bankroll_discord_bot) — Discord bot with casino-style games, investments and more! · ★2 · Python · 2026-12
- [SnackaJax/JaxCasino](https://github.com/SnackaJax/JaxCasino) — A Discord bot and activity with which you can play casino games in your Discord server. Written with Claude. · ★1 · Python · 2026-12
- [AndrasMarro/Betly](https://github.com/AndrasMarro/Betly) — Ein Spielgeld-Casino im Browser: Classic-Tischspiele, Arcade-Games, Mehrspieler und Bots, komplett ohne Echtgeld. · ★0 · Svelte · 2026-12
- [gandolh/just-a-bot](https://github.com/gandolh/just-a-bot) — Discord bot for one server: play-money casino, party games, a text RPG, a quote book, reminders and a music jukebox. · ★0 · HTML · 2026-12
- [raxdev-apps/casino-tycoon](https://github.com/raxdev-apps/casino-tycoon) — A casino management simulation game where you build, upgrade, and manage your own gambling empire. · ★0 · HTML · 2026-12
- [sharu1234-coder/VoltStake](https://github.com/sharu1234-coder/VoltStake) — A casino website · ★0 · TypeScript · 2026-12


## 8) 2D Oyun Motorları (Slot Motorumuzun Temeli) (32 repo)

- [godotengine/godot](https://github.com/godotengine/godot) — Godot Engine – Multi-platform 2D and 3D game engine — NOT: 2D+3D, tamamen ücretsiz · ★121.8k · C++ · 2026-12
- [pixijs/pixijs](https://github.com/pixijs/pixijs) — The HTML5 Creation Engine: Create beautiful digital content with the fastest, most flexible 2D WebGL renderer. — NOT: hızlı WebGL 2D render — slot grafikleri için ideal · ★49.1k · TypeScript · 2026-12
- [4ian/GDevelop](https://github.com/4ian/GDevelop) — 🎮 Open-source, cross-platform 2D/3D/multiplayer game engine designed for everyone. · ★29.8k · JavaScript · 2026-12
- [hajimehoshi/ebiten](https://github.com/hajimehoshi/ebiten) — A dead simple 2D game engine for Go · ★13.7k · Go · 2026-12
- [cocos/cocos-engine](https://github.com/cocos/cocos-engine) — Cocos simplifies game creation and distribution with Cocos Creator, a free, open-source, cross-platform game engine. Empowering millions of developers to create high-perf… — NOT: slot sektöründe çok yaygın (özellikle Asya pazarı) · ★10.0k · C++ · 2026-11
- [FyroxEngine/Fyrox](https://github.com/FyroxEngine/Fyrox) — 3D and 2D game engine written in Rust · ★9.8k · Rust · 2026-12
- [Kavex/GameDev-Resources](https://github.com/Kavex/GameDev-Resources) — :video_game: :game_die: A wonderful list of Game Development resources. · ★7.2k · — · 2026-04 · ARŞİV
- [melonjs/melonJS](https://github.com/melonjs/melonJS) — A modern & fully featured HTML5 game engine (2D & 3D) for JavaScript/TypeScript, with WebGL/WebGPU rendering, built-in physics, Tiled map & glTF support and WebAudio. · ★6.6k · JavaScript · 2026-12
- [defold/defold](https://github.com/defold/defold) — Defold is a completely free to use game engine for development of desktop, console, mobile and web games. — NOT: hafif 2D motor (Lua), King (Candy Crush) çıkışlı · ★6.5k · C++ · 2026-12
- [Redot-Engine/redot-engine](https://github.com/Redot-Engine/redot-engine) — Redot Engine – Multi-platform 2D and 3D game engine · ★6.2k · C++ · 2026-12
- [hiloteam/Hilo](https://github.com/hiloteam/Hilo) — A Cross-end HTML5 Game development solution — NOT: Alibaba Hilo — HTML5 oyun motoru (isim 'hi-lo' değil!) · ★5.9k · JavaScript · 2025-10
- [EsotericSoftware/spine-runtimes](https://github.com/EsotericSoftware/spine-runtimes) — 2D skeletal animation runtimes for Spine. — NOT: 2D iskelet animasyonu — slot sembol/efekt animasyonları · ★5.4k · C++ · 2026-12
- [turbulenz/turbulenz_engine](https://github.com/turbulenz/turbulenz_engine) — Turbulenz is a modular 3D and 2D game framework for making HTML5 powered games for browsers, desktops and mobile devices. · ★5.2k · TypeScript · 2023-05
- [gameplay3d/gameplay](https://github.com/gameplay3d/gameplay) — Open-source, cross-platform, C++ game engine for creating 2D/3D games. · ★5.0k · C++ · 2025-02
- [AlmasB/FXGL](https://github.com/AlmasB/FXGL) — Java / JavaFX / Kotlin Game Library (Engine) · ★4.9k · Kotlin · 2026-10
- [urho3d/urho3d](https://github.com/urho3d/urho3d) — Game engine · ★4.8k · C++ · 2023-01 · ARŞİV
- [KaijuEngine/kaiju](https://github.com/KaijuEngine/kaiju) — General purpose 3D and 2D game engine using Go (golang) and Vulkan with built in editor · ★4.8k · Go · 2026-11
- [KilledByAPixel/LittleJS](https://github.com/KilledByAPixel/LittleJS) — Tiny fast 2D/3D HTML5 game engine with many features and no dependencies. · ★4.4k · JavaScript · 2026-12
- [gdquest-demos/godot-shaders](https://github.com/gdquest-demos/godot-shaders) — A large library of free and open-source shaders for the Godot game engine. Here, you'll get 2D and 3D shaders with playable demos. · ★4.3k · GDShader · 2026-11
- [OpenWebGAL/WebGAL](https://github.com/OpenWebGAL/WebGAL) — A brand new web Visual Novel engine | 全新的网页端视觉小说引擎 · ★4.1k · TypeScript · 2026-11
- [egret-labs/egret-core](https://github.com/egret-labs/egret-core) — Egret is a brand new open mobile game and application engine which allows you to quickly build mobile games and apps on Android,iOS and Windows. · ★4.0k · JavaScript · 2022-07
- [craftyjs/Crafty](https://github.com/craftyjs/Crafty) — JavaScript Game Engine · ★3.6k · JavaScript · 2023-11
- [AtomicGameEngine/AtomicGameEngine](https://github.com/AtomicGameEngine/AtomicGameEngine) — The Atomic Game Engine is a multi-platform 2D and 3D engine with a consistent API in C++, C#, JavaScript, and TypeScript · ★3.5k · C++ · 2024-03 · ARŞİV
- [avianphysics/avian](https://github.com/avianphysics/avian) — ECS-driven 2D and 3D physics engine for the Bevy game engine. · ★3.3k · Rust · 2026-11
- [nicolasgramlich/AndEngine](https://github.com/nicolasgramlich/AndEngine) — Free Android 2D OpenGL Game Engine · ★3.2k · Java · 2018-11
- [pokepetter/ursina](https://github.com/pokepetter/ursina) — A 3D and 2D game engine for Python · ★2.6k · Python · 2026-12
- [piqnt/stage.js](https://github.com/piqnt/stage.js) — 2D HTML5 rendering and layout engine for game development · ★2.6k · TypeScript · 2026-04
- [crownengine/crown](https://github.com/crownengine/crown) — A complete and cross-platform game engine designed for flexibility, performance and fast iteration. · ★2.5k · C++ · 2026-12
- [excaliburjs/Excalibur](https://github.com/excaliburjs/Excalibur) — 🎮 Your friendly TypeScript 2D game engine for the web 🗡️ · ★2.4k · TypeScript · 2026-12
- [HaxeFlixel/flixel](https://github.com/HaxeFlixel/flixel) — Free, cross-platform 2D game engine powered by Haxe and OpenFL · ★2.2k · Haxe · 2026-11
- [phoboslab/Impact](https://github.com/phoboslab/Impact) — HTML5 Game Engine · ★2.1k · JavaScript · 2024-11
- [ejoy/ejoy2d](https://github.com/ejoy/ejoy2d) — A 2D Graphics Engine for Mobile Game · ★2.0k · C · 2018-09


## 9) 3D / 2.5D Motorlar & AI Görsel→3D Araçları (2Dto3D hattı) (25 repo)

- [AUTOMATIC1111/stable-diffusion-webui](https://github.com/AUTOMATIC1111/stable-diffusion-webui) — Stable Diffusion web UI — NOT: AI görsel üretimi (slot temaları/semboller) · ★165.4k · Python · 2026-03
- [Comfy-Org/ComfyUI](https://github.com/Comfy-Org/ComfyUI) — The most powerful and modular diffusion model GUI, api and backend with a graph/nodes interface. The fastest local inference engine in the world. — NOT: node-tabanlı AI görsel üretimi · ★150.7k · Python · 2026-12
- [mrdoob/three.js](https://github.com/mrdoob/three.js) — JavaScript 3D Library. — NOT: en yaygın 3D kütüphanesi — gerçek 3D slot için · ★120.8k · JavaScript · 2026-12
- [BabylonJS/Babylon.js](https://github.com/BabylonJS/Babylon.js) — Babylon.js is a powerful, beautiful, simple, and open game and rendering engine packed into a friendly JavaScript framework. — NOT: güçlü WebGL 3D motoru — gerçek 3D slot istersen · ★26.6k · TypeScript · 2026-12
- [graphdeco-inria/gaussian-splatting](https://github.com/graphdeco-inria/gaussian-splatting) — Original reference implementation of "3D Gaussian Splatting for Real-Time Radiance Field Rendering" — NOT: fotoğraflardan 3D (radiance field) · ★24.7k · Python · 2025-10
- [img2threejs/img2threejs](https://github.com/img2threejs/img2threejs) — Rebuild the object in a reference image as a code-only, procedural, quality-gated, animation-ready Three.js model. Token-efficient image-to-3D. — NOT: referans görseli prosedürel three.js 3D objesine çevirir — 2Dto3D sihri · ★22.9k · Python · 2026-12
- [Tencent-Hunyuan/Hunyuan3D-2](https://github.com/Tencent-Hunyuan/Hunyuan3D-2) — High-Resolution 3D Assets Generation with Large Scale Hunyuan3D Diffusion Models. · ★15.7k · Python · 2025-10
- [nerfstudio-project/nerfstudio](https://github.com/nerfstudio-project/nerfstudio) — A collaboration friendly studio for NeRFs — NOT: neural radiance fields — foto→3D araştırma altyapısı · ★12.3k · Python · 2025-07
- [playcanvas/supersplat](https://github.com/playcanvas/supersplat) — 3D Gaussian Splat Editor · ★10.8k · TypeScript · 2026-12
- [lightningpixel/modly](https://github.com/lightningpixel/modly) — Desktop app to generate 3D models from images or prompt using local AI — runs entirely on your GPU · ★9.0k · TypeScript · 2026-12
- [ashawkey/stable-dreamfusion](https://github.com/ashawkey/stable-dreamfusion) — Text-to-3D & Image-to-3D & Mesh Exportation with NeRF + Diffusion. · ★8.9k · Python · 2023-12
- [VAST-AI-Research/TripoSR](https://github.com/VAST-AI-Research/TripoSR) — TripoSR: Fast 3D Object Reconstruction from a Single Image — NOT: görsel→3D model üretimi (2Dto3D hattının kalbi) · ★7.6k · Python · 2026-06
- [nerfstudio-project/gsplat](https://github.com/nerfstudio-project/gsplat) — CUDA accelerated rasterization of gaussian splatting · ★6.0k · Python · 2026-12
- [xxlong0/Wonder3D](https://github.com/xxlong0/Wonder3D) — Single Image to 3D using Cross-Domain Diffusion for 3D Generation · ★5.5k · Python · 2025-03
- [Tencent-Hunyuan/Hunyuan3D-2.1](https://github.com/Tencent-Hunyuan/Hunyuan3D-2.1) — From Images to High-Fidelity 3D Assets with Production-Ready PBR Material · ★4.7k · Python · 2025-10
- [TencentARC/InstantMesh](https://github.com/TencentARC/InstantMesh) — InstantMesh: Efficient 3D Mesh Generation from a Single Image with Sparse-view Large Reconstruction Models · ★4.6k · Python · 2025-01
- [dreamgaussian/dreamgaussian](https://github.com/dreamgaussian/dreamgaussian) — [ICLR 2024 Oral] Generative Gaussian Splatting for Efficient 3D Content Creation · ★4.4k · Python · 2024-01
- [MrNeRF/LichtFeld-Studio](https://github.com/MrNeRF/LichtFeld-Studio) — Train, inspect, edit, automate, and export 3D Gaussian Splatting scenes from a single native application. · ★4.1k · C++ · 2026-12
- [hustvl/4DGaussians](https://github.com/hustvl/4DGaussians) — [CVPR 2024] 4D Gaussian Splatting for Real-Time Dynamic Scene Rendering · ★4.1k · Jupyter Notebook · 2024-10
- [sparkjsdev/spark](https://github.com/sparkjsdev/spark) — :sparkles:  An advanced 3D Gaussian Splatting renderer for THREE.js · ★4.0k · TypeScript · 2026-12
- [AiuniAI/Unique3D](https://github.com/AiuniAI/Unique3D) — [NeurIPS 2024] Unique3D: High-Quality and Efficient 3D Mesh Generation from a Single Image · ★3.6k · Python · 2025-07
- [Anttwo/SuGaR](https://github.com/Anttwo/SuGaR) — [CVPR 2024] Official PyTorch implementation of SuGaR: Surface-Aligned Gaussian Splatting for Efficient 3D Mesh Reconstruction and High-Quality Mesh Rendering · ★3.6k · C++ · 2024-09
- [Tencent-Hunyuan/Hunyuan3D-1](https://github.com/Tencent-Hunyuan/Hunyuan3D-1) — Tencent Hunyuan3D-1.0: A Unified Framework for Text-to-3D and Image-to-3D Generation · ★3.5k · Python · 2026-11
- [aras-p/UnityGaussianSplatting](https://github.com/aras-p/UnityGaussianSplatting) — Gaussian Splatting visualization for Unity · ★3.5k · C# · 2026-11
- [hbb1/2d-gaussian-splatting](https://github.com/hbb1/2d-gaussian-splatting) — [SIGGRAPH'24] 2D Gaussian Splatting for Geometrically Accurate Radiance Fields · ★3.4k · Python · 2026-08


## 10) Awesome Listeler & Küratöri Kaynaklar (9 repo)

- [MrNeRF/awesome-3D-gaussian-splatting](https://github.com/MrNeRF/awesome-3D-gaussian-splatting) — Curated list of papers and resources focused on 3D Gaussian Splatting, intended to keep pace with the anticipated surge of research in the coming months. · ★9.0k · Python · 2026-11
- [openMVG/awesome_3DReconstruction_list](https://github.com/openMVG/awesome_3DReconstruction_list) — A curated list of papers & resources linked to 3D reconstruction from images. · ★4.4k · — · 2021-10
- [cwchenwang/awesome-3d-diffusion](https://github.com/cwchenwang/awesome-3d-diffusion) — A collection of papers on diffusion models for 3D generation. · ★1.3k · — · 2026-10
- [yyeboah/Awesome-Text-to-3D](https://github.com/yyeboah/Awesome-Text-to-3D) — A growing curation of Text-to-3D, Diffusion-to-3D works. · ★617 · TeX · 2026-12
- [apehex/awesome-poker](https://github.com/apehex/awesome-poker) — :spades: :hearts: :clubs: :diamonds: A curated list of awesome poker resources & tools to improve your game. · ★431 · — · 2024-04
- [BETTING-CODE/awesome-esports-sites](https://github.com/BETTING-CODE/awesome-esports-sites) — A curated list of awesome esport betting sites – live, statistics and other resources. · ★22 · — · 2024-05
- [servercharlie/awesome-html5gamedev](https://github.com/servercharlie/awesome-html5gamedev) — A curated list of awesome things related to HTML5 Game Development · ★17 · — · 2017-03
- [nekzabirov/awesome-igaming](https://github.com/nekzabirov/awesome-igaming) — A curated list of open-source software, specifications, and resources for building iGaming, online casino, and sports betting platforms. · ★14 · — · 2026-11
- [michaelmeicp/awesome-asia-gaming-regulation](https://github.com/michaelmeicp/awesome-asia-gaming-regulation) — A curated, sourced tracker of Asia casino & gaming regulation: regulators, laws, licensing, AML and recent changes across Macau, Singapore, the Philippines, Japan and mor… · ★0 · — · 2026-09

## Sonraki Adımlar (Plan)

1. **İndir & analiz et:** bu listedeki repoları tek tek `git clone` ile indir; motor mimarisi, RNG/matematik modeli, reel (makara) sistemi, ödeme tablosu (paytable), animasyon ve ses katmanlarını karşılaştır.
2. **Kendi motorumuzu yaz:** Phaser/PixiJS (2D) veya Three.js/Babylon (3D) tabanına, `StakeEngine/math-sdk` mantığındaki (kurallar + kazanma dağılımı simülasyonu) bir matematik çekirdeği ekle.
3. **2.5D / "2Dto3D" hattı:** AI ile görsel üret (SD/ComfyUI) → görselden 3D model çıkar (TripoSR / Gaussian Splatting) → 3D sahneyi ortografik kamerayla veya önceden render edilmiş sprite dizileri (flipbook) olarak 2D'ye bas. Böylece oyuncuya "2D ama derinlikli" hissi verirsin — tıpkı gerçek slotlardaki gibi (kartı çevirince arka yüzü görünür = 3D dönüş).
4. **Oyun çeşitlendir:** slot motorunun çekirdeğini (RNG + bahis + ödeme tablosu + animasyon zaman çizelgesi) aynı tutup üstüne crash, mines, plinko, wheel gibi Stake tarzı oyunları ekle; güzel 2D oyunlarda aynı hattı kullan.
5. **Compliance uyarısı:** gerçek para/kumar yayınlamadan önce yerel mevzuatı (lisans, yaş sınırı) mutlaka kontrol et; bu repolar çoğunlukla eğitim/demo amaçlı.
