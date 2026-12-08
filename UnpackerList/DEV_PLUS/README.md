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
