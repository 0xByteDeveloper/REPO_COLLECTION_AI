#!/usr/bin/env python3
"""THANOS_PLUS_HARDCORE test varlık üretici — HARDCORE motorlarının
doğrulandığını kanıtlayan örnekler:
  1. pe_imphash_upx.exe   → import konum-hash d4fdcab1 (UPX 0.59-0.93) — NFD doğrulaması
  2. pe_upxstruct.exe     → DosX UPX-yaşı yapı kuralı (3 bölüm + IAT deseni)
  3. pe_size_mismatch.exe → pe-anomaly GERÇEK formülü (5× + >1MB)
  4. pe_encrypted.exe     → XOR-şifreli gömülü PE (kriptoanaliz testi)
  5. go_pclntab.elf       → Go pclntab magic (FLOSS detectGoCompiler)
  6. rust_marker.elf      → rustc/1.75.0 dizesi (FLOSS detectRustCompiler)
  7. crypto_aes.bin       → AES S-box başlangıcı (kripto sabit katmanı)
  8. pe_dosx_themida.exe  → DosX bölüm sözlüğü '.themida' (227 girişli)
"""
import struct, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

OUT = "/tmp/thanos_plus_tests"
os.makedirs(OUT, exist_ok=True)

def make_pe(sections, ep_rva, ep_bytes=b"", imports_dll=None, machine=0x14C,
            linker=(9, 0), overlay=None):
    """sections: [(name, vsize, rawsize, chars)]"""
    pe_off = 0x80
    num_sec = len(sections)
    opt_size = 224
    sec_tab = pe_off + 24 + opt_size
    hdr_end = sec_tab + num_sec * 40
    file_align = 0x200

    raw_off = hdr_end
    sec_entries = []
    for (name, vsize, rawsize, chars, *extra) in sections:
        raw_off = (raw_off + file_align - 1) & ~(file_align - 1)
        sec_entries.append((name, vsize, rawsize, chars, raw_off,
                            extra[0] if extra else None))   # extra = gömülü veri
        raw_off += max(rawsize, 0x10)

    total_size = raw_off + 0x200 + (len(overlay) if overlay else 0)
    buf = bytearray(total_size)

    buf[0:2] = b"MZ"
    struct.pack_into("<I", buf, 0x3C, pe_off)
    stub = b"This program cannot be run in DOS mode.\r\r\n$"
    buf[0x40:0x40 + len(stub)] = stub

    struct.pack_into("<I", buf, pe_off, 0x4550)
    struct.pack_into("<H", buf, pe_off + 4, machine)
    struct.pack_into("<H", buf, pe_off + 6, num_sec)
    struct.pack_into("<I", buf, pe_off + 8, 0x67000000)
    struct.pack_into("<H", buf, pe_off + 20, opt_size)
    struct.pack_into("<H", buf, pe_off + 22, 0x0102)

    opt = pe_off + 24
    struct.pack_into("<H", buf, opt, 0x10B)
    struct.pack_into("<B", buf, opt + 2, linker[0])
    struct.pack_into("<B", buf, opt + 3, linker[1])
    struct.pack_into("<I", buf, opt + 4, 0x200)
    struct.pack_into("<I", buf, opt + 16, ep_rva)
    struct.pack_into("<I", buf, opt + 20, 0x1000)
    struct.pack_into("<I", buf, opt + 28, 0x400000)
    struct.pack_into("<I", buf, opt + 32, 0x1000)
    struct.pack_into("<I", buf, opt + 36, 0x200)
    struct.pack_into("<I", buf, opt + 56, len(sections) * 0x1000 + 0x2000)  # SizeOfImage
    struct.pack_into("<I", buf, opt + 92, 16)                               # NumberOfRvaAndSizes
    struct.pack_into("<I", buf, opt + 60, hdr_end)                          # SizeOfHeaders

    # imports: [(dll, [fonksiyonlar])] — .idata benzeri son bölüme temiz yerleşim
    if imports_dll:
        n = len(imports_dll)
        # içerik planı: [descriptors 20*(n+1)] [INT'ler] [hint/name'ler] [dll adları] [IAT]
        cur = 0
        desc_off = cur; cur += 20 * (n + 1)
        int_offs = []
        for dll, funcs in imports_dll:
            int_offs.append(cur); cur += 4 * (len(funcs) + 1)
        name_offs = []
        for dll, funcs in imports_dll:
            for fn in funcs:
                name_offs.append(cur); cur += 2 + len(fn) + 1
                if cur & 1: cur += 1
        dll_offs = []
        for dll, funcs in imports_dll:
            dll_offs.append(cur); cur += len(dll) + 1
        content_sz = (cur + 0x0F) & ~0x0F
        # ham bölme: son bölümün raw alanına yazılmalı — bölüm listesine .idata eklemedik;
        # onun yerine son bölümün rawsize'ını genişletip oraya koyarız
        last = sec_entries[-1]
        idata_file_off = last[4]                       # son bölüm raw başlangıcı
        sec_vaddr = (len(sec_entries)) * 0x1000        # son bölümün RVA'sı
        def rva(off): return sec_vaddr + off
        c = bytearray(content_sz)
        for i, (dll, funcs) in enumerate(imports_dll):
            d = desc_off + i * 20
            struct.pack_into("<I", c, d + 0, rva(int_offs[i]))
            struct.pack_into("<I", c, d + 12, rva(dll_offs[i]))
            struct.pack_into("<I", c, d + 16, rva(int_offs[i]))   # IAT = INT kopyası
            for k, fn in enumerate(funcs):
                struct.pack_into("<I", c, int_offs[i] + k * 4, rva(name_offs[i * 100 + k] if False else 0))
        # adlar (gerçek ofsetlerle — i*dll başına fonksiyon bloklarına bölünmüş liste)
        idx = 0
        for i, (dll, funcs) in enumerate(imports_dll):
            for k, fn in enumerate(funcs):
                no = name_offs[idx]; idx += 1
                c[no] = 0; c[no + 1] = 0
                c[no + 2:no + 2 + len(fn)] = fn.encode()
                # INT'yi şimdi doldur (gerçek RVA ile)
                struct.pack_into("<I", c, int_offs[i] + k * 4, rva(no))
            do = dll_offs[i]
            c[do:do + len(dll) + 1] = dll.encode() + b"\0"
        # import dizini
        struct.pack_into("<I", buf, opt + 96 + 8, rva(desc_off))
        struct.pack_into("<I", buf, opt + 96 + 12, 20 * (n + 1))
        # son bölüm ham alanına yaz (taşarsa genişlet)
        need = idata_file_off + content_sz
        if len(buf) < need:
            buf.extend(b"\0" * (need - len(buf)))
        buf[idata_file_off:idata_file_off + content_sz] = c
        # son bölüm rawsize'ını güncelle
        sh_last = sec_tab + (len(sec_entries) - 1) * 40
        struct.pack_into("<I", buf, sh_last + 16, max(content_sz, 0x10))
        # EP baytlarını tekrar yerleştir (genişletme sırasında korunmuş — buf başı değişmedi)

    for i, (name, vsize, rawsize, chars, roff, extra) in enumerate(sec_entries):
        sh = sec_tab + i * 40
        nb = name.encode()[:8]
        buf[sh:sh + len(nb)] = nb
        struct.pack_into("<I", buf, sh + 8, vsize)
        struct.pack_into("<I", buf, sh + 12, (i + 1) * 0x1000)
        struct.pack_into("<I", buf, sh + 16, rawsize)
        struct.pack_into("<I", buf, sh + 20, roff)
        struct.pack_into("<I", buf, sh + 36, chars)
        if extra:
            buf[roff:roff + len(extra)] = extra

    # EP baytları
    for (name, vsize, rawsize, chars, roff, extra) in sec_entries:
        if (0x1000 * (sec_entries.index((name, vsize, rawsize, chars, roff, extra)) + 1)) <= ep_rva < (0x1000 * (sec_entries.index((name, vsize, rawsize, chars, roff, extra)) + 2)):
            fo = roff + (ep_rva - (sec_entries.index((name, vsize, rawsize, chars, roff, extra)) + 1) * 0x1000)
            buf[fo:fo + len(ep_bytes)] = ep_bytes
    if overlay:
        buf[total_size - len(overlay):] = overlay
    return bytes(buf)

R = 0x40000040; W = 0x80000040; X = 0x20000060; RWX = 0xE0000060; RW = 0xC0000040

# 1) import konum-hash: kernel32!LoadLibraryA,GetProcAddress → d4fdcab1 (UPX 0.59-0.93)
pe = make_pe([(".text", 0x1000, 0x200, X),
              (".rdata", 0x1000, 0x400, R)],
             0x1000, b"\x55\x8B\xEC\x6A\xFF",
             imports_dll=[("KERNEL32.dll", ["LoadLibraryA", "GetProcAddress"])])
open(f"{OUT}/pe_imphash_upx.exe", "wb").write(pe)

# 2) UPX-yaşı yapı: 3 bölüm (raw=0 RWX / RWX / R) + kernel32 IAT deseni
pe = make_pe([("UPX0", 0x1000, 0x0, RWX),
              ("UPX1", 0x2000, 0x600, RWX),
              (".rsrc", 0x400, 0x200, R)],
             0x2000, b"\x60\xBE\x10\x30\x40\x00\x8D\xBE",
             imports_dll=[("KERNEL32.dll", ["GetProcAddress", "VirtualProtect", "ExitProcess"])])
open(f"{OUT}/pe_upxstruct.exe", "wb").write(pe)

# 3) pe-anomaly 5× formülü: raw=0x200, vsize=0x120000 (>5× ve >1MB)
pe = make_pe([(".text", 0x1000, 0x200, X),
              (".bigsec", 0x120000, 0x200, R)],
             0x1000, b"\x55\x8B\xEC")
open(f"{OUT}/pe_size_mismatch.exe", "wb").write(pe)

# 4) XOR-şifreli gömülü PE: temiz bir PE'yi 5 baytlık anahtarla şifrele + kapsayıcı PE'nin overlay'ine göm
inner = make_pe([(".text", 0x1000, 0x200, X)], 0x1000, b"\x55\x8B\xEC\xC3")
key = bytes([0x37, 0xA5, 0x12, 0x99, 0x4C])
enc = bytes(b ^ key[i % len(key)] for i, b in enumerate(inner))
pe = make_pe([(".text", 0x1000, 0x200, X), (".data", 0x1000, 0x200, RW)],
             0x1000, b"\x55\x8B\xEC", overlay=enc)
open(f"{OUT}/pe_encrypted.exe", "wb").write(pe)

# 5) Go pclntab ELF: .rdata benzeri bölümde f0ffffff0000 + quantum=2 ptr=8
def make_elf(sections, entry=0x1000):
    ehsize, phentsize, phnum = 64, 56, 1
    shoff = 0x1000
    data = bytearray(0x2000)
    data[0:4] = b"\x7fELF"
    data[4] = 2; data[5] = 1   # 64-bit LE
    data[6] = 1; data[7] = 0   # EXEC
    struct.pack_into("<H", data, 16, ehsize)
    struct.pack_into("<H", data, 54, phentsize)
    struct.pack_into("<H", data, 56, phnum)
    struct.pack_into("<Q", data, 40, shoff)     # e_shoff
    struct.pack_into("<Q", data, 24, entry)
    # bölümler
    sh = shoff
    struct.pack_into("<H", data, 58, 64)        # e_shentsize
    struct.pack_into("<H", data, 60, len(sections) + 1)
    for i, (name, content, flags) in enumerate(sections):
        o = 0x1200 + i * 0x400
        data.extend(b"\0" * (o - len(data)))
        data.extend(content)
        struct.pack_into("<I", data, sh + (i + 1) * 64 + 4, 1)          # SHT_PROGBITS
        struct.pack_into("<Q", data, sh + (i + 1) * 64 + 8, flags)      # sh_flags (AX=6)
        struct.pack_into("<Q", data, sh + (i + 1) * 64 + 24, o)         # sh_offset
        struct.pack_into("<Q", data, sh + (i + 1) * 64 + 32, len(content))
    return bytes(data)

pclntab = bytes([0xF0, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x02, 0x08]) + b"\x00" * 0x100
elf = make_elf([(".text", b"\x55\x48\x89\xE5" + b"\x90" * 0x100, 6),
                (".rdata", pclntab + b"runtime.main\0runtime.morestack\0" * 4, 2)])
open(f"{OUT}/go_pclntab.elf", "wb").write(elf)

# 6) Rust: rustc/ sürüm dizesi
elf = make_elf([(".text", b"\x55\x48\x89\xE5" + b"\x90" * 0x100, 6),
                (".rdata", b"rustc/1.75.0 (82e1608a6)\0library/core\0" + b"\x90" * 0x100, 2)])
open(f"{OUT}/rust_marker.elf", "wb").write(elf)

# 7) AES S-box ilk 32 baytı (kripto sabit katmanı)
SBOX = bytes([0x63,0x7C,0x77,0x7B,0xF2,0x6B,0x6F,0xC5,0x30,0x01,0x67,0x2B,0xFE,0xD7,0xAB,0x76,
              0xCA,0x82,0xC9,0x7D,0xFA,0x59,0x47,0xF0,0xAD,0xD4,0xA2,0xAF,0x9C,0xA4,0x72,0xC0])
open(f"{OUT}/crypto_aes.bin", "wb").write(b"\x90" * 0x100 + SBOX + b"\x90" * 0x100)

# 8) DosX bölüm sözlüğü: '.themida' adı (227 girişli sözlükteki Themida 3.X deseni)
pe = make_pe([(".text", 0x1000, 0x200, X), (".themida", 0x2000, 0x600, RWX)],
             0x1000, b"\xE8\x00\x00\x00\x00")
open(f"{OUT}/pe_dosx_themida.exe", "wb").write(pe)

for f in sorted(os.listdir(OUT)):
    print(f"  {OUT}/{f}  ({os.path.getsize(OUT + '/' + f)} bayt)")
