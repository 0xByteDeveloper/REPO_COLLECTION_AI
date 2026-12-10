# THANOS_PLUS_HARDCORE_FULL_CPP — DEV_PLUS
## AVENGERS_PLUS_HARDCORE — v5.0 bulucu + v2.0 UNPACK motoru

**DEV** (v5.0): paketleyici/packer BULUCU (DEEP 24 kategori · 70.863 depo tam
süpürme hasadı — `thanos sss <dosya>` her tespiti "hangi deponun hangi
satırından" bulduğunu yazar). Bulucu motorları değişmedi.

**DEV_PLUS v1.0** (unpack motoru): `up_algo` (NRV2B/D/E · LZMA1 · DEFLATE ·
UPX filtreleri) · `up_upx` (PE32/PE32+ + ELF32/64 — `upx -d` bayt-özdeş) ·
`up_formats` (PyInstaller 5.x+6.x, asar, wxapkg) · `up_engine` (kademeli
planlayıcı + envanter).

**AVENGERS_PLUS_HARDCORE (v2.0)** — 95 deponun "her satırı, her algoritması,
her kodu, her kelimesi, her işlevi" yeniden denetimi; eksiklerin tamamı tek
projede:
- `up_crypt` — **şifreli-PE KPA deşifresi** (DIE/DosX anahtar-ofset tablolarıyla;
  XOR-XNOR/ADD-SUB/SUB-REV, klen 1-20) → `thanos_up decrypt <f>`
- `up_carve` — **gömülü nesne çıkarma**: entropy-map 18 + neoz 11 magic, PNG
  IEND / ZIP EOCD / JPEG EOI boyut çözücüleri, miras-boyut, metin sınıflama →
  `thanos_up carve <f> -o DIR`
- `aph_forensics` — Enigma sürümü · VMP 2.x yapısal · Arxan GuardIT zinciri ·
  RPCrypt rcXorLayout · Nuitka sürümü+OneFile · cx_Freeze · yamalı-UPX ·
  VB6 P-Code · .NET hedef çerçevesi · lisans katmanı · MSBuild kötücülü ·
  InstallShield stored · ELF derleyici · APK framework'leri · Android ELF
  koruyucuları · Mach-O araç zinciri · .NET anti-analizi · 514 kötücül aile
  (536 YARA kuralından saf C++ hatıyla üretilen tablo)
- `aph_authenticode` — WIN_CERTIFICATE→DER→CMS imzalayan CN/O/veren/seri
- `aph_floss` — FLOSS statik kod çözücü aday puanlaması + Go stack-string
- 16 hata düzeltmesi (fat Mach-O hiç tanınmıyordu · elfRelro asla atanmıyordu ·
  Rich/import tutarlılığı · UTF-16 tek-hiza · MS-DOS EP ölüydü · Spinel reload
  yolu · differingBytes uzunluk farkı · PyPackerDetect EP kuralları ·
  11 DosX anomalisi · risk modeli artıkları · IOC kategorileri · ...)

Derleme: `make devplus` (Linux) · `make CXXWIN=<mingw-g++> thanos_up.exe`.
Test: `bash tests/run_tests.sh` (35+) + `bash tests/devplus_tests.sh` (4/4) +
`bash tests/aph_tests.sh` (**34/34 AVENGERS**) + `thanos_up sss --selftest` (59/59).

Kullanım: `thanos_up decrypt|carve|unpack|plan|envanter|yontemler|graf|sss|tarama`
+ `thanos --diff` (Spinel TAM port) · `thanos --gen-sig` · `thanos --gen-yara`.

---

# GOD MOD SSS TIER (v3.0) — AVENGERS_PLUS_HARDCORE UNPACKER

**796 depo · 24 DEEP kategorisi tamamı · satır-satır denetim** — eksik
algoritmaların tamamı tek projede (detay: `docs/GOD_MOD_SSS_TIER_AVENGERS.md`):

- `gm_crypto` — AES-128/256 (ECB/CBC/CTR) · MD5 · SHA-1/256 · HMAC · PBKDF2 ·
  RC4 · XTEA · MT19937 · RANROT-B (RFC/FIPS vektörlü, oracle doğrulamalı)
- `up_gm_formats(2)` — AutoIt A3X (EA05/EA06 bayt-özdeş) · EVB+aPLib · Steam
  DRM · PyArmor v8 statik · Hermes HBC · bytenode · CRX3 · Inno/NSIS/ISc/MSI/
  MSCF/inx · oyun biçimleri (IL2CPP/Unity/Unreal/VPK/Godot/GameMaker/RPA/
  RGSSAD) · firmware (binwalk tablosu + uImage/boot/AVB + D-Link AES) ·
  Android (DEX oyma+onarım + ZIP + imza bloğu) · wxapkg V1MMWX çözme · XPACK ·
  VMP EP imzaları + PACKER_INFO + filigran · Themida merdiveni + makine-ID
- `up_gm_rnc` — **RNC (Rob Northen Compression) v1**: imza+başlık çift-CRC16
  doğrulaması + tam Huffman×3/LZ77 açma (Kaynak: aybe/RNCUnpacker —
  Simon Tatham algoritması; gidiş-dönüş testi bayt-bayt doğrulandı)
- `up_gm_js` — obfuscator.io (dizi + döndürme + base64 + RC4 statik) ·
  p.a.c.k.e.r (radix çözümü) · JSFuck/sojson/Akamai/webpack tespitleri
- `up_gm_detect` — de4dot ~100-obfuscator tablosu + ConfuserEx kripto sabitleri
  + KoiVM + JVM şekilleri + Electron fuses + Mach-O cryptid + Android .so
  tablosu → `sss` motoruna katman
- **P03/P04 el denetimi tespitleri** — LoGiC.NET (filigran) · DarksVM (KoiVM
  mod) · XUnion (UnXorToString/GetDelegateForPtr) · DotWall (deneme
  filigranı, UTF-16) · MemeVM.Runtime · Specter (Python, çift-koşul)
- **3 kritik hata düzeltmesi**: asar LE pickle zinciri · wxapkg mutlak-ofset
  düzeni · DEX map_list girdi düzeni

Yeni komutlar: `a3x` `evb` `steam` `pyarmor` `dex` `jsdec` `bicim` `wxadec` `rnc`

Testler: **62/62 GOD MOD** + 34/34 AVENGERS + 4/4 DEV_PLUS +
59/59 öz-denetim · 0 FP

# GOD MOD SSS TIER — FAZ 2 (v3.1): 70.864-REPO TAM SWEEP

**DEEP listesinin 70.864 reposunun TAMAMI** part-part (P01-P17) indirilip
her satırı taranıyor; bulgeler motor tablolarına otomatik entegre oluyor
(detay: `docs/GOD_MOD_FAZ2_70K.md` — pipeline durumu `scripts/godmod2/`):

- `up_gm_sweep.cpp` — 4 katmanlı sweep taraması:
  - **kSweepDie**: DIE (10.923) + PEiD master (8.360) imza-DB'lerinden
    aile-normalize hex imzalar (FP-elemeli)
  - **kSweepPG**: PackGenome (CCS'23) unpacking-stub imzaları — **K-of-N**
    eşleşme + overlay-öncesi konum filtresi
  - **kSweepHex**: 70K taramadan frekans-doğrulanmış yeni magic'ler
    (≥4 repo, ≥2 non-fork)
  - **kSweepVer**: packer-sürüm string merdivenleri (VMProtect 1.25→3.9.4,
    ASPack/tElock/NSPack/Themida/ConfuserEx/Reactor …) — ASCII + UTF-16LE
- `up_gm_detect.cpp` — **VMProtect 3.5.1 kaynak sızıntısı katmanı**
  (MulanYueh/VMProtect3.5.1): EP'de `mov eax,0xDEADC0DE` (loader hata yolu) ·
  FACE0000 runtime marker'ları · 3.5.x rastgele bölüm adı şeması ·
  3100-bayt sahte export (CheckDebugger) · SDK marker · gizli PACKER_INFO
- **FP disiplini**: her aday imza 12 temiz sistem ikilisinde denenir;
  eşleşen elenir → motor 0 FP (ls/python3/bash/git/curl/make)
- Süreklilik: `manifest.json` repo-durum kaydı — oturum kesilse kaldığı
  yerden devam (`runner.sh` + `watcher.sh` otomatik entegrasyon)
