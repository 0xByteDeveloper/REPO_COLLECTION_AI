# GOD MOD SSS TIER — AVENGERS_PLUS_HARDCORE UNPACKER

**THANOS_PLUS_HARDCORE_FULL_CPP — DEV_PLUS v3.0 "GOD MOD SSS TIER"**
Bulucu: v5.0 GOD MOD SSS TIER Packer Bulucu (değişmedi) + UNPACK motoru: 796-depo
satır-satır denetiminin tüm algoritmaları tek projede.

## Bu sürüm neyi getiriyor (v2.0 AVENGERS_PLUS_HARDCORE → v3.0 GOD MOD SSS TIER)

Önceki sürüm 95 depoyu (kategori 12 — Packer Tespit & Analiz) denetlemişti.
Bu sürüm **DEEP listesinin 24 kategorisinin tamamı** için repo seçimi yapıp
**796 depoyu indirdi, satır-satır denetledi** ve eksik algoritmaların tamamını
C++17 olarak tek projeye taşıdı:

| Küme | Kategoriler | Repo sayısı | Başlıca algoritmalar |
|---|---|---|---|
| A native-VM | VMProtect · Themida/WinLicense · Devirt | 77 | VMP EP imza tablosu (sürüm derecelendirmesi), PACKER_INFO+LZMA statik açma, VMP3 filigranı, Themida sürüm merdiveni, TIGER/FISH/RISC/CISC makine-ID, Themida 2.x magic-jump tablosu, gavz anti-debug imzaları, VMP 3.0.9 handler desenleri |
| B .NET | ConfuserEx · Eazfuscator · Reactor · SmartAssembly · de4dot · Enigma | 188 | de4dot ~100-obfuscator tablosu, ConfuserEx 7 kripto sabiti + AntiTamper çözücü, KoiVM (fish/0x68736966), Reactor AES+NecroBit desenleri, Eazfuscator PY0+crypto, EVB VFS+aPLib, Enigma Protector XOR/RC4 desenleri |
| C native | UPX · Klasik PE · Emulator | 112 | UPX tam format tablosu (sürüm/biçim/yöntem baytları), yamalı-UPX geri kazanımı, bozuk-magic onarımı (YTS./UUU.), MoleBox STB, SafeDisc IOCTL+LCG, SecuROM virusek, HackShield hsupdate.env, SFFS Blowfish, tElock, XPACK statik, unipacker OEP/dump/IAT çekirdeği |
| D Android | Mobil 脱壳 · APK/Dex | 44 | DEX oyma+onarım (map_list + SHA1/adler32), APK ZIP EOCD geriye-tarama, APK imza bloğu v2/v3, Android paketleyici saplama-sınıf tablosu, ART ofset tablosu |
| E py/node | PyInstaller · Electron/asar | 75 | PyArmor v8 statik açma (PY0 + AES-128-CTR sayaç=2 + MD5 anahtar), PYZ, marshal tür kodları, pyc 3.14/3.15 magic, asar çift-pickle LE zinciri (3 hata düzeltildi!), bütünlük+unpacked+asarmor, Hermes HBC tam format, bytenode V8 cache, CRX3 |
| F script | JS · JVM · AutoIt | 84 | AutoIt A3X EA05/EA06 (MT19937 + RANROT-B + LZSS — bayt-özdeş oracle), obfuscator.io dizi+döndürme+base64+RC4 statik çözümü, p.a.c.k.e.r radix çözümü, sojson/Akamai/JSFuck/jjencode tespitleri, JVM obfuscator şekil imzaları |
| G kurulum-fw | NSIS/Inno/IS/MSI · wxapkg · Firmware | 93 | Inno sürüm tablosu, NSIS firstheader+blok haritası, InstallShield CAB (ISc + dosya tablosu), MSI/CFB/MSCF, InstallScript 0xF1, wxapkg PC AES-256-CBC çözme (V1MMWX), binwalk 50-magic tablosu, uImage/boot.img/AVB, D-Link SHRS/encrpted_img AES anahtarları |
| H oyun-diğer | Oyun · Serbest · Tespit | 89 | IL2CPP metadata sürüm tablosu (16→31 → Unity sürümü), UnityFS bayrakları, RPA-3.0/ALT-1.0, Unreal pak footer, VPK, utoc, Godot GDPC (gömülü exe), GameMaker FORM+GEN8, Steam DRM (SteamXor+XTEA+AES), COFF makine tablosu, Mach-O cryptid (FairPlay), Electron fuse'ları |

## Yeni komutlar (thanos_up)

```
a3x      <dosya> [-o DIZIN]           AutoIt A3X açma (EA05/EA06, LZSS) — bayt-özdeş
evb      <dosya> [-o DIZIN]           Enigma Virtual Box VFS + aPLib + parçalı akış
steam    <dosya>                      Steam DRM incelemesi (appId/OEP/AES anahtarları)
pyarmor  <dosya> <runtime> [-o DIZIN] PyArmor v8 statik açma (AES-CTR, marshal çıktısı)
dex      <dosya> [-o DIZIN] [--derin] DEX oyma + onarım + APK imza bloğu + ZIP analizi
jsdec    <dosya>                      JS deobfuscation (obfuscator.io/p.a.c.k.e.r statik)
bicim    <dosya>                      30+ biçim kimliği (oyun/kurulum/firmware/HBC/CRX3)
wxadec   <dosya> <wxid> [-o dosya]    PC wxapkg V1MMWX çözme (PBKDF2+AES-256-CBC+XOR)
```

Mevcut: sss · tarama · plan · envanter · unpack · decrypt · carve · yontemler · graf · ozdenetim · --serve

## Tespit motoruna eklenen katman (sss)

`up::gmd::detectExtras` — SssEngine'in her taramasında çalışır:
de4dot tablosu, ConfuserEx sabitleri, KoiVM, Reactor/Eazfuscator işaretleri,
VMP EP imzaları + PACKER_INFO + filigran, Themida merdiveni + makine-ID +
gavz, UPX ARTeam damgaları, CAPE loader YARA, JVM obfuscator'ları, Android
.so tablosu, Electron fuses, Mach-O cryptid, kurulum çıkarıcıları, oyun
biçimleri, firmware, HBC/bytenode/CRX3, AutoIt, EVB, Steam, PyArmor, JS.

## Kritik hata düzeltmeleri (denetim bulguları)

1. **asar_extract**: BE okuma → LE çift-pickle zinciri; veri başlangıcı
   `8 + headerSize`; iç içe JSON yürüyüşü; unpacked/integrity/asarmor.
2. **wxapkg_extract**: `0xED` EOF'ta değil **@13**; `fileCount` **@14**;
   girdi ofsetleri **MUTLAK** (dataStart'e göre değil); `dataStart = 14 + indexLen`.
   (Gerçek wxapkg üzerinde doğrulandı: 161 dosya çıkarıldı.)
3. **DEX map_list** girdi düzeni (tip @+0, ofset @+8) — gerçek dex üzerinde doğrulandı.

## Kripto çekirdeği (gm_crypto — sıfır bağımlılık)

AES-128/256 (ECB/CBC/CTR) · MD5 · SHA-1 · SHA-256 · HMAC-SHA1/256 ·
PBKDF2-HMAC-SHA1 · RC4 · XTEA (Steam CBC zinciri) · SteamXor ·
MT19937 (AutoIt özel temper'i) · RANROT-B/LAME (çift dönüşümlü) —
tümü RFC 2202/6070/1050 + FIPS-197 vektörleriyle ve autoit_ripper
Python oracle'ıyla bayt-özdeş doğrulandı.

## Testler

- `tests/godmod_tests.sh` — **51/51** (gerçek repo örnekleri + sentetik biçimler)
- `tests/aph_tests.sh` — 34/34 (AVENGERS_PLUS_HARDCORE v2.0 seti, aynen)
- `tests/run_tests.sh` — 35 geçti + 6 ortam-atlaması (v4.0 seti, aynen)
- `tests/devplus_tests.sh` — 4/4 (biçim çıkarıcıları GERÇEK biçimlere güncellendi)
- SSS öz-denetim — 59/59 PASS
- Yanlış pozitif disiplini — sistem ikililerinde 0 FP

## Derleme

```
make thanos_up        # Linux (g++ -std=c++17, sıfır bağımlılık)
make thanos_up.exe    # Windows çapraz (llvm-mingw / mingw-w64 x86_64)
```

## Kaynak disiplini

Her sabit repo kanıtlıdır (docs/SOURCES.md + spec dosyaları). 796-depo seçimi:
24 DEEP kategorisi × adı geçen repolar + açıklamada anılan araçlar +
yıldız-sıralı algoritma depoları; içeriksiz/boş/silinmiş repolar ayrı
kayıtlıdır. Denetim raporları ve uygulama spesifikasyonları
`scripts/gm/spec_*.md` konumunda saklanır.
