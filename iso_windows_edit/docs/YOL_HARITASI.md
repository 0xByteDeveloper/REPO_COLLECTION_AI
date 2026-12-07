# Yol Haritası — MVP'den v1.0'a

## v0.1 (TESLİM EDİLDİ)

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

## v0.2 (TESLİM EDİLDİ — bu commit: x1 eksikler + x2 C++ + x3 bulguları)

- [x] **C++ motoru** (`cpp/`): tek ikili `iwx` — 11 kaynak dosya, bağımlılıksız
      (kendi JSON çözümleyicisi + mini HTTP sunucusu), gömülü veri tabanı (1585 kayıt)
- [x] **Web GUI**: `iwx gui` → `http://127.0.0.1:<boş port>/` — işletim sistemi boş
      portu atar; panel: Ne Yapacağız / Ne Oluyor / Ne Yaptık + canlı denetim + API
- [x] Perf katmanı: 21 tweak (VBS/mitigasyon/MMAgent/SvcHost eşiği/...) — perf.json
- [x] DISM offline hattı: paket/capability/feature/appx-offline/StartComponentCleanup
- [x] ISO hattı: ESD→WIM, WIM capture, ISO rebuild (xorriso/oscdimg), quick_scan
- [x] verify döngüsü: tshark DNS+SNI çıkarımı → 4 sınıf + beyaz liste sınıflandırması
- [x] sysdelta: snapshot → diff → "hangi kilit geri açılmış" raporu
- [x] svchost atıf motoru (x3.3): netstat+tasklist birleştirme, 10 bilinen eşleme
- [x] Update geri açma vektörleri + IWX-Watchdog üretimi (x3.3)
- [x] Kernel/ETW denetimi: autologger + filtre sürücü denetimi (x3.3)
- [x] Vanilla diff (değer düzeyi), simplewall XML, AdGuard filtresi, autounattend,
      AME playbook üretimi
- [x] Veri tabanı büyümesi: 48 servis, 45 görev, 102 politika, 47 appx, 21 perf,
      10 svchost, 7 drivers, 10 vanilla, 5 vektör — TOPLAM 1585
- [x] Dokümanlar: PERF_VE_RAM.md (x3/x3.1-3.3), EKSIK_ANALIZ.md (x1 denetimi)
- [x] Python tarafı aynı veriyle senkron: yeni list komutları + 9 gen çıktısı; 17 test

## v0.3 — gerçek ISO üzerinde uçtan uca

- [ ] Gerçek Windows 11 ISO ile image-audit.sh + iwx iso scan testi (GitHub Actions:
      ISO'yu indiren workflow → denetim → rapor artefaktı)
- [ ] HiveView/appx bölümlerini gerçek kovanlarla kalibre et
- [ ] IWX-Apply.ps1 + iwx.exe Windows makinede pilot test (temiz VM + önce/sonra
      tshark ölçümü, kanıt ekran görüntüleri)
- [ ] Geri alma sihirbazı (tek tıkla tüm IWX değişikliklerini söken -Undo modu)
- [ ] iwx gui'ye ISO yükleme/düzenleme akışı (orkestratörün görsel yüzü)

## v0.4 — ekosistem

- [ ] Winget/scoop paketi; tek satır kurulum
- [ ] Windows MSI/tek-exe dağıtımı (C++ motoru statik derleme)
- [ ] Topluluk alan adı beslemesi (yeni uç nokta → PR → listede → selfcheck)

## v1.0 — "kontrolcünün kontrolcüsü"

- [ ] Sürekli doğrulama: iwx verify sürekli mod + sapma raporu
      ("bu ay X yeni uç noktası belirdi, %95'i zaten listede")
- [ ] Editli ISO güven puanı: parmak izi + vanilla diff + kapalı kaynak riski → A/B/C notu

## Katkı

- Yeni alan adı: `isowx/data/domains_thirdparty.json`'a satır + `selfcheck` geçsin
- Yeni parmak izi: `fingerprints.json`'a marker kümesi
- Yeni perf tweak: `perf.json` (FR33THY kuralı: ölçüm notu olmadan PR kabul edilmez)
- Veri değişince: `python3 scripts/build_data.py && python3 scripts/build_data2.py`
  sonra `python3 scripts/gen_cpp_data.py && cd cpp && make` (C++ gömülüsü yenilenir)
- Test: `python3 -m pytest tests/ -q` (17/17) + `cpp/iwx selfcheck`
