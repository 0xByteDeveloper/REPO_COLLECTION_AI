#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
unicorn_preview.py — multiclient_guard DEV / MOD-3 dinamik önizleme motoru.

Ne yapar (dosya HİÇ AÇILMAZ, koşturulmaz):
  * PE section'larını ImageBase'e map eder (Windows yukleyici davranisi)
  * stack kurar, sahte TEB/PEB map eder (BeingDebugged=0)
  * import'lari adres atanan stub'lara çözer (IAT doldurma — loader taklidi)
  * CreateMutexW/GetLastError/ExitProcess/IsDebuggerPresent stub'lari SEMANTİK
    taklit eder (kod kancası ile)
  * giriş noktasını N adım koşturur → "process belleği nasıl görünürdü" görünümü:
    yazmaçlar, stack, section hexdump'ları, çalışma kararı

--bypass (plan json'da): CreateMutexW stub HER ZAMAN yeni handle + GetLastError=0
döner → multiclient koruması "etkisiz" görünümlü akış koşar (tespit dahil:
normal modda koruma ExitProcess(2) ile ikinci örneği engeller — iki durum da
gösterilir).

Gerekli: pip install unicorn   (2.1.x)
Kullanım: python3 unicorn_preview.py --plan hedef.exe.mgemu.json
"""
import json, sys, argparse

try:
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_PROT_ALL, UC_HOOK_CODE, UC_HOOK_MEM_INVALID
    from unicorn.x86_const import (UC_X86_REG_RSP, UC_X86_REG_RAX, UC_X86_REG_RCX, UC_X86_REG_RDX,
                                   UC_X86_REG_R8, UC_X86_REG_R9, UC_X86_REG_RIP, UC_X86_REG_GS_BASE)
except ImportError:
    try:
        from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_PROT_ALL, UC_HOOK_CODE, UC_HOOK_MEM_INVALID
        from unicorn.x86_const import *
    except ImportError:
        print("[hata] unicorn yok: pip install unicorn")
        sys.exit(127)

STACK_BASE  = 0x7FF00000
STACK_SIZE  = 0x40000
TEB_ADDR    = 0x7EF00000
PEB_ADDR    = 0x7EF01000
STUB_BASE   = 0x7EF20000
STUB_STRIDE = 0x20
ERROR_ALREADY_EXISTS = 183

state = {"last_error": 0, "verdict": None, "exit_code": None, "calls": []}


def align(addr, size, page=0x1000):
    start = addr & ~(page - 1)
    end = (addr + size + page - 1) & ~(page - 1)
    return start, end - start


def run(plan_path):
    plan = json.load(open(plan_path))
    data = open(plan["file"], "rb").read()
    base = plan["imageBase"]
    entry = base + plan["entryRva"]
    bypass = plan.get("bypass", False)
    steps = plan.get("steps", 2000)

    print(f"  hedef    : {plan['file']}")
    print(f"  ImageBase: {hex(base)}  entry: {hex(entry)}  bypass={bypass} steps={steps}")

    uc = Uc(UC_ARCH_X86, UC_MODE_64)

    # ---- goruntu alani ----
    img_size = 0
    for s in plan["sections"]:
        img_size = max(img_size, s["va"] + s["vsize"])
    map_start, map_sz = align(base, img_size + 0x10000)
    uc.mem_map(map_start, map_sz, UC_PROT_ALL)

    # ---- section'lari map et (raw -> virtual) ----
    for s in plan["sections"]:
        if s["rawSize"] > 0:
            uc.mem_write(base + s["va"], data[s["rawPtr"]: s["rawPtr"] + s["rawSize"]])
    print(f"  {len(plan['sections'])} section belleğe map edildi (kod CALISTIRMADAN onceki gorunum)")

    # ---- stack + TEB/PEB ----
    uc.mem_map(STACK_BASE, STACK_SIZE, UC_PROT_ALL)
    uc.mem_map(TEB_ADDR, 0x2000, UC_PROT_ALL)   # TEB + PEB sayfaları
    uc.reg_write(UC_X86_REG_GS_BASE, TEB_ADDR)
    uc.mem_write(TEB_ADDR + 2, b"\x00")           # TEB->BeingDebugged = 0
    uc.mem_write(PEB_ADDR + 2, b"\x00")           # PEB->BeingDebugged = 0
    uc.mem_write(TEB_ADDR + 0x60, PEB_ADDR.to_bytes(8, "little"))
    uc.reg_write(UC_X86_REG_RSP, STACK_BASE + STACK_SIZE - 0x1000)
    print(f"  stack {hex(STACK_BASE)}+{hex(STACK_SIZE)}, TEB={hex(TEB_ADDR)} (BeingDebugged=0)")

    # ---- import stub'larini coz (IAT snap) ----
    stub_addr = {}
    next_stub = STUB_BASE
    uc.mem_map(STUB_BASE, 0x10000, UC_PROT_ALL)
    for imp in plan.get("imports", []):
        for fn in imp["funcs"]:
            if fn.startswith("#") or fn in stub_addr:
                continue
            stub_addr[fn] = next_stub
            uc.mem_write(next_stub, b"\xC3")       # RET — semantik hook tetikler
            next_stub += STUB_STRIDE
    # IAT: thunk dizilerini bulamıyoruz (plan adres vermez) → RIP-göreli çağrıları
    # koda kancasıyla yakalayacağız: code hook, stub adreslerine çarpınca semantiği
    # kendimiz uygular ve dönüşü simüle ederiz.
    print(f"  {len(stub_addr)} import stub'i hazirlandi")

    # ---- IAT cozumu (loader davranisi: thunk slotlarina stub adresleri) ----
    resolved = 0
    for imp in plan.get("imports", []):
        iats = imp.get("iat", [])
        for k, fn in enumerate(imp["funcs"]):
            if k >= len(iats) or fn.startswith("#"):
                continue
            sa = stub_addr.get(fn)
            if sa is None:
                continue
            uc.mem_write(base + iats[k], sa.to_bytes(8, "little"))
            resolved += 1
    print(f"  IAT cozumu: {resolved} slot stub adresiyle dolduruldu (LdrpSnapIAT davranisi)")

    # ---- semantik API kancalari ----
    def ret_from_stub(uc, regs):
        rsp = uc.reg_read(UC_X86_REG_RSP)
        ret = int.from_bytes(uc.mem_read(rsp, 8), "little")
        uc.reg_write(UC_X86_REG_RIP, ret)
        uc.reg_write(UC_X86_REG_RSP, rsp + 8)

    def hook_code(uc, address, size, user_data):
        for fn, sa in stub_addr.items():
            if address == sa:
                state["calls"].append(fn)
                if fn in ("CreateMutexW", "CreateMutexA", "CreateMutexExW"):
                    if bypass:
                        # KORUMAYI ETKISIZ KIL: yeni handle + last_error=0
                        uc.reg_write(UC_X86_REG_RAX, 0xDEAD0001)
                        state["last_error"] = 0
                        state["verdict"] = "bypass: CreateMutexW → yeni handle, GetLastError=0"
                    else:
                        # NORMAL KORUMA: mutex 'zaten var' — ikinci ornek algilandi
                        uc.reg_write(UC_X86_REG_RAX, 0xDEAD0002)
                        state["last_error"] = ERROR_ALREADY_EXISTS
                        state["verdict"] = "korumali: CreateMutexW → ERROR_ALREADY_EXISTS(183)"
                    ret_from_stub(uc, None)
                    return
                elif fn in ("OpenMutexW", "OpenMutexA"):
                    uc.reg_write(UC_X86_REG_RAX, 0 if not bypass else 0xDEAD0003)
                    state["last_error"] = 0 if bypass else 2
                    ret_from_stub(uc, None)
                    return
                elif fn == "GetLastError":
                    uc.reg_write(UC_X86_REG_RAX, state["last_error"])
                    ret_from_stub(uc, None)
                    return
                elif fn == "IsDebuggerPresent":
                    uc.reg_write(UC_X86_REG_RAX, 0)
                    ret_from_stub(uc, None)
                    return
                elif fn in ("ExitProcess", "TerminateProcess", "exit"):
                    code = uc.reg_read(UC_X86_REG_RCX)
                    state["exit_code"] = code
                    state["verdict"] = (state["verdict"] or "") + f" | {fn}({code}) → DURDURULDU"
                    uc.emu_stop()
                    return
                elif fn in ("Sleep", "SleepEx"):
                    ret_from_stub(uc, None)
                    return
                else:
                    uc.reg_write(UC_X86_REG_RAX, 0)
                    ret_from_stub(uc, None)
                    return
        return

    uc.hook_add(UC_HOOK_CODE, hook_code)

    def hook_mem_invalid(uc, access, address, size, value, user_data):
        # bilinmeyen belleğe erişim → sayfayı map et (sandbox davranışı)
        try:
            uc.mem_map(address & ~0xFFF, 0x1000, UC_PROT_ALL)
            return True
        except Exception:
            return False

    uc.hook_add(UC_HOOK_MEM_INVALID, hook_mem_invalid)

    # ---- kos ----
    print(f"\n  --- UNİCORN ÇALIŞIYOR (stack kurulu, kod koşuyor) ---")
    try:
        uc.emu_start(entry, 0, count=steps)
    except Exception as e:
        print(f"  [emu durdu: {type(e).__name__} {e}]")

    # ---- sonuc: bellek nasıl görünürdü ----
    print("\n  --- BELLEK GÖRÜNÜMÜ (koşudan sonra) ---")
    print("  yazmaçlar:")
    for label, reg in (("RAX", UC_X86_REG_RAX), ("RCX", UC_X86_REG_RCX),
                       ("RDX", UC_X86_REG_RDX), ("R8", UC_X86_REG_R8), ("RIP", UC_X86_REG_RIP)):
        print(f"    {label} = {hex(uc.reg_read(reg))}")
    rsp = uc.reg_read(UC_X86_REG_RSP)
    print(f"    RSP = {hex(rsp)}  stack[0:16]={uc.mem_read(rsp, 16).hex()}")
    print("  section dökümü (VA | ilk 16 bayt):")
    for s in plan["sections"]:
        addr = base + s["va"]
        try:
            bts = uc.mem_read(addr, 16)
            print(f"    {hex(addr):>14} {s['name']:<10} {bts.hex()}  [{s['perms']}]")
        except Exception:
            print(f"    {hex(addr):>14} {s['name']:<10} <erisilemez>")
    print(f"  TEB->BeingDebugged = {uc.mem_read(TEB_ADDR + 2, 1).hex()} (0 = temiz)")

    print("\n  --- KARAR ---")
    print(f"  API çağrı zinciri: {state['calls'][:12]}")
    if state["verdict"]:
        print(f"  {state['verdict']}")
    if state["exit_code"] is not None:
        if state["exit_code"] == 2:
            print("  SONUÇ: koruma ÇALIŞTI — ikinci örnek ExitProcess(2) ile engellendi.")
            print("        (bypass modunda bu akış yeni-handle döner ve engellenmez)")
        elif state["exit_code"] == 0:
            print("  SONUÇ: koruma ETKİSİZ — akış ExitProcess(0) ile normal bitti.")
        else:
            print(f"  SONUÇ: ExitProcess({state['exit_code']})")
    else:
        print("  SONUÇ: adım limitine ulaşıldı (exit çağrılmadı) — koruma kararı belirsiz; --steps artırın.")
    return 0


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--plan", required=True)
    a = ap.parse_args()
    sys.exit(run(a.plan))
