# iso_windows_edit (IWX) — Windows ISO Kontrolcüsü

> **"Bizi izleyen her şeyi kapat; kalanını da ölçüp kanıtla."**
> Tek çatı: ISO/imaj **denetimi** + editli Windows **parmak izi tespiti** + tam telemetri
> **kapanış listesi** + hosts/güvenlik duvarı/PowerShell **üretimi** + harici araç **orkestrasyonu**.
>
> **v0.2:** Tüm program C++ motoruna taşındı — **tek ikili `iwx`**, gömülü veri tabanı
> (1.585 kayıt) ve **gömülü web arayüzü**: `iwx gui` → `http://127.0.0.1:<boş port>/`
> (işletim sistemi boş portu otomatik atar). Python paketi aynı veriyle referans uygulama
> olarak kalır.

[![durum](https://img.shields.io/badge/durum-v0.2.0-4da3ff)]() [![motor](https://img.shields.io/badge/C%2B%2B%20motor-tek%20ikili-f34b7d)]() [![test](https://img.shields.io/badge/pytest-17%2F17-2dd4a7)]() [![lisans](https://img.shields.io/badge/lisans-MIT-yellow)](LICENSE)

## Bu proje ne yapıyor?

| # | Kabiliyet | Nasıl |
|---|-----------|-------|
| 1 | **Herhangi bir Windows ISO'sunu/imajını denetler** | `iwx iso scan <iso>` / `tools/image-audit.sh` (7z + wimlib) veya DISM ile aç, `iwx audit <hedef>` |
| 2 | **Editli ISO'nun kim olduğunu söyler** | Atlas / Revi / tiny11 / AME / Ghost Spectre / WinLove + araç izleri (9 parmak izi) |
| 3 | **Editlinin KAPATAMADIĞINI bulur** | Satıcı telemetrileri (NVIDIA/VS/Office/Edge/Chrome), hosts/güvenlik duvarı, aggressive tier — hepsini `AÇIK` olarak işaretler ve çözüm komutunu verir |
| 4 | **svchost'un içindeki SUÇLUYU bulur** (x3.3) | netstat + tasklist birleştirme: hangi svchost servisi hangi Microsoft ucuna bağlanıyor — atıf tablosu (`iwx list svchost`, `iwx monitor net`) |
| 5 | **Tek tıkla tam kapanış paketi üretir** | `iwx gen powershell` → `IWX-Apply.ps1` (politika matrisi + kill switch + görev temizliği + appx + DISM offline + perf katmanı + update kilidi) |
| 6 | **Servisleri BİR DAHA AÇILMAYACAK şekilde kapatır** | `--permanent` → ACL DENY (Windows'un kendisi bile geri açamaz) + geri alma fonksiyonu |
| 7 | **Windows Update'i tamamen kilitler + geri açılmasına karşı bekçilik eder** | 3 kuşak kilit (WaaSMedicSvc iki konum + ACL + görevler + 538 alan adı) + `IWX-Watchdog.ps1` (5 dk'da bir denetler) |
| 8 | **Kernel/ETW tarafını denetler** (x3.3) | Autologger oturumları, filtre sürücüleri, pktmon atıf tarifleri (`iwx list drivers`, `iwx monitor etw`) |
| 9 | **Performans/RAM katmanı** (x3) | 21 tweak: VBS/mitigasyon/MMAgent/SvcHost eşiği/Widgets/Copilot/Recall — FR33THY ölçüm disipliniyle (`iwx list perf`, `docs/PERF_VE_RAM.md`) |
| 10 | **Kanıtlar** | `iwx verify --seconds 120` (tshark → DNS/SNI → sınıflandırma) + `iwx verify delta` (hangi kilit geri açılmış?) |
| 11 | **Web paneli** | `iwx gui` → 127.0.0.1 boş port — Ne Yapacağız / Ne Oluyor / Ne Yaptık |

## Hızlı başlangıç

### C++ motoru (önerilen — tek ikili, kurulum yok)

```bash
git clone https://github.com/0xByteDeveloper/REPO_COLLECTION_AI.git
cd REPO_COLLECTION_AI/iso_windows_edit/cpp
make                # Linux: g++ ≥ 9 · Windows: g++ -std=c++17 -O2 src/*.cpp -o iwx.exe -lws2_32

./iwx selfcheck     # 1.585 kayıt doğrulanır
./iwx demo          # vanilla (1/100) vs editli (93/100) denetimleri
./iwx gui           # → http://127.0.0.1:<boş port>/  (tarayıcıda aç)
```

Windows'ta MinGW: `g++ -std=c++17 -O2 src/*.cpp -o iwx.exe -lws2_32`
(MSVC: `cl /std:c++17 /EHsc src/*.cpp ws2_32.lib /Fe:iwx.exe`)

### Python referansı

```bash
pip install -e .            # ya da hiçbir şey kurmadan: python3 -m isowx ...
python3 -m isowx selfcheck  # veri tabanını doğrula
python3 -m isowx demo       # örnek denetim raporları (vanilla + editli imaj)
```

**Canlı Windows'unu denetle:** (yönetici PowerShell)
```powershell
powershell -ExecutionPolicy Bypass -File .\tools\IWX-LiveAudit.ps1 -OutJson iwx-live.json
# sonra Linux/WSL/GitHub Actions'ta:
python3 -m isowx audit iwx-live.json --profile aggressive
```

**Herhangi bir ISO'yu denetle (Linux):**
```bash
sudo apt install p7zip-full wimtools
./tools/image-audit.sh Win11.iso --profile aggressive
```

**Tam kapanış paketi üret:**
```bash
iwx gen powershell --profile aggressive -o IWX-Apply.ps1      # veya python3 -m isowx gen ...
iwx gen powershell --profile maximum --permanent -o IWX-Apply-Max.ps1
iwx gen hosts   --scope spy,extra,thirdparty -o hosts
iwx gen firewall -o firewall.ps1
iwx gen watchdog -o IWX-Watchdog.ps1     # update geri açılma bekçisi (x3.3)
iwx gen simplewall -o simplewall.xml     # WFP giden kuralları
iwx gen adguard   -o iwx-adguard.txt     # AdGuard Home/pi-hole aboneliği
iwx gen unattend  -o autounattend.xml    # ISO'ya koy (katılımsız kapanış)
iwx gen playbook  -o iwx-playbook.ame.json  # AME Wizard formatı
```

## Profiller (kademeli risk)

| Profil | Tier'ler | Ne kapanır | Ne bozulabilir |
|--------|----------|------------|----------------|
| `safe` | safe | Telemetri çekirdeği, reklam kimliği, öneriler, Cortana/Bing, Recall/Copilot/Widget, VS/Office/Edge/Chrome politikaları | Pratikte hiçbir şey |
| `aggressive` | + aggressive, perf | Konum/mikrofon/kamera global RED, arka plan uygulamaları, Xbox/SysMain/WSearch, GameDVR, Edge arka plan | Phone Link, Xbox, dosya arama indeksi, konum uygulaması |
| `maximum` | + choice, extreme, update | + yazdırma/biyometri tercihe bağlı, **VBS/HVCI (güvenlik kaybı!)**, **Windows Update tam kilidi** | Yazdırma, Windows Hello, güvenlik yamaları — `docs/GUVENLIK_UYARILARI.md`'yi OKU |

## Veri tabanı (gömülü, `isowx/data/` — C++ iklisine de gömülür)

| Dosya | İçerik | Kaynak |
|-------|--------|--------|
| `domains_spy.json` | 347 Microsoft telemetri alan adı | WindowsSpyBlocker (MIT) — gerçek liste |
| `domains_extra.json` | 399 ek Microsoft ucu | WindowsSpyBlocker (MIT) |
| `domains_update.json` | 538 Windows Update ucu | WindowsSpyBlocker (MIT) |
| `domains_thirdparty.json` | 28 NVIDIA/VS/Office/Edge/Google ucu (risk etiketli) | IWX kürasyonu |
| `services.json` | 48 servis (risk notlu, BITS/SSDP/Edge güncelleyici dahil) | Sophia/Atlas/WSB + x3.3 gözlemleri |
| `tasks.json` | 45 zamanlanmış görev (update geri açma görevleri dahil) | WSB/Sophia/EXLOUD + x3.3 |
| `registry.json` | 102 politika (Recall/Copilot/Widgets/NCSI/LLMNR/ETW autologger dahil) | O&O/Sophia/Win11Debloat/resmî dokümanlar |
| `appx.json` | 41 sökülecek appx + 6 KORUNAN | Win11Debloat/Sophia |
| `perf.json` | 21 performans/RAM tweak (VBS/mitigasyon/MMAgent...) | Atlas/Revi/FR33THY/MS |
| `svchost.json` | 10 svchost servis→uç eşlemesi + tuzaklar (x3.3) | kullanıcı gözlemi + MS Q&A vakaları |
| `wu_watchdog.json` | 5 update geri açma vektörü + karşı önlemler | MS Q&A/superuser/tenforums |
| `drivers.json` | 7 kernel/ETW denetim kaydı | MS Learn ETW + Sysinternals pratiği |
| `vanilla.json` | 10 vanilla referans değeri (diff) | VanillaWindowsRegistryHives fikri |
| `fingerprints.json` | 9 editli-Windows parmak izi | Atlas/Revi/AME/NTDEV repoları |

## Belgeler

- **[docs/BLOCKLIST.md](docs/BLOCKLIST.md)** — TAM detaylı engelleme listesi (kullanıcının ana isteği)
- **[docs/PERF_VE_RAM.md](docs/PERF_VE_RAM.md)** — editli Windows RAM yöntemleri, Tiny7/100MB cevabı, svchost/update/kernel çözümleri (x3/x3.1-3.3)
- **[docs/EKSIK_ANALIZ.md](docs/EKSIK_ANALIZ.md)** — v0.1→v0.2 kapsam denetimi (x1: 14 eksik kapatıldı)
- **[docs/EDITLI_WINDOWS_ANALIZ.md](docs/EDITLI_WINDOWS_ANALIZ.md)** — editli Windows'lar ne yapıyor?
- **[docs/MIMARI.md](docs/MIMARI.md)** — mimari: neden orkestratör + C++ motoru
- **[docs/KAYNAK_ESLEME.md](docs/KAYNAK_ESLEME.md)** — hangi repodan hangi algoritma alındı (birleştirme haritası)
- **[docs/GUVENLIK_UYARILARI.md](docs/GUVENLIK_UYARILARI.md)** — dürüst risk tablosu + geri alma
- **[docs/YOL_HARITASI.md](docs/YOL_HARITASI.md)** — MVP → v1.0
- **[research/](research/)** — 3.063 repoluk araştırma: Arastirma.md · Cantsee.md · DEV_Arastirma.md
- **[web/index.html](web/index.html)** — görsel özet · **[cpp/web/dashboard.html](cpp/web/dashboard.html)** — canlı web paneli

## Yasal not

Bu araç, **sahibi olduğun** Windows kopyasında ve kendi imajlarında kullanım içindir.
Windows lisans koşulları değiştirilen imajın yeniden dağıtımına izin vermez;
IWX yalnızca kişisel kullanım için imajı denetler/değiştirir, dağıtım yapmaz.

## Katkı ve test

```bash
python3 -m pytest tests/ -q   # 17 test, stdlib dışı bağımlılık yok
cpp/iwx selfcheck             # C++ motoru veri doğrulaması
```

Veri değişince C++ gömülüsünü yenile:
`python3 scripts/build_data.py && python3 scripts/build_data2.py && python3 scripts/gen_cpp_data.py && cd cpp && make`
