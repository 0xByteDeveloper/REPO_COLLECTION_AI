#!/usr/bin/env python3
# mk_vmtoolsd_pe.py — D11-a "vmtoolsd vekilinde koşum" kanıt ikilisi:
# el yapımı minimal x64 PE = vmtoolsd VEKİLİ (gölge süreç modeli).
#   .text başı: vekil "hizmet döngüsü" (EP: xor eax,eax; ret + çağıran dönüş
#   noktaları 0x40/0x48 — KTRAP'tan uyanan thread'in özgün çağıranları)
#   .text sonu: MAĞARA (0x200 bayt 0xCC) — vmxgate zincirinin PTE-Exec yazdığı
#   bölge; RIP-hijack kabuğu buraya enjekte edilir (vmtoolsd komutu).
import struct, sys, os

IMG_BASE = 0x140000000
TEXT_RAW, TEXT_RVA, TEXT_VSZ = 0x400, 0x1000, 0x2000
EP_RET, CALLER1 = 0x40, 0x10     # özgün çağıran = EP+0x40 (hizmet döngüsü içi)
CAVE_OFF = 0x1E00                  # .text sonu mağara (VA = 0x140002E00)

# ---- .text ----
c = bytearray()
c += bytes([0x31, 0xC0])                                  # xor eax,eax (EP)
c += bytes([0xC3])                                         # ret
c += b'\x90' * (0x10 - len(c))
c += bytes([0x48, 0x31, 0xC0])                            # caller1: and sakin ol
c += bytes([0xC3])                                         # ret (özgün dönüş noktası)
c += b'\x90' * 0x30
c += bytes([0x48, 0x31, 0xC9])                             # caller2: hizmet döngüsü dalı
c += bytes([0xC3])
c += b'\x90' * (0x40 - len(c))
# 0x40..0xC0: vekil gövde (NOP dolgu — funcs taraması EP/caller'ları bulur)
c += b'\x90' * (0xC0 - len(c))
# 0xC0: bir E8 iç-çağrı (funcs güven skoru için)
c += bytes([0xE8]) + struct.pack('<i', -(len(c) + 5))      # call EP (göreli -0xC5)
c += b'\x90' * 0x30
code = bytes(c)
assert len(code) <= CAVE_OFF, "gövde mağarayı ezdi"
full = bytearray(TEXT_VSZ)
full[0:len(code)] = code
# mağara: 0xCC dolgu (kabuk bunların üstüne yazılır)
for i in range(CAVE_OFF, TEXT_VSZ):
    full[i] = 0xCC

# ---- başlıklar (import yok — saf syscall ikilisi; mapper boş IAT'ı tolere eder) ----
dos = b'MZ' + b'\x00' * 0x3A + struct.pack('<I', 0x40)

opt = bytearray(240)
struct.pack_into('<H', opt, 0, 0x20B)          # PE32+
struct.pack_into('<I', opt, 4, TEXT_VSZ)        # SizeOfCode
struct.pack_into('<I', opt, 16, TEXT_RVA)       # EP
struct.pack_into('<I', opt, 20, TEXT_RVA)       # BaseOfCode
struct.pack_into('<Q', opt, 24, IMG_BASE)       # ImageBase
struct.pack_into('<I', opt, 32, 0x1000)         # SectionAlignment
struct.pack_into('<I', opt, 36, 0x200)          # FileAlignment
struct.pack_into('<H', opt, 48, 6)              # OS subst sys ver
struct.pack_into('<I', opt, 56, TEXT_RVA + TEXT_VSZ)  # SizeOfImage
struct.pack_into('<I', opt, 60, 0x400)          # SizeOfHeaders
struct.pack_into('<H', opt, 68, 3)              # CONSOLE
struct.pack_into('<Q', opt, 72, 0x40000)        # StackReserve (vmtoolsd ~256KB+)
struct.pack_into('<Q', opt, 80, 0x1000)
struct.pack_into('<Q', opt, 88, 0x100000)
struct.pack_into('<Q', opt, 96, 0x1000)
struct.pack_into('<I', opt, 108, 16)            # NumberOfRvaAndSizes

sec_text = struct.pack('<8sIIIIIIHHI', b'.text\x00\x00\x00',
                      len(full), TEXT_RVA, TEXT_VSZ, TEXT_RAW, 0, 0, 0, 0, 0x60000020)
fh = struct.pack('<HHIIIHH', 0x8664, 1, 0, 0, 0, 0xF0, 0x22)   # 1 bölüm

hdr = (dos + b'PE\x00\x00' + fh + bytes(opt) + sec_text).ljust(TEXT_RAW, b'\x00')

out = bytearray(hdr)
out += bytes(full)                                # .text @ 0x400 (0x2000 raw)

dst = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(os.path.abspath(__file__)), '05_vmtoolsd.exe')
with open(dst, 'wb') as f:
    f.write(bytes(out))
print("OK: %s (%d bayt) — cave VA 0x%x" % (dst, len(out), IMG_BASE + TEXT_RVA + CAVE_OFF))
