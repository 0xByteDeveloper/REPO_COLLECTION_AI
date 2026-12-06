# THANOS — 95 Depo Analiz Raporu (v2.0 güncellemeli)

> **Kategori 12 "Packer Tespit & Analiz"** (`unpackerlist.md`, WebGUI `#/cat/11`) — 95 depo
> Her depo ayrıştırıldı, içeriği sınıflandırıldı ve THANOS motorlarına katkısı haritalandı.
> Analiz tarihi: 2026-12-07 · Yöntem: 5 paralel derin-okuma ajanı + doğrulama taramaları

---

## 1. Yönetici Özeti

| Sınıf | Adet | Örnek |
|---|---|---|
| **Gerçek dedektör / motor** | 25 | Detect-It-Easy, PyPackerDetect, Spinel, PE-Informer, pe-anomaly, binscope… |
| **İmza veritabanı** | 12 | packing-box userdb (5.591), K-atc peid.yar (7.616), wesinator, AidoWedo… |
| **YARA kural seti** | 2 | PackGenome-Artifacts (94 kural/25 aile), K-atc rules.zip (375 dosya) |
| **Değerlendirme / araştırma** | 7 | FFRI ×2, Minhduc ML, FrappierLab RNN, HPC sayaçları, PANDA dinamik |
| **Sarmalayıcı / dağıtım** | 13 | MCP sunucusu, PowerShell modülü, PHP reimplementasyon, flatpak'lar |
| **Alakasız (yanlış eşleşme)** | 36 | PackID kargo şirketi, yapboz oyunu, ayak taburesi, FB hack aracı, SEO spam |

**Imza havuzu birleşimi:** 49.570 imza kaydı → dedup → **6.074 özgün imza** (`signatures/peid_master.sig`)

---

## 2. DESTEKLEYEN DEPOLAR → MOTOR HARİTASI

### [T] Tespit İmzaları (Power Stone)
| Depo | ★ | Sağladığı | THANOS kullanımı |
|---|---|---|---|
| packing-box/peid | 154 | 5.591 imzalık birleşik userdb (BobSoft+PEiDTab+ExeinfoPe+PEV, 2021) + trie eşleştirme algoritması (ep_only/section_start/full 3 mod) | **master DB pivotu** + trie motoru |
| neoz/peid-rs | 0 | 4.457 imza (BobSoft 2023 revizyonu, ~150 modern: VProtect, Obsidium 1.4.5, MPress 2.17, Go 1.15.3) + Normal/Deep/Hardcore mod ayrımı + first-byte bucketing + VMProtect 3.x bölüm buluşsalısı | master DB katkısı + Deep/Hardcore tarama modu |
| horsicq/Detect-It-Easy | 12.050 | 2.907 .sg kuralı + **peid_rules/PE/** (4.445 kategori-etiketli imza: packer/protector/installer/compiler) + yara_rules (68K satır) | peid_rules kategorili katkı; UPX/NSIS/InstallShield EP desenleri S motoruna |
| K-atc/PEiD | 17 | **peid.yar: 7.616 YARA kuralı** — 11 farklı userdb kaynağının (pyew, AlienVault×4, cuckoo, SANS, seifreed, peframe…) peid2yara sentezi | YARA→userdb geri-çevrim: 8.451 imza (313 özgün çıktı) |
| wolfram77web/app-peid | 350 | Orijinal PEiD v0.95 binary + userdb.txt (4.445) + Normal/Deep/Hardcore mod dokümantasyonu | DB soyundan doğrulama |
| ynadji/peid | 19 | 4.445 imza (BobSoft hattı) — "gereksiz görünen" repolar arasındaki sürpriz gerçek varlık | DB katkısı |
| libcrack/python-peid | 10 | 3.592 imza (SANS jclausing) + peutils kullanımı | DB katkısı |
| cylance/PyPackerDetect | 35 | signatures_short (1.832) + signatures_long — **FFRI: ham PEiD %54.8 FPR** kanıtı | DB + FP-hijyeni tasarım kararı (derleyici imzaları bilgiye ayrılır) |
| wesinator/PEiD-signature-improved | 0 | 4.276 imza — Armadillo FP temizliği yapılmış | DB katkısı |
| AidoWedo/PEid-Updated-Userdb | 1 | 3.712 imza — SANS güncellemesi | DB katkısı |
| ElektroStudios/PEiD-DB-Manager | 5 | VB imza yöneticisi — GetBlocks/SortUserDB/RemoveUserDBDuplicates semantiği | dedup mantığı referansı |
| flaxa/peid-c | 1 | packing-box trie'sinin C gömülü hali (db.h 13.9MB) + yarım-joker (nibble) | C motoru referansı |

### [H] Heuristik Yapı (Reality Stone)
| Depo | ★ | Sağladığı |
|---|---|---|
| cylance/PyPackerDetect | 35 | 5 dedektör mimarisi: PEID imza + BadEntryPointSection (acceptable/alt/delphi/driver listeleri, **EP-overlap tespiti**) + LowImportCount (≤10, mscoree guard) + PackerSectionName (**56 girişli sözlük**) + NonStandardSection (**74 beyaz liste**). TPR 94.6% / FPR 2.2% (FFRI ölçümü) |
| songshiyu777/pe-anomaly | 0 | 9 anomali kuralı: virtual-section (raw=0), entropy 6.8/7.5 bantları, RWX, sparse-imports (iki kademe), orphan/packer-entry/non-code EP, tls-callbacks, size-mismatch (>5× & >1MB), many-exec (>5) |
| 1v4mp1r3/binary-packer-analysis-lab | 0 | packlab: overlay eşiği (>1MiB ∥ >%20), imports==0, debug-section muafiyeti, skor 40/25/10 + verdict 70/35 |
| omakasekim/Spinel | 0 | ELF "UPX! ilk 4KiB + bölüm tablosu yok" kuralı, .vmp+digit bölüm kuralı, bütçe sertleştirmesi |
| usevel/PE-Informer | 0 | ".text yoksa packer" kuralı, packer adı substring sözlüğü (UPX/vmp/themida/winlic/aspack/adata/MPRESS/enigma) |
| hesh-coder/pe-packerDetector | 1 | 76 satırlık knownPackerSections.txt (kod kırık, veri kullanıldı) |
| fatrolls/UpxPackerDetector | 4 | 69 UPX stub varyantı EP imzası + EP→file-offset çevirimi |

### [A] Entropi & İstatistik (Space Stone)
| Depo | ★ | Sağladığı |
|---|---|---|
| omakasekim/Spinel | 0 | Zig: packed_threshold=**7.2**, min_packed_size=**256**, **artımlı kayan pencere** O(n+win×256), findHighEntropyRegions (bölge birleştirme), classify bantları, PE/ELF/Mach-O parser (uzun ad, min(Raw,Virtual), PT_LOAD fallback), bütçe = len×32+16MiB |
| broskieking/entropy-map | 0 | window=4096/step=win/4/max 8192 pencere, **chi-square**, printable/zero oranı, carve imzaları (MZ/ELF/ZIP/7z…), text/code/packed sınıflaması |
| usevel/PE-Informer | 0 | C++ Shannon entropi (cache'li), bölüm eşiği **7.4 (.rsrc muaf)** |
| horsicq/DIE protector kuralları | — | Zprotect >**7.6**, Themida ≥**7.5**, VMProtect >**7.6**, DosX tüm-görüntü >7.3 — gerçek üretim eşikleri |
| sibashreeta/PacketDetector | 2 | 5-parça chunk entropisi (eşik yok — yalnız fikir düzeyinde) |

### [N] Nitelik & Metadata (Time Stone)
| Depo | ★ | Sağladığı |
|---|---|---|
| usevel/PE-Informer | 0 | Rich header çözümü (DanS/XOR-key/entries — **orijinal koddaki ölü döngü hatası tespit edildi ve düzeltildi**), **3.849 girişli comp.id tablosu** (VS97→VS2026, MIT lisans), linker sürüm fallback tablosu |
| horsicq/Detect-It-Easy | 12.050 | getVersionStringInfo/getManifest davranışı, debug dizini/PDB taraması, isNet kontrolü |
| FFRI/PackerDetectionToolEvaluation | 14 | rce_label_convert.json — **packer ad normalizasyon sözlüğü** (PEtite/Petite, NeoLite/Neolite, NsPacK/NSPack karışıkları) |

### [S] Sorgu Kuralları (Mind Stone)
| Depo | ★ | Sağladığı |
|---|---|---|
| horsicq/Detect-It-Easy db/PE/*.sg | — | Gerçek EP/overlay desenleri: UPX x86/x64 (`60BE........8DBE........57`), NSIS overlay (`EFBEADDE'Null?oftInst'`), NSIS EP, InstallShield `ISc(` — **birebir kopyalandı, kural REF'lerinde atıf** |
| packgenome/PackGenome-Artifacts | 30 | CCS'23: 94 YARA kural / 25 aile — **DIE'nin kaçırdığı packer'lar için kurallar** (BeRo×3, neolite×5, exe32pack×2, jdpack×2, packman×3); koşul yapısı (pe.is_32bit, overlay, not dotnet); FPR 0 / TDR 100 / DIE'den ~350× hızlı |
| AtharvaG109/binscope | 0 | ASCII marker listesi (UPX!, MPRESS1/2, Themida, Petite, ASPack, kkrunchy, PEC2), API kombo tespiti (injector, shellcode_loader, process_hollowing), 0-100 skor modeli |
| sheyunyang/yara-packer-detector | 0 | Jenerik bulgu cheat-sheet'i (EP son bölümde, W+X, yalnız LoadLibrary/GetProcAddress importları) — kural dosyası 0; genel kurallar S'ye çevrildi |

### [O] Ortak Akıl / Füzyon (Soul Stone)
| Depo | ★ | Sağladığı |
|---|---|---|
| FFRI/PackerDetectorConsideration | 0 | **Ensemble kanıtı: tek araçlar TPR %80.9-95.0 iken OR-birleşim %95.87** — THANOS füzyon mimarisinin doğrudan gerekçesi; PyPackerDetect TPR 94.6/FPR 2.2, Manalyze TPR 95/**FPR 41** (gürültülü sezgisel!) |
| FFRI/PackerDetectionToolEvaluation | 14 | DIE FPR 0.7 ama **BeRo 129/130, Neolite 22/130 kaçırır**; Yoda Crypter/Protector karıştırılır; pypeid imza FPR %54.8 → THANOS'ta derleyici imzaları bilgiye ayrıldı, full-file imzalar düşük ağırlıklı |
| 1v4mp1r3 (packlab) | 0 | Skorlama şablonu: high=40/medium=25/low=10, verdict ≥70 packed-likely / ≥35 suspicious |
| AtharvaG109/binscope | 0 | Ağırlık modeli: entropy×10 (max 30), W+X +15, imza ×15 (max 30), kombo 25/18/12/5 |

---

## 3. DESTEKLEYİCİ / SARMALAYICI DEPOLAR (doğrudan motor katkısı olmayan)

| Depo | İçerik | Değer |
|---|---|---|
| Kevin4562/Detect-It-Easy-MCP | MCP sunucusu: 9 araç (die_scan_file/batch/compare…), bayrak bitmask'leri | LLM API tasarım şablonu |
| Dump-GUY/Invoke-DetectItEasy | PowerShell modülü: diec.exe sarmalayıcı, entropy≥7 filtresi | Toplu tarama örüntüsü |
| radoi-teodor/detect-it-easy-php | Saf PHP yeniden implementasyon: 12 JSON imza + blok entropi | Alternatif imza şeması fikri |
| JerryLinLinLin/detect-it-easy-skills | diec CLI kopya kâğıdı | CLI parametre referansı |
| JNACHO2001, 0netdbg, sunzu94 (DIE fork'ları) | DIE DB anlık görüntüleri (2104/2002/1266 .sg) | DB büyüme ölçümü: 1266→2907 |
| CusDec-dev/My-Detect-It-Easy-Signs | 2 topluluk imzası (salatstealer ≥5/7 marker sayacı) | Puanlamalı marker deseni |
| guihkx, flathub (flatpak ×2) | DIE dağıtım paketleri | — |
| bytz0, pulody (temalar) | Qt QSS temaları | — |
| detect-it-easy.github.io, RiritoNinigaya, loneicewolf, sunzu94, detect-it-easy-software | Tanıtım sitesi / boş depo / boş ADDONS / **FLOSS fork'u (DIE ile ilgisiz!)** | — |

## 4. ML / ARAŞTIRMA DEPOLARI

| Depo | Yaklaşım | Sonuç |
|---|---|---|
| Minhduc0204/Packer-Detection-ML | 15 PE-header özelliği (entropy, suspicious_imports, VirtualSize, …) + DT/RF/XGBoost/LightGBM/KNN + voting; packing-box dataset (3.510 örnek, 26 sınıf) | XGB/LGBM **%97.86** (ajan yeniden hesapladı) — özellik listesi A/H motorlarıyla örtüşüyor |
| FrappierLabUdeS/PackerDetection | PyTorch RNN/GRU/LSTM + self-attention; 2.997 talimat-iz + 2.370 API-iz (25 sınıf) | dinamik/iz tabanlı yol haritası (v2 adayı) |
| ChanChanMan3097 (CSE-6324) | 20 Intel HPC olayı + LR/LDA/KNN/CART/NB/SVM (3 sınıf: LZMA/UPX/Neither) | küçük veri (29 örnek) — fikir düzeyinde |
| elManto/PackerDetector | PANDA (QEMU) write-then-execute izleme + syscall profil | dinamik analiz fikri (TODO bitmemiş) |

## 5. ALAKASIZ DEPOLAR (yanlış eşleşme — 36 depo)

**Aynı adlı farklı şirketler/projeler:**
- `packid/*` (api-doc, privacy-policy), `rafael-angonese/packid`, `marcosrenatodev/PackID-Test`, `tarcisio-vieira/packid-api`+`packid-web`, `sk1nny/PackID`, `umfe/packid`, `willian8000/packid` → Brezilyalı **PackID IoT/kargo şirketi** ailesi + işe alım testleri
- `Zaphiroth/PackID` → Çin ilaç pazarı **paket kodu** analizi (R dili)
- `chrisdickinson/git-packidx-parser` → **git packfile** .idx parser
- `sstodghill/Peid-Utilities` → **Persistent Entity ID** (CableLabs SAFI UUID aracı, 1.413 dosya)
- `peid-devs/peid_backend`, `heydru-oficial/peid-pet` → evcil hayvan kimlik kartı servisi
- `samwong1990/Peid` → Android **fatura bölme** uygulaması (451 dosya)
- `dongmhuong12-netizen/PeiD` → Vietnamca **Discord botu**

**PEID adlı başka şeyler:**
- `allblck05-bit ×2`, `ralllz` → **P**uzzle **E**dukatif **I**nklusif **D**igital (Endonezce yapboz oyunu)
- `ninethuwn/happy-20.10-for-peid` → "Peid" adlı kişiye doğum günü sayfası
- `zouhairfjg-ui/repose-peid` → **repose-pieds** (Fransızca ayak taburesi) satış sayfası
- `dhayes95/PEID` → tensor-train matematik kütüphanesi
- `joelkhanna84/Peid.cfc` → ColdFusion session testi
- `WallQ/PEID`, `Brayantoro/frontend-Peid`, `tsrtsr/peid-session4-template`, `luanmonteiro252014-creator/PEID` (boş) → okul projeleri

**Siber güvenlikle ilgisiz / riskli / spam:**
- `Armanx007/peid`, `Talhahcking/peid-Talha-`, `Cyber-31 ×2` → decompile **Facebook hesap kırma** araçları (güvenlik riski — hiçbir varlık alınmadı)
- `kostusard/peid`, `brave-quartz79/peid` → 500'er dosyalık Çince kumar **SEO spam**
- `i-bthn/peid` (bayram tebrik kartı), `arirarif/pEid-special` (yılbaşı partisi), `Toha018/peid` (boş), `heyliceeee/peid` (okul projesi), `dinopaulo/peid` (spor raporu), `tapiasamantha7122/peid` (404), `ShadowGuard-AI/...` (404), `surcreak/PackIdea` (Android alıştırma), `kotiramprasad` + `aryanmalto9` (PDF raporları — yalnız referans)
- `tesey4ik68/peID` → **700MB Rusça inşaat dokümantasyon uygulaması** (indirme aşamasında tespit edildi, atlandı)

---

## 6. KRİTİK TEKNİK BULGULAR (THANOS'a doğrudan aktarılan)

1. **userdb.sig formatı**: `[ad -> yazar]` + `signature =` (boşlukla ayrılmış hex, `??` joker) + `ep_only = true/false` (+ nadiren `section_start_only`). EP-anchored imzalar Entry Point'ten prefix-eşleşmesiyle aranır.
2. **Trie + 3 mod** (packing-box): ep_only / section_start_only / tam-dosya; orijinal PEiD bunlara Normal/Deep/Hardcore der.
3. **Entropi eşik konsensüsü**: 6.8 (elevated) / **7.2 (ana — Spinel+binscope+entropy-map+K-atc-YARA aynı değerde)** / 7.25 (packlab) / 7.4 (PE-Informer, .rsrc muaf) / 7.5 (pe-anomaly HIGH, DIE-Themida) / 7.6-7.8 (DIE-VMProtect/Zprotect, binscope High).
4. **min_packed_size=256** (Spinel): n bayt log2(n) biti geçemez — küçük bölümlerde entropi sinyali bastırılır.
5. **FFRI FP kanıtı**: ham PEiD imza DB'si temiz dosyalarda %54.8 ateşlenir → EP-imzaları yüksek, tam-dosya imzaları düşük ağırlık; derleyici imzaları (MSVC/Delphi/MinGW…) PACKED değil bilgi.
6. **OR-ensemble kazancı**: %80-95 → **%95.9 TPR** (FFRI Consideration) → THANOS füzyonunda ağırlıklı oylama + anlaşma bonusu.
7. **DIE boşlukları** (FFRI): BeRo 129/130, Neolite 22/130, Yoda karıştırma → PackGenome aile listesi + kendi kurallarımızla kapatıldı.
8. **Rich header** packer'lar tarafından silinir → "Rich yok + MSVC import var" sinyali; Rich VARLIĞI negatif ağırlık. PE-Informer'ın 3.849 girişli comp.id tablosu (MIT) birebir gömüldü (özgün koddaki ölü döngü hatası düzeltildi).
9. **ELF UPX deseni**: bölüm tablosu düşürülür + "UPX!" magic ilk 4KiB'de (Spinel + bağımsız laboratuvar doğrulaması).
10. **Bütçe sertleştirmesi** (Spinel): data.len×32+16MiB — hostil dosyalarda kuadratik patlama engellenir.

## 7. KAPSAM DIŞI / v2 ADAYLARI

- DIE-engine C++ motorunun kendisi (ayrı depo — bu kategoride yok; davranışsal sözleşmesi help/*.md'den çözümlendi)
- PackGenome kaynak .yar üretimi (derlenmiş .yarc — Docker+angr gerekli; kurallar elden yazıldı)
- FrappierLab RNN iz-sınıflandırma (930MB trace dataset — v2'de dinamik modül)
- PANDA dinamik analiz (elManto) — v2 yolu

---

## 8. THANOS+ v2.0 EKLEMESİ — v1.0 analizin kaçırdıkları (dürüst düzeltme)

v1.0 analizinde **hiç değinilmemiş 4 gerçek katkı deposu** ve **DIE .sg desen havuzu**
tespit edildi (bkz. `AUDIT_V1_FINDINGS.md`):

| Depo | Sınıf | v1.0 durumu | v2.0 katkısı |
|---|---|---|---|
| mesaleh/PackiD | gerçek dedektör | **analiz edilmemiş** | C++ PEiD aracı: (değer,maske) yarım-bayt joker modeli + MODE_NORMAL/DEEP/HARDCORE semantiği + EP hizalama düzeltmesi + 4.319 imzalık özgün soy DB |
| tavris/Python-PEiD | imza DB'si | **analiz edilmemiş** | 2 DB (1.832 Neil/BobSoft + 3.592 SANS) — mevcut soyun alt kümesi olduğu doğrulandı |
| bennyhat/peid-finder | araç | **analiz edilmemiş** | EP-dizgi özet tekniği (tanımlama amaçlı — rapor alanları sha256/imphash ile kapsanıyor) |
| DIE fork'ları (0netdbg/JNACHO2001/sunzu94) | DB anlık görüntüsü | yalnız "DB büyüme ölçümü" notu | **1.457 özgün compareEP deseni** çıkarıldı → 1.190'sı master DB'ye girdi + DosX YARA heuristik seti (60+ kural) motorlara taşındı |

Ayrıca v1.0'da "sarmalayıcı" sınıfına atılan **binscope**'un API kombinasyonları ve
**radoi-teodor/detect-it-easy-php**'nin 12 JSON imza DB'sinin alınamadığı, v2.0'da
tamamının eklendiği belgelenir. Sınıflandırma tablosundaki "12 imza DB'si" sayısı v2.0'da
15'tir (PackiD + tavris×2 eklendi).
