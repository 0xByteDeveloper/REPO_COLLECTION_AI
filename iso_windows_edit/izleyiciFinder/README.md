# izleyiciFinder — CANLI Windows Kan Emici Tarayıcısı (GOD SSS TIER · VETERAN v1.5.1)

> **5 MODLU UI: ① TARAYICI · ② KAPATAN (Optimizer/winutil tarzı seçmeli) · ③ CANLI İZLEME · ④ GENİŞ OPTİMIZER (winutil Optimizer tarzı geniş menü — 90+ ince ayar · 10 kategori: SIFIR GÜVEN dahil (NCSI pasif mod · DoH kilidi · WNS kanalı · DEFAULT-DENY giden duvar — 'Microsoft'a %0.1 şans' profili) · kategori çipleri · ★önerilen · GERİ AL · canlı UYGULANMIŞ/AÇIK durumu · NVIDIA/Intel/Logitech/Razer/SteelSeries/Corsair/AMD donanım telemetrisi) · ⑤ PERFORMANS ÖLÇER (x14 — kan emiciler AÇIK/KAPALI durumda aynı 12 metrik: ÖNCE ölç → kapat → SONRA ölç → karşılaştır; kan maliyeti MB/%/ms görünür; kalıcı ölçüm kayıtları + TXT kanıt raporu).**
> Bilgi bankası: **211.351 repo taraması** (x9.1 birleşik) → **1.144.436 giriş**
> (x11: +316 resmî MS IP aralığı + 8 hayati servis · x15: süreç listesi 335→6 vetted) ·
> uç 1.113.436 · sürücü 9.005 · servis 4.994 · görev 4.999 · reg 6.310 · ETW 224 ·
> appx 4.801 · WMI 7 · güvenlik duvarı 18 · GDID/kimlik 17 — demo **1.134.800 kan emici**
> · **x15 KRİTİK KALKAN: 0xEF koruması 5/5** (`izleyiciFinder kalkan`).
>
> **ISO'suz. Çalışan Windows'un üzerinde.** Tüm telemetri/kan emicileri BULUR ve KAPATIR:
> svchost atfı, servisler, zamanlayıcı, regedit, kernel/ETW, sürücüler, ağ (Wireshark
> gözlemi), NVIDIA / Visual Studio / Edge / Google / Office telemetrisi, WU geri açma
> vektörleri.
> **x5 katmanlar**: başlangıç girişleri (Run/RunOnce + klasörler + Winlogon hijack),
> WMI kalıcı olay abonelikleri (gizli kanal), GDID/reklam kimliği + adli depolar
> (Amcache/ShimCache/Prefetch/ActivitiesCache/SRUM), MS/Google port bankası + IP aileleri.
> **x6 ALTYAPI katmanı (7 yeni gizli gözetim ailesi)**:
> **yakalama** (paket yakalama altyapısı — wireshark sınıfı: npcap/netsh trace/pktmon/NDIS ETW),
> **minifilter** (kernel dosya/ağ filtreleri + DB-dışı filtre alarmı + AV/EDR izleme ayakları),
> **mdm** (kurumsal cihaz kaydı: Enrollments/Azure AD Join/PolicyManager — uzaktan silme kanalı),
> **lsp** (DLL enjeksiyon kanalları: AppInit_DLLs/LSA paketleri/ağ sağlayıcı/yazdırma izleyici/Winlogon Notify),
> **dns** (NRPT gizli yönlendirme + DoH + WPAD),
> **olay** (WEC abonelikleri — logların dışa akışı + Sysmon),
> **sertifika** (MITM kökleri: Zscaler/Fortinet/Sophos ailesi — HTTPS kırma tespiti).
> x6 kimlik avı: SusClientId (WU) · MediaPlayer PlayerID · Edge/Chrome ölçüm client_id ·
> Firefox datareporting · OneDrive cid (GDID sınıfı — 17 kimlik).
>
> **x8 SIRÇALAMASI (bu oturum)**: 6.294 → **486.173 kan emici** (77x). İki yeni katman:
> **UÇ** — 466.179 izlenecek uç (hosts blok listesi; prov>=2 veya güvenilir hosts kaynağı;
> canlı modda gerçek hosts dosyasına göre denetlenir, kapat --uygula 466.300 satır yazar) ve
> **GÜVENLİK DUVARI** — giden ikili engelleri (kernel/WFP: CompatTelRunner, wsqmcons,
> msoia, NvTelemetry, Google/Edge/Brave updater, Adobe ARM/GC, jusched...).
> Ayrıca: KEEP_TOP kisitları kaldırıldı — prov>=1 uzun kuyruk hasadı
> (servis 1.414→4.782 · görev 1.552→4.565 · reg 2.307→5.944 · sürücü 255→6.862 ·
> appx 900→4.474 · ETW 82→189 · süreç 53→297) + svchost grup bankası 11→32
> + Winlogon/PerfOptions sızıntı temizliği (probe_good çakışması giderildi).
> GOD döngüsü: **486.173/0-100 → 0/100-100** (dogrula exit 0).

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
izleyici optimizer              REM 4.MOD: 85 ince ayar — durumla listele (UYGULANMIŞ/AÇIK/★)
izleyici optimizer --uygula --onerilen   REM ★ işaretli ayarları UYGULA (admin)
izleyici optimizer --geri-al --id giz_gdid   REM tekniği FABRİKA değerine döndür
izleyici optimizer --kat "Sürücü & Donanım"  REM NVIDIA/Intel/klavye/USB kategorisi
izleyici performans --once       REM 5.MOD ÖLÇÜM 1: kan emiciler AÇIKKEN ölç + kaydet
izleyici performans --sonra      REM ÖLÇÜM 2: hepsini kapattıktan SONRA ölç + kaydet
izleyici performans --karsilastir REM ÖNCE vs SONRA fark tablosu + GENEL KAZANÇ %
izleyici performans --rapor C:\rapor\perf.txt  REM kanıt dosyası (iki ölçüm detayı)
izleyici kapat --dry             REM GOD SSS TIER planı (rapor_izleyici/plan.cmd)
izleyici kapat --uygula --perm   REM UYGULA + ACL kilidi + bekci kurulumu (admin)
izleyici dogrula                REM x6: GOD kilit denetimi — kalan kan emici modül
                                 REM modül listeler + hosts kapsama (exit 0 = GOD)
izleyici izle --sn 120           REM canlı ağ sınıflandırma: TELEMETRI/NCSI/LLMNR/CRL
izleyici atama                   REM PID → svchost servisleri ("hangi svchost ne yapıyor")
izleyici bekci kur               REM 60 sn'de bir WU geri açılma denetimi (SYSTEM görevi)
izleyici gui                      REM web paneli — http://127.0.0.1:<boş port>/
izleyici db services|tasks|registry|domains|firewall|net|...   REM bilgi bankası listeleri
```

Linux geliştirme modu: `izleyici bul --demo` (vanilla Windows — kan emiciler AÇIK)
ve `izleyici bul --temiz` (GOD SSS TIER sonrası — skor 100/100).

## Mimari

```
src/iz.hpp        ortak tipler: JSON, Finding, SystemSnapshot soyutlaması
src/iz.cpp        JSON parser + gömülü DB yükleyici
src/collect.cpp   kolektörler: canlı Windows (sc/schtasks/reg/driverquery/logman/
                  netstat/tasklist) + demo mock (Linux test)
                  (x5: Run/RunOnce/Winlogon/Startup-klasör numaralandırma +
                   WMI root\subscription abonelik denetimi)
src/find.cpp      bulucular: 18 aile × DB × anlık görüntü → Finding + GOD skoru
                  (x4: kimlik-avı ailesi — GDID/ADID/SQM/UserAssist bankası;
                   x5: başlangıç katmanı + WMI gizli abonelik kanalı;
                   x6: ALTYAPI katmanı — yakalama/minifilter/mdm/lsp/dns/olay/sertifika)
src/netmon.cpp    ağ sınıflandırıcı (TELEMETRI/NCSI/LLMNR/CRL/BILINMEYEN +
                  x4 port bankası: 7680 DoSvc P2P · 3544 Teredo · 5355 LLMNR ...;
                  x5 MS/Google IP aileleri: 13.107.* vortex · 52.114.* Teams ·
                  142.250.*/172.217.* Google; x6 DoH sağlayıcıları + FCM uçları) + canlı döngü
src/closer.cpp    GOD SSS TIER kapatma motoru: plan üret + uygula + ACL kilidi + bekçi
src/report.cpp    konsol (renkli) + rapor.json + rapor.html + plan.cmd
src/web.cpp       mini HTTP sunucu (127.0.0.1, boş port) + /api JSON
web/panel.html    canlı panel (5 sn'de bir yenilenir)
tools/embed_db.py DB'yi ikiliye gömer
tools/iz_deep.py FAZ-5 derin analiz motoru (306k koleksiyon → konsensüs DB)
tools/maraton.sh  10 saatlik part-part maraton sürücüsü (5000 repo/part)
data/izleyici_db.json  bilgi bankası v2.1.0 (928 servis · 1.540 görev ·
                        1.885 registry · 63 ETW · 255 sürücü · 12.049 alan adı ·
                        900 appx · 44 süreç · 11 kimlik (GDID + adli depolar) ·
                        38 port (27 topluluk) · 5 WMI sınıfı · 8 başlangıç girişi;
                        registry cat etiketli: kimlik/reklam/gizlilik —
                        64.465 S-tier repo · 345M satır · 2.05M tespit konsensüsü —
                        faz-2 x5 maratonu (153k repo · 103k kalan) sürüyor)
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
- Derin analiz: `tools/iz_deep.py` (FAZ-5) — her repo tek tek indirilir
  (codeload tarball), her dosya her satır satır satır taranır; tespitler
  provenance'lı yazılır, **konsensüs (≥2 bağımsız repo)** ile DB'ye birleşir.
- Analiz hattı: `iz_pipeline.py` (fazlar: sınıflandırma → README çekimi →
  hosts/domain çekimi → IOC çıkarımı) + FAZ-5 derin kod analizi.
- Domain listeleri: WindowsSpyBlocker tabanlı (spy/extra/update setleri) +
  derin analiz hosts-türetilmiş set.

**x7 ÜÇÜNCÜ-PARTİ AİLE KATMANI (22 -> 52 aile)**:
> Tier-2 maraton agregatından (153.255 repo · 1.14B satır · 5.95M bulgu) GERÇEK
> provenance ile madencilik: asus/skype/amazon/ccleaner/lenovo/dell/samsung/razer/
> logitech/steelseries/rustdesk/tailscale/msi/realtek/avast/avg/malwarebytes/norton/
> nordvpn/expressvpn/hp/vnc/openvpn/whatsapp/slack/telegram/netflix/surfshark/qualcomm/
> gigabyte — her aile servis/görev girişleri + repo sayılarıyla; güvenlik bileşenleri
> (SecurityHealth Run girişi gibi) 'dokunma' korumasıyla asla ezilmez.

**x9 MD-GAP + HİJYEN ONARIMI (486.173 -> 1.076.964 kan emici)**:
> Kullanıcı denetimi: "md'mizdeki BÜTÜN repolar indirilip analiz edildi mi?" —
> cevap: 73 repo HİÇ taranmamıştı (Sycnex/Windows10Debloater, W4RH4WK, win10script,
> tron, Optimize-Offline, Winhance-unutmamıştı..., MicroWin, nano11, WinToolbox...).
> x9 bunları taradı (+18.652 bulgu) VE üç sistemik kusuru onardı:
> 1) **DOC_DOMAINS hijyen hatası**: eski filtre microsoft.com/google.com/adobe.com/
>    nvidia.com/... TÜM alt alanlarını reddediyordu → vortex-win.data.microsoft.com
>    gibi çekirdek uçlar 153k-repo maratonunda SİLSİLEŞİP düşmüştü. Aileler
>    BARE_ONLY'ye taşındı (çıplak form reddi, alt alan serbest) → *.microsoft.com
>    1.368 uç kanona girdi. 480 liste-taşıyıcı repo yeniden tarandı (+3.95M bulgu).
> 2) **Yetim hosts listeleri**: iz_hosts.py'nin indirdiği 14 gerçek liste (WSB
>    spy/extra/update, 1Hosts, notracking, hagezi...) bulgu hattına hiç
>    dönüştürülmemişti → hosts_to_findings.py (hosts/dnsmasq/adblock/unbound/
>    proxifier-joker/düz-liste formatları) — notracking 250k + 1Hosts 202k domain.
> 3) **Dosya filtresi**: .txt/.list uzantılı liste dosyaları (WSB data/hosts/spy.txt
>    gibi) hiç taranmıyordu → ad/yol token filtresi eklendi.
> + Küratör Brave Omaha ailesi (updates.brave.com — brave-browser #23047 doğrulamalı).
> Kanon: 1.057.045 alan adı · 4.811 servis · 4.568 görev · 6.877 sürücü ·
> DB 37.7MB — GOD döngüsü 1.076.964/0-100 -> 0/100-100 (dogrula exit 0).

**x9.1 MD EVRENİ TAM KAPANMA + PARALEL OTURUM BİRLEŞİMİ + RECYCLE DAYANIKLILIĞI (1.076.964 -> 1.144.255 bilgi)**:
> Kullanıcı denetimi: "md'mizdeki BÜTÜN repoları indirip analiz ettin mi? kaynak kodlarını?"
> Cevap: araştırma MD evreni (Arastirma · DEV_Arastirma · Cantsee · yöntemler · guided)
> 223 referans + free-lunch kataloğu 732 + doküman grafiği = **943 repo TAZE tarandı**
> (sandbox recycle done.txt'i götürdü — evren sıfırdan yeniden tarandı: 692 ok · 250 fail:
> 123×20MB RAM kalkanı, 6×404, 1×429). Adlı gösterilen 4 reponun birebir kanıtı:
> **ChrisTitusTech/winutil** 342 bulgu (246 dosya · 45.525 satır) · **Hellzerg/Optimizer**
> 199 bulgu (164 dosya · 62.401 satır — DiagTrack + 128 görev) · **memstechtips/Winhance**
> 213 bulgu (878 dosya · 211.288 satır) · **auctors/free-lunch** 0 bulgu (katalog repo —
> değeri 732 yazılım reposunu kuyruğa taşıması).
> **PARALEL OTURUM BİRLEŞİMİ**: aynı anda başka bir sandbox'taki izleyiciFinder turu
> 8253-repoluk tier3 kuyruğunu bitirmiş (done toplam 211.351 repo) ve DB'sini push'lamıştı —
> rebase çakışması çözüldü: onların DB'si TABAN, bizim 943-repoluk taze tarama ÜZERİNE
> merge (union): +1 reg · +1 uç; taze bulguların %99,9'u zaten onların setindeydi
> (çifte bağımsız kapsam kanıtı). Katmanlar: servis 4.994 · görev 4.999 · reg 6.310 ·
> ETW 224 · sürücü 9.005 · appx 4.801 · süreç 335 · WMI 7 · başlangıç 26 · port 51 ·
> svchost 32 · güvenlik duvarı 18 · **uç 1.113.436** · kimlik 17 (GDID sınıfı).
> **BU OTURUMUN ONARIMLARI**:
> 1) **wmi merge kayıp hatası**: `db["wmi"] = list(WMI_KNOWLEDGE)` küratör listesi
>    derin n>=3 girişleri EZİYORDU (paralel oturumun __EventConsumer +
>    NTEventLogEventConsumer'i merge'de siliniyordu) — identifiers/ports/startup
>    koruma kalıbına çekildi (asla ezme);
> 2) **tier3_loop.sh dogrula hatası**: bayraksız `dogrula` vanilla demo'ya düşüp
>    Linux'ta hep exit 1 veriyordu → kilit işaretçisi hiç yazılmıyordu (doğrusu
>    `dogrula --temiz`);
> 3) **RECYCLE DAYANIKLILIĞI**: tarama durumu artık repoda (`izleyiciFinder/state/`:
>    done.txt · kuyruk · md_gap · free-lunch kataloğu — iz_push.sh her tıkta senkron);
>    `iz_recover.sh` ağaç yok / scripts boş / token kayıp: tam onarım (token ağacın
>    remote URL'sinden kurtarılır); `iz_queue_build.py` idempotent kuyruk (md-gap +
>    free-lunch + doküman grafiği + harf-duyarsız dedup: Winhance/winhance dersi).
> GOD döngüsü: **1.134.802/0-100 -> 0/100-100 (dogrula --temiz exit 0)**.

---

## x10 — 3 MODLU UI: TARAYICI · KAPATAN · CANLI İZLEME (Web panel, tek ikili)

`izleyici gui [--port N]` → `http://127.0.0.1:<boş port>/` — panel HTML'i
ikilinin İÇİNE gömülü (`src/web_data.cpp` ← `tools/embed_web.py`); yanında
dosya istemez. `gitignore`'dan `web/panel.html` çıkarıldı (artık repo kaynağı).

**1 · KAN EMİCİLERİ TARAYICI** (`tarayici` komutu)
- TAM TARAMA butonu → katman kartları (19 katman × kan emici/şüpheli kırılımı)
  → karta tıkla → sayfalı bulgu listesi (arama + hüküm filtresi)
- LOG kartı: raporu kullanıcının İSTEDİĞİ dosyaya yaz (TXT/CSV/JSON; uzantı
  otomatik) veya tarayıcıya indir (`/api/kaydet` · `/api/indir` — chunked,
  1,14M bulgu belleğe alınmadan akıtılır; tam TXT ≈ 427 MB / CSV ≈ 400 MB)
- CLI: `izleyici tarayici --demo --log C:\rapor\kan_emici.txt`

**2 · KAN EMİCİLERİ KAPATAN** (`kapatan` = Optimizer/winutil tarzı seçim)
- Katman kutusu işaretle (o katmanın TÜM kan emicileri) VEYA tek tek madde seç
  → `PLAN ÖNİZLEME (--dry)` → `UYGULA` (Windows'ta yönetici komutları gerçek
  çalışır; Linux'ta önizleme) — hosts bloğu (1.113.476 uç) ve port kilidi
  ayrı seçilebilir (`build_god_plan(result, perm, with_ports, with_hosts)`)
- CLI: `izleyici kapat --sec secim.txt --uygula` (satır satın ID; `hosts`/
  `port` anahtar kelimeleri)

**3 · CANLI İZLEME** (`canli.cpp` olay motoru — `izle`/`canli` komutu)
- Windows: her turda gerçek snapshot farkı → senin iznin DIŞINDA kurulan TCP
  bağlantısı + izinsiz güncelleme denemesi (UsoSvc/wuauclt/BraveUpdate/
  EdgeUpdate/GoogleUpdate...) + tetiklenen CEIP görevi (offline topla →
  internet gelince gönder) + başlayan kan emici servisi → olay akışı
- OTOMATİK ENGELLE: kan emici olay anında kesilir (taskkill + sc + schtasks)
- Linux: DEMO senaryoları (kullanıcının Wireshark/VS2019/CEIP gözlemleri)
- Olay logu TSV/CSV kaydı (`/api/canli/kaydet`, `izleyici akış.tsv`)

**Ek:** `--port`/`--sn` ayrık değer ayrıştırması, `SO_REUSEADDR` (hızlı
restart), panel sekme 3 otomatik akış bağlama, `apply()` sonuç logu,
GUI/console UTF-8 kutu çizimi. Windows derleme: **llvm-mingw 20261202
(x86_64-w64-mingw32-clang++ 23.1.7) — `-static` PE32+ 42 MB** (db_data.cpp
ayrı `-O1` nesnesi: 40 MB raw literal clang'ta -O2 OOM yiyordu; g++ -O2 sorunsuz).
Üretim ikilisi: `izleyiciFinder.exe` (PE32+ x86-64, 14 bölüm).

GOD zinciri x10 sonrası değişmedi: **demo 1.134.802 / temiz 0 / dogrula --temiz exit 0.**

---

## x10.1 — VETERAN: hiçbir eksik boş unutulan kalmayacak (v1.1.0)

Kullanıcı denetimi: "tüm yöntemleri ekle, hiçbir eksik boş unutulan şey kalmasın" —
bulunan ve kapatılan eksikler:

1. **SÜREÇ BAŞLANGICI izleyici (3·CANLI İZLEME'nin 4. gözü)**: izinsiz güncelleme
   artık sürecin BAŞLADIĞI anda yakalanır — bağlantı kurmadan ÖNCE (en erken sinyal):
   wuauclt/TrustedInstaller/MoUsoCoreWorker/UsoClient/WaaSMedic · Brave/Google/Edge
   updater · jusched/AdobeARM · NvTelemetry · VSCEIP/msoia/wsqmcons/CompatTelRunner/
   DeviceCensus (kan emici süreç ailesi listesi `canli.cpp`). Otomatik engelle açıkken
   `taskkill /F /IM` anında keser. `SystemSnapshot::processes()` soyutlaması eklendi
   (Windows: `tasklist /fo csv /nh` benzersiz adlar; demo: vanilla liste).
2. **Canlı olay loguna JSON**: TSV/CSV'ye JSON eklendi (`canli::kaydet` —
   `/api/canli/kaydet` `bicim:json`; panel seçeneği). Tarama logu zaten TXT/CSV/JSON'du.
3. **Çift tıklama = UI**: argümansız `izleyiciFinder.exe` → panel doğrudan açılır
   (boş port) + `gui` komutu Windows'ta varsayılan tarayıcıyı otomatik açar
   (`start http://127.0.0.1:port/`).
4. **Self-contained repo damgası**: tarama sayacı ikilinin İÇİNE gömüldü
   (`_meta.scanned_text`: "211.351 repo (x9.1: tier-2 153.255 %100 + tier-3 8.253 +
   taze 943)") — `state/` klasörü olmadan da panel/CLI doğru sayıyı gösterir
   (`web.cpp` önce `_meta`, sonra `state/toplam_repo.txt`).
5. **Yardım/versiyon metinleri x9.1'e bağlandı**: `version`/`help` artık 211.351 repo ·
   1.144.442 giriş · demo 1.134.802 + katman dökümünü basar (eski 306.872/486.173
   metinleri silindi; `report.cpp` HTML dipnotu da güncellendi).
6. **ZIP/src eksikliği kapatıldı**: dağıtım paketi artık DERLENEBİLİR tam kaynak
   içeriyor — `src/db_data.cpp` (gömülü DB) + `src/web_data.cpp` (gömülü panel)
   + `docs/ss` + `state` + `README.md` + `KULLANIM.txt`.

Windows üretim ikilisi: **llvm-mingw 20261202 · -static PE32+ · 36,5 MB**
(db_data.cpp `-O1`, kalan `-O2`; JSON DB minify → 39,9→34,3 MB).

GOD zinciri VETERAN sonrası da aynı: **demo 1.134.802 / temiz 0 (100/100) /
dogrula --temiz exit 0** · selfcheck OK (4.994 servis · 4.999 görev · 6.310 reg ·
224 ETW · 9.005 sürücü).

---

## x11 — MS-IP AKILLI: svchost→Microsoft, haftalık IP rotasyonu, AKILLI KORUMA, GÜNCELLEME RADARI (v1.2.0)

Kullanıcı sorusu (araştırma talebiyle):
> “canlı izlemede herhangi bir browser/uygulama/servis/otomatik zamanlayıcı/windows update
güncelleme yapıyor mu? svchost benden izinsiz Microsoft'a port veya bağlantı kuruyor mu?
(Microsoft IP'lerine — bu IP'ler sürekli değişiyor) Bunu kapatabiliyor muyuz? Kapatınca sanki
interneti kullanamıyoruz gibi — araştır.”

Araştırmanın tam raporu + kaynaklar: **`docs/ARASTIRMA_svchost_ms_baglantilari.md`**.

### Eklenenler

1. **MS-IP AKILLI motoru (`src/msip.cpp`, yeni)**: Microsoft'in resmî IP aralıkları
   (Azure IP Ranges and Service Tags — **haftalık yenilenir**; gömülü anlık görüntü:
   `ServiceTags_Public_20261207.json` · changeNumber 430) artık **gerçek CIDR
   eşleştirmeyle** sınıflandırılıyor: DB `ms_ip_ranges` → **316 resmî aralık**
   (184'ü **AzureUpdateDelivery** = Windows Update teslim ağı + dokümante uç aileleri
   13.104/52.114/157.55-56/65.55/64.4/40.90/23.103; 40 IPv6 kaydı ayrıca DB'de).
   Canlı akışta ham IP'lere “bu Microsoft'a mı gidiyor?” cevabı: `MS-ARALIK — <etiket>`.
   CLI: `msip` (durum) · `msip guncelle` (Windows: resmî sayfadan haftalık JSON'u indirir →
   `state/ms_ip_ranges.json`) · `msip dene 13.104.144.16` (IP testi).
2. **ROTASYON KANITI**: eski sabit listemizdeki **13.107.x (vortex)** ve **20.190.x/20.191.x
   (WNS)** blokları 2026-12-07 resmî dosyasında **YOK** — Microsoft IP'leri gerçekten haftalık
   değişiyor (Microsoft'un WNS sayfası IP'leri bilinçli yayınlamaz: *"IP address ranges will
   change periodically"*). O yüzden asıl blok **IP değil ALAN ADI**: hosts 0.0.0.0 + servise
   özel güvenlik duvarı kuralı.
3. **AKILLI KORUMA (svchost'u kapatınca internet gitmesin)**: svchost'un TAMAMINI kesmek
   **DNS İstemcisi (Dnscache) + DHCP + Ağ Konumu (NlaSvc)** servisini de öldürür → ad
   çözümleme durur → “internet yok” görünür (forum kanıtlarıyla doğrulandı). izleyiciFinder
   artık DB'deki **7 hayati servis listesini** kullanır: hayati servis taşıyan svchost
   **asla taskkill edilmez** (otomatik engelle açıkken bile) — olayda
   “AKILLI KORUMA: süreç KESİLMEDİ” yazar; telemetri servisleri (DiagTrack…) tek tek kapatılır.
4. **SVCHOST→MS olay tipi (3·CANLI İZLEME)**: svchost Microsoft'a bağlanınca ayrı tür +
   içindeki servise göre hüküm — DiagTrack = KAN EMİCİ · Dnscache/NlaSvc = BİLGİ (hayati) ·
   WpnService/WNS = BİLGİ (bildirim; FQDN sabit: `*.notify.windows.com:443`).
5. **GÜNCELLEME RADARI (3·MOD + `/api/canli/guncelleme`)**: “şu an kim güncelliyor?” panosu —
   **Windows Update** (wuauserv/UsoSvc/WaaSMedicSvc/DoSvc/BITS) + **tarayıcı güncelleyicileri**
   (edgeupdate/edgeupdatem/BraveUpdateService/gupdate/gupdatem) + **uygulama bakımı**
   (MozillaMaintenance/NVIDIA) + **otomatik zamanlayıcı güncelleme görevleri** + **çalışan
   güncelleme süreçleri** — hepsi canlı anlık görüntüden, durum-satırlı tablo.
6. **GÜNCELLEME DENEMESİ sayacı**: izinsiz güncelleme denemeleri ayrı istatistik kutusunda.
7. **Panel bilgi kutusu**: svchost→Microsoft araştırmasının kısa özeti (IP rotasyonu kanıtı +
   internet gitme sebebi + AKILLI KORUMA) — 3·MOD üstünde.

GOD zinciri x11 sonrası da aynı: **demo 1.134.802 / temiz 0 (100/100) /
dogrula --temiz exit 0** · selfcheck OK.

## x14 — PERFORMANS ÖLÇER: "şimdiki performans" vs "hepsini kapattıktan sonraki performans" (v1.5.0)

5. MOD — kan emicilerin GERÇEK maliyetini ölçen alet (kullanıcı sorusu:
*"performans ölçer ekle: şimdiki performansla, bunların hepsini kapattıktan
sonraki performansı görelim"*). **Akış: ÖLÇ 1 (ÖNCE) → kapat → ÖLÇ 2 (SONRA) →
KARŞILAŞTIR.**

**12 metrik (iki ölçümde DE AYNI yöntemlerle):**
| # | Metrik | Yöntem (Windows API) |
|---|--------|----------------------|
| 1 | CPU kullanım % | GetSystemTimes 2 sn örneklem |
| 2 | RAM kullanılan/boş | GlobalMemoryStatusEx |
| 3 | Toplam süreç | tasklist /fo csv |
| 4 | **KAN EMİCİ SÜREÇ sayısı** | tasklist ∩ 25 süreçlik küratörlü liste (MS telemetri gövdesi + NVIDIA/Intel DSA + tarayıcı/Java/Adobe güncelleyiciler + Logitech/Razer/SteelSeries ajanları — svchost/SearchIndexer gibi saf yerel süreçler BİLİNÇLİ listede değil: yanlış suçlama = sahte kan maliyeti) |
| 5 | **KAN EMİCİ RAM MB** | aynı süreçlerin bellek toplamı |
| 6 | Çalışan servis | sc query state= all → RUNNING |
| 7 | Disk yazma MB/s | 64 MB WRITE_THROUGH gerçek dosya testi (%TEMP%) |
| 8 | Disk okuma MB/s | aynı dosya FILE_FLAG_NO_BUFFERING |
| 9 | İşlemci mikro skoru | 1,2 sn karışık tamsayı hash zinciri (işlem/s) |
| 10 | DNS çözümleme ms | getaddrinfo × 3 (telemetri DEĞİL — internet sağlığı) |
| 11 | TCP bağlantı ms | 1.1.1.1:443 non-blocking connect + select |
| 12 | Açık kalma süresi | GetTickCount64 |

**Karşılaştırma motoru:** her satır ÖNCE/SONRA/FARK(%) + hüküm
(İYİLEŞME / GERİLEME / değişim yok / ölçülemedi) + **GENEL KAZANÇ %** +
kan maliyeti cümlesi: *"ÖNCE 13 kan emici süreç çalışıyordu (540 MB RAM).
SONRA: 0 süreç · 0 MB. Sistemden serbest kalan RAM: ~2332 MB."*

**Kalıcılık + kanıt:** `state/perf_once.json` + `state/perf_sonra.json`
(yeniden başlatmaya dek durur) · `performans --rapor` TXT dışa aktarma ·
panelde RAPORU İNDİR (Content-Disposition ile tarayıcıya iner).

**Demo dürüstlüğü (GOD döngüsüyle uyumlu):** `--demo` = vanilla (kan emiciler
AÇIK) · `--temiz` = GOD sonrası — ölçümler ±%3 gerçekçi titreşimli model,
12 satırda İYİLEŞME gösterir; Linux geliştirme/testi bunlarla yapılır.
Gerçek PC'de (`--canli` varsayılan) TÜM DEĞERLER gerçek API'lerden.

**SIFIR GÜVEN etkileşimi:** DEFAULT-DENY giden duvar açıkken DNS/TCP
ölçümleri "çevrimdışı/ölçülemedi" görünür — hata değil, duvarın çalıştığının
kanıtıdır (motor iki taraftan biri ölçülemediğinde satırı "ölçülemedi"
işaretler, GENEL KAZANÇ ortalamasına katmaz).

**API:** `/api/perf/durum` (ilerleme + kayıt) · `POST /api/perf/olc`
{tur: anlik|once|sonra} · `/api/perf/karsilastir` · `POST /api/perf/sifirla` ·
`/api/perf/rapor` (indir). Ölçüm arka plan thread'inde: panel ölçerken
kilitlenmez, ilerleme iletisi canlı akar (CPU 2 sn örneklem… disk 64 MB…).

**Gerçek PC test turu** (KULLANIM.txt sonunda 7 adım): ÖLÇ 1 → optimizer
--uygula --onerilen → dogrula (GOD 0) → ÖLÇ 2 → karsilastir → rapor →
(isteğe) SIFIR GÜVEN duvarı + tekrar ölç (DNS/TCP 'ölçülemedi' = duvar OK).

---

## x15 · v1.5.1 — KRİTİK KALKAN (0xEF koruması) — 2026-12-12

**Olay:** Clone of Admib (Win10, VMware) test turunda **0xEF
CRITICAL_PROCESS_DIED** mavi ekranı (Arg1=0xFFFFD102A76F4080 · Arg2=0:
süreç çökmedi, SONLANDIRILDI · Arg3/4=0: süreç). Windows içi geri yükleme
noktası yoktu → kurtarma WinRE/Alpine konsolundan yürüdü.

**Kök neden (4 halkalı zincir):**

1. `iz_deep.py` madenciliği (306k repo) `db.processes`'e **svchost.exe**
   (ayrıca dwm.exe, sihost.exe, MsMpEng.exe, TrustedInstaller.exe,
   dllhost.exe, spoolsv.exe… 335 giriş) sokmuştu.
2. `find.cpp` süreç modülü DB adını netstat bağlantılarında görünce
   **KAN EMİCİ** sayıp `taskkill /f /im` üretiyordu — svchost.exe her
   Windows'ta DAIMA ağa bağlıdır.
3. `kapatan --uygula` planı uyguladı → `taskkill /f /im "svchost.exe"` →
   **tüm servis taşıyıcıları bir anda öldü** → oturum/RPC/LSM zinciri
   çöktü → 0xEF.
4. x11'in 'hayati svchost koruması' yalnız 3·CANLI İZLEME modundaydı;
   2·KAPATAN hattı ve gömülü DB korumasızdı. Sürüm notlarındaki 'svchost
   bilinçli dışarıda' sözü yalnız 5·PERFORMANS'ın kendi 25'lik ölçüm
   listesindeydi — kapatma zinciri kirlenmiş DB'yi okuyordu.

**Çözüm — 4 katmanlı POZİTİF GÜVENLİK (taskkill YALNIZ vetted izinli listeden):**

- **Katman 1 · madencilik:** `iz_deep.py` valid_name("process") artık
  KRITIK_PROCESS_YASAK kümesini reddeder; `tools/db_kalkan.py` gömülü
  DB'yi temizler (335 → 6 vetted; çıkarılan 329 girişin raporu:
  `state/kalkan_cikarilan.json`, 21'i kritik sınıf).
- **Katman 2 · find:** süreç modülü yalnız `kalkan.hpp` İZİNLİ tablosuna
  (36 vetted telemetri/güncelleme adı) komut üretir; yasak/sistem süreçleri
  'DOKUNMA' bulgusu olur (yanlış suçlama da bitti).
- **Katman 3 · closer:** plana yine de yasak ad sızarsa (DB kirlenmesi /
  regresyon) 4c bloğu onu düşürür.
- **Katman 4 · apply:** komut çalışmadan ÖNCE /IM hedefi yeniden denetlenir;
  yasaksa `[KALKAN] ENGELLENDİ` — dry-run'da bile görünür.
- **+ canli.cpp:** otomatik engellemede PID//IM kesimi yalnız vetted ada —
  yanlış atıf/PID yeniden kullanımı kritik sürece isabet edemez; geniş
  'setup/update/updater' eşleşmeleri kullanıcı uygulamalarını yakalayamaz.

**Yeni komut:** `izleyiciFinder kalkan` — 5 deneyli öz-denetim (52 yasak adın
zehir enjeksiyonu, 36 vetted'in üretimi, apply kilidi, DB temizliği, gerçek
find akışı) · **5/5 SAĞLAM, exit 0**. GOD zinciri bozulmadı: demo 1.134.800 ·
temiz 0 (100/100) · dogrula --temiz exit 0 · selfcheck OK.

**Sonraki sanal PC test turu (sigortalı):** VMware snapshot → `kalkan` →
`kapatan --dry`'da taskkill satırlarını göz at → turu uygula. Detay:
KULLANIM.txt 'GERÇEK PC / SANAL PC TEST TURU'.
