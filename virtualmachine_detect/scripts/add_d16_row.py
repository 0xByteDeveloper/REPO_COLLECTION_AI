#!/usr/bin/env python3
# add_d16_row.py — ProjectGuided.md defterine D16 satırı ekler
p = '/home/z/my-project/download/ProjectGuided.md'
s = open(p, encoding='utf-8').read()
anchor = "korunarak; test 0 hata. | 2026-12-13 |"
row = ("\n| D16 | (paralel derin iş — DUVAR v2 Anti-Debug Core genişletmesi) | "
       "**TAMAMLANDI**: wall2.cpp debugger_present'ine 2 klasik eklendi — "
       "(5) DONANIM KESME NOKTALARI: GetThreadContext(CONTEXT_DEBUG_REGISTERS) → "
       "Dr0..Dr3/Dr7 — x64dbg HWBP'ı ve Frida-tracing debug kayıtları (temiz süreçte "
       "hepsi sıfır); (6) ÇEKİRDEK HATA-AYIKLAYICI: NtQuerySystemInformation("
       "SystemKernelDebuggerInformation=0x23) → KdDebuggerNotPresent=0 / "
       "KdDebuggerEnabled=1 = /debug önyükleme (inceleme laboratuvarı işareti; "
       "VMP+pafish ortak kanalı). Desen mevcut NtQIP bloğuyla aynı (typedef + static "
       "lambda çözümü) — MSVC CI derleme kanıtı. | 2026-12-13 |")
assert anchor in s, 'anchor yok'
s = s.replace(anchor, anchor + row, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ledger D16 satırı eklendi')
