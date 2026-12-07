# iso_windows_edit (IWX) — Windows ISO Denetleyici

> **"Bizi izleyen her şeyi kapat; kalanını da ölçüp kanıtla."**
> Tek çatı: ISO/imaj **denetimi** + editli Windows **parmak izi tespiti** + tam telemetri
> **kapanış listesi** + hosts/güvenlik duvarı/PowerShell **üretimi** + harici araç **orkestrasyonu**.

[![durum](https://img.shields.io/badge/durum-v0.1.0%20MVP-4da3ff)]() [![test](https://img.shields.io/badge/pytest-17%2F17-2dd4a7)]() [![lisans](https://img.shields.io/badge/lisans-MIT-yellow)](LICENSE)

## Bu proje ne yapıyor?

| # | Kabiliyet | Nasıl |
|---|-----------|-------|
| 1 | **Herhangi bir Windows ISO'sunu/imajını denetler** | `tools/image-audit.sh` (Linux: 7z + wimlib) veya DISM ile aç, `isowx audit <dizin>` |
| 2 | **Editli ISO'nun kim olduğunu söyler** | Atlas / Revi / tiny11 / AME / Ghost Spectre / WinLove + araç izleri (9 parmak izi) |
| 3 | **Editlinin KAPATAMADIĞINI bulur** | Satıcı telemetrileri (NVIDIA/VS/Office/Edge/Chrome), hosts/güvenlik duvarı, aggressive tier — hepsini `AÇIK` olarak işaretler ve çözüm komutunu verir |
| 4 | **Tek tıkla tam kapanış paketi üretir** | `isowx gen powershell` → `IWX-Apply.ps1` (politika matrisi + servis kill switch + görev temizliği + appx sökümü + hosts + doğrulama) |
| 5 | **Servisleri BİR DAHA AÇILMAYACAK şekilde kapatır** | `--permanent` → ACL DENY (Windows'un kendisi bile geri açamaz) + geri alma fonksiyonu |
| 6 | **Windows Update'i tamamen kilitler** | 3 kuşak: servisler (WaaSMedic dahil) + politikalar + 538 update alan adı (ağ) — `maximum` profili |
| 7 | **Kanıtlar** | Kurulum sonrası Wireshark/tshark kontrol listesi `docs/BLOCKLIST.md > Doğrulama` |

## Hızlı başlangıç

```bash
git clone https://github.com/0xByteDeveloper/REPO_COLLECTION_AI.git
cd REPO_COLLECTION_AI/iso_windows_edit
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
python3 -m isowx gen powershell --profile aggressive -o IWX-Apply.ps1
python3 -m isowx gen powershell --profile maximum --permanent -o IWX-Apply-Max.ps1
python3 -m isowx gen hosts   --scope spy,extra,thirdparty -o hosts
python3 -m isowx gen firewall -o firewall.ps1
```

## Profiller (kademeli risk)

| Profil | Tier'ler | Ne kapanır | Ne bozulabilir |
|--------|----------|------------|----------------|
| `safe` | safe | Telemetri çekirdeği, reklam kimliği, öneriler, Cortana/Bing, Recall/Copilot/Widget, VS/Office/Edge/Chrome politikaları | Pratikte hiçbir şey |
| `aggressive` | + aggressive, perf | Konum/mikrofon/kamera global RED, arka plan uygulamaları, Xbox/SysMain/WSearch, GameDVR, Edge arka plan | Phone Link, Xbox, dosya arama indeksi, konum uygulaması |
| `maximum` | + choice, extreme, update | + yazdırma/biyometri tercihe bağlı, **VBS/HVCI (güvenlik kaybı!)**, **Windows Update tam kilidi** | Yazdırma, Windows Hello, güvenlik yamaları — `docs/GUVENLIK_UYARILARI.md`'yi OKU |

## Veri tabanı (gömülü, `isowx/data/`)

| Dosya | İçerik | Kaynak |
|-------|--------|--------|
| `domains_spy.json` | 347 Microsoft telemetri alan adı | WindowsSpyBlocker (MIT) — gerçek liste |
| `domains_extra.json` | 399 ek Microsoft ucu | WindowsSpyBlocker (MIT) |
| `domains_update.json` | 538 Windows Update ucu | WindowsSpyBlocker (MIT) |
| `domains_thirdparty.json` | 28 NVIDIA/VS/Office/Edge/Google ucu (risk etiketli) | IWX kürasyonu |
| `services.json` | 38 servis (risk notlu) | Sophia/Atlas/WSB belgeleri |
| `tasks.json` | 27 zamanlanmış görev | WSB/Sophia/EXLOUD |
| `registry.json` | 92 politika (offline hive eşlemeli) | O&O/Sophia/Win11Debloat/resmî dokümanlar |
| `appx.json` | 41 sökülebilir appx + 6 KORUNAN | Win11Debloat/Sophia |
| `fingerprints.json` | 9 editli-Windows parmak izi | Atlas/Revi/AME/NTDEV repoları |

## Belgeler

- **[docs/BLOCKLIST.md](docs/BLOCKLIST.md)** — TAM detaylı engelleme listesi (kullanıcının ana isteği)
- **[docs/EDITLI_WINDOWS_ANALIZ.md](docs/EDITLI_WINDOWS_ANALIZ.md)** — editli Windows'lar ne yapıyor? Windows 7 → 100 MB mümkün mü?
- **[docs/MIMARI.md](docs/MIMARI.md)** — mimari: neden orkestratör?
- **[docs/KAYNAK_ESLEME.md](docs/KAYNAK_ESLEME.md)** — hangi repodan hangi algoritma alındı (birleştirme haritası)
- **[docs/GUVENLIK_UYARILARI.md](docs/GUVENLIK_UYARILARI.md)** — dürüst risk tablosu + geri alma
- **[docs/YOL_HARITASI.md](docs/YOL_HARITASI.md)** — MVP → v1.0
- **[research/](research/)** — 3.063 repoluk araştırma: Arastirma.md · Cantsee.md · DEV_Arastirma.md
- **[web/index.html](web/index.html)** — görsel özet: ne yaptık / ne yapacağız

## Yasal not

Bu araç, **sahibi olduğun** Windows kopyasında ve kendi imajlarında kullanım içindir.
Windows lisans koşulları değiştirilen imajın yeniden dağıtımına izin vermez;
IWX yalnızca kişisel kullanım için imajı denetler/değiştirir, dağıtım yapmaz.

## Katkı ve test

```bash
python3 -m pytest tests/ -q   # 17 test, stdlib dışı bağımlılık yok
```
