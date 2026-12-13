#!/usr/bin/env python3
# add_d12_row.py — ProjectGuided.md defterine D12 satırı ekler
p = '/home/z/my-project/download/ProjectGuided.md'
s = open(p, encoding='utf-8').read()
anchor = 'D11-b regresyon 13/13 + D11-c gmeasure 20 sonda + motor 42/42 + vmd_realpc selftest 7/7 — hepsi bu oturumda yeniden doğrulandı (sandbox geri dönüşü sonrası). | 2026-12-13 |'
row2 = ("\n| D12 | (paralel derin iş — D11-a derinleşmesi: çoklu-değer BIOS pili) | "
        "**TAMAMLANDI — ÜÇ KATMANLI KANIT**: (1) DEV `guestfix_build_regshell_multi` — "
        "tek NtOpenKey + 5×NtSetValueKey + NtClose = 7 syscall, tek uyanışta TÜM BIOS "
        "değerleri; `shellprov` çoklu prova basar (5 değerin adı+verisi çözülür + parite "
        "+ korunum + özgün dönüş + hata yolu: açılış hatası → pil hiç başlamaz). "
        "**GERÇEK BULGU (D12): 5 değerli kabukta js disp8 menzili aşıldı (+289 > int8 127) "
        "→ hata yolu mağara dışına fırlıyordu → x86-64 uzun formu `js rel32` (0F 88) — "
        "derleyicilerin gerçek çözümü; mini-yorumlayıcı yeni formu öğrendi**; "
        "(2) motor testleri: Mod4-coklu 5/5 ek (0 hata); (3) livestep `vmtoolsd multi` — "
        "952 baytlık pil kabuğu Unicorn TAM-ISA koşumunda, kovan ölçümü: 5 değer "
        "KALDI → Dell GECTI → **TUM BIYOS DEGERLERI GECTI**; `vmtoolsd_prov.sh` 31/31 "
        "(tek+çoklu+hata yolu+regresyon). | 2026-12-13 |")
assert anchor in s, 'anchor bulunamadı'
s = s.replace(anchor, anchor + row2, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ledger D12 satırı eklendi')
