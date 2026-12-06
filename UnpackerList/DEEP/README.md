# DEEP — ReverseAll Unpacker Kataloğu · WebGUI (C++)

**DEEP**, [ReverseAll](https://github.com/0xByteDeveloper/ReverseALL) projesinin
unpacker/deobfuscator kataloğunu (`unpackerlist.md`) masaüstünde gezilebilir bir
**WebGUI**'ye dönüştüren, tek çalıştırılabilir dosyalık bir **C++** uygulamasıdır.

```
┌─────────────────────────────────────────────────────────────┐
│                    DEEP (bin/DEEP.exe)                       │
│                                                              │
│   ┌────────────┐   gömülü    ┌──────────────────────┐        │
│   │  C++ çekirdek │ ───────▶ │   Controller.html     │        │
│   │  70.864 depo  │  servis   │   (WebGUI, tarayıcı)  │        │
│   │  24 kategori  │ ◀──────── │                      │        │
│   │  API (/api/*) │  fetch    │  JS arayüz katmanı    │        │
│   └────────────┘   C++ → HTML → C++ döngüsü          │        │
└─────────────────────────────────────────────────────────────┘
```

## Hızlı Başlangıç

1. `bin/DEEP.exe` dosyasına çift tıkla (Windows) ya da Linux'ta `./bin/DEEP` çalıştır.
2. Konsol çıktısı:
   ```
   [17:31:09] DEEP v1.0 — ReverseAll Unpacker Katalogu
   [17:31:09] Veri: 70864 depo / 24 kategori (tarama: 2026-12-03)
   [17:31:09] WebGUI : http://127.0.0.1:8775/
   ```
3. Tarayıcı otomatik açılır (açılmazsa adresi elle gir).

**Port:** Öncelikli port `8775`'tir. Port doluysa sunucu otomatik olarak sıradaki
boş portu (8776, 8777, …) seçer ve seçtiği adresi konsola yazar.

## Ne Yapıyor?

- **Kategori listesi (ana sayfa):** 24 koruyucu/kategori kartı, her biri renkli
  kalkan logosu, depo sayısı, tier dağılım çubuğu ve öne çıkan 3 depo ile.
  VMProtect, Themida, Eazfuscator, ConfuserEx, .NET Reactor, UPX, Android 脱壳,
  PyInstaller, wxapkg, Firmware, **Serbest** (devirt / oyun / serbest geliştirici)
  ve dahası.
- **Tier listesi (başarı listesi):** Bir kategoriye tıklayınca o ailenin bütün
  depoları yıldız sırasıyla tier bantlarına (S+, S, A, B, C, D) ayrılır; her
  satırın altında ne yaptığı yazar. Tier şeridinden filtrele, kategori içinde ara,
  sayfala.
- **Büyük öğretici panel:** Bir depoya tıklayınca açılır — *Ne Yapıyor?* /
  *Nasıl Çalışıyor?* / *Başarı Durumu* / *Sürümleri Kapsamı* bölümleri, aktif
  bakım bilgisi, sürüm etiketleri, aynı kategoriden öne çıkanlar ve GitHub bağlantısı.
- **Genel arama:** Başlıktaki kutudan bütün katalogta ara (ilk 300 sonuç,
  yıldız sırasıyla).

### Tier sistemi (yıldız tabanlı)

| Tier | Eşik | Anlamı |
|---|---|---|
| **S+** | ≥ 5.000 ★ | Efsane — ekosistemin standart aracı |
| **S** | ≥ 1.000 ★ | Kanıtlanmış — alanında referans |
| **A** | ≥ 100 ★ | Güçlü topluluk desteği |
| **B** | ≥ 20 ★ | Bilinen, kullanılan araç |
| **C** | ≥ 1 ★ | Niş veya az bilinen |
| **D** | 0 ★ | Yeni / gözden kaçmış |

## Klasör Yapısı

```
DEEP/
├── bin/
│   ├── DEEP.exe        # Windows x64 (statik, tek dosya — çalıştırmak için sadece bu yeter)
│   └── DEEP            # Linux derlemesi (aynı kaynak)
├── src/
│   ├── main.cpp        # HTTP sunucu + API uçları + veri ayrıştırma + port fallback
│   ├── http_server.hpp # Minimal taşınabilir HTTP katmanı (WinSock2 / POSIX)
│   ├── knowledge.hpp   # 24 kategori için Türkçe öğretici bilgi tabanı
│   ├── data.hpp        # ÜRETİLDİ: gömülü katalog (unpackerlist.md'den)
│   └── controller_html.hpp  # ÜRETİLDİ: gömülü WebGUI (web/Controller.html'den)
├── web/
│   └── Controller.html # WebGUI kaynağı (tek dosya; CSS+JS dahil, dış bağımlılık yok)
├── tools/
│   └── embed.py        # unpackerlist.md + Controller.html → gömülü .hpp üretici
├── build_windows.bat   # MinGW derlemesi (MSVC alternatifi yorumda)
├── build_linux.sh
└── README.md
```

## C++ → HTML → C++ Döngüsü

1. **C++ katmanı** tüm veriyi exe'nin içine gömer (data.hpp: 70.864 depo,
   controller_html.hpp: arayüz) — ek dosya/ internet gerektirmez.
2. **HTML katmanı** tarayıcıda çalışır; sayfaları çizer.
3. **HTML, C++'a geri döner:** arayüzdeki her etkileşim (`/api/*` uçları) gömülü
   C++ sunucuya fetch isteği atar, C++ JSON üretir, HTML işler — döngü tamamlanır.

### API uçları

| Uç | İşlev |
|---|---|
| `GET /` | Controller.html (gömülü WebGUI) |
| `GET /api/stats` | Toplam depo/kategori/tarama tarihi |
| `GET /api/categories` | 24 kategori + tier dağılımı + ilk 3 depo |
| `GET /api/cat?i=&p=&n=&q=&t=` | Kategori tier listesi (sayfalama, arama `q`, tier filtresi `t`) |
| `GET /api/repo?fn=owner/repo` | Depo detayı + öğretici bilgi + sürümler + benzerler |
| `GET /api/search?q=` | Global arama (ilk 300, yıldız sırasıyla) |

## Derleme

### Windows (MinGW-w64)
```bat
build_windows.bat
:: veya elle:
:: x86_64-w64-mingw32-g++ -std=c++17 -O2 -static src\main.cpp -o bin\DEEP.exe -lws2_32 -lshell32
```

### Windows (MSVC — Visual Studio Geliştirici Komut İstemi)
```bat
cl /utf-8 /std:c++17 /EHsc /O2 src\main.cpp /Fe:bin\DEEP.exe ws2_32.lib shell32.lib
```
> Not: `knowledge.hpp` UTF-8 Türkçe metin içerir; MSVC için `/utf-8` bayrağı zorunludur.

### Linux
```bash
./build_linux.sh
# veya: g++ -std=c++17 -O2 src/main.cpp -o bin/DEEP
```

## Veriyi Güncelleme

`unpackerlist.md` güncelliğinde gömülü veriyi yeniden üret:

```bash
# DEEP klasörünün bir üstündeki unpackerlist.md için:
python3 tools/embed.py ../unpackerlist.md
# sonra yeniden derle
```

`embed.py` MD'yi ayrıştırır (24 kategori, tablo satırları), kompakt `DEEP1`
formatına çevirir ve `src/data.hpp` + `src/controller_html.hpp` dosyalarını üretir.
Üretilen dosyalar depoya dahildir; Python olmadan da derleme yapılabilir.

## Veri Kaynağı

- Katalog: `unpackerlist.md` — **70.864 depo / 24 kategori** (tarama: 2026-12-03,
  245 sorguluk GitHub Search API ailesi, canlı API denetimli false-positive temizliği).
- Her satır: hedef koruyucu, depo adı, yıldız, son güncelleme, açıklama.
- Öğretici metinler: `src/knowledge.hpp` (koruyucu aile başına elle yazılmış
  "nedir / nasıl çözülür / tipik sürümler" bilgi tabanı).

## Notlar

- Sunucu yalnızca `127.0.0.1` (localhost) dinler; dışarıdan erişilemez.
- Veri anlık görüntüdür (exe içine gömülü); güncel yıldızlar için GitHub sayfasına bak.
- Windows Defender/smartscreen ilk çalıştırmada uyarı verebilir (imzasız exe) —
  "Yine de çalıştır" de.
