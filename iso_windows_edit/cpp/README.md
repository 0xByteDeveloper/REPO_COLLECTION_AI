# IWX C++ Motoru — "Windows ISO Kontrolcüsü" (tek ikili)

C++17 · bağımlılıksız (kendi JSON çözümleyicisi + mini HTTP sunucusu) ·
gömülü veri tabanı (1.585 kayıt) · gömülü web arayüzü.

## Derleme

**Linux (geliştirme/test):**
```bash
make                # g++ -std=c++17 -O2
./iwx selfcheck
./iwx demo
./iwx gui           # http://127.0.0.1:<boş port>/ — port'u işletim sistemi atar
```

**Windows (MinGW-w64):**
```bash
g++ -std=c++17 -O2 src/*.cpp -o iwx.exe -lws2_32
```

**Windows (MSVC):**
```
cl /std:c++17 /EHsc src/*.cpp ws2_32.lib /Fe:iwx.exe
```

## Kaynak dosyaları

| Dosya | İçerik |
|---|---|
| `iwx.hpp` | ortak başlık: JSON tipi, util, veri tipleri, SystemView soyutlaması |
| `modules.hpp` | modül API bildirimleri (audit/gen/iso/monitor/verify/http/gui) |
| `core.cpp` | JSON çözümleyici (recursive-descent, özgün) + komut çalıştırma + profil sistemi + veri yükleme |
| `views.cpp` | MockSystemView (demo) · JsonDumpView (PS dökümü) · LiveView (netstat/tasklist/reg canlı) |
| `audit.cpp` | 11 denetçi: servis/görev/politika/alan adı/appx/parmak izi/update hattı/kernel-ETW/svchost atıf/vanilla diff/perf + rapor üretimi (HTML+JSON) |
| `apply_gen.cpp` | kill switch + ACL, görev temizliği, politika matrisi, appx, DISM offline, update 3 kuşak kilidi, perf katmanı, 9 üretici (hosts/firewall/simplewall/AdGuard/powershell/reg/unattend/playbook/watchdog) |
| `iso.cpp` | ISO ayıkla (7z/xorriso), WIM info/apply (wimlib/DISM), ESD→WIM, capture, ISO yeniden üret (xorriso/oscdimg) |
| `monitor.cpp` | canlı ağ süreç haritası (svchost atıflı), WU watchdog döngüsü, ETW denetimi |
| `verify.cpp` | tshark DNS+SNI sınıflandırma (4 sınıf + beyaz liste), sysdelta regresyon |
| `http.cpp` | mini HTTP sunucusu — 127.0.0.1 bind port 0 → boş port |
| `gui.cpp` | API yönlendirme: /, /api/version, /api/stats, /api/plan, /api/audit, /api/svchost, /api/drivers, /api/gen/watchdog, /api/data/* |
| `main.cpp` | CLI: selfcheck/list/audit/demo/gen/iso/monitor/verify/gui |
| `data_gen.cpp` | ÜRETİLDİ — veri tabanının ikiliye gömülmüş hali |
| `dashboard.h` | ÜRETİLDİ — web paneli HTML'i (ham dizge) |

## Veri gömme hattı

```
isowx/data/*.json  (tek kaynak — Python tarafıyla ortak)
   │ scripts/build_data.py (v0.1 çekirdeği) + build_data2.py (v0.2 genişletmesi)
   ▼
scripts/gen_cpp_data.py
   │
   ├── src/data_gen.cpp   (JSON'lar kaçışlı dizge olarak)
   └── src/dashboard.h    (web/dashboard.html → ham dizge)
```

Veri değişince: `python3 scripts/gen_cpp_data.py && make`

## Komutlar

```
iwx selfcheck                 veri tabanı doğrulama (1.585 kayıt)
iwx list services|tasks|registry|appx|perf|svchost|drivers|watchdog|vanilla|domains
iwx audit <hedef|demo>        denetim (mock/JSON döküm) — rapor: iwx-rapor/
iwx demo                      vanilla (1/100) vs editli (93/100) + uygulama paketi
iwx gen <ne> -o dosya         hosts|firewall|powershell|reg|simplewall|adguard|unattend|playbook|watchdog
iwx iso scan|wiminfo|apply|esd2wim|capture|rebuild
iwx monitor net|wuwatch|etw   canlı izleme (x3.3)
iwx verify [--seconds N|--from-tsv] · verify delta
iwx gui [--port N]            web arayüzü — port verilmezse BOŞ PORT atanır
```

## Tasarım notları

- **Sadece 127.0.0.1**: HTTP sunucusu loopback'e bağlanır — dışarıdan erişilemez.
- **Port 0 = boş port**: işletim sistemi kullanılabilir portu atar, adres konsola
  yazılır (kullanıcı gereksinimi x2).
- **Dry-run ilkesi**: C++ motoru Windows dışında çalıştırıldığında üretim yapar,
  uygulama yapmaz; uygulama her zaman kullanıcı tarafından gözden geçirilebilir
  betikler (.ps1/.reg/hosts) üzerinden olur.
- **Özgün kod**: JSON çözümleyici ve HTTP sunucusu dahil tüm satırlar bu proje için
  yazıldı; harici kütüphane yok (lisans temizliği + tek ikili).
