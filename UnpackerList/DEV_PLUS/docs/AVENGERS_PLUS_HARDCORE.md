# THANOS_PLUS_HARDCORE_FULL_CPP — AVENGERS_PLUS_HARDCORE

> **DEV_PLUS v2.0 — "AVENGERS_PLUS_HARDCORE"** · 95 deponun "her satırı, her
> algoritması, her kodu, her kelimesi, her işlevi" denetiminden çıkan EKSİK
> algoritmaların TAMAMI tek projede birleştirildi.
>
> Denetim: Kategori 12 "Packer Tespit & Analiz" 95 depo — 92'si indirildi ve
> satır-satır envanterlendi (`tools/hardcore_inventory` disiplini), 1 boş depo
> (0 dosya), 1 silinmiş (HTTP 404), 1 silinmiş varyant (özdeş içerik erişilebilir).
> 4 paraya yönelik kötücül depo (Facebook hesap kırma) yalnızca packer-analizi
> İÇERMEDİĞİNİ doğrulamak için okundu — hiçbir işlevi taşınmadı.

## Sürüm hiyerarşisi

| Sürüm | Kapsam |
|---|---|
| v1.0 THANOS | 5 motor (T H A N S) |
| v2.0 THANOS+ | 19 imza kaynağı birleşimi + FP hijyeni |
| v3.0 HARDCORE | 95-depo ilk denetimi → T+ H+ O+ motorları |
| v4.0 FULL_CPP | tek ikili thanos_pipe, %100 C++ |
| v5.0 GOD MOD SSS TIER | DEEP 24 kategori tam süpürme hasadı (Ω motoru) |
| DEV_PLUS v1.0 | UNPACK motoru (up_algo/up_upx/up_formats/up_engine) — "AVENGERS(PLUS)" |
| **DEV_PLUS v2.0 — AVENGERS_PLUS_HARDCORE** | **95-depo yeniden denetimi: eksik algoritmaların tamamı + UNPACK'e deşifre (decrypt) ve gömülü-nesne çıkarma (carve) yolları** |

## YENİ modüller (95-depo denetiminin eksik listesi)

### UNPACK tarafı (thanos_up'a yeni yollar)
| Modül | İşlev | Kaynak (depo:dosya:satır) |
|---|---|---|
| `up_crypt` | **Şifreli-PE KPA deşifresi** — XOR-XNOR/ADD-SUB/SUB-REV, anahtar uzunluğu 1-20; anahtar kurtarma + bayt-özdeş gidiş-dönüş | DIE/DosX `__GenericHeuristicAnalysis_By_DosX.7.sg:15634-15761` (scanBufferForEncryptedPe + verifyEncryptedPeSignature + anahtar-ofset tabloları) |
| `up_carve` | **Gömülü nesne ÇIKARMA** — 18 magic (entropy-map) + 11 magic (neoz: BMP/WebP/WAV/AVI/MP4/MP3/Ogg/FLAC/WASM/TTF-WOFF) + PNG IEND yürüyüşü + ZIP EOCD+yorum + JPEG EOI boyut çözücüleri + miras-boyut + metin sınıflama (BOM/satır-sonu/shebang/dil) | entropy-map `carve.py:23-175` + neoz `fileinfo.rs:139-224, 227-481` |
| CLI | `thanos_up decrypt <f>` · `thanos_up carve <f> -o DIR` · unpack'e otomatik crypt→carve yolları | — |

### Bulucu tarafı (eksik algoritmaların portu)
| Modül | İşlevler | Kaynak |
|---|---|---|
| `aph_forensics` | Enigma sürüm damgası (major.minor + build tarihi) · VMP 2.x **yapısal** dedektörü (son-5'te ≥3 boş bölüm + EP son dolu bölümde + 0xE0000060∧H>7.6 ya da 2×"9C 8D 64") · Arxan GuardIT EP zinciri (skipJumpsAndNops + PUSH→LEA RSP→MOVUPD→PUSH 0x10/TEST RSP) · RPCrypt rcXorLayout zincir doğrulaması · PEUnion referans doğrulaması · Nuitka sürüm çıkarıcı (PyStructSequence RIP-göreli yürüyüş) + OneFile · cx_Freeze taban kimliği (pythonNN.dll + Py_* + stub dizgileri + service/console/GUI) · **Yamalı-UPX** import şekli · VB6 P-Code/Native · .NET hedef çerçevesi (antifake regex'li) · lisans/trial katmanı · MSBuild build-event kötücül düzeni · InstallShield stored PE + seyrek-ızgara · ELF .comment derleyici/linker kimliği · APK framework kayıtları (Flutter/Kivy/Cordova/Qt/IL2CPP/Godot/RenPy/OpenCV/Kotlin/RN/Xamarin/Walle/LSPatch) · Android ELF koruyucuları (APKiD ailesi: Zimperium/DexGuard/RootBeer/Bangcle/360/Ijiami/Tencent) · Mach-O LC_BUILD_VERSION platform/SDK + Swift/ObjC/Go · .NET anti-analizi (AntiILDASM/AntiDe4dot/...) · **kötücül-aile tablosu** (536 YARA kuralı → 514 aile / 2803 dizgi, `thanos_pipe malware-yara` ile saf C++ üretim) | DIE db/PE+db/ELF+db/APK+db/MACH *.sg + yara_rules (satır referansları kod içinde) |
| `aph_authenticode` | WIN_CERTIFICATE → DER → CMS SignedData → SignerInfo eşleşmeli **imzalayan CN/O, veren CN, geçerlilik, seri** | neoz `authenticode.rs:38-193` |
| `aph_floss` | Kod çözücü-fonksiyon adayı puanlaması (nzxor/shift/mov sayımı + security-cookie filtresi + tight-loop + ağırlıklı skor + ilk-20) + Go stack-string çıkarımı (amd64/i386 desenleri birebir) | FLOSS `features/extract.py:50-365`, `identify.py:84-133`, `language/go/extract.py:40-130` |

### Düzeltmeler (denetimde bulunan hatalar)
| Hata | Düzeltme |
|---|---|
| `elfRelro` asla atanmıyordu → her ELF'e haksız +8 "RELRO-yok" | PT_GNU_RELRO (0x6474E552) taraması eklendi |
| Fat Mach-O magic'i LE okunuşla 0xCAFEBABE'ye karşılaştırılıyordu → **hiçbir fat ikili tanınmıyordu** | 0xBEBAFECA düzeltmesi + fat32/fat64 BE girdi çözümü (fat64 32 bayt) |
| Spinel kayan pencere `step>window` durumunda artımlı güncelleme iki pencerenin dışını okuyordu | reload yolu (entropy.zig:141-151) |
| histogramDistance boş girdide ÷0 (NaN) + kelepçesiz | boş-girdi koruması + min(1.0) |
| differingBytes uzunluk farkını saymıyordu | uzunluk farkı dahil (diff.zig:39-44) |
| Rich denetimi yalnız "toplam sıfır" durumunu görüyordu | import-sayısı tutarlılığı + kaynak-boyut kontrolü (Manalyze'ın 3 bulgusu) |
| UTF-16 IOC taraması yalnız çift hizayı deniyordu | hizalama hatasında idx+=1 (tek-hizalı dizgiler) |
| `; format = msdos` kapılı imzalar asla ateşlenmiyordu (EP hesaplanmıyordu) | MS-DOS EP = header*16 + (CS<<4) + IP (packing-box msdos.py) |
| MSDOS EP imzaları · BOM'lu userdb ilk satırı düşüyordu · tek `?` jokeri reddediliyordu | sigengine: msdosEntryOff + BOM soyumu + tek-? kabulü |
| .NET yalnız "isDotNet" biti idi | COR20/CLI başlık: BSJB çalışma-zamanı sürümü + ILONLY/32BIT/STRONGNAME/NATIVE_EP |
| Mach-O EP ölüydü (entryoff=-1) + BE desteklenmiyordu | LC_MAIN entryoff + uçbirim-duyarlı okuma + MH_PIE/MH_NO_HEAP_EXECUTION/MH_ALLOW_STACK_EXECUTION + LC_UUID |
| ELF uçbirim/uzun-numara desteği yoktu | BE ELF + shnum==0→shdr[0].sh_size + shstrndx==0xFFFF→shdr[0].sh_link |
| PyPackerDetect EP-bölümü kuralları kaynaktan sapan üç yerdeydi | ".BSS" büyük-küçük harf duyarlı liste · uçlar-dahil vsize-only overlap · Delphi-BSS dışlayıcılığı |
| RWX şiddeti kod-adlı bölümde MEDIUM'da kalıyordu | pe-anomaly: kod-adı MEDIUM, diğerleri CRITICAL |
| 11 DosX yara anomalisi eksikti | SuspiciousImageBase/ZeroSizedOptionalHeader/EntryPointBeyondImage/SectionNameNonPrintable/ResourceHighEntropy/ResourceDominatedBinary/DOSStubMissing/SelfModifyingHeaders/CLRHeaderInNativePE (+TinyPE/AuthenticodeCorrupt zaten vardı) |
| risk modelinde ilginç-dize/kaynak/şüpheli-kütüphane payları yoktu | +1×10 dize · +5 kaynak · +8 şüpheli kütüphane (binscope analyzer.rs:1801-1817) |
| IOC kategorileri eksikti | ipv4 + winapi + crypto kategorileri · URL herhangi-yerde · hkcr/hku · her-sürücü yol · genel unix yolu |
| PackGenome "N of them" 0.7 indirgeme + overlay kaçınma yoktu | kural bayrağı `overlay_avoid` + ⌊0.7·N⌋ indirgemesi |
| normalizeFamily artık eş adları kaçırıyordu | vfp&exeNc / 1337 Exe Crypter / Stelth PE / BeRo |
| tarama-sonucu çakışma çözümü yoktu | DIE _FixDetects.9.sg: AHpacker∧ExE Pack, Turbo∧Microsoft Linker, Delphi tool, >1 derleyici→VC++, MSIL/C#→C# |
| --diff Spinel'in basitleştirilmiş alt kümesi idi | TAM port: blok konum-durumları + hash-onaylı **taşınma** tespiti + aralık entropileri + (isim,tekrar) eşleştirmeli diffSections |
| RDTSC yalnız 1-2 EP imzasının içindeydi | genel statik gösterge (elManto dinamik bulgusunun statik vekili) |
| relocCount alanı asla dolmuyordu | .reloc blok sayımı (Minhduc0204 "Relocations" özelliği) |
| CreateProcessA şüpheli-API listesinde yoktu | CORE listesine eklendi (Minhduc 4-API setinin 4.'sü) |

## Bilinçli kapsam dışı (95-depo denetimi — fiziksel gerekçelerle)

| Konu | Neden |
|---|---|
| FLOSS emüle tabanlı stack-string/tight-string kurtarma | x86 emülatörü gerekirir — statik alt küme (aph_floss) portlandı |
| DosX EP komut-düzeyi ispat motoru (traceEp* ailesi, ~7600 satır JS) | tam x86 kod-çözücü + sembolik kanıt gerektirir; EP bayt-deseni katmanı (mevcut) + Arxan zincir yürüyüşü (yeni) statik karşılıklarıdır |
| .NET method-düzeyi IL taraması (MethodDef gövdesi eşleştirme) | tam meta-veri yığını gezgini gerekirir; COR20/BSJB+hedef-çerçeve+anti-analiz katmanı portlandı |
| PANDA/QEMU iz, RNN/GRU iz-modelleri, PMU donanım sayaçları, ML sınıflandırıcılar | modallite dışı (izleyici v3.0 kararları — HARDCORE_95_MATRIX.md) |
| 4 phishing aracı deposunun işlevleri | kötücül — yalnızca packer-analizi içermedikleri doğrulandı, hiçbir kod alınmadı |
| FFRI etiketli-veri kümesi değerlendirme arabası | araç değil veri-bilimi altyapısı; sözlük/FP-dersi katkıları zaten füzyonda |

## Testler

| Paket | Sonuç |
|---|---|
| `tests/run_tests.sh` (v5.0 gerileme) | 35 geçti · 6 ortam-atlaması (upx/cmake yok) — taban çizgisiyle özdeş |
| `tests/devplus_tests.sh` (v1.0 unpack) | 4/4 (up_algo 7/7 dahil) |
| `tests/aph_tests.sh` (**AVENGERS yeni**) | **34/34** — şifreli-PE gidiş-dönüş (3 şifre × bayt-özdeş), carve boyut çözücüleri (PNG/ZIP/JPEG), 15 forensik tespit, MS-DOS EP, Spinel taşınma tespiti, gen-yara, 0 FP |
| `thanos_up sss --selftest` | 59/59 |

## İkililer

`thanos` / `thanos_up` (Linux x86-64) · `thanos.exe` / `thanos_up.exe`
(Windows x86-64, llvm-mingw statik) — C++17, sıfır çalışma-zamanı bağımlılığı.

## Kullanım

```
thanos_up decrypt SIFRELI.exe -o acik.exe     # KPA anahtar kurtarma + deşifre
thanos_up carve yuk.exe -o cikti/             # gömülü nesneler (boyut çözücülü)
thanos_up unpack yuk.exe -o dir/              # UPX/PyInstaller/wxapkg/asar/crypt/carve
thanos --diff A B                             # Spinel TAM yapısal-diff
thanos --gen-yara ornek.exe                   # binscope IOC-skorlu YARA sentezi
thanos_up sss / tarama / plan / envanter / graf / ozdenetim
```
