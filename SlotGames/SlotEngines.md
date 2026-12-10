# SlotEngines — Oyun Motoru Adayları (Base Seçimi İçin Değerlendirme Listesi)

> Kaynak: `SlotGames.md` (430 repo) içinden **motor / framework / SDK** niteliğindeki ~97 repo bu dosyada toplandı.
> Amaç: her satırı tek tek açıp incele → kullanışlılığına puan ver → birini (veya birkaçını) **base** olarak seç.
> Biçim SlotGames.md ile aynı: her sonuç 1 satır — repo + açıklama + ★yıldız + dil + son güncelleme.
> Tarih: 2026-12-10 · Dosya: `REPO_COLLECTION_AI/SlotGames/SlotEngines.md`

---

## Hızlı Tavsiyem (verilere dayalı görüş — son kararı sen ver)

Web tabanlı slot motoru hedefi için en mantıklı **kombinasyon**:

| Katman | Aday | Neden |
| --- | --- | --- |
| Render (2D çekirdek) | [pixijs/pixijs](https://github.com/pixijs/pixijs) | ★49.1k, TS, 2026-12'de aktif — slot grafikleri için endüstri standardı |
| Reel motoru | [schmooky/pixi-reels](https://github.com/schmooky/pixi-reels) | PixiJS v8 için hazır slot reel engine — tekerleği baştan icat etmezsin |
| Sunucu mantığı | [fromstan/pokie](https://github.com/fromstan/pokie) | Sunucu tarafı video slot mantık çerçevesi, 2026-12'de aktif |
| RTP matematiği | [walidelkersh/slot-simulation-engine](https://github.com/walidelkersh/slot-simulation-engine) | lines & ways değerlendiricileri, PAR sheet, RTP tuner (Python+JS) |
| Referans standart | [engineio/math-sdk](https://github.com/engineio/math-sdk) | RESMİ Stake Engine Math SDK — kurallar + kazanma dağılımı simülasyonu |

Alternatif yollar:
- **Godot yolu:** [CadanoX/Godot-Slot-Machine](https://github.com/CadanoX/Godot-Slot-Machine) (★67) örnek alınarak Godot ile — tek ikili dosya, web export var ama tarayıcıda PixiJS kadar hafif değil.
- **Unity yolu:** [KenjiShiguma/SlotMachinePrototype](https://github.com/KenjiShiguma/SlotMachinePrototype) (★20) — "enterprise slot mekanikleri" içeren, base başlangıç noktası olarak tanımlanmış.
- **3D yol (2Dto3D hattı):** render [three.js](https://github.com/mrdoob/three.js) veya [Babylon.js](https://github.com/BabylonJS/Babylon.js) + sembol modelleri [TripoSR](https://github.com/VAST-AI-Research/TripoSR) / [img2threejs](https://github.com/img2threejs/img2threejs) ile AI üretimi.

---

## Değerlendirme Ölçütleri (her repoya tek tek bakarken kontrol et)

1. **Slot matematiği:** reel / paytable / lines & ways / RTP / free-spins mantığı kod içinde gerçekten var mı? (Yoksa sadece "görsel slot".)
2. **Render katmanı:** WebGL (PixiJS/Three) mı, Canvas/DOM/jQuery mi? — jQuery'li olanlar 2018 döneminden, tarih kokar.
3. **Dil & stack:** TS/JS (tarayıcı hedefimize birebir) · Python (simülasyon/RTP) · C# (Unity) · GDScript (Godot) · PHP (sunucu platformları).
4. **Aktivite:** son güncelleme tarihi (satırda var), açık issue/PR sayısı, README'de demo linki.
5. **Dokümantasyon + demo:** `npm i && npm run dev` ile 5 dakikada ayağa kalkıyor mu? Ekran görüntüsü/video var mı?
6. **Lisans:** MIT/Apache-2.0 rahat kullanılır · GPL zorlar · AGPL (ör. vip90-bet-core) sunucu paylaşımını da zorunlu kılar — mutlaka LICENSE dosyasını aç.
7. **Boyut & öğrenme eğrisi:** tek küçük kütüphane mi, tam platform mu? Base olarak küçük olanı seçmek daha kolay kontrol edilebilir.
8. **2Dto3D uyumu:** sembol animasyonları (çevirme/flip, shatter, particle) için Spine/particle desteği ya da 3D render geçişi var mı?

Puanlama: her adaya 1-5 ver → aşağıdaki tabloya işle.

---

## İçindekiler

- A) Slot'a Özel Motor Çekirdekleri — en güçlü base adayları (11 repo)
- B) Resmî Stake Engine Ekosistemi — referans standart (6 repo)
- C) Masa Oyunu Motorları & Sunucuları (6 repo)
- D) Genel 2D Motorlar — render katmanı adayları (29 repo)
- E) 3D Motorlar & AI Görsel→3D — 2Dto3D hattı (25 repo)
- F) Casino Platform / Backend Motorları — tam sistem istersen (15 repo)
- G) Motor Gibi Okunacak Oyun Kaynak Kodları — referans (5 repo)
- H) Senin Puanlama Tablon (boş — doldur)

---

## A) Slot'a Özel Motor Çekirdekleri (11 repo) — BASE ADAYLARI

- [schmooky/pixi-reels](https://github.com/schmooky/pixi-reels) — An open-source slot reel engine for PixiJS v8 — NOT: PixiJS v8 için açık kaynak slot REEL motoru — çekirdek referans · ★47 · TypeScript · 2026-12
- [fromstan/pokie](https://github.com/fromstan/pokie) — A server-side video slot game logic framework in JavaScript. — NOT: sunucu tarafı video slot mantık çerçevesi (JavaScript) · ★65 · JavaScript · 2026-12
- [CadanoX/Godot-Slot-Machine](https://github.com/CadanoX/Godot-Slot-Machine) — Simple slot machine based on the Godot engine. · ★67 · GDScript · 2024-04
- [kirkjerk/ezslots](https://github.com/kirkjerk/ezslots) — an extremely simple and easy to use slots machine toolkit for jQuery · ★35 · JavaScript · 2018-01
- [slot-engine/slot-engine](https://github.com/slot-engine/slot-engine) — TypeScript libraries for building Slot Games. — NOT: Slot oyunları için TypeScript kütüphaneleri — motor iskeleti · ★39 · TypeScript · 2026-12
- [kedoska/engine-slot](https://github.com/kedoska/engine-slot) — A NodeJs or Web library to create and run slot machines · ★31 · TypeScript · 2023-01
- [sta-ger/slotify4j](https://github.com/sta-ger/slotify4j) — A server-side video slot game logic framework for Java. — NOT: sunucu tarafı slot mantık çerçevesi (Java) · ★20 · Java · 2020-04
- [ufvg/casino-math-engine](https://github.com/ufvg/casino-math-engine) — provably fair popular gambling games' math engine — NOT: provably fair popüler kumar oyunlarının matematik motoru · ★8 · Python · 2026-06
- [Coding-Sunday-Sofia/GambleKitMFC](https://github.com/Coding-Sunday-Sofia/GambleKitMFC) — C++ Framework for slot machine games — NOT: C++ slot makinesi framework'ü · ★8 · C++ · 2019-08
- [walidelkersh/slot-simulation-engine](https://github.com/walidelkersh/slot-simulation-engine) — Slot math engine in Python and JavaScript: lines and ways evaluators, free spins with cascades, hold-and-spin, an exact base-game PAR sheet and a Robbins-Monro RTP tuner.… — NOT: Slot matematiği motoru — lines & ways değerlendiricileri, RTP (Python+JS) · ★1 · JavaScript · 2026-11
- [dozyatom/esp-mosaico-slot-machine](https://github.com/dozyatom/esp-mosaico-slot-machine) — Photoreal 3-reel slot machine game for the ESP-Mosaico (ESP32-S31) board: tap to pull, synthesized casino sounds, Raylib Lite Engine — NOT: gömülü kart için — web base'i değil, sadece ilgi çekici referans · ★0 · C · 2026-11

## B) Resmî Stake Engine Ekosistemi (6 repo) — REFERANS STANDART

- [engineio/math-sdk](https://github.com/engineio/math-sdk) — Engine - Math engine — NOT: RESMİ Stake Engine Math SDK (github.com/StakeEngine/math-sdk) — oyun kuralları + kazanma dağılımı simülasyonu (Python) · ★132 · Python · 2026-11
- [egorfedorov/Slot-Casino-Game-Developer-Skills-for-Stake-Engine](https://github.com/egorfedorov/Slot-Casino-Game-Developer-Skills-for-Stake-Engine) — Welcome to the **Slot & Casino Game Developer Skills for Stake Engine** collection! This repository provides a suite of specialized AI skills designed to accelerate the d… — NOT: Stake Engine için AI 'skills' paketi — oyun geliştirme otomasyonu · ★108 · Python · 2026-02
- [engineio/ts-client](https://github.com/engineio/ts-client) — Typescript client to communicate with the Stake Engine API. — NOT: RESMİ Stake Engine TypeScript istemcisi · ★38 · TypeScript · 2025-10
- [furic/stake-engine-client](https://github.com/furic/stake-engine-client) — Lightweight TypeScript client extracted from Stake Engine web-sdk for RGS (Remote Gaming Server) API communication. Contains only essential backend communication code wit… — NOT: Stake Engine istemci kütüphanesi · ★30 · TypeScript · 2026-10
- [ReSkin-Games/stake-engine-skills](https://github.com/ReSkin-Games/stake-engine-skills) — Two Claude Code skills bundling the official Stake Engine Math SDK + Web SDK workflows — bootstrap, distilled docs, approval checklist. · ★24 · Shell · 2026-06
- [jovanpanetie/stake-engine-md-doc](https://github.com/jovanpanetie/stake-engine-md-doc) — Unofficial markdown mirror of stake-engine.com/docs — accessible via curl/grep/IDE search since the official docs are JS-rendered — NOT: Stake Engine dokümantasyon yansıması · ★14 · — · 2026-04

## C) Masa Oyunu Motorları & Sunucuları (6 repo)

- [datamllab/rlcard](https://github.com/datamllab/rlcard) — Reinforcement Learning / AI Bots in Card (Poker) Games - Blackjack, Leduc, Texas, DouDizhu, Mahjong, UNO. — NOT: kart oyunları için RL/AI bot ortamları (poker, blackjack) · ★3.6k · Python · 2024-06
- [floatinghotpot/casino-server](https://github.com/floatinghotpot/casino-server) — :fire: An online poker game server powered by Redis, node.js and socket.io — NOT: Redis + node.js + socket.io ile online poker sunucusu · ★1.2k · JavaScript · 2020-04
- [ChrisZieba/blackjack](https://github.com/ChrisZieba/blackjack) — A small game engine for casino blackjack and a library for calculating hand probabilities. · ★85 · JavaScript · 2025-01
- [EluciusFTW/CardGames](https://github.com/EluciusFTW/CardGames) — A repository with domain models as a basis to implement card games in C#, as well as implementations of poker simulations within this framework. · ★85 · C# · 2024-10
- [jconradi/baccarat-engine](https://github.com/jconradi/baccarat-engine) — A baccarat engine for calculating results, roadmaps, and other baccarat related statistics. Features a plugin architecture for performing other calculations within the r… — NOT: bakara sonuç/roadmap hesap motoru · ★71 · JavaScript · 2023-03
- [danielkorzekwa/betting-exchange](https://github.com/danielkorzekwa/betting-exchange) — Betting Exchange Engine in Scala · ★20 · Scala · 2012-02

## D) Genel 2D Motorlar — Render Katmanı Adayları (29 repo)

- [godotengine/godot](https://github.com/godotengine/godot) — Godot Engine – Multi-platform 2D and 3D game engine — NOT: 2D+3D, tamamen ücretsiz · ★121.8k · C++ · 2026-12
- [pixijs/pixijs](https://github.com/pixijs/pixijs) — The HTML5 Creation Engine: Create beautiful digital content with the fastest, most flexible 2D WebGL renderer. — NOT: hızlı WebGL 2D render — slot grafikleri için ideal · ★49.1k · TypeScript · 2026-12
- [4ian/GDevelop](https://github.com/4ian/GDevelop) — 🎮 Open-source, cross-platform 2D/3D/multiplayer game engine designed for everyone. · ★29.8k · JavaScript · 2026-12
- [hajimehoshi/ebiten](https://github.com/hajimehoshi/ebiten) — A dead simple 2D game engine for Go · ★13.7k · Go · 2026-12
- [cocos/cocos-engine](https://github.com/cocos/cocos-engine) — Cocos simplifies game creation and distribution with Cocos Creator, a free, open-source, cross-platform game engine. Empowering millions of developers to create high-perf… — NOT: slot sektöründe çok yaygın (özellikle Asya pazarı) · ★10.0k · C++ · 2026-11
- [FyroxEngine/Fyrox](https://github.com/FyroxEngine/Fyrox) — 3D and 2D game engine written in Rust · ★9.8k · Rust · 2026-12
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
- [egret-labs/egret-core](https://github.com/egret-labs/egret-core) — Egret is a brand new open mobile game and application engine which allows you to quickly build mobile games and apps on Android,iOS and Windows. · ★4.0k · JavaScript · 2022-07
- [craftyjs/Crafty](https://github.com/craftyjs/Crafty) — JavaScript Game Engine · ★3.6k · JavaScript · 2023-11
- [AtomicGameEngine/AtomicGameEngine](https://github.com/AtomicGameEngine/AtomicGameEngine) — The Atomic Game Engine is a multi-platform 2D and 3D engine with a consistent API in C++, C#, JavaScript, and TypeScript · ★3.5k · C++ · 2024-03 · ARŞİV
- [avianphysics/avian](https://github.com/avianphysics/avian) — ECS-driven 2D and 3D physics engine for the Bevy game engine. — NOT: fizik motoru (Bevy/Rust) — slot için şart değil, çip/para düşürme efekti istersen · ★3.3k · Rust · 2026-11
- [nicolasgramlich/AndEngine](https://github.com/nicolasgramlich/AndEngine) — Free Android 2D OpenGL Game Engine · ★3.2k · Java · 2018-11
- [pokepetter/ursina](https://github.com/pokepetter/ursina) — A 3D and 2D game engine for Python · ★2.6k · Python · 2026-12
- [piqnt/stage.js](https://github.com/piqnt/stage.js) — 2D HTML5 rendering and layout engine for game development · ★2.6k · TypeScript · 2026-04
- [crownengine/crown](https://github.com/crownengine/crown) — A complete and cross-platform game engine designed for flexibility, performance and fast iteration. · ★2.5k · C++ · 2026-12
- [excaliburjs/Excalibur](https://github.com/excaliburjs/Excalibur) — 🎮 Your friendly TypeScript 2D game engine for the web 🗡️ · ★2.4k · TypeScript · 2026-12
- [HaxeFlixel/flixel](https://github.com/HaxeFlixel/flixel) — Free, cross-platform 2D game engine powered by Haxe and OpenFL · ★2.2k · Haxe · 2026-11
- [phoboslab/Impact](https://github.com/phoboslab/Impact) — HTML5 Game Engine · ★2.1k · JavaScript · 2024-11
- [ejoy/ejoy2d](https://github.com/ejoy/ejoy2d) — A 2D Graphics Engine for Mobile Game · ★2.0k · C · 2018-09

## E) 3D Motorlar & AI Görsel→3D — 2Dto3D Hattı (25 repo)

### E1) 3D render motorları
- [mrdoob/three.js](https://github.com/mrdoob/three.js) — JavaScript 3D Library. — NOT: en yaygın 3D kütüphanesi — gerçek 3D slot için · ★120.8k · JavaScript · 2026-12
- [BabylonJS/Babylon.js](https://github.com/BabylonJS/Babylon.js) — Babylon.js is a powerful, beautiful, simple, and open game and rendering engine packed into a friendly JavaScript framework. — NOT: güçlü WebGL 3D motoru — gerçek 3D slot istersen · ★26.6k · TypeScript · 2026-12
- [sparkjsdev/spark](https://github.com/sparkjsdev/spark) — :sparkles: An advanced 3D Gaussian Splatting renderer for THREE.js · ★4.0k · TypeScript · 2026-12

### E2) Görsel üretimi (tema + sembol konseptleri)
- [AUTOMATIC1111/stable-diffusion-webui](https://github.com/AUTOMATIC1111/stable-diffusion-webui) — Stable Diffusion web UI — NOT: AI görsel üretimi (slot temaları/semboller) · ★165.4k · Python · 2026-03
- [Comfy-Org/ComfyUI](https://github.com/Comfy-Org/ComfyUI) — The most powerful and modular diffusion model GUI, api and backend with a graph/nodes interface. The fastest local inference engine in the world. — NOT: node-tabanlı AI görsel üretimi · ★150.7k · Python · 2026-12

### E3) Görsel→3D model üretimi (2Dto3D sihri)
- [img2threejs/img2threejs](https://github.com/img2threejs/img2threejs) — Rebuild the object in a reference image as a code-only, procedural, quality-gated, animation-ready Three.js model. Token-efficient image-to-3D. — NOT: referans görseli prosedürel three.js 3D objesine çevirir — 2Dto3D sihri · ★22.9k · Python · 2026-12
- [Tencent-Hunyuan/Hunyuan3D-2](https://github.com/Tencent-Hunyuan/Hunyuan3D-2) — High-Resolution 3D Assets Generation with Large Scale Hunyuan3D Diffusion Models. · ★15.7k · Python · 2025-10
- [lightningpixel/modly](https://github.com/lightningpixel/modly) — Desktop app to generate 3D models from images or prompt using local AI — runs entirely on your GPU · ★9.0k · TypeScript · 2026-12
- [ashawkey/stable-dreamfusion](https://github.com/ashawkey/stable-dreamfusion) — Text-to-3D & Image-to-3D & Mesh Exportation with NeRF + Diffusion. · ★8.9k · Python · 2023-12
- [VAST-AI-Research/TripoSR](https://github.com/VAST-AI-Research/TripoSR) — TripoSR: Fast 3D Object Reconstruction from a Single Image — NOT: görsel→3D model üretimi (2Dto3D hattının kalbi) · ★7.6k · Python · 2026-06
- [xxlong0/Wonder3D](https://github.com/xxlong0/Wonder3D) — Single Image to 3D using Cross-Domain Diffusion for 3D Generation · ★5.5k · Python · 2025-03
- [Tencent-Hunyuan/Hunyuan3D-2.1](https://github.com/Tencent-Hunyuan/Hunyuan3D-2.1) — From Images to High-Fidelity 3D Assets with Production-Ready PBR Material · ★4.7k · Python · 2025-10
- [TencentARC/InstantMesh](https://github.com/TencentARC/InstantMesh) — InstantMesh: Efficient 3D Mesh Generation from a Single Image with Sparse-view Large Reconstruction Models · ★4.6k · Python · 2025-01
- [dreamgaussian/dreamgaussian](https://github.com/dreamgaussian/dreamgaussian) — [ICLR 2024 Oral] Generative Gaussian Splatting for Efficient 3D Content Creation · ★4.4k · Python · 2024-01
- [AiuniAI/Unique3D](https://github.com/AiuniAI/Unique3D) — [NeurIPS 2024] Unique3D: High-Quality and Efficient 3D Mesh Generation from a Single Image · ★3.6k · Python · 2025-07
- [Tencent-Hunyuan/Hunyuan3D-1](https://github.com/Tencent-Hunyuan/Hunyuan3D-1) — Tencent Hunyuan3D-1.0: A Unified Framework for Text-to-3D and Image-to-3D Generation · ★3.5k · Python · 2026-11

### E4) Gaussian Splatting ailesi (fotogerçekçi 3D)
- [graphdeco-inria/gaussian-splatting](https://github.com/graphdeco-inria/gaussian-splatting) — Original reference implementation of "3D Gaussian Splatting for Real-Time Radiance Field Rendering" — NOT: fotoğraflardan 3D (radiance field) · ★24.7k · Python · 2025-10
- [nerfstudio-project/nerfstudio](https://github.com/nerfstudio-project/nerfstudio) — A collaboration friendly studio for NeRFs — NOT: neural radiance fields — foto→3D araştırma altyapısı · ★12.3k · Python · 2025-07
- [playcanvas/supersplat](https://github.com/playcanvas/supersplat) — 3D Gaussian Splat Editor · ★10.8k · TypeScript · 2026-12
- [nerfstudio-project/gsplat](https://github.com/nerfstudio-project/gsplat) — CUDA accelerated rasterization of gaussian splatting · ★6.0k · Python · 2026-12
- [MrNeRF/LichtFeld-Studio](https://github.com/MrNeRF/LichtFeld-Studio) — Train, inspect, edit, automate, and export 3D Gaussian Splatting scenes from a single native application. · ★4.1k · C++ · 2026-12
- [hustvl/4DGaussians](https://github.com/hustvl/4DGaussians) — [CVPR 2024] 4D Gaussian Splatting for Real-Time Dynamic Scene Rendering · ★4.1k · Jupyter Notebook · 2024-10
- [Anttwo/SuGaR](https://github.com/Anttwo/SuGaR) — [CVPR 2024] Official PyTorch implementation of SuGaR: Surface-Aligned Gaussian Splatting for Efficient 3D Mesh Reconstruction and High-Quality Mesh Rendering · ★3.6k · C++ · 2024-09
- [aras-p/UnityGaussianSplatting](https://github.com/aras-p/UnityGaussianSplatting) — Gaussian Splatting visualization for Unity — NOT: Unity tarafına taşınırsan · ★3.5k · C# · 2026-11
- [hbb1/2d-gaussian-splatting](https://github.com/hbb1/2d-gaussian-splatting) — [SIGGRAPH'24] 2D Gaussian Splatting for Geometrically Accurate Radiance Fields · ★3.4k · Python · 2026-08

## F) Casino Platform / Backend Motorları (15 repo) — TAM SİSTEM İSTERSEN

- [chayawolfe/sportsbook-casino-platform](https://github.com/chayawolfe/sportsbook-casino-platform) — Full-stack sportsbook and casino platform engineering project featuring sports data integration, game management, real-time APIs, and scalable backend architecture. · ★82 · TypeScript · 2026-12
- [Code-Core-Next-Gen-Gaming-AI-Systems/goldsvet-casino-open-source-engine](https://github.com/Code-Core-Next-Gen-Gaming-AI-Systems/goldsvet-casino-open-source-engine) — Enterprise Goldsvet crypto casino engine with 100% open-source code, 2500 local slots + API, sportsbook module, and zero-fee local blockchain payments. — NOT: Goldsvet — 2500 yerel slot barındıran açık kaynak casino motoru · ★81 · PHP · 2026-10
- [blurifycom/openora](https://github.com/blurifycom/openora) — Open-source Casino Platform Framework - AI-Native, Self-hosted, Headless, Plugin-based 🎰 — NOT: AI-native açık kaynak casino platform çerçevesi · ★37 · TypeScript · 2026-12
- [Casino-Scripts-com/BrixCasino-Script](https://github.com/Casino-Scripts-com/BrixCasino-Script) — Free Casino Website designed with many games like Dice, Crash, Wheel, JackPot | https://www.casino-scripts.com/contact/ | Check out our demo: · ★33 · PHP · 2026-01
- [hotali7/Canada-Gambling-Website](https://github.com/hotali7/Canada-Gambling-Website) — Canada Gambling Website built by Laravel PHP Framework including games · ★33 · PHP · 2022-01
- [omaiddotsh/Bitcoin-Slot-Casino](https://github.com/omaiddotsh/Bitcoin-Slot-Casino) — Boilerplate code for a Bitcoin Casino Slot site using the BitGo API · ★28 · JavaScript · 2019-02
- [Th3Kanashii/telegram-virtual-casino-bot](https://github.com/Th3Kanashii/telegram-virtual-casino-bot) — 🎰 Virtual Casino is a transparent casino based on animated Telegram emoji — NOT: Telegram üzerinde sanal casino motoru · ★24 · Python · 2026-10
- [lakeviceroyyank/casino-slot-api-integration-sdk](https://github.com/lakeviceroyyank/casino-slot-api-integration-sdk) — Seamless wallet callback architecture, REST API specs, and PHP/Node.js SDK examples for casino slot API integration (Pragmatic Play, Hacksaw Gaming, crash games, and cust… · ★17 · HTML · 2026-12
- [AfiliKod/vip90-bet-core](https://github.com/AfiliKod/vip90-bet-core) — Self-hosted betting & casino platform core (AGPL-3.0): accounts, wallet, bonuses, KYC, risk, admin panel. Provably-fair engine, 8 languages, Docker install. — NOT: lisans AGPL-3.0 — dikkat · ★15 · JavaScript · 2026-12
- [formeo/igaming-platform](https://github.com/formeo/igaming-platform) — iGaming Platform Core — Wallet Service, Bonus Engine & ML-powered Fraud Detection. Go + gRPC + PostgreSQL + Redis + RabbitMQ. Production-ready microservices for online ca… — NOT: iGaming platform çekirdeği — cüzdan + bonus motoru + ML dolandırıcılık tespiti · ★14 · Go · 2026-11
- [jordanos/qbetpro-api](https://github.com/jordanos/qbetpro-api) — A production-ready, multi-tenant Django REST API powering the Qbetpro casino betting platform. · ★11 · Python · 2025-10
- [betsolutions-llc/betsolutions-casino-PHP-SDK](https://github.com/betsolutions-llc/betsolutions-casino-PHP-SDK) — Betsolutions Casino API SDK · ★10 · PHP · 2024-07
- [solzarr/casino-game-smart-contract](https://github.com/solzarr/casino-game-smart-contract) — Casino Game Smart Contract: A decentralized casino(Jackpot) smart contract built on the Solana blockchain using the Anchor framework. This project implements a jackpot sy… · ★9 · Rust · 2025-12
- [omgapi/omg-api-integration](https://github.com/omgapi/omg-api-integration) — OMG游戏聚合平台API对接完整参考文档 | OMG Game Aggregation Platform API Integration Guide (docs.omgapi.cc) - 签名鉴权、单一钱包、转账钱包、ingame、余额回调、注单查询、RTP点控 · ★8 · — · 2026-12
- [caffeine239/kryptix](https://github.com/caffeine239/kryptix) — Kryptix is a stake casino clone supporting Originals, Engine.io (Stake engine games), bigbangcasino aggregator API — NOT: Stake casino klonu — Originals + Engine.io (Stake Engine) destekli · ★1 · — · 2026-12

## G) Motor Gibi Okunacak Oyun Kaynak Kodları (5 repo) — REFERANS

- [alchimya/cc-crazy-monkey](https://github.com/alchimya/cc-crazy-monkey) — A Single Payline Slot Machine made with Cocos Creator...and love :) — NOT: Cocos Creator ile tek payline'lı slot — motor referansı · ★117 · JavaScript · 2016-10
- [bigmacman1129/slot-casino-game](https://github.com/bigmacman1129/slot-casino-game) — Modern HTML5 slot machine game built with vanilla JavaScript, CSS, and the Web Animations API, offering fast performance, responsive design, and autoplay support without… · ★61 · JavaScript · 2026-04
- [luanit96/Slots-Machine-Phaser3](https://github.com/luanit96/Slots-Machine-Phaser3) — slot game phaser 3 — NOT: Phaser 3 ile slot örneği · ★26 · JavaScript · 2022-12
- [KenjiShiguma/SlotMachinePrototype](https://github.com/KenjiShiguma/SlotMachinePrototype) — A slot machine game prototype built in Unity and C#. It features essential gameplay mechanics found in most enterprise slot machine games, and functions as a base startin… — NOT: Unity + C# — "base başlangıç noktası" olarak tanımlıyor kendini · ★20 · C# · 2020-12
- [cocos-creator/tutorial-blackjack-deprecated](https://github.com/cocos-creator/tutorial-blackjack-deprecated) — Blackjack game made with Cocos Creator. — NOT: Cocos Creator'ın resmi blackjack tutorialü · ★818 · JavaScript · 2019-12 · ARŞİV

---

## H) Senin Puanlama Tablon (boş — sen doldur)

Önceden doldurulabilen sütunlar md'deki açıklamalardan geldi; **Lisans, Puan ve Not sütunları senin**.
Lisans için repoda `LICENSE` dosyasına bak (ölçüt 6).

| Repo | Katman | Matematik? | Render? | Lisans | Puan (1-5) | Not |
| --- | --- | --- | --- | --- | --- | --- |
| schmooky/pixi-reels | slot reel motoru | ? | ✓ PixiJS v8 | … | … | … |
| slot-engine/slot-engine | slot kütüphaneleri | ? | ? | … | … | … |
| fromstan/pokie | sunucu mantık | ✓ | ✗ | … | … | … |
| walidelkersh/slot-simulation-engine | RTP matematiği | ✓ lines/ways/PAR | ✗ | … | … | … |
| kedoska/engine-slot | slot kütüphanesi | ? | ? | … | … | … |
| ufvg/casino-math-engine | provably fair math | ✓ | ✗ | … | … | … |
| engineio/math-sdk | Stake Engine resmî | ✓ | ✗ | … | … | … |
| pixijs/pixijs | 2D render çekirdeği | ✗ | ✓ WebGL | … | … | … |
| godotengine/godot | tam motor | ✗ | ✓ | … | … | … |
| cocos/cocos-engine | tam motor | ✗ | ✓ | … | … | … |
| mrdoob/three.js | 3D render | ✗ | ✓ WebGL | … | … | … |
| BabylonJS/Babylon.js | 3D motor | ✗ | ✓ WebGL | … | … | … |

("?" = açıklamadan anlaşılmıyor, repo'yu açınca bak.)

---

## Sonraki Adım

1. Tabloyu doldur → en yüksek puanlı 2-3 motoru seç.
2. Seçtiklerini `git clone` ile indir → klasör yapısı, örnek oyun, README kalitesi, kod boyutu karşılaştır (istediğin an "körükleri indirip analize başla" de, birlikte başlarız).
3. Base seçildikten sonra: **PixiJS (render) + seçilen mantık çekirdeği + 2Dto3D hattı (TripoSR/img2threejs)** birleşimiyle kendi slot motorunu yaz.
