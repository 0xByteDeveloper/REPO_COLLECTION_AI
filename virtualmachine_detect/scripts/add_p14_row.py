#!/usr/bin/env python3
# add_p14_row.py — ProjectGuided.md: Parti 14 satırını güncelle
p = '/home/z/my-project/download/ProjectGuided.md'
s = open(p, encoding='utf-8').read()
old = "| 14 | 26001-28000 | **KOŞUYOR** (otomatik zincir — oturum kapanmaz) | — | 2026-12-13 |"
new = ("| 14 | 26001-28000 | **BİTTİ** (zincir otomatik: besleme (D15 filtresiyle ilk koşum) "
       "+ derleme + 48/48 test + push; Parti 15 başladı — hedef 30000; rapor: parti14_report.md) "
       "| 2000 işlenen; **912 bulgulu**; kümülatif bulgulu **11073**; 17/17 aile; 55 zengin repo "
       "(≥5 aile); bu oturumun paralel derin işleri: **D11-a DERİN** (vmtoolsd vekilinde TAM-ISA "
       "koşum 21/21 + kalıcı vmd-livestep.yml CI hattı) + **D12** (çoklu-değer BIOS pili 7 syscall; "
       "GERÇEK BULGU: js disp8 menzil aşımı → js rel32; TUM BIYOS DEGERLERI GECTI 31/31) + **D13** "
       "(imza-metrik yükseltmesi: motor 103→443 metrik — al-khaser x5 hedefi AŞILDI; Windows 278) + "
       "**D14** (BIOS pili gerçek dağıtımı: biosbattery komutu, canlı SSN çözümü) + **D15** (besleme "
       "FP-hijyeni: jenerik anahtarlar atılır) | 2026-12-13 |")
assert old in s, 'parti14 anchor yok'
s = s.replace(old, new, 1)
# Parti 15 satırı ekle (D11-DERİN satırından önce tabloya)
anchor15 = "| D9 | (paralel derin iş — D5 emri: Mod 4 + livestep Faz 3)"
row15 = ("| 15 | 28001-30000 | **KOŞUYOR** (otomatik zincir — oturum kapanmaz) | — | 2026-12-13 |\n" + anchor15)
s = s.replace(anchor15, row15, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ledger parti14/15 guncellendi')
