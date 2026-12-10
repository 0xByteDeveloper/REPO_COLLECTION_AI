# Parti 12 Raporu (repo 22001-24000) — Zincir Devam + D11 Derin İşi

> Durum: FINAL — işlenen toplam 24069/60.676, Parti-12 dilim bulgulu repo 1025
> (zincirin en zengin dilimi; 9-PARTİ emri sürüyor → Parti 13 kendiliğinden koşuyor)

## Segment istatistikleri

| Ölçüm | Değer |
| --- | --- |
| İşlenen toplam (havuz) | 24069 / 60.676 |
| Parti-12 dilim işlenen | 2000 |
| Parti-12 bulgulu repo | **1025** (dilim rekoru — P11: 965) |
| Kümülatif bulgulu repo | **9158** (net +1017) |
| Aile kapsamı (bulgulu) | 17 / 17 |
| Zengin repo (≥5 aile) | 54 |
| Son repo (dilim) | hakito/SlimVDI |

### Aile dağılımı (aile → bulgulu repo sayısı)

| Aile | Bulgulu repo |
| --- | --- |
| VM yazılımı marka dizileri (vmware/virtualbox/qemu/xen) | 718 |
| HWID/parmak izi değiştirme (spoof tarafı) | 277 |
| Zamanlama sezgileri (GetTickCount/QPC/Sleep) | 252 |
| Sanal disk/BIOS model dizileri | 192 |
| VM/korumalı bölge karakter dizileri | 105 |
| Süreç/pencere sayımı | 78 |
| Hypervisor/konuk-ana iletişim (vmcall/vmport/hypercall) | 58 |
| Tanımlayıcı tablolar (SIDT/SGDT/SLDT/SMSW/STR) | 55 |
| CPUID hypervisor yaprağı (0x40000000-03) | 55 |
| RDTSC zamanlama taraması | 48 |

### En zengin repolar (≥5 aile — ilk sıralar)

| Repo | Aile |
| --- | --- |
| wellingtonlee/malware-analysis-skills | 14 |
| lucife03/winC2 | 11 |
| officialdedsec/-ExeShield-Advanced-Windows-EXE-Protector-Licensing | 11 |
| wyq138/MaodieFire-Antivirus | 10 |
| GiantVM/KVM-Annotation | 10 |
| uditchhipa/phantom-evasion | 9 |
| Vihaan2012-cmyk/vmpx-expanded | 9 |
| join010255/VMProtect-Analysis-Files | 9 |

## D11 derin işi (bu partinin paralel turu — "sıradaki görev" emri)

Üçlü de TAMAMLANDI ve CI'da kanıtlandı:

1. **D11-a — kabuğun canlı-VM doğrulaması (vmtoolsd vekilinde koşum):**
   `DEV/src/mod4/shellrun.cpp` — katı mini-x64 yorumlayıcı + sahte NT çekirdeği. Kabuğu
   komut-seviyesinde koşturur (beyaz-liste dışı bayt = prova hatası; RIP=mağara,
   [RSP]=özgün dönüş adresi). Kanıt: NtOpenKey→NtSetValueKey→NtClose sırası + UTF-16
   argümanlar + yığın paritesi + callee-saved + js hata dalı. **GERÇEK BULGU:** eski
   kabuğun `48 83 EC B8` (sub rsp,0xB8) imm8 İŞARET-uzatma tuzağı — 0xB8=-72 → rsp 72
   bayt ARTAR, yerel alan çağıran yığınına taşardı. Düzeltme: `48 81 EC B8 00 00 00`
   (imm32). İkinci ders: REX.R **bit2**'dir (bit1 X'tir) — yorumlayıcı düzeltildi.
   Motor 42/42 test; CI adımı 12 koştu.
2. **D11-b — PDBX/PDBless motor taşınması (gerçek sembol çözümü):**
   `livestep/engine/format/pdb.{h,cpp}` — MVP_GOD PDBX çekirdeğinin odaklı taşıması
   (MSF 7.00 + S_GPROC32 + S_PUB32 → seg/off→VA). `pdb <file.pdb>` komutuyla
   sym/bt/apilog GERÇEK adlarla çözülür; kanıt korpusu test32.exe+test32.pdb:
   `sym 0x401000 = Topla`, `sym 0x401012 = Deneme+0x2` — **13/13 denetim**
   (scripts/livestep_pdb_prov.sh); pdbless katman PDB yokken aynen sürer.
3. **D11-c — metrics panelinin wmic/reg tam ölçüm satırları:**
   `DEV/src/mod4/gmeasure.cpp` — 20 sondalık tam batarya (BIOS 5 + CS/CSProduct 5 +
   Baseboard/Memory/Disk 3 + MAC/NetAdapter 2 + kalıntı 3 + UUID). Taşınabilir
   ayrıştırıcı + katman-etiketli MetricRow'lar; `metrics` komutu artık tam bataryayı
   koşturuyor; `gmeasure` CLI 20 satırlık panel üretiyor (14 VM-desenli KALDI).

**CI AZURE run 48591976404 — TÜM ADIMLAR YEŞİL**, yeni kanıt adımları bizzat koştu:
- adım 12: "KABUK KOSUM PROVASI KANIT: NtOpenKey→NtSetValueKey→NtClose sirasi + UTF-16
  argümanlar + ozgun donus + yigin paritesi" → **D11-a KANIT: katman-3 kabugu
  komut-seviyesinde kosuldu (vekil senaryosu)**
- adım 13: "GMEASURE KANIT: 20 satir uretildi — 14 VM-desenli KALDI" → **D11-c KANIT:
  wmic/reg tam batarya satırları üretildi (skor paneli dolu)**

Operasyonel ders: workflow'un gerçek kaynağı `scripts/vmd_windows_ci.yml` — repo
kopyasına doğrudan düzenleme sync_push'ta eziliyordu (CI adımları ilk koşuda yoktu);
kaynağa taşındı, artık kalıcı. (Genel rapor üreticisi: `scripts/build_parti_report.py`
— kalan partilerin raporlarını otomatikler.)

## Zincir durumu

P3: 607 · P4: 137 · P5: 874 · P6: 780 · P7: 941 · P8: 328 · P9: 970 · P10: 926 ·
P11: 965 · **P12: 1025 bulgulu** — kümülatif **9158**. Parti 13 koşuyor (hedef 26000).
Sürücüler: parti_loop (zincir) + push_loop (~10 dk push) — sandbox geri dönüşümlerinde
done.txt'ten kaldığı yerden yeniden başlatılır (bu oturumda yeniden başlatıldı +
repo blobless re-klon — kayıt altında).
