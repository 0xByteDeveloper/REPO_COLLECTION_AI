# Parti 11 Raporu (repo 20001-22000) — Zincir Devam

> Durum: FINAL — işlenen toplam 22042/60.676, Parti-11 dilim bulgulu repo 965

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 22042 / 60.676 |
| Parti-11 dilim işlenen | 2000 |
| Parti-11 bulgulu repo | 965 |
| Aile kapsamı (bulgulu) | 17 |
| Korunan kaynak | 0.1 MB (%80 disk kuralı) |
| Son repo | sebastianspicker/aula-ti8168-sip-endpoint |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 654 |
| HWID/parmak izi değiştirme (spoof tarafı) | 265 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 259 |
| Sanal disk/BIOS model dizileri | 179 |
| VM/korumalı bölge karakter dizileri | 101 |
| CPUID hypervisor yaprağı (0x40000000-03) | 91 |
| Süreç/pencere sayımı | 81 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 80 |

### En zengin repolar (≥5 aile)

| Repo | Aile sayısı |
| --- | --- |
| KarpelesLab/nixvm | 5 |
| gimbal-dev/gimbal-local | 6 |
| G4sp4rCS/C2R2-v2 | 10 |
| umpolungfish/toxoglosser | 9 |
| wanttobeno/AntiVirtualMachine | 9 |
| Cristallin2006/ghidra-skill-for-dsh | 5 |
| cloudbase/qemu | 5 |
| FujiwaraChoki/BlxdMoon | 9 |
| marceldobehere/MaslOS | 5 |
| secrary/SSMA | 5 |
| Cisco-Talos/Barbervisor | 6 |
| Daaboulex/vfio-stealth-nix | 7 |
| Largo-m/SecuSploitX | 5 |
| spender-sandbox/cuckoo-modified | 6 |
| levex/kernel-qemu-pci | 5 |

### Önceki partiler (aynı zincirde)

P3: 607 · P4: 137 · P5: 874 · P6: 780 · P7: 941 · P8: 328 · P9: 970 bulgulu — kümülatif
6217 (P9 sonunda). İmza tablosu büyümesi P10'da: registry 80+, files 65+, disk 83+,
mac 22+, wmi 44+ (besleme otomatik her partide).

### D10 turu (bu oturumun 2. derin iş dalgası) — Mod 4 derinleştirme

**rampatch v2:** SMBIOS Type 1 GERÇEK alan yaması (_DMI_ EPS çözümleme + yapı yürüyüşü +
dize tablosu + eş-uzunluk boşluk-dolgulu yazım: üretici/ürün/seri; geri-okuma doğrulaması)
+ kovan UTF-16 dize yaması (RAM-geneli VMware/innotek/VirtualBox dizeleri konak
değerleriyle — volatile-hive kanalı, açılış-sonrası görev).

**guestfix v2:** vekilde ntdll export çözümü + Nt* SSN taraması (ssn komutu; NtSetValueKey/
NtCreateKey/NtCreateFile/NtQuerySystemInformation... 8 fonksiyon) + **kayıt-yama KABUĞU**
(NtOpenKey→NtSetValueKey REG_SZ→NtClose): konum-izleyici iki-geçişli inşa, RIP-göreli gömülü
UTF-16 veri, yığın paritesi korunur, SSN'ler canlı çözülür. **objdump disasm kanıtı**: kabuk
tam geçerli x64 (jl→epilogue; lea 0xC8/0x130/0x158 hedefleri; imm 0x14 doğru). 28/28 test.

**CI Azure (run 40-43) YEŞİL.** İmza tabloları otomatik büyüyor (parti beslemesi).

### Zincir (9-parti emri sürüyor — bu oturum: 10'dan itibaren zincir)

Parti 10 bitti → Parti 11 otomatik (hedef 22000) → 60.676'ya dek parti_loop.sh +
push_loop.sh (~10 dk'da bir PROGRESS.md + push) arka planda.

### D10 kuyruğu (sıradaki derin işler)

1. guestfix v2: gerçek Nt* syscall kabukları (ntdll export'larından SSN çözümü +
   NtSetValueKey/NtCreateKey kalıcı kayıt düzeltmeleri).
2. livestep Faz 3+ : PDBX/PDBless motorlarının engine yanına taşınması (gerçek
   sembol çözümü — export+çağrı-hedef üstüne).
3. rampatch v2: SMBIOS System Information tablosunda gerçek seri/UUID yazımı +
   regf hive CM_KEY_NODE değer düzeltmeleri (konuk-registry katman 2/3 karışımı).

