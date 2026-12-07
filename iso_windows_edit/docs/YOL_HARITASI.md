# Yol Haritası — MVP'den v1.0'a

## v0.1 (TESLİM EDİLDİ — bu commit)

- [x] Veri tabanı: 1.284 WSB + 28 3.parti alan adı, 38 servis, 27 görev, 92 politika,
      41+6 appx, 9 parmak izi (`scripts/build_data.py` ile üretim, selfcheck)
- [x] Denetim çekirdeği: 3 toplayıcı (mock / canlı PS / offline hive), 7 denetçi, skorlu
      tek dosya HTML+JSON rapor
- [x] Uygulama üretimi: IWX-Apply.ps1 (profilli + kalıcı ACL kill switch + doğrulama
      bölümü), IWX-Harden.reg, hosts, firewall.ps1
- [x] Editli ISO tespiti: Atlas/Revi/AME/Ghost/WinLove/NTLite/MSMG/WinReducer imzaları
- [x] Araçlar: IWX-LiveAudit.ps1 (canlı toplayıcı), IWX-OfflineApply.ps1 (reg load),
      image-audit.sh (Linux ISO hattı)
- [x] 17 test (pytest), örnek raporlar (reports/sample-demo), 5 doküman + 3 araştırma MD
- [x] Görselleştirme: web/index.html

## v0.2 — gerçek ISO üzerinde uçtan uca

- [ ] Gerçek Windows 11 ISO ile image-audit.sh testi (GitHub Actions'da otomatik:
      ISO'yu indiren workflow → denetim → rapor artefaktı)
- [ ] HiveView'in appx/servis bölümlerini gerçek kovanlarla kalibre et
- [ ] VanillaWindowsRegistryHives taban line: vanilla imaj otomatik diff
      ("editli ISO vanilla'dan ne farklı?" raporu)

## v0.3 — uygulama tarafı

- [ ] IWX-Apply.ps1'in Windows makinede koşulan pilot testi (temiz VM + önce/sonra
      tshark ölçümü, kanıt ekran görüntüleri)
- [ ] Geri alma sihirbazı (tek tıkla tüm IWX değişikliklerini söken -Undo modu)
- [ ] Zamanlanmış "telemetri geri geldi mi?" nöbetçi görevi (IWX-Watchdog)

## v0.4 — ekosistem

- [ ] Winget/scoop paketi; tek satır kurulum
- [ ] Basit web GUI (Streamlit/HTMX): ISO yükle → raporu gör → profil seç → paketi indir
- [ ] Topluluk alan adı beslemesi (yeni uç nokta → PR → listede)

## v1.0 — "kontrolcünün kontrolcüsü"

- [ ] Sürekli doğrulama: Wireshark/tshark otomasyonu + sapma raporu
      ("bu ay X yeni uç noktası belirdi, %95'i zaten listede")
- [ ] Editli ISO güven puanı: parmak izi + diff + kapalı kaynak riski → A/B/C notu

## Katkı

- Yeni alan adı: `isowx/data/domains_thirdparty.json`'a satır + `selfcheck` geçsin
- Yeni parmak izi: `fingerprints.json`'a marker kümesi
- Test: `python3 -m pytest tests/ -q` (17/17 yeşil kalmalı)
