# Parti 14 Raporu (repo 26001-28000) — Zincir Devam

> Durum: FINAL — işlenen toplam 28029/60676, Parti-14 dilim bulgulu repo 912


## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 28029 / 60676 |
| Parti-14 dilim işlenen | 2000 |
| Parti-14 bulgulu repo | **912** |
| Kümülatif bulgulu repo | **11073** (net +912) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 55 |
| Son repo (dilim) | block65/pontoon |


### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 710 |
| Sanal disk/BIOS model dizileri | 221 |
| HWID/parmak izi değiştirme (spoof tarafı) | 211 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 191 |
| VM/korumalı bölge karakter dizileri | 82 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 57 |
| Süreç/pencere sayımı | 52 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 47 |
| CPUID hypervisor yaprağı (0x40000000-03) | 47 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 39 |


### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| yxzeroo/deobf-tools | 10 |
| M3str3/Picaro | 10 |
| Un-9oon/stealth-privesc | 10 |
| dgrachov/csgo-xenforo-loader | 8 |
| 0xKeval/WhiteRabbitTracker | 8 |
| Shtan7/Hypervisor | 8 |
| Dreaming-Codes/BarelyMetal | 7 |
| Aetsu/Neton | 7 |


## Paralel derin iş (bu partinin turu)

**Bu oturumun paralel derin işleri (D11-a DERİN → D15)**: (1) D11-a derinleştirme — kabuğun CANLI-VM koşumu vmtoolsd VEKİLİNDE, Unicorn TAM-ISA + ntkern syscall çekirdeği (0F 05 tuzağı, Windows x64 syscall ABI) + sanal kovan → 21/21; kalıcı Linux CI hattı vmd-livestep.yml kuruldu; (2) D12 — çoklu-değer BIOS pili: tek uyanış 5 değer 7 syscall, GERÇEK BULGU: js disp8 menzil aşımı → js rel32 (0F 88) uzun formu; vmtoolsd multi TUM BIYOS DEGERLERI GECTI (31/31 toplam); (3) D13 — imza-metrik yükseltmesi: motor 103 → 443 METRIK (Linux) / 278 (Windows) — al-khaser x5 hedefi AŞILDI, sayı havuzla canlı büyür; (4) D14 — BIOS pili GERÇEK dağıtımı: guestfix_deploy_bios_battery + biosbattery komutu (canlı SSN çözümü — konuğun ntdll'sinden); (5) D15 — besleme FP-hijyeni: jenerik anahtarlar + komut-artıkları havuza girmiyor. Sandbox geri dönüşü sonrası tam durum geri yükleme + zincir sürücülerinin yeniden başlatılması (done.txt'ten) da bu oturumda.


## Zincir durumu

Kümülatif bulgulu **11073**. Parti 15 koşuyor (hedef 30000).

Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.
