#!/usr/bin/env python3
"""THANOS+ v2 test PE üretici — v1 buglarının düzeltildiğini kanıtlar.
Üretir:
  1. pe_vmp.exe      → .vmp0/.vmp1 bölümleri (v1'de HİÇ tespit edilemiyordu!)
  2. pe_upx.exe      → UPX0/UPX1 bölümleri + UPX EP stub baytları
  3. pe_clean.exe    → normal .text/.data (FP kontrolü)
  4. pe_aspack_nibble.exe → Aspack v2.12 yarım-bayt jokerli imza ('?? ?8 0? ?0...')
  5. pe_vmp3.exe     → VMP 3.x tuhaf kısa bölümler + büyük payload (neoz sezgiseli)
  6. pe_themida_case.exe → 'themida' KÜÇÜK HARF bölüm adı (v1 case bug'ı)
"""
import struct, os

OUT = "/tmp/thanos_plus_tests"
os.makedirs(OUT, exist_ok=True)

def make_pe(sections, ep_rva, ep_bytes=b"", imports_dll=None, machine=0x14C):
    """sections: [(name, vsize, rawsize, chars)]"""
    pe_off = 0x80
    num_sec = len(sections)
    opt_size = 224
    sec_tab = pe_off + 24 + opt_size
    hdr_end = sec_tab + num_sec * 40
    file_align = 0x200

    # bölüm yerleşimi
    raw_off = hdr_end
    sec_entries = []
    for (name, vsize, rawsize, chars) in sections:
        raw_off = (raw_off + file_align - 1) & ~(file_align - 1)
        sec_entries.append((name, vsize, rawsize, chars, raw_off))
        raw_off += max(rawsize, 0x10)

    total_size = raw_off + 0x200
    buf = bytearray(total_size)

    # DOS header
    buf[0:2] = b"MZ"
    struct.pack_into("<I", buf, 0x3C, pe_off)
    # DOS stub
    stub = b"This program cannot be run in DOS mode.\r\r\n$"
    buf[0x40:0x40+len(stub)] = stub

    # PE header
    struct.pack_into("<I", buf, pe_off, 0x4550)  # PE\0\0
    struct.pack_into("<H", buf, pe_off+4, machine)
    struct.pack_into("<H", buf, pe_off+6, num_sec)
    struct.pack_into("<I", buf, pe_off+8, 0x67000000)  # timestamp (future → N.TIMESTAMP testi değil, normal)
    struct.pack_into("<H", buf, pe_off+20, opt_size)
    struct.pack_into("<H", buf, pe_off+22, 0x0102)  # EXECUTABLE_IMAGE | 32BIT_MACHINE

    opt = pe_off + 24
    struct.pack_into("<H", buf, opt, 0x10B)       # PE32
    struct.pack_into("<B", buf, opt+2, 2)         # linker 2.25 → Borland fallback testi... değil, 9.0 MSVC
    struct.pack_into("<B", buf, opt+3, 0)
    struct.pack_into("<I", buf, opt+4, 0x200)
    struct.pack_into("<I", buf, opt+16, ep_rva)   # AddressOfEntryPoint
    struct.pack_into("<I", buf, opt+20, 0x1000)   # BaseOfCode
    struct.pack_into("<I", buf, opt+28, 0x400000) # ImageBase
    struct.pack_into("<I", buf, opt+32, 0x1000)   # SectionAlignment
    struct.pack_into("<I", buf, opt+36, 0x200)    # FileAlignment
    size_img = 0x1000
    for (_, vsize, _, _, _) in sec_entries:
        size_img += (vsize + 0xFFF) & ~0xFFF
    struct.pack_into("<I", buf, opt+56, size_img) # SizeOfImage
    struct.pack_into("<I", buf, opt+60, hdr_end)  # SizeOfHeaders
    struct.pack_into("<H", buf, opt+68, 3)        # subsystem CUI
    struct.pack_into("<H", buf, opt+70, 0x8160)   # dllchars: ASLR|NX|... (temiz dosya)
    struct.pack_into("<I", buf, opt+92, 16)       # NumberOfRvaAndSizes

    # bölümler
    st = sec_tab
    vaddr = 0x1000
    for (name, vsize, rawsize, chars, roff) in sec_entries:
        nb = name.encode()[:8]
        buf[st:st+8] = nb.ljust(8, b"\x00")
        struct.pack_into("<I", buf, st+8, vsize)
        struct.pack_into("<I", buf, st+12, vaddr)
        struct.pack_into("<I", buf, st+16, rawsize)
        struct.pack_into("<I", buf, st+20, roff)
        struct.pack_into("<I", buf, st+36, chars)
        vaddr += (vsize + 0xFFF) & ~0xFFF
        st += 40

    # EP baytları
    if ep_bytes and sections:
        # ilk bölüm raw offset'ine yaz (EP RVA = ilk bölüm vaddr varsayımı)
        _, _, rawsize, _, roff = sec_entries[0]
        buf[roff:roff+len(ep_bytes)] = ep_bytes[:rawsize]

    # import tablosu (basit) — .idata yerine ikinci bölüme koy
    if imports_dll:
        # basit: 1 DLL, 3 fonksiyon
        pass

    return bytes(buf)

CODE = 0x60000020   # CODE|EXECUTE|READ
DATA = 0xC0000040   # INITIALIZED_DATA|READ|WRITE

# 1) VMProtect — .vmp0/.vmp1 (v1'de tespit EDİLEMİYORDU)
pe = make_pe([(".vmp0", 0x2000, 0x200, CODE), (".vmp1", 0x8000, 0x1000, CODE), (".rdata", 0x400, 0x200, DATA)],
             ep_rva=0x1000, ep_bytes=b"\x68\x00\x00\x40\x00\xe8\x00\x00\x00\x00\xc3")
open(f"{OUT}/pe_vmp.exe", "wb").write(pe)

# 2) UPX — UPX0/UPX1 + klasik UPX stub EP
upx_ep = bytes.fromhex("60BE") + b"\x00\x00\x40\x00" + bytes.fromhex("8DBE") + b"\x00\x00\x00\x00" + bytes.fromhex("57")
pe = make_pe([("UPX0", 0x2000, 0x00, CODE), ("UPX1", 0x4000, 0x1200, CODE), (".rsrc", 0x400, 0x200, DATA)],
             ep_rva=0x2000, ep_bytes=upx_ep)
open(f"{OUT}/pe_upx.exe", "wb").write(pe)

# 3) temiz — .text/.data/.rsrc
import random
random.seed(42)
code = bytearray(b"\x55\x8B\xEC" + b"\x6A\x00\xE8") + bytes(random.randrange(256) for _ in range(0x5f00))
code = bytes(code[:0x6000])
pe = make_pe([(".text", 0x6000, 0x6000, CODE), (".data", 0x2000, 0x800, DATA), (".rsrc", 0x400, 0x200, DATA), (".reloc", 0x200, 0x200, 0x42000040)],
             ep_rva=0x1000, ep_bytes=code[:0x100])
open(f"{OUT}/pe_clean.exe", "wb").write(pe)

# 4) Aspack v2.12 yarım-bayt jokerli imza testi
# imza: ?? ?8 0? ?0 00 ... (master DB'deki gerçek Aspack v2.12 satırı)
aspack_ep = bytes.fromhex("60") + bytes([0x03]) + bytes([0x30, 0x00, 0x00, 0x00, 0xE8]) + b"\x00" * 40
pe = make_pe([(".aspack", 0x3000, 0x600, CODE), (".adata", 0x800, 0x200, DATA)],
             ep_rva=0x1000, ep_bytes=aspack_ep)
open(f"{OUT}/pe_aspack_nibble.exe", "wb").write(pe)

# 5) VMP 3.x — tuhaf kısa bölümler + büyük payload (neoz sezgiseli)
pe = make_pe([(".xkq", 0x20000, 0x20000, CODE), (".bza", 0x800, 0x400, CODE), (".pl", 0x200, 0x200, DATA)],
             ep_rva=0x1000, ep_bytes=b"\x60\xe8\x00\x00\x00\x00")
open(f"{OUT}/pe_vmp3.exe", "wb").write(pe)

# 6) themida KÜÇÜK HARF (v1 case bug testi)
pe = make_pe([("themida", 0x4000, 0x1000, CODE), (".data", 0x1000, 0x400, DATA)],
             ep_rva=0x1000, ep_bytes=b"\x60\xe8")
open(f"{OUT}/pe_themida_case.exe", "wb").write(pe)

# 7) MPRESS küçük harf bölümleri + native magic
pe = make_pe([(".mpress1", 0x3000, 0x800, CODE), (".mpress2", 0x1000, 0x400, DATA)],
             ep_rva=0x1000, ep_bytes=b"\x60\x57")
# MPRESS native magic: 57 69 6e ?? ?? 20 2e = 'Win .. .' — DOS stub alanına yaz
magic = b"Win\x00\x00 ."
pe = bytearray(pe)
pe[0x50:0x50+len(magic)] = magic
open(f"{OUT}/pe_mpress_case.exe", "wb").write(bytes(pe))

print("test PEları üretildi:")
for f in sorted(os.listdir(OUT)):
    print(f"  {OUT}/{f}  ({os.path.getsize(OUT + '/' + f)} bayt)")
