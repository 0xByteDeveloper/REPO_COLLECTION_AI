#!/usr/bin/env python3
# add_d15_row.py — ProjectGuided.md defterine D15 satırı ekler
p = '/home/z/my-project/download/ProjectGuided.md'
s = open(p, encoding='utf-8').read()
anchor = "Windows-only bölümde); MSVC CI derleme kanıtı. | 2026-12-13 |"
row = ("\n| D15 | (paralel derin iş — besleme FP-hijyeni) | **TAMAMLANDI**: feed_dev.py "
       "FP-hijyen bloğu — havuzdaki her gerçek PC'de bulunan JENERİK anahtarlar "
       "(HARDWARE\\DESCRIPTION\\System, CentralProcessor\\0, DEVICEMAP\\Scsi, "
       "CurrentControlSet\\Services...) ve komut-artıkları (PowerShell kalıntıları: "
       "' -Name ', 'Get-Item'...) beslemeye ARTIK GİRMEZ (reg_fp_noise filtresi). "
       "Skor tavanları zaten korur (family cap 0.08 + 3-aile kuralı) ama rapor "
       "gürültüsü düşer + imza yoğunluğu artar. Havuz tazelendi: registry 88→83 "
       "(5 jenerik atıldı), disk 120→125, wmi 52→55 — bulgulu repo 10.649; motor "
       "443 metrik KORUNDU (340 temiz imza + 103 taban); test 0 hata. | 2026-12-13 |")
assert anchor in s, 'anchor yok'
s = s.replace(anchor, anchor + row, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ledger D15 satırı eklendi')
