# guided - multiclient_guard Gorev Dosyasi (REPO_COLLECTION_AI)

> Bu dosya "ne yaptik / ne yapacagiz" kaydidir. Koleksiyonun kendisi: `multiclient_guard.md` (17.246 repo).
> Hedef repo: https://github.com/0xByteDeveloper/REPO_COLLECTION_AI (main branch)

## 1) Gorevin tanimi

- **Kontrat:** Anticheat'lardan, multiclient engelleme projelerinden ve multiclient/anticheat bypass projelerinden (hepsi dahil) olabildigince fazla repoyu cekip tum yontemleri ogrenmek.
- **Nihai hedef:** Ogrenilen tum yontemlerle dunyanin en koruyucu multiclient guard projesini insa etmek.
- **Olcu:** ~500k'ya yakin proje cekimi (olcekleme plani bolum 5).
- **Oturum is yuku:** oturum basina 10 is (job). Bu oturumda 10/10 kullandi: is1-9 fetch, is10 analiz+uretim.

## 2) Bu oturumda yapilanlar (isler ve sonuclari)

| Is | Kapsam | Sorgu | Durum |
|---|---|---|---|
| is1 | multiclient + multiboxing + tek-istem terimleri | 11 | tamam |
| is2 | anticheat cekirdegi + yildiz dilimleri (stars:0..>1000) | 13 | tamam |
| is3 | anticheat bypass / evasion (kdmapper, BYOVD, battleye, EAC...) | 13 | tamam |
| is4 | hwid / donanim parmak izi / spoofer | 8 | tamam |
| is5 | anti-debug / anti-tamper / vm & sandbox tespiti | 13 | tamam |
| is6 | oyuna ozel anticheat (minecraft, roblox, cs2, valorant, rust, gta...) | 13 | tamam |
| is7 | AI/ML destekli tespit (aimbot detection, neural anticheat...) | 6 | tamam |
| is8 | tazelik pencereleri (pushed:>= tarih, sifir yildiz uzun kuyruk) | 7 | tamam |
| is9 | genisletme terimleri (alt account, smurf, heartbeat, movement check...) | 11 | tamam |
| is10 | analiz + multiclient_guard.md + JSON uretimi | - | tamam |

**Toplam: 95 sorgu -> 17.246 benzersiz repo** (alan-ilgili kuratasyon: 11.141; AI/ML isaretli: 1.762).

**Uretilen dosyalar:**
- `multiclient_guard.md` - katalog: en cok yildizlilar (top 60), yildizsiz-ama-ise-yarayan (skorlu), en son guncellenenler + AI destekliler, kategori kategori ham tam liste (17.246 satir kayit), istatistik + sorgu kapsam tablosu.
- `multiclient_guard_data.json` - ham veri seti (repolar + eslestikleri sorgular; sonraki isler icin).
- `scripts/fetch_repos.py` - checkpoint'li fetch pipeline (state.json ile kaldigi yerden devam eder).
- `scripts/build_md.py` - katalog uretici (alan filtresi: pozitif/negatif regex).

**Teknik notlar:**
- GitHub Search API: oturumlu 30 istek/dk; sorgu basina 1000 sonuc ust siniri -> buyuk kategoriler `stars:` ve `pushed:` dilimleriyle parcalandi (anticheat=3911, anti-cheat=5704, hwid=5154, spoofer=18222, multi-client=19403 eslesme evreni).
- Token yalnizca `GH_TOKEN` ortam degiskeninden okunur; uretilen hicbir dosyaya yazilmaz.
- Kategoriler sorgu provenansindan turetir; kuratore bolumlerde alan-ilgililigi regex'i uygulanir (ham liste bolum 4'te filtresiz durur).

## 3) Yontem haritasi (hangi repodan ne ogreniyoruz)

### 3.1 Multiclient engelleme (savunma - bizim cekirdek alanimiz)
- Tek istem kilidi: named mutex / dosya kilidi / tek-instance kilit deseni (`singleton` kategorisi) + sunucu tarafinda oturum token'i (tek token = tek istemci).
- Coklu hesap / alt hesap tespiti: `alt account detection`, `smurf detection` sorgulari (92 eslesme).
- Sunucu-authoritative mimari: TShock (2926 yildiz, Terraria) - server-side characters + anticheat.
- Synchronized multi-client state: microsoft/agent-host-protocol (506) - oturum senkronizasyonu (AI agent oturumlari; ayni desen bizim guard'imize uyarlanir).
- Tespit sinyalleri: ayni HWID'den coklu oturum, ayni makineden coklu istemci process imzasi, socket/davranis desenleri.

### 3.2 Anticheat motorlari (tespit yontemleri)
- Grim (1823, Java): fully async, predictive movement simulation - 99.99% antikb; movement check'ler.
- intave (384): kurumsal performans odakli anticheat; Negativity (246), WatchNeko (25, 170+ check: Killaura/AimBot/Reach/Scaffold), Little-Anti-Cheat (302, Source games).
- donnaskiez/ac (690): **kernel mode anti cheat** (C++); UltimateAntiCheat (661): usermode sistem.
- AntiCheat-Testing-Framework (825): herhangi bir anticheat'i test etme cercevesi (savunma test yontemi!).
- VAC kaynak kodu (826): Valve'in imza-tabanli yakalama sistemi (disassembly'den cikarilmis).

### 3.3 Bypass / evasion (saldiri yuzeyi - savunmayi tasarlamak icin MUTLAKA ogrenilir)
- kdmapper (3256): iqvw64e.sys Intel surucusu suistimali ile **imzasiz surucuyu bellege manuel map** etme -> kernel yuklemesi atlatma.
- HEVD (3131) + BYOVD (1042): vurunabilir surucu suistimali (Bring Your Own Vulnerable Driver) arastirmasi.
- qemu-anti-detection (1746): QEMU'yi gizleyip mhyprot/EAC/nProtect/VMProtect/Themida tespitlerini atlatma.
- EACBypass-CR3ReadyDrv (261): undetected EAC bypass kurulum surucusu; 64KernelDriverCleaner (235): surucu temizleme.
- VAC-Bypass (661) + Loader (511): imza/ban atlatma.
- CheckPlease (932): PowerShell/Python/Go/Ruby/C sandbox evasion modulleri.
- Karar: guard tasariminda bu yuzeylerin her biri icin karsi-olkcu konuslandirilir (bkz. bolum 4 M6).

### 3.4 HWID / donanim parmak izi (kimliklendirme - multiclient tespitinin bel kemiği)
- Fingerprint tarafimiz: creepjs (2567, cihaz+browser parmak izi), clientjs (2228, saf JS device fingerprint), SilentSniffer (5827, de-anonymization cercevesi), fpscanner (806, bot detection fingerprint).
- Spoofer tarafimiz (saldirt): HWID spoofer ailesi (hwid spoofer sorgusu 1113 eslesme) - disk serial/MAC/SMBIOS/MachineGuid sahteciligi.
- Ders: guclu parmak izi = birden cok bagimsiz kaynak (disk+MAC+SMBIOS+OS yapi taslari+davranis); tek kaynak = tek spoofer ile devrilir.

### 3.5 VM / sandbox / emulator tespiti
- al-khaser (7207): VM/emulation/debugger/sandbox tespit teknikleri kataloğu (CUDA).
- VMAware (1547): state-of-the-art VM detection kutuphanesi; antivmdetection (784), VBoxCloak (427), VmwareHardenedLoader (2437, anti-anti-vm).
- safe-exam-browser-bypass (405): SEB icin VM + display tespiti atlatma (sinav guvenligi = multiclient benzeri senaryo).
- Ders: VM tespiti zayif sinyaller (CPUID, RDTSC timing, registry, MAC OUI) uzerinden; ancak anti-anti-VM repolari da izlenmeli cunku saldiran ayni sinyalleri sahteler.

### 3.6 Anti-debug / anti-tamper
- ScyllaHide (4415, anti-anti-debugger), HyperDbg (4251, native debugging), HyperHide (1683, hipervisor tabanli anti-anti-debug).
- IOSSecuritySuite (2758, iOS anti-tamper Swift), talsec/Free-RASP (523, mobile RASP).
- NoVmp (2242) + VMProtect-devirtualization (1560): VMProtect korumasini kirarken kullanilan yontemler -> korumamizi buna gore sertlestiririz.
- ZygiskFrida (1099): Frida gadget enjeksiyonuyla anti-tamper atlatma (Android).

### 3.7 Multiboxing (coklu istemci acma araclari - engellenecek yuzey)
- D2rLoader (154) + MythosLoader (148): Diablo 2 Resurrected tek PC'de birden cok istemci acma.
- WowOpenBox (84): WoW multiboxing; nicotine (52) + EVE-X-Preview (40): EVE Online multiboxing.
- SpellFire (40): WoW hacking cercevesi; gtautofarmer (25): Growtopia coklu instance.
- Ders: multibox acarisini engellemek icin mutex/isim boru kilidi + process imza + oturum token baglama kombinasyonu sart (bolum 4 M1).

### 3.8 AI/ML destekli tespit (yeni nesil)
- sunone_aimbot (1072): AI tabanli aimbot (C++/Python, YOLO) - **saldirt tarafi**: tespit icin once saldirinin nasil calistigini ogrenmek gerekir.
- waldo-vision/optical.flow.demo (526): optik akis + ML ile hile tespiti.
- OculusAI (1, cok yeni): Minecraft icin **sinir agi anticheat** (Paper & Folia) - tam da kullanici isteginin "AI ile yapilmis kaliteli proje" ornegi.
- WatchNeko (25): 170+ tespitli Minecraft anticheat (Killaura/AimBot/Reach/Scaffold).
- Charlatano (663): JVM hileleri - tespit tarafinin Java davranis izlerini anlamak icin.
- hookprobe (56, cok yeni): "Free AI that blocks hackers" - AI destekli otomatik savunma.

## 4) Bizim projenin mimarisi - "en koruyucu multiclient guard" (yapilacak)

Her modul, katalogdaki kategorilerden beslenir:

| Modul | Gorev | Yontem kaynagi |
|---|---|---|
| M1 Istem kilidi | named mutex + dosya kilidi + process imza; multibox loader'larini engelleme | 3.1, 3.7 (D2R/WowOpenBox tersine muhendislik) |
| M2 Oturum tokeni + heartbeat | sunucu-authoritative tek-token-tek-istemci; heartbeat kaybi = coklu istemci sinyali | TShock, agent-host-protocol, heartbeat anticheat sorgulari |
| M3 Donanim+davranis parmak izi | disk serial+MAC+SMBIOS+MachineGuid+davranis; ayni parmak izinden coklu oturum = multiclient | creepjs, clientjs, SilentSniffer; spoofer kataloguna karsi cok-kaynak tasarim |
| M4 VM/sandbox/emulator tespiti | CPUID, RDTSC, MAC OUI, registry; qemu-anti-detection'in sahteledigi sinyalleri capraz dogrulama | al-khaser, VMAware, antivmdetection |
| M5 Anti-debug/anti-tamper | IsDebuggerPresent+PEB+hipervisor tespiti+integrity check; ScyllaHide/HyperHide karsi onlemleri | ScyllaHide, HyperDbg, IOSSecuritySuite, talsec |
| M6 Kernel guvenlik katmani | imzali surucu + surucu yukleme izleme; kdmapper/BYOVD suistimaline karsi | donnaskiez/ac, kdmapper, HEVD, BYOVD, 64KernelDriverCleaner |
| M7 ML anomali motoru | aimbot/killaura davranis anomalisi; istatistiksel hareket analizi; optik akis | Grim (movement sim), waldo-vision, OculusAI, WatchNeko |
| M8 Yanit politikasi | kademeli: uyari/kick/ban; sunucu dogrulamasi; HWID bazli ban (spoofer'a karsi davranis onugu) | hwid katalogu, ban evasion dersleri |

On derece: once M1+M2+M3 (sunucu tarafinda multiclient engelleme cekirdegi), sonra M4-M6 (istemci sertlestirme), en son M7-M8 (akillı katman).

## 5) 500k olcekleme plani (matematik ve yol)

**Gozlem:** 95 sorgu -> 17.246 tekil repo (~25 dk API suresi). Bu oturum nişin cekirdegini neredeyse tam kapsadi; ancak 500k tekil repo icin sorgu evreni genisletilip dilimlemeye devam edilecek.

**API gercekleri:**
- Oturumlu: 30 istek/dk -> 43.200 istek/gun; sayfa basina 100 repo -> teorik ~4.3M kayit/gun tarama (dedupe sonrasi ~1-2M tekil).
- Sorgu basina ust sinir 1000 sonuc -> 500k tekil repo = ~500 tam-derinlik sorgu dilimi x 10 sayfa = ~50.000 istek = ~28 saat saf API = **~21 oturum (oturum basina 10 is x ~8 dk)**.

**Dilimleme anahtarlari (sorgu caprazlari):**
- `stars:` bantlari (0-10, 11-100, 101-1000, 1000+) x `pushed:` ceyrek pencereleri (3'er aylik) x `language:` (C++, C#, Java, Python, Rust, C, JS...) x `topic:` (anticheat, game-hacking, cheat-detection...).
- Yeni evren anahtar kelime bankasi: cheat, trainer, aimbot, esp, wallhack, injector, undetected, internal, external, kernel driver, mapper, spoof, ban evasion, radar, roblox, minecraft, cs2, valorant, fortnite, gta, rust, apex, eac, battleye, vanguard, faceit, byfron, vac, gameguard, xigncode3, nprotect, themida, vmprotect, enigma, denuvo...
- Ileri duzey: GitHub Code Search API (readme/kod icinde anticheat ibaresi gecen repo keifi) + users (yuksek katkili guvenlik gelistiricilerinin tum repolari).

**Sonraki oturum isleri (hazir tasarim):**
- is11: cheat/trainer/aimbot/esp/injector evreni (stars x tarih dilimleriyle, ~40 sorgu)
- is12: language dilimleri (language:C++ anticheat, language:Rust cheat...) (~30 sorgu)
- is13: topic:game-hacking, topic:anticheat tam dilimleme (~20 sorgu)
- is14: is16+ dilimleri: pushed:2023-01-01..2023-03-31 tarzi ceyrek pencereleri (uzun kuyrug tam sayim)
- is15: code search API ile readme bazli keif (daha yavas, daha derin)
- is16-19: tekrar eden dilim turlari (state.json otomatik atlar, kaldigi yerden devam eder)
- is20: birlestir + multiclient_guard.md yeniden uret + push

**Devat komutu (oturum basina):**
```
cd /home/z/my-project/scripts
GH_TOKEN=<token> python3 fetch_repos.py 480 1 2 3      # veya yeni is numaralari
GH_TOKEN=<token> python3 build_md.py                    # katalogu tazele
```
Token hicbir zaman dosyalara yazilmaz; yalnizca ortam degiskeni.

## 6) Durum ve notlar

- Bu oturum: 10/10 is harcandi; katalog + veri seti + gorev kaydi uretildi ve REPO_COLLECTION_AI'ye push edildi (bkz. bolum 7 sonucu).
- Etik cerceve: koleksiyon **savunma amacli** arastirmadir; bypass repolari saldiri yuzeyini anlamak icin kataloglanir, kullanilmaz.
- Hicbir dosyada token/anahtar bulunmaz; sızıntı kontrolu yapildi (`github_pat` aramasi = 0 sonuc).

## 7) Dosya haritasi

| Dosya | Icerik |
|---|---|
| `multiclient_guard.md` | Ana katalog (17.246 repo; kuratasyon + ham liste + istatistik) |
| `multiclient_guard_data.json` | Ham veri seti (repolar, eslestikleri sorgular; makine okunur) |
| `guided.md` | Bu dosya: gorev, yontem haritasi, mimari, olcekleme plani |
| `scripts/fetch_repos.py` | Fetch pipeline (10+ is plani, checkpoint) |
| `scripts/build_md.py` | Katalog uretici |
| `scripts/data/raw/*.json` | Sorgu-basina ham sonuclar (95 dosya) |
| `scripts/data/state.json` | Checkpoint (hangi sorgular bitti) |
