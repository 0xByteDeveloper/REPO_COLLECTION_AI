# Batch-6 İstatistikleri — Toplu İndirme + Analiz (İLK VERİMLİ PARTİ)

Üretim: 2026-12-10 01:01 (oturum 9) | Evren: 187.533 benzersiz repo
Kuyruk: 2.000 = **P3_hwid 1.601 + P2_antidebug kalanı 399** (fix v2 ile ilerleyen ilk parti)

## İndirme
- **İndirilen: 1.731 tarball (3.523 MB — 13,5 dk)** — GERÇEKTEN yeni repolar
- Atlanan: 269 (>25 MB / boş / err) | Disk zirvesi %71 (kurallara uygun)

## Analiz (tek tek tarama)
- **Yeni taranan: 1.729** (16,5 dk, 4 paralel süreç)
- **Birikimli tarama: 7.059 repo** (batch-1: 1.727 + batch-2: 1.799 + batch-3: 1.804 + batch-6: 1.729)
- Teknik ailesi: 64

## HWID katmanı öğrenimi (P3_hwid 1.601 repo) → DEV beslemesi
En sık HWID aileleri: `hwid_composite` 581, `mac_address` 687, `disk_serial` 510,
`hwid_smbios_board` 141, `volume_serial` 99, `machine_guid` 91.

**`src/core/hwid.cpp` güncellendi (Windows gerçek ölçüm kolonuna 3 yeni bileşen):**
1. `HW.SMBIOS.SERIAL` — RSMB tablosundan Type 2 (Base Board) Manufacturer + Serial
   çözümü (`GetSystemFirmwareTable`, kendi struct yürüyüşü) — `hwid_smbios_board`
   ailesinin 141 repoda kullandığı yöntem;
2. `HW.OS.PRODUCTID` — `HKLM\...\CurrentVersion\ProductId`;
3. `HW.GPU.NAME` — Display sınıfı kayıt defterinden GPU adı (`DriverDesc`/nvlddmkm).
   Bileşik HWID (SHA-256) artık 8 bileşen over: MachineGuid | VolumeSerial | DiskSerial |
   MAC | BaseBoardSerial | ProductId | GPU | CPUID brand.

Zirvedeki aileler (birikimli): iat_patch 1.510, mutex_guid_name 1.417,
debugger_process_names 1.286, function_hooking 1.000, parent_process_check 935,
singleton_patterns 884, emulation_bypass 881, named_mutex 832, unhooking 767,
memory_write_patch 715, mac_address 687.

Sonraki adım: batch-7 (2.000 yeni; P3_hwid kalanı + P4_multiclient'e geçiş).
