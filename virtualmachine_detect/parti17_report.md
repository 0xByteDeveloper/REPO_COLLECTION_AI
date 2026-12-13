# Parti 17 Raporu (repo 32001-34000) — Zincir Devam

> Durum: FINAL — işlenen toplam 34016/60676, Parti-17 dilim bulgulu repo 572


## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 34016 / 60676 |
| Parti-17 dilim işlenen | 2000 |
| Parti-17 bulgulu repo | **572** |
| Kümülatif bulgulu repo | **13358** (net +572) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 29 |
| Son repo (dilim) | 2162689074/codex-reset-monitor |


### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 425 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 164 |
| HWID/parmak izi değiştirme (spoof tarafı) | 154 |
| Sanal disk/BIOS model dizileri | 98 |
| VM/korumalı bölge karakter dizileri | 42 |
| Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS) | 28 |
| SMBIOS/DMI/WMI donanım sorguları | 26 |
| Anti-debug yoldaşları (IsDebuggerPresent/NtQIP) | 21 |
| Süreç/pencere sayımı | 19 |
| CPUID hypervisor yaprağı (0x40000000-03) | 19 |


### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| arasuaswin/CloudCrucible | 15 |
| a1b2d56/packer-antidebug-auditor | 11 |
| ITherso/monolith-test | 10 |
| Ridanshi/evasive-malware-trigger-identification | 9 |
| Raynskhiri/MalwareScope | 8 |
| gaigelama/winecloak | 7 |
| dwk-hng/NT230_BaiTap_Anti_Dynamic_Analysis | 7 |
| Pizzamarinarasadd/dynamicWorkflow | 7 |


## Paralel derin iş (bu partinin turu)

**Bu partinin paralel işleri**: motor 443→483 metrik (Parti-16 beslemesiyle havuz büyüdü: disk 149, registry 92, mac 32 — D13 canlı-sayı kanıtı), Parti 17 zinciri sağlıklı; izleme ritmi kesintisiz.


## Zincir durumu

Kümülatif bulgulu **13358**. Parti 18 koşuyor (hedef 36000).

Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.
