# Parti 10 Raporu (repo 18001-20000) — Zincir Devam

> Durum: FINAL — işlenen toplam 20042/60.676, Parti-10 dilim bulgulu repo 926

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 20042 / 60.676 |
| Parti-10 dilim işlenen | 2000 |
| Parti-10 bulgulu repo | 926 |
| Aile kapsamı (bulgulu) | 17 |
| Korunan kaynak | 1.4 MB (%80 disk kuralı) |
| Son repo | cristeigabriela/tf-rs |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 633 |
| HWID/parmak izi değiştirme (spoof tarafı) | 257 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 241 |
| Sanal disk/BIOS model dizileri | 173 |
| VM/korumalı bölge karakter dizileri | 96 |
| Süreç/pencere sayımı | 88 |
| CPUID hypervisor yaprağı (0x40000000-03) | 81 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 78 |

### En zengin repolar (≥5 aile)

| Repo | Aile sayısı |
| --- | --- |
| qwnd-real/pulzar-hypervisor-next | 7 |
| cutecatsandvirtualmachines/DmaProtect | 7 |
| hfiref0x/VMDE | 8 |
| airaccelerate/server_loader | 7 |
| bank2014/AntiTamper | 8 |
| RealUrsus/ScoopyNG | 13 |
| AlSch092/helpervisor | 5 |
| milescoviello/OS-DEV | 6 |
| EGKrb/Fathom | 6 |
| mukendi/ArgusVisor | 5 |
| hydra123311/nullhv | 6 |
| rohaaan/hypervisor-for-beginners | 5 |
| zast-ai/skill-security-reviewer | 5 |
| gerhart01/Hyper-V-Tools | 15 |
| nek0YanSu/CheckVM-Sandbox | 5 |

### Önceki partiler (aynı zincirde)

P3: 607 · P4: 137 · P5: 874 · P6: 780 · P7: 941 · P8: 328 · P9: 970 bulgulu — kümülatif
6217 (P9 sonunda). İmza tablosu büyümesi P10'da: registry 80+, files 65+, disk 83+,
mac 22+, wmi 44+ (besleme otomatik her partide).

### D9 turu (bu oturumun derin işi) — MOD 4 KURULDU + FAZ 3 SEMBOLLER

**MOD 4 VM_REALPC_controlmanager (D5-1..6)** — `DEV/src/mod4/` + `vmd_realpc` CLI:
- Katman 1 (.vmx): idempotent plan + .vmdbackup geri alma + denetim (Linux test kapsamı);
- Katman 2 (RAM): vmxgate zinciri (SeDebug→vmx bul→.vmem eşleme PCI deliğiyle→RPM/WPM
  + dosya modu→4-düzey yürüyüş→Virt R/W) + _DMI_/KSD(PML4[495])/ACPI çapaları,
  tarama-yama-doğrula;
- Katman 3 (vekil): EPROCESS imza→vmtoolsd DTB→.text mağara (PTE Exec/RW)→KTRAP_FRAME
  (CS=0x33/SS=0x2B/syscall 0F05@rip-2)→RIP 8-bayt ATOMİK yazım→marker 0x600DCAFE;
- x1 paneli (vmrun list+vmls+.vmx; ▶/⏸/⏵/⏻g/⏻h/⟳/⏲/⏲; 50sn sınırı);
- D5-2 konuk-içi ölçüm: vmrun -gu/-gp runProgramInGuest + VM-deseni taraması;
- D5-5 skor paneli: GECTI/KALDI + TUM METRIKLER GECTI; D5-6 sertleştirme (rollback/audit).

**LIVESTEP FAZ 3 (sembol katmanı):** funcs (pdbless E8/E9 çağrı-hedef taraması — gerçek
ControlManagerCMD.exe'de 579 fonksiyon; refs=güven skoru), sym (name+off), bt (koşu-sonrası
yığın dönüş adresleri sembollerle — pe/04_stacktest.exe kanıtı), apilog (çağıran sembolleri).

**CI KANITLARI (Azure Windows, run 35+36 YEŞİL):** "MOD 4 KANIT: katman-1 motoru canli
(idempotent + skor paneli)" + wall2 + 2.1 inject provası + PowerShell varyantı hepsi geçti.
Motor 20/20 test + selftest 7/7. MSVC dersleri: SE_DEBUG_NAME geniş-dize, e_lfanew kapsam
sızması (Linux TU boş derlendiği için CI'da ortaya çıktı), shell32, göreli selftest yolu.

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

