# Parti 18 Raporu (repo 34001-36000) — Zincir Devam

> Durum: FINAL — işlenen toplam 36118/60676, Parti-18 dilim bulgulu repo 779


## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 36118 / 60676 |
| Parti-18 dilim işlenen | 2000 |
| Parti-18 bulgulu repo | **779** |
| Kümülatif bulgulu repo | **14137** (net +779) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 31 |
| Son repo (dilim) | oldccat66/my-packer |


### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 598 |
| HWID/parmak izi değiştirme (spoof tarafı) | 127 |
| Sanal disk/BIOS model dizileri | 122 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 105 |
| VM/korumalı bölge karakter dizileri | 69 |
| Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS) | 50 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 48 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 43 |
| Süreç/pencere sayımı | 40 |
| CPUID hypervisor yaprağı (0x40000000-03) | 36 |


### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| fortify24x7/al-khaser | 14 |
| metoo10987/al-khaser | 14 |
| sooqua/VanderLeague | 9 |
| lephuduc/kayumi | 9 |
| lotus-eyed-one/DenuvoEmu | 9 |
| doktornand/HWiD-Protector | 8 |
| BlackTom900131/awesome-game-security | 8 |
| antyg/wdacking | 8 |


## Paralel derin iş (bu partinin turu)

**Bu partinin paralel işleri**: sürdürülebilir izleme ritmi + canlı-sayı kanıtı (motor 483 metrik PROGRESS.md'de resmileşti) + CI yeşil kesintisiz; Parti 18 dilimi zengin VM-tespit repoları içeriyordu (aquynh/iVM 4 aile, XenC...).


## Zincir durumu

Kümülatif bulgulu **14137**. Parti 19 koşuyor (hedef 38000).

Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.
