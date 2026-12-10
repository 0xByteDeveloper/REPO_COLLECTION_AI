# ARAŞTIRMA — Sürücü / Ekran Kartı / Klavye / Flash Bellek Telemetrisi
**izleyiciFinder v1.3.0 · x12** — kullanıcı sorusu: *"bilgisayardaki driverler nvidia, ekran kartı intel sızdırmalar kan emmeler + taktığım flash belleğin, klavyenin driverleri bile kan emici barındırıyor mudur?"*

> Bu doküman izleyiciFinder'ın 4·GENİŞ OPTİMIZER sekmesindeki **Sürücü & Donanım** kategorisinin (14 ince ayar) bilimsel dayanağıdır. Kaynaklar: 211.351 repo evreni (izleyici-db nvidia 12 · intel · logitech 6 · razer 9 · steelseries 4 repo kanıtı) + resmî satıcı belgeleri + topluluk tespitleri.

---

## 1. NET CEVAP (özet tablo)

| Donanım | Sürüücü KENDİSİ telemetri yollar mı? | Yan/arka YAZILIM telemetri yollar mı? | izleyiciFinder kapsıyor mu? |
|---|---|---|---|
| **NVIDIA ekran kartı** (nvlddmkm.sys) | HAYIR — kernel sürücüsü ağa çıkmaz | **EVET** — NvTelemetryContainer.exe, NvTelemetryNetworkService, NvTmMon/NvTmRep görevleri, GeForce Experience | ✅ sur_nvtelemetry + sur_nvtelemetrynetwork + sur_nvgfe_tasks (+ tarayıcı sürücü katmanı: nvlddmkm "izle" kararı) |
| **Intel ekran kartı / iGPU** (igdkmd64.sys) | HAYIR — sürücü çekirdekte, ağ yok | **EVET** — Intel Computing Improvement Program (CIP/esrv.exe), DSA (Driver & Support Assistant), IntelAudioService, Arc Control telemetrisi | ✅ sur_intelcip + sur_inteldsa + sur_intelaudio + sur_intel_gputelemetry |
| **Klavye/fare** (klavya sınıf sürücüsü kbdclass.sys, HID usbhid.sys) | HAYIR — sınıf sürücüleri anonim, ağ protokolü içermez | **KISMEN** — yalnız Logitech Options+/G HUB, Razer Synapse, SteelSeries GG, Corsair iCUE gibi **satıcı yazılımı** kuruluysa | ✅ sur_logitech + sur_razer + sur_steelseries + sur_icue (+ süreç katmanı LGHUBUpdaterService bulgusu) |
| **Flash bellek / USB disk** (usbstor.sys) | HAYIR — USB mass-storage sınıf sürücüsü telefon etmez | **HAYIR (donanımda)** — ama içindeki üretici aracı (SanDisk Dashboard, Kingston SSD Manager, AutoRun başlatıcı) kuruluysa EVET | ✅ üçüncü parti katmanı + süreç katmanı; ayrıca Windows'un ADLİ kayıtları (aşağıda) |
| **AMD Radeon** | HAYIR | **EVET** — AMD Updater/RadeonSoftware görevleri | ✅ sur_amd |

**KURAL:** Windows'ta *kernel sürücüsü* (.sys) doğrudan ağ yürütme kodu taşımaz; telemetri, sürücü paketiyle gelen **kullanıcı-modu yan servisler + zamanlanmış görevler** üzerinden akar. Yani "ekran kartı sürücüsü beni izliyor" cümlesi teknik olarak yanlıştır — doğru cümle: *"sürücü KURULUMU üç gizli telemetri servisi daha kuruyor."* izleyiciFinder tam da bu yan servisleri keser.

---

## 2. NVIDIA — en gürültülü ekran kartı telemetrisi

**Kanıtlar (211.351 repo evreninden):** 12 repo (Disable-Nvidia-Telemetry, NVCleanstall, winutil-katilleri...) aynı servis setini öldürüyor.

Sürücü paketinin sessizce kurduğu bileşenler:
| Bileşen | Ne yapar | Sızıntı |
|---|---|---|
| `NvTelemetryContainer.exe` (NvTelemetryContainer servisi) | Ana telemetri konteyneri: oyun oturumları, GPU sıcaklık/fan eğrileri, çökme istatistikleri | telemetry.gfe.nvidia.com, gfe.nvidia.com |
| `NvTelemetryNetworkService` | Ağ bacağı — günlük birkaç bağlantı | nvidia telemetri uçları (hosts bloğunda) |
| Görevler: `\NVIDIA Corporation\NvTmMon_*`, `NvTmRep_*`, `NvTmRep_CrashReport2`, `NvTmRep_OnIdle` | Saatlik "rapor toplama" — sürücü 7/24 arka plan trafiği yapar | NVIDIA uçları |
| GeForce Experience (opsiyonel kurulum) | Otomatik sürücü arama + login; oyundan saniyelik ekran görüntüsü "highlights" | nvidia.com/gfe uçları |

**Zarar mı?** NVIDIA bu veriyi "sürücü kalitesini iyileştirmek" için toplar; profillemenin kaynağı TAM olarak budur. NVCleanstall gibi araçların yaptığı tek şey bu üçlüyü kurmamaktır — izleyiciFinder kurulu sistemde de aynısını **kapatarak** yapar (4·GENİŞ OPTİMIZER → sur_nvtelemetry ★önerilen).

**Mükemmel örnek olay (klavye sınıfına da ışık tutar):** NVIDIA sürücüsünde `nvlddmkm.sys` zararsızdır; DB'de kararı "izle"dir — çünkü SÜRÜCÜ değil, yan servisler kan emer.

## 3. Intel — "sürücü asistanı" kılığında veri toplayıcı

**Kanıtlar:** Intel'in resmî destek sayfası (Intel CIP hata çözümü) + topluluk tespitleri + izleyici-db intel ailesi.

| Bileşen | Ne yapar |
|---|---|
| **Intel® Computing Improvement Program (CIP)** — `ESRV_SVC_QUEENCREEK`, `USER_ESRV_SVC_QUEENCREEK`, `esrv.exe` | GPU sürücüsü kurulumunda sessizce kurulur; "Intel deneyimini iyileştirmek" için sistem/etkinlik ölçümleri toplar. Intel resmî sitesi bu programı **Apps&Features'ten elle kaldırmayı** önerir — tam da izleyiciFinder'ın otomatikleştirdiği şey. |
| **Intel Driver & Support Assistant (DSA)** — `DSAService`, `DSAUpdateService` | "Sürücü tarayıcı" gibi görünür; arkada Intel telemetri uçlarına envanter yollar. |
| `IntelAudioService` | Intel Smart Sound (iGPU HDMI ses) istatistik kanalı. |
| Arc Control / Graphics Command Center telemetri | FPS/overlay ölçüm verisi Intel'e gider (resmî "Turn off telemetry overlay" anahtarı bunu doğrular). |

Not: `IntelAudioService` ve CIP kanıtları 211.351-repo evreninde 2-repo tespit olarak da geçiyor (izleyici-db'de "derin analiz" işaretli).

## 4. KLAVYEN — çoğu masum, yazılımı kan emici

**Sürüücü tarafı:** Standart bir klavye Windows'ta `kbdclass.sys` (klavye sınıf) + `hidusb.sys/usbhid.sys` (USB HID) sürücüleriyle çalışır. Bunlar:
- Ağ protokolü içermezler (telefon edemezler),
- Microsoft'a tuş vuruşu göndermezler,
- Yerel olarak da tuş kaydı tutmazlar.

**Kan emici taraf — SATICI YAZILIMI:** "Oyuncu" klavyelerinde kan emici, kabelle değil, **kurulan eşlik yazılımıdır**:

| Yazılım | Davranış | izleyici-db kanıtı |
|---|---|---|
| **Logitech G HUB / Options+** (`LGHUBUpdaterService`, `logi_lamparray_service`, LGHUB süreçleri) | Bulut hesabı + cihaz telemetri uçlarına düzenli bağlantı; ayrıca 125 GB log şişirme hatasıyla ünlü | logitech ailesi — 6 repo |
| **Razer Synapse** (`RazerSynapse`, `RazerCentralService`, `RazerExperienceService`, `GameScannerService` görevi) | **Oyun tarama** görevi her hafta kurulu oyunları tarar; tuş yapılandırmaları Razer bulutunda | razer ailesi — 9 repo |
| **SteelSeries GG** (`SteelSeriesGGClient`, `SteelSeriesSonar`, `SteelSeriesGGUpdateService...`) | Oyun algılama + mikrofon/sonar ölçümleri; "hangi oyunu oynadın" listesi gider | steelseries ailesi — 4 repo |
| **Corsair iCUE** (`CorsairService`) | Cihaz kullanım istatistiği ("stats" bildirimleri) Corsair'e yollanır | topluluk tespiti |

Sonuç: klavye "driverleri" değil, **marka yazılımı** kan emer. izleyiciFinder'da sürücü taraması bu servisleri bulur, 4·GENİŞ OPTİMIZER "Sürücü & Donanım" kategorisi risk notuyla kapatır (orta risk: yazılım otomatik güncellenmez — ama klavyenin temel çalışması USB HID ile sürücüsüz de devam eder).

## 5. FLASH BELLEK — donanım değil, WINDOWS sizin takibinizi tutuyor

**Sürüücü tarafı:** `usbstor.sys` (USB Mass Storage sınıf sürücüsü) telemetri içermez, ağa çıkmaz. Flash belleğin kendi içindeki denetleyici firmware'i de WiFi/IP yığını taşımaz.

**Ama iki gerçek sızıntı var:**

1. **Windows'un adli kayıtları (telemetri DEĞİL, takip EVET):** Her USB cihaz taktığınızda Windows kaydeder:
   - `HKLM\SYSTEM\CurrentControlSet\Enum\USBSTOR\...\` — üretici + model + **cihaz seri numarası**
   - `MountedDevices` — volume GUID eşlemesi
   - `C:\Windows\inf\setupapi.dev.log` — takılma zaman damgalı kaydı
   - PluggedDevices/Windows.edb- tipi artıklar

   Bu kayıtlar **dışarı gönderilmez** (adli analizde kullanılır — Elcomsoft/SANS USB forensics literatürü), ama cihazı kimin, ne zaman taktığı diskinizde yatar. izleyiciFinder bunları tarayıcıda "adli iz" olarak listeler; silmek yeniden takınca geri yazılır (bu yüzden "sil" yerine "bilgi" kararı verir).

2. **Flash belleğin İÇİNDEKİ kurulum aracı:** Bazı üretici bellekler `Autorun.inf`/`LaunchU3.exe` tarzı başlatıcı ya da "SanDisk Dashboard/Kingston SSD Manager" gibi yardımcılarla gelir. Bunlar kuruluysa kendi telemetri uçlarına bağlanır — tarayıcı bunları süreç/katman taramasında (ikili firewall listesi + üçüncü parti aileler) yakalar.

## 6. izleyiciFinder ne yapıyor, ne YAPAMAZ (dürüst sınır)

**Yapıyor (v1.3.0):**
- 85 ince ayarın 14'ü doğrudan donanım/sürücü telemetrisi (Sürücü & Donanım kategorisi): NVIDIA 3 hizmet + görevler, Intel CIP/DSA/Audio/Arc, Logitech, Razer, SteelSeries, Corsair, AMD + USB adli iz açıklaması
- Tarayıcı (1. mod): 9.005 sürücü DB girişi + süreç katmanı (çalışan NvTelemetryContainer/esrv/LGHUB süreçleri) + güvenlik duvarı katmanı (giden ikili engelleri)
- Canlı izleme (3. mod): bu servisler yeniden bağlanırsa anında olay üretir, otomatik engelle keser

**Yapamaz (fizik sınırı):**
- Kernel sürücüsünün bellek içi davranışını değiştiremez (o .sys dosyaları ağa çıkmadığı için gerek de yok)
- Donanım FIRMWARE'i (ör. mousunuzun iç çipinde yazılı "anonymize edici") denetleyemez
- USB adli kayıtlarını kalıcı olarak sildiremez (Windows tasarımı) — taramada bilgi olarak gösterir

**Test edilme planı:** Bu analiz demo modda doğrulandı; **gerçek PC testi** kullanıcı tarafında yapılacaktır. Gerçek makinede beklenen: `optimizer` → Sürücü & Donanım kategorisinde AÇIK durumu görünen satırlar (kurulu NVIDIA/Intel bileşenlerine göre) → ÖNERİLENLERİ SEÇ → UYGULA → durumların UYGULANMIŞ'a dönmesi.

---
*Kaynaklar: Intel resmî destek (Intel CIP removal, Arc Control telemetry toggle), NVIDIA topluluk araçları (Disable-Nvidia-Telemetry, NVCleanstall/guru3d), Elcomsoft/SANS USB forensics yazıları, izleyici-db (211.351 repo taraması: nvidia 12 · logitech 6 · razer 9 · steelseries 4 repo aile kanıtları).*
