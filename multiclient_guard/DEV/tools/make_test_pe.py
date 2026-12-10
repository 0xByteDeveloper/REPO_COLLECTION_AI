#!/usr/bin/env python3
# -*- coding: utf-8 -*-
r"""
make_test_pe.py — MOD-3/MOD-2 test hedefi: "multiclient korumalı" sentetik PE üretir.
Ürettiği exe'de:
  * IAT: kernel32!(CreateMutexW, GetLastError, ExitProcess), user32!(FindWindowW)
  * .rdata: Global\{GUID} mutex adı + VM tespit stringleri
  * .text: gerçek koruma akışı → CreateMutexW → GetLastError → EXIT(2)/(0)
  * ölü kod bölgesi: cpuid(0F A2) / rdtsc(0F 31) / mov dx,5658h / SIDT — VM izleri
Statik motor (pe_file.cpp) bunların hepsini adrese bağlı bulur; Unicorn önizlemesi
guard'ın ExitProcess(2) ile engellediğini, --bypass'ta etkisiz kaldığını gösterir.
Kullanım: python3 make_test_pe.py [cikti.exe]  (varsayılan /tmp/mcg_test_target.exe)
"""
import struct, sys

OUT = sys.argv[1] if len(sys.argv) > 1 else "/tmp/mcg_test_target.exe"
IMAGE_BASE = 0x140000000
HDR_SIZE = 0x200

# ---- bölüm (section) tablosu: (ad, VA, VirtualSize, RawPtr, RawSize, karakter) ----
TEXT_VA, TEXT_RAW, TEXT_SZ = 0x1000, 0x200, 0x200
RDATA_VA, RDATA_RAW, RDATA_SZ = 0x2000, 0x400, 0x800      # RVA 0x2000..0x2800 kapsar
DATA_VA, DATA_RAW, DATA_SZ = 0x3000, 0xC00, 0x200
SECTIONS = [
    (b".text\0\0\0",  TEXT_VA,  TEXT_SZ,  TEXT_RAW,  TEXT_SZ,  0x60000020),
    (b".rdata\0\0",   RDATA_VA, RDATA_SZ, RDATA_RAW, RDATA_SZ, 0x40000040),
    (b".data\0\0\0",  DATA_VA,  DATA_SZ,  DATA_RAW,  DATA_SZ,  0xC0000040),
]
SIZE_OF_IMAGE = 0x5000

# ---- .rdata içi RVA planı ----
IMPORT_DESC_RVA = 0x2000
INT_RVA = 0x2100
IAT_RVA = 0x2200
NAME_RVA = 0x2300          # import-by-name alanı
DLLNAME_RVA = 0x2500       # dll isimleri
STR_RVA = 0x2600           # mutex adı + VM stringleri
DEADCODE_RVA = 0x1180       # ölü VM-tespit kodu (.text içinde)

MUTEX_NAME = "Global\\{7E2B9C41-8A3D-4F5E-9C6B-1D2E3F4A5B6C}"

def p16(x): return struct.pack("<H", x)
def p32(x): return struct.pack("<I", x)
def p64(x): return struct.pack("<Q", x)

rdata = bytearray(RDATA_SZ)

def put_at(rva, data):
    assert RDATA_VA <= rva and rva + len(data) <= RDATA_VA + RDATA_SZ, f"rdata tasmasi: {hex(rva)}"
    off = rva - RDATA_VA
    rdata[off:off + len(data)] = data

# ================= .text: koruma akışı =================
code = bytearray()
fixups = []  # (kod icindeki disp konumu, hedef etiketi)

def emit(b): code.extend(b)

emit(b"\x48\x83\xEC\x28")            # sub rsp,0x28
emit(b"\x31\xC9")                    # xor ecx,ecx      (lpMutexAttributes=NULL)
emit(b"\x31\xD2")                    # xor edx,edx      (bInitialOwner=FALSE)
emit(b"\x4C\x8D\x05" + b"\x00" * 4)  # lea r8,[rip+X]   (lpName -> mutex stringi)
fixups.append((len(code) - 4, "mutexStr"))
emit(b"\xFF\x15" + b"\x00" * 4)      # call [rip+X]     (CreateMutexW)
fixups.append((len(code) - 4, "iat_CreateMutexW"))
emit(b"\xFF\x15" + b"\x00" * 4)      # call [rip+X]     (GetLastError)
fixups.append((len(code) - 4, "iat_GetLastError"))
emit(b"\x85\xC0")                    # test eax,eax
emit(b"\x75\x07")                    # jnz +7  -> blocked (mov ecx,2)
emit(b"\xB9\x00\x00\x00\x00")        # mov ecx,0        (izin yolu: exit code 0)
emit(b"\xEB\x05")                    # jmp +5  -> exit call
emit(b"\xB9\x02\x00\x00\x00")        # blocked: mov ecx,2 (korumali exit code)
emit(b"\xFF\x15" + b"\x00" * 4)      # call [rip+X]     (ExitProcess)
fixups.append((len(code) - 4, "iat_ExitProcess"))
emit(b"\xCC\xCC\xCC")                # int3 dolgu

# ---- ölü VM-tespit kodu (asla çağrılmaz; statik motor bulur) ----
while len(code) < (DEADCODE_RVA - TEXT_VA):
    code.append(0x90)
code.extend(
    b"\x0F\xA2"            # cpuid
    b"\x0F\x31"            # rdtsc
    b"\xBA\x58\x56"        # mov dx,0x5658  (VMware backdoor port)
    b"\x0F\x01\x38"        # sidt/sgdt ailesi (0F 01, modrm<0xC0, reg=0)
    b"\x0F\x00\x18"        # sldt/str ailesi (0F 00, modrm<0xC0, reg=0)
    b"\x68\x58\x4D\x56"    # push dword 'VMXh'
)
# ---- anti-disasm tuzaklari (disasm_guard.cpp test kaniti) ----
# 1) opak koşul önermesi: xor eax,eax; jz +2; çöp E9 — doğrusal disassembler desync
code.extend(b"\x31\xC0\x74\x02\xE9\xCC\xCC")
# 2) EB 00 desync + EB FE self-jump
code.extend(b"\xEB\x00\xEB\xFE")
# 3) E8 zinciri (chunk-chain): call +0 hedefi bir sonraki E8 — zincir imzası
code.extend(b"\xE8\x00\x00\x00\x00" b"\xE8\x00\x00\x00\x00" b"\x90\x90\x90\x90")
assert len(code) <= TEXT_SZ

for pos, what in fixups:
    insn_end_rva = TEXT_VA + pos + 4
    if what == "mutexStr":
        target = IMAGE_BASE + STR_RVA
    elif what == "iat_CreateMutexW":
        target = IMAGE_BASE + IAT_RVA + 0
    elif what == "iat_GetLastError":
        target = IMAGE_BASE + IAT_RVA + 8
    elif what == "iat_ExitProcess":
        target = IMAGE_BASE + IAT_RVA + 16
    else:
        raise SystemExit("bilinmeyen fixup")
    disp = target - (IMAGE_BASE + insn_end_rva)
    code[pos:pos + 4] = struct.pack("<i", disp)

# ================= .rdata icerigi =================
names = [b"CreateMutexW\0", b"GetLastError\0", b"ExitProcess\0", b"FindWindowW\0"]
noff = NAME_RVA
name_rvas = []
for n in names:
    put_at(noff, b"\x00\x00" + n)        # hint(2) + isim
    name_rvas.append(noff)
    noff += 2 + len(n)

put_at(DLLNAME_RVA + 0, b"KERNEL32.dll\0")
put_at(DLLNAME_RVA + 32, b"USER32.dll\0")

# INT + IAT: x64 thunk = 8 bayt — RVA ALT dword'de (dusuk 4 bayt), ust 4 sifir
for i, nr in enumerate(name_rvas):
    thunk = p32(nr) + b"\x00" * 4
    put_at(INT_RVA + i * 8, thunk)
    put_at(IAT_RVA + i * 8, thunk)
put_at(INT_RVA + 4 * 8, b"\x00" * 8)
put_at(IAT_RVA + 4 * 8, b"\x00" * 8)

# import tanimlayicilari: kernel32(3 fn) + user32(1 fn) + null
put_at(IMPORT_DESC_RVA + 0,
       p32(INT_RVA) + p32(0) + p32(0) + p32(DLLNAME_RVA) + p32(IAT_RVA))
put_at(IMPORT_DESC_RVA + 20,
       p32(0) + p32(0) + p32(0) + p32(DLLNAME_RVA + 32) + p32(IAT_RVA + 24))
put_at(IMPORT_DESC_RVA + 40, b"\x00" * 20)

# stringler
put_at(STR_RVA, MUTEX_NAME.encode() + b"\x00")
put_at(STR_RVA + 80, b"VMwareVMware\0")
put_at(STR_RVA + 96, b"Microsoft Hv\0")
put_at(STR_RVA + 112, b"SystemBiosVersion\0")
put_at(STR_RVA + 136, b"already running\0")
put_at(STR_RVA + 156, b"IsDebuggerPresent\0")

data_sec = bytearray(DATA_SZ)

# ================= PE basliklari =================
buf = bytearray(HDR_SIZE)
buf[0:2] = b"MZ"
struct.pack_into("<I", buf, 0x3C, 0x80)
pe = 0x80
buf[pe:pe + 4] = b"PE\0\0"
coff = pe + 4
struct.pack_into("<H", buf, coff + 0, 0x8664)     # Machine x64
struct.pack_into("<H", buf, coff + 2, 3)          # NumberOfSections
struct.pack_into("<H", buf, coff + 16, 0xF0)      # SizeOfOptionalHeader
struct.pack_into("<H", buf, coff + 18, 0x0022)    # Characteristics
opt = coff + 20
struct.pack_into("<H", buf, opt + 0, 0x20B)       # PE32+ magic
struct.pack_into("<I", buf, opt + 16, TEXT_VA)    # AddressOfEntryPoint
struct.pack_into("<Q", buf, opt + 24, IMAGE_BASE)
struct.pack_into("<I", buf, opt + 32, 0x1000)     # SectionAlignment
struct.pack_into("<I", buf, opt + 36, 0x200)      # FileAlignment
struct.pack_into("<I", buf, opt + 56, SIZE_OF_IMAGE)
struct.pack_into("<I", buf, opt + 60, HDR_SIZE)
struct.pack_into("<H", buf, opt + 68, 3)          # Subsystem: console
struct.pack_into("<H", buf, opt + 70, 0x0080)     # DllCharacteristics: NX
struct.pack_into("<I", buf, opt + 108, 16)        # NumberOfRvaAndSizes
dirs = opt + 112
struct.pack_into("<II", buf, dirs + 1 * 8, IMPORT_DESC_RVA, 0x14C)  # import dizini

sec = opt + 0xF0
for i, (nm, va, vsz, raw, rsz, ch) in enumerate(SECTIONS):
    o = sec + i * 40
    buf[o:o + 8] = nm
    struct.pack_into("<I", buf, o + 8, vsz)
    struct.pack_into("<I", buf, o + 12, va)
    struct.pack_into("<I", buf, o + 16, rsz)
    struct.pack_into("<I", buf, o + 20, raw)
    struct.pack_into("<I", buf, o + 36, ch)

out = bytes(buf) + bytes(code).ljust(TEXT_SZ, b"\x00") + bytes(rdata).ljust(RDATA_SZ, b"\x00") + bytes(data_sec)
out += b"\x00" * ((-len(out)) % 0x200)  # son hiza
open(OUT, "wb").write(out)
print(f"yazildi: {OUT}  ({len(out)} bayt)")
print(f"  mutex adi  : {MUTEX_NAME}")
print(f"  IAT slotlar: CreateMutexW@{hex(IAT_RVA)} GetLastError@{hex(IAT_RVA+8)} "
      f"ExitProcess@{hex(IAT_RVA+16)} FindWindowW@{hex(IAT_RVA+24)}")
print(f"  olum VM kodu (RVA {hex(DEADCODE_RVA)}): cpuid/rdtsc/mov dx,5658h/sidt/sldt/VMXh")
