# Parti 13 Raporu (repo 24001-26000) — Zincir Devam

> Durum: FINAL — işlenen toplam 26410/60676, Parti-13 dilim bulgulu repo 1028


## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 26410 / 60676 |
| Parti-13 dilim işlenen | 2000 |
| Parti-13 bulgulu repo | **1028** |
| Kümülatif bulgulu repo | **10161** (net +1028) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 77 |
| Son repo (dilim) | huanlin-labs/dsh-isolation-gate |


### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 768 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 226 |
| Sanal disk/BIOS model dizileri | 203 |
| HWID/parmak izi değiştirme (spoof tarafı) | 194 |
| CPUID hypervisor yaprağı (0x40000000-03) | 109 |
| RDTSC zamanlama taraması | 104 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 100 |
| VM/korumalı bölge karakter dizileri | 97 |
| Süreç/pencere sayımı | 96 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 85 |


### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| andreottigiulio/VirtDetect | 14 |
| goodman1016/al-khaser | 14 |
| Undertaker-afk/CrackProtect | 14 |
| Saker-Alfaqih/SecureCore-DRM-Engine | 13 |
| shikherjha/Host-Integrity-Verification-Client | 12 |
| Doseuser/Advanced-EDR-AV-Evasion-Framework | 12 |
| Hunter-124/Scootware-Loader | 12 |
| Chimera-Co/chimera | 12 |


## Paralel derin iş (bu partinin turu)

**D11 paralel turu (bu partinin penceresinde)**: (a) kabuk koşumu provası — mini-x64 yorumlayıcı + sahte NT çekirdeği (shellrun.cpp, imm8 işaret-uzatma tuzağı GERÇEK BULGU'suyla düzeltildi, motor 42/42); (b) PDBX/PDBless motoru livestep'e taşındı (pdb komutu — GERÇEK sembol çözümü 13/13); (c) wmic/reg 20 sondalık tam ölçüm bataryası (gmeasure). CI workflow kaynağı kalıcı hale getirildi (scripts/vmd_windows_ci.yml → D11-a shellprov + D11-c gmeasure kanıt adımları CI'da bizzat koşuyor — Azure run 48591976404 TÜMÜ YEŞİL).


## Zincir durumu

Kümülatif bulgulu **10161**. Parti 14 koşuyor (hedef 28000).

Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde done.txt'ten kaldığı yerden yeniden başlatılır.
