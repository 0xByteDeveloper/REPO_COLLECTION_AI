# UIManager — MMORPG Oyun Kataloğu · WebGUI (C++)

**UIManager**, [MMORPG_Clientless_Cheat](../) araştırmasının oyun kataloğunu
(539 oyun / 159.137 repo) masaüstünde gezilebilir bir **WebGUI**'ye dönüştüren,
tek çalıştırılabilir dosyalık bir **C++** uygulamasıdır.

```
┌─────────────────────────────────────────────────────────────┐
│                   UIManager (bin/UIManager)                  │
│                                                              │
│   ┌────────────┐   gömülü    ┌──────────────────────┐        │
│   │  C++ çekirdek │ ───────▶ │   Controller.html     │        │
│   │  539 oyun     │  servis   │   (WebGUI, tarayıcı)  │        │
│   │  159k repo    │ ◀──────── │                      │        │
│   │  API (/api/*) │   fetch   │  JS arayüz katmanı    │        │
│   └────────────┘   C++ → HTML → C++ döngüsü          └────────────┘
└─────────────────────────────────────────────────────────────┘
```

## Hızlı Başlangıç

1. `bin/UIManager` dosyasını çalıştır (Windows: `bin/UIManager.exe`).
2. Konsol çıktısı:
   ```
   [01:04] UIManager v1.0 — MMORPG Oyun Kataloğu WebGUI
   [01:04] Veri: 539 oyun / 159137 repo (detay: 539 oyun)
   [01:04] WebGUI : http://127.0.0.1:8800/
   ```
3. Tarayıcı otomatik açılır (açılmazsa adresi elle gir).

**Port:** Öncelikli port `8800`'dür. Doluysa sunucu sıradaki boş portu (8801, 8802, …) seçer.

## Ne Yapıyor?

- **Oyun kartları (ana sayfa):** 539 oyun, her kartta logo (96×96, web'den toplanmış),
  repo sayısı, yıldız toplamı ve en yüksek 4 hile kategorisi.
- **Arama çubuğu:** `M` yazınca önce M ile *başlayan* oyunlar (Metin2, MapleStory,
  Minecraft…), sonra M *içeren* oyunlar; Canlı öneri listesi (⌨ ok tuşları + Enter).
- **Sonsuz kaydırma:** Sayfa sonuna indikçe **50'şer** oyun yüklenir (IntersectionObserver).
- **Oyun detayı (karta tıkla):** Kategori dağılım çubukları — kaç farmbot, kaç clientless,
  kaç cheat, kaç RCE… — ve o oyuna ait depo listesi (repo adı, açıklama, dil, yıldız,
  kategori etiketleri; GitHub bağlantıları).

## API Uç Noktaları

| Uç | Parametreler | Açıklama |
|----|--------------|----------|
| `/api/stats` | — | oyun/repo/detay sayıları |
| `/api/games` | `q` (arama), `p` (sayfa), `n` (adet, max 200) | prefix-öncelikli arama + sayfalama |
| `/api/game` | `name` (oyun adı) | kategori sayıları + depo listesi (≤300) |
| `/api/search` | `q` | arama kutusu önerileri (ilk 10) |
| `/logo/<slug>.png` | — | oyun logosu (96×96, yoksa 404 → JS baş-harf kutusu) |
| `/detail.json` | — | ham detay dosyası (21 MB) |

## Veri

- **Gömülü:** `research/data/uim_catalog.txt` → `src/data.hpp` (539 oyun özeti; `tools/embed.py`).
- **Dosya:** `detail/uim_detail.json` (21 MB; oyun → depo listesi). Binary yanında
  `detail/` klasöründe aranır (yoksa `../detail/`).
- **Logolar:** `web/logos/<slug>.png` — 96×96 PNG, beyaz zemin, aspect-oranı korunmuş
  (6 px pad). Kaynak: z-ai image-search (OSS). Eksik logolarda arayüz baş harf kutusu gösterir.

Kategori sözlüğü (16): clientless, farmbot, cheat, dupe, exploit, bug, rce,
privateserver, anticheat, injector, packet, memoryedit, multibox, web, account, speed.

## Derleme

```bash
# Linux
g++ -std=c++17 -O2 -Wall src/main.cpp -o bin/UIManager
# MinGW (cross)
x86_64-w64-mingw32-g++ -std=c++17 -O2 -static src/main.cpp -o bin/UIManager.exe -lws2_32 -lshell32
# MSVC
cl /utf-8 /std:c++17 /EHsc /O2 src\main.cpp /Fe:bin\UIManager.exe ws2_32.lib shell32.lib
```

Veri/HTML güncelleme: `python3 tools/embed.py` (uim_catalog.txt ve Controller.html'i
gömülü hpp'lere çevirir) → yeniden derle.

## Dizin Yapısı

```
UIManager/
├── bin/UIManager        # derlenmiş binary (Linux)
├── detail/uim_detail.json  # oyun → repo listesi (21 MB)
├── src/
│   ├── main.cpp         # API + veri modeli
│   ├── http_server.hpp  # minimal HTTP (loopback, boş-port arama)
│   ├── data.hpp         # gömülü katalog (üretim: tools/embed.py)
│   └── controller_html.hpp
├── tools/embed.py       # veri/HTML gömme aracı
├── web/
│   ├── Controller.html  # WebGUI (arama + sonsuz kaydırma + modal)
│   └── logos/*.png      # 120 oyun logosu (96×96)
└── docs/ekran_*.png     # arayüz ekran görüntüleri
```

## Test

`scripts/test_uim_gui.py` (Playwright): ilk yükleme 50 kart → kaydırma 200'e çıkar;
`M` araması prefix-öncelikli; Metin2 modalı 15 kategori + 300 repo satırı;
375 px mobilde yatay taşma yok.
