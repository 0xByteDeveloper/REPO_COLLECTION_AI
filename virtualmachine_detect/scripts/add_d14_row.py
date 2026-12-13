#!/usr/bin/env python3
# add_d14_row.py — ProjectGuided.md defterine D14 satırı ekler
p = '/home/z/my-project/download/ProjectGuided.md'
s = open(p, encoding='utf-8').read()
anchor = "Windows boyutu: 103+88+87=278 (reg+file kanalları) — her iki platform ≥250. | 2026-12-13 |"
row = ("\n| D14 | (paralel derin iş — D12 pilinin gerçek dağıtımı) | **TAMAMLANDI — BIOS PİLİ "
       "GERÇEK DAĞITIMI**: `guestfix_deploy_bios_battery` (guestfix.cpp, Windows) + "
       "`vmd_realpc biosbattery [proc]` komutu — akış: vekil bul (EPROCESS→DTB) → SSN'ler "
       "KONUĞUN KENDİ ntdll'sinden CANLI çözülür (NtOpenKey/NtSetValueKey/NtClose — sabit "
       "gömme yok) → .text mağara (PTE Exec) → 952 baytlık çoklu-değer BIOS pili "
       "(guestfix_build_regshell_multi) mağaraya yazılır → KTRAP uyanan thread → syscall "
       "sablaması doğrulaması (rip-2'de 0F 05) → RIP'e mağara VA'sı (8-bayt ATOMİK yazım). "
       "Uyanan vmtoolsd thread'i: NtOpenKey → 5×NtSetValueKey(REG_SZ) → NtClose → özgün "
       "dönüş. Kanıt zinciri (gerçek VM'de): `biosbattery` → `metrics` (gmeasure) → BIOS "
       "değerleri GECTI — Mod-4 uçtan-uca kapanış. Linux derlemesi temiz (komut "
       "Windows-only bölümde); MSVC CI derleme kanıtı. | 2026-12-13 |")
assert anchor in s, 'anchor yok'
s = s.replace(anchor, anchor + row, 1)
open(p, 'w', encoding='utf-8').write(s)
print('ledger D14 satırı eklendi')
