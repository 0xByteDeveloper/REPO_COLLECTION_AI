# Parti 16 Raporu (repo 30001-32000) — Zincir Devam

> Durum: FINAL — işlenen toplam 32114/60676, Parti-16 dilim bulgulu repo 780


## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 32114 / 60676 |
| Parti-16 dilim işlenen | 2000 |
| Parti-16 bulgulu repo | **780** |
| Kümülatif bulgulu repo | **12786** (net +780) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 30 |
| Son repo (dilim) | amoffatt/sandbox-cmd |


### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 566 |
| HWID/parmak izi değiştirme (spoof tarafı) | 145 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 118 |
| Sanal disk/BIOS model dizileri | 108 |
| VM/korumalı bölge karakter dizileri | 77 |
| Süreç/pencere sayımı | 49 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 40 |
| Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS) | 36 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 32 |
| CPUID hypervisor yaprağı (0x40000000-03) | 30 |


### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| therealOri/PyVM | 13 |
| Lrht-llw/Virtual-machine-detection | 10 |
| neelakandanz/Flutter-Neo-Shield | 8 |
| dsnezhkov/pufferfish | 8 |
| ywandy/qemu-mini2440 | 8 |
| hackndev/qemu | 7 |
| albertzsigovits/malware-writeups | 7 |
| byte2mov/re-kit-2.0 | 7 |


## Paralel derin iş (bu partinin turu)

**Bu partinin paralel işleri**: README yenileme (dört modül güncel durumu) + top-level teslimat README'si + izleme/CI sertlik kontrolleri; motor 443 metrik kanalında --audit ve --json tam geçerli doğrulandı; push ritmi 10 dk kesintisiz.


## Zincir durumu

Kümülatif bulgulu **12786**. Parti 17 koşuyor (hedef 34000).

Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.
