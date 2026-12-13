# Parti 15 Raporu (repo 28001-30000) — Zincir Devam

> Durum: FINAL — işlenen toplam 30010/60676, Parti-15 dilim bulgulu repo 933


## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 30010 / 60676 |
| Parti-15 dilim işlenen | 2000 |
| Parti-15 bulgulu repo | **933** |
| Kümülatif bulgulu repo | **12006** (net +933) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 49 |
| Son repo (dilim) | ligoj/plugin-vm |


### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 727 |
| Sanal disk/BIOS model dizileri | 200 |
| HWID/parmak izi değiştirme (spoof tarafı) | 179 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 175 |
| VM/korumalı bölge karakter dizileri | 87 |
| CPUID hypervisor yaprağı (0x40000000-03) | 52 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 50 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 44 |
| Süreç/pencere sayımı | 44 |
| Kayıt defteri anahtarları (VBoxDrv/vmtoolsd/BIOS) | 41 |


### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| Maff1t/JuanLesPIN-Public | 13 |
| wpggles/pafish4vs | 11 |
| ReversingID/Binary-Samples | 8 |
| levi-gundert/Malicious-Evasion | 8 |
| crvvdev/free-loader | 8 |
| legumbre/qemu-z80 | 8 |
| INotGreen/Check-SandBox | 7 |
| Athexblackhat2/shadowfang | 7 |


## Paralel derin iş (bu partinin turu)

**Bu partinin paralel işleri**: D16 (DUVAR v2 anti-debug genişletmesi — HWBP DR0-3/DR7 + çekirdek debugger NtQSI 0x23) + D14-FIX (Windows kapsam dersi — CI yeşile döndü) + CI sertleştirmeleri: D12 çoklu-kabuk greps + D13 metrik sayısı ≥250 sert kanıtı; vmd-livestep.yml hattı ilk kez tam tur koştu (D11-a 21/21 + D11-b 13/13 Azure'da kalıcı).


## Zincir durumu

Kümülatif bulgulu **12006**. Parti 16 koşuyor (hedef 32000).

Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.
