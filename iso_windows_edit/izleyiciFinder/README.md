# izleyiciFinder — CANLI Windows Kan Emici Tarayıcısı (GOD SSS TIER MVP)

> **ISO'suz. Çalışan Windows'un üzerinde.** Tüm telemetri/kan emicileri BULUR ve KAPATIR:
> svchost atfı, servisler, zamanlayıcı, regedit, kernel/ETW, sürücüler, ağ (Wireshark
> gözlemi), NVIDIA / Visual Studio / Edge / Google / Office telemetrisi, WU geri açma
> vektörleri.

Aynı projenin **ISO hattı** için: üst dizin `isowx/` + `cpp/` (IWX).
**Tüm yöntemlerin bilgi bankası**: `../yöntemler.md`.

## Derleme

```bash
cd izleyiciFinder
make                # Linux: g++ → ./izleyici
# Windows (MSYS2): make CXX=x86_64-w64-mingw32-g++ TARGET=izleyici.exe
# Windows (MSVC):  cl /std:c++17 /EHsc src\*.cpp /Fe:izleyici.exe
make test           # selfcheck + demo + plan + gui testleri
```

Tek ikili; DB (`data/izleyici_db.json`) gömülü taşınır (`make embed` → `src/db_data.cpp`).

## Kullanım

```bat
izleyici bul                     REM CANLI sistemde tara (Windows'ta) — rapor + GOD skoru
izleyici kapat --dry             REM GOD SSS TIER planı (rapor_izleyici/plan.cmd)
izleyici kapat --uygula --perm   REM UYGULA + ACL kilidi + bekci kurulumu (admin)
izleyici izle --sn 120           REM canlı ağ sınıflandırma: TELEMETRI/NCSI/LLMNR/CRL
izleyici atama                   REM PID → svchost servisleri ("hangi svchost ne yapıyor")
izleyici bekci kur               REM 60 sn'de bir WU geri açılma denetimi (SYSTEM görevi)
izleyici gui                      REM web paneli — http://127.0.0.1:<boş port>/
izleyici db services|tasks|registry|domains|net|...   REM bilgi bankası listeleri
```

Linux geliştirme modu: `izleyici bul --demo` (vanilla Windows — kan emiciler AÇIK)
ve `izleyici bul --temiz` (GOD SSS TIER sonrası — skor 100/100).

## Mimari

```
src/iz.hpp        ortak tipler: JSON, Finding, SystemSnapshot soyutlaması
src/iz.cpp        JSON parser + gömülü DB yükleyici
src/collect.cpp   kolektörler: canlı Windows (sc/schtasks/reg/driverquery/logman/
                  netstat/tasklist) + demo mock (Linux test)
src/find.cpp      bulucular: 8 aile × DB × anlık görüntü → Finding + GOD skoru
src/netmon.cpp    ağ sınıflandırıcı (TELEMETRI/NCSI/LLMNR/CRL/BILINMEYEN) + canlı döngü
src/closer.cpp    GOD SSS TIER kapatma motoru: plan üret + uygula + ACL kilidi + bekçi
src/report.cpp    konsol (renkli) + rapor.json + rapor.html + plan.cmd
src/web.cpp       mini HTTP sunucu (127.0.0.1, boş port) + /api JSON
web/panel.html    canlı panel (5 sn'de bir yenilenir)
tools/embed_db.py DB'yi ikiliye gömer
data/izleyici_db.json  bilgi bankası (41 servis, 40 görev, 71 reg, 7 ETW, 5 sürücü,
                        domain setleri, WU vektörleri, üçüncü parti aileleri)
```

## Bulguların hükümleri

| Hüküm | Anlamı |
|---|---|
| **KAN EMİCİ** | veri toplayıp dışarı gönderen/engellenmesi gereken bileşen — AKTİF |
| ŞÜPHELİ | yüklü/pasif ya da DB dışı ama telemetri çağrışımı var |
| BİLGİ | zararsız sınıf (NCSI, CRL/OCSP, sürücü-dürüst-notları) |
| TEMİZ | kapalı/iyi değerde |

## Kaynak

- Bilgi bankası: `../repo_collection/` — **306.872 repo** koleksiyonu
  (GitHub Search API, 24 içerik kategorisi) + elle kürelenmiş çekirdek.
- Analiz hattı: `iz_pipeline.py` (fazlar: sınıflandırma → README çekimi →
  hosts/domain çekimi → IOC çıkarımı).
- Domain listeleri: WindowsSpyBlocker tabanlı (spy/extra/update setleri).
