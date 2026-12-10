#!/usr/bin/env python3
# mk_minipe.py — livestep Faz-3 (bt/funcs) kanıtı için el yapımı minimal x64 PE.
# Amaç: iç içe çağrılar yığında GERÇEK dönüş adresleri bıraksın → bt onları
# sembollerle göstersin; E8/E9 hedefleri funcs taramasında güven skoru alsın.
import struct

IMG_BASE = 0x140000000
# bölüm düzeni (FileAlignment=0x200, SectionAlignment=0x1000):
#   headers 0x0..0x400 | .text raw 0x400 (0x1000) RVA 0x1000 | .data raw 0x1400 RVA 0x2000
TEXT_RAW, TEXT_LEN, TEXT_RVA = 0x400, 0x1000, 0x1000
DATA_RAW, DATA_RVA = 0x1400, 0x2000
IAT_RVA, IMP_RVA, NAME_RVA, HINT_RVA = 0x2000, 0x2010, 0x2030, 0x2080

# ---- .text: iç içe çağrı ağacı ----
F1, F2, F3 = 0x40, 0x60, 0x80          # EP'ye göre ofsetler
c = bytearray()
# EP (RVA 0x1000):
c += bytes([0x48, 0x83, 0xEC, 0x28])                      # sub rsp, 0x28
c += bytes([0xE8]) + struct.pack('<i', F1 - (len(c) + 5))  # call f1
c += bytes([0xE8]) + struct.pack('<i', F2 - (len(c) + 5))  # call f2
c += bytes([0x31, 0xC0])                                  # xor eax, eax
c += bytes([0x48, 0x83, 0xC4, 0x28])                      # add rsp, 0x28
c += bytes([0xC3])                                        # ret
c += b'\x90' * (F1 - len(c))
# f1:
c += bytes([0xE8]) + struct.pack('<i', F2 - (F1 + 5))    # call f2 (iç içe)
c += b'\x90' * 4
c += bytes([0xC3])
c += b'\x90' * (F2 - len(c))
# f2:
c += bytes([0xE8]) + struct.pack('<i', F3 - (F2 + 5))     # call f3
c += b'\x90' * 6
c += bytes([0xC3])
c += b'\x90' * (F3 - len(c))
# f3: GetTickCount (IAT'tan) + ret
rel_iat = (IMG_BASE + IAT_RVA) - (IMG_BASE + TEXT_RVA + F3 + 6)
c += bytes([0xFF, 0x15]) + struct.pack('<i', rel_iat)     # call qword [rip+rel]
c += bytes([0xC3])
code = bytes(c).ljust(TEXT_LEN, b'\x00')

# ---- .data: IAT + import deskriptörü + dll adı + hint ----
iat = struct.pack('<Q', IMG_BASE + HINT_RVA) + struct.pack('<Q', 0)
imp = struct.pack('<IIIII', HINT_RVA, 0, 0, NAME_RVA, IAT_RVA)
imp += struct.pack('<IIIII', 0, 0, 0, 0, 0)   # NULL sonlandırıcı
name = b'KERNEL32.DLL\x00'
hint = struct.pack('<HH', 0, 0) + b'GetTickCount\x00'

data = bytearray(0x200)
data[0x00:0x10] = iat                      # IAT @ RVA 0x2000
data[0x10:0x10 + len(imp)] = imp            # imp @ RVA 0x2010
data[0x30:0x30 + len(name)] = name          # name @ RVA 0x2030
data[0x80:0x80 + len(hint)] = hint          # hint @ RVA 0x2080

# ---- başlıklar ----
dos = b'MZ' + b'\x00' * 0x3A + struct.pack('<I', 0x40)   # e_lfanew@0x3C = 0x40

opt = bytearray(240)
struct.pack_into('<H', opt, 0, 0x20B)      # magic PE32+
struct.pack_into('<I', opt, 4, TEXT_LEN)   # SizeOfCode
struct.pack_into('<I', opt, 16, TEXT_RVA)  # AddressOfEntryPoint
struct.pack_into('<I', opt, 20, TEXT_RVA)  # BaseOfCode
struct.pack_into('<Q', opt, 24, IMG_BASE)  # ImageBase
struct.pack_into('<I', opt, 32, 0x1000)    # SectionAlignment
struct.pack_into('<I', opt, 36, 0x200)     # FileAlignment
struct.pack_into('<H', opt, 48, 6)         # MajorSubsystemVersion
struct.pack_into('<I', opt, 56, 0x3000)    # SizeOfImage
struct.pack_into('<I', opt, 60, 0x400)     # SizeOfHeaders
struct.pack_into('<H', opt, 68, 3)         # Subsystem = CONSOLE
struct.pack_into('<Q', opt, 72, 0x100000)  # StackReserve
struct.pack_into('<Q', opt, 80, 0x1000)    # StackCommit
struct.pack_into('<Q', opt, 88, 0x100000)  # HeapReserve
struct.pack_into('<Q', opt, 96, 0x1000)    # HeapCommit
struct.pack_into('<I', opt, 108, 16)       # NumberOfRvaAndSizes
struct.pack_into('<I', opt, 120, IMP_RVA); struct.pack_into('<I', opt, 124, len(imp))  # Import
struct.pack_into('<I', opt, 208, IAT_RVA); struct.pack_into('<I', opt, 212, len(iat))  # IAT

sec_text = struct.pack('<8sIIIIIIHHI', b'.text\x00\x00\x00',
                       len(c), TEXT_RVA, TEXT_LEN, TEXT_RAW, 0, 0, 0, 0, 0x60000020)
sec_data = struct.pack('<8sIIIIIIHHI', b'.data\x00\x00\x00',
                        0x200, DATA_RVA, 0x200, DATA_RAW, 0, 0, 0, 0, 0xC0000040)

fh = struct.pack('<HHIIIHH', 0x8664, 2, 0, 0, 0, 0xF0, 0x22)   # 2 bölüm

hdr = (dos + b'PE\x00\x00' + fh + bytes(opt) + sec_text + sec_data).ljust(TEXT_RAW, b'\x00')

# ---- dosya ----
out = bytearray(hdr)
out += code                                  # .text @ 0x400
out += b'\x00' * (DATA_RAW - len(out))
out += data                                  # .data @ 0x1400

with open('/tmp/mini_stacktest.exe', 'wb') as f:
    f.write(bytes(out))
print("OK: /tmp/mini_stacktest.exe (%d bayt)" % len(out))
