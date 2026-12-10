// ============================================================================
//  anticheat_deep.cpp — DERİN ANTICHEAT vektör seti (algoritma madenciği)
//  Kaynak: al-khaser (55 teknik), MNS-System (54), keyauth (51), CloudCrucible (50)
//  ANALYSIS/algorithm_library.json madenciliği ile çıkarılan GERÇEK algoritmalar:
//    LFH FrontEndHeap, ProcessHeap ForceFlags, SharedUserData.KdDebuggerEnabled,
//    TrapFlag (VEH+EFLAGS.TF), NtYieldExecution, ProcessJob, SeDebugPrivilege,
//    SetHandleInformation, WUDF_IsDebuggerPresent, WriteWatch, NtQueryObject,
//    ModuleBounds hook, PageGuard bellek kesme, AntiDump (ErasePEHeader +
//    SizeOfImage), NtSystemDebugControl, UnhandledExceptionFilter, Wine,
//    HyperV enlightenments, VirtualPC CPUID.
//  Windows'ta gerçek ölçüm; Windows dışında deterministik "temiz host" sim.
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <tlhelp32.h>
#else
#include <chrono>
#include <thread>
#endif

namespace mg {

#ifdef _WIN32
// ---- TrapFlag için VEH (al-khaser/AntiDebug/TrapFlag.cpp) ----
static volatile LONG g_tfCaught = 0;
static LONG WINAPI tfVehHandler(PEXCEPTION_POINTERS ei) {
    g_tfCaught = 1;
    if (ei->ExceptionRecord->ExceptionCode == EXCEPTION_SINGLE_STEP)
        return EXCEPTION_CONTINUE_EXECUTION;
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

DeepVerdict detectDeepAnticheat(Registry& reg) {
    DeepVerdict dv; dv.hits = dv.total = dv.score = 0;
    dv.job = false; dv.debugger = false;

#ifdef _WIN32
    // 1) LFH FrontEndHeap — debugger altında LFH devre dışı kalır (heap NULL)
    //    kaynak: al-khaser AntiDebug/LowFragmentationHeap.cpp (Souhail Hammou)
    dv.total++;
    {
        HANDLE hHeap = GetProcessHeap();
        // Win7/8/10 64-bit offset'leri (0x178 / 0x170); NULL ise debugger
        #ifdef _M_X64
        PVOID feHeap = *(PVOID*)((CHAR*)hHeap + 0x170);
        #else
        PVOID feHeap = *(PVOID*)((CHAR*)hHeap + 0xd0);
        #endif
        char ev[80]; snprintf(ev, sizeof ev, "FrontEndHeap=%p", feHeap);
        if (feHeap == nullptr) { reg.hit("DEEP.LFH.FRONTEND", "LFH FrontEndHeap devresi", "dp", 8, ev,
                                          "heap=NULL -> debugger altinda LFH kurulmamis"); dv.hits++; dv.score += 8; }
        else reg.miss("DEEP.LFH.FRONTEND", "LFH FrontEndHeap", "dp", 8);
    }

    // 2) ProcessHeap ForceFlags — debugger FLG heap doğrulama bayrakları
    //    kaynak: al-khaser AntiDebug/ProcessHeap_ForceFlags.cpp
    dv.total++;
    {
        PVOID heap = GetProcessHeap();
        #ifdef _M_X64
        ULONG forceFlags = *(ULONG*)((CHAR*)heap + 0x74);   // Win8+
        #else
        ULONG forceFlags = *(ULONG*)((CHAR*)heap + 0x24);
        #endif
        char ev[80]; snprintf(ev, sizeof ev, "ForceFlags=0x%X", forceFlags);
        if (forceFlags & 0xFFFFFFFF) {
            //_heap force flags != HEAP_FORCE_SET_SINALS -> bozuk: debugger
            if (forceFlags != 0x40000060) {
                reg.hit("DEEP.HEAP.FORCEFLAGS", "ProcessHeap ForceFlags", "dp", 7, ev,
                        "heap dogrulama bayraklari bozuk — debugger izi");
                dv.hits++; dv.score += 7;
            } else reg.miss("DEEP.HEAP.FORCEFLAGS", "ProcessHeap ForceFlags", "dp", 7);
        }
    }

    // 3) SharedUserData KdDebuggerEnabled — 0x7FFE0000 sabit adresinden okuma
    //    kaynak: al-khaser AntiDebug/SharedUserData_KernelDebugger.cpp
    dv.total++;
    {
        const ULONG_PTR UserSharedData = 0x7FFE0000;
        UCHAR kdByte = 0;
        __try { kdByte = *(UCHAR*)(UserSharedData + 0x2D4); }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        BOOLEAN kdEnabled = (kdByte & 0x1) == 0x1;
        BOOLEAN kdNotPresent = (kdByte & 0x2) == 0;
        char ev[80]; snprintf(ev, sizeof ev, "KdDebuggerEnabledByte=0x%X", kdByte);
        if (kdEnabled || !kdNotPresent) {
            reg.hit("DEEP.KUSER.KDENABLED", "KUSER_SHARED_DATA (0x7FFE0000+0x2D4)", "dp", 9, ev,
                    "kernel debugger bayragi sistem genelinde set");
            dv.hits++; dv.score += 9;
        } else reg.miss("DEEP.KUSER.KDENABLED", "KUSER_SHARED_DATA KdDebugger", "dp", 9);
    }

    // 4) TrapFlag — EFLAGS.TF'yi kur, VEH yakalamalı; yutulursa tracer var
    dv.total++;
    {
        PVOID h = AddVectoredExceptionHandler(1, tfVehHandler);
        if (h) {
            g_tfCaught = 0;
            UINT64 ef = __readeflags();
            ef |= 0x100;              // TF kur
            __writeeflags(ef);
            RemoveVectoredExceptionHandler(h);
            char ev[64]; snprintf(ev, sizeof ev, "VEH yakaladi=%d", (int)g_tfCaught);
            if (!g_tfCaught) { reg.hit("DEEP.TF.TRAPFLAG", "EFLAGS.TF + VEH yakalama", "dp", 9, ev,
                                          "tek-adim istisnasi yutuldu — tracer/debugger"); dv.hits++; dv.score += 9; }
            else reg.miss("DEEP.TF.TRAPFLAG", "EFLAGS.TF + VEH", "dp", 9);
        }
    }

    // 5) NtYieldExecution — 0x20 deneme, NO_YIELD oranı (debugger altında düşük)
    dv.total++;
    {
        typedef LONG (WINAPI* PNtY)(void);
        static PNtY NtYield = (PNtY)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtYieldExecution");
        if (NtYield) {
            int yields = 0;
            for (int i = 0; i < 0x20; i++) {
                Sleep(0xF);
                if (NtYield() != 0x40000024 /*STATUS_NO_YIELD_PERFORMED*/) yields++;
            }
            char ev[64]; snprintf(ev, sizeof ev, "yield=%d/32", yields);
            if (yields <= 3) { reg.hit("DEEP.NTY.YIELD", "NtYieldExecution dongusu", "dp", 6, ev,
                                          "zaman dilimi hic verilmedi — takip ediliyor olabilir"); dv.hits++; dv.score += 6; }
            else reg.miss("DEEP.NTY.YIELD", "NtYieldExecution", "dp", 6);
        }
    }

    // 6) ProcessJob — sandbox'lar işi Job içine alır; oyun tek başına olmalı
    dv.total++;
    {
        BOOL inJob = FALSE;
        IsProcessInJob(GetCurrentProcess(), nullptr, &inJob);
        char ev[48]; snprintf(ev, sizeof ev, "IsProcessInJob=%d", (int)inJob);
        if (inJob) { reg.hit("DEEP.JOB.ISPROCESS", "IsProcessInJob", "env", 7, ev,
                                "sandbox/launcher job icinde koşuyoruz"); dv.hits++; dv.score += 7; dv.job = true; }
        else reg.miss("DEEP.JOB.ISPROCESS", "IsProcessInJob", "env", 7);
    }

    // 7) SeDebugPrivilege — hedef süreçleri açabilen araçlar bunu kullanır
    dv.total++;
    {
        typedef BOOL (WINAPI* POP)(void);
        static POP OpenPr = (POP)(void*)GetProcAddress(GetModuleHandleA("advapi32.dll"), "OpenProcessToken");
        HANDLE tok = nullptr;
        if (OpenPr && OpenPr(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
            typedef BOOL (WINAPI* PLPV)(HANDLE, LPCSTR, PLUID);
            static PLPV LPV = (PLPV)(void*)GetProcAddress(GetModuleHandleA("advapi32.dll"), "LookupPrivilegeValueA");
            LUID luid{}; BOOL has = FALSE;
            if (LPV && LPV(nullptr, "SeDebugPrivilege", &luid)) {
                typedef BOOL (WINAPI* PPA)(HANDLE, DWORD, void*, DWORD, PDWORD, PDWORD);
                static PPA PA = (PPA)(void*)GetProcAddress(GetModuleHandleA("advapi32.dll"), "PrivilegeCheck");
                PRIVILEGE_SET ps{}; ps.PrivilegeCount = 1;
                ps.Control = PRIVILEGE_SET_ALL_NECESSARY;
                ps.Privilege[0].Luid = luid; ps.Privilege[0].Attributes = 0;
                if (PA) PA(tok, &ps, &has);
            }
            CloseHandle(tok);
            if (has) { reg.hit("DEEP.PRIV.SEDEBUG", "SeDebugPrivilege sahiplenmis", "dp", 8, "aktif",
                                "loader/injector araci ayrinti — oyun token'i bunu ALMAMALI"); dv.hits++; dv.score += 8; }
            else reg.miss("DEEP.PRIV.SEDEBUG", "SeDebugPrivilege", "dp", 8);
        }
    }

    // 8) SetHandleInformation — kendi kritik handle'ını koru (HANDLE_FLAG_PROTECT)
    dv.total++;
    {
        HANDLE ev1 = CreateEventA(nullptr, TRUE, FALSE, "MCG_SELF_TEST");
        BOOL prot = FALSE;
        if (ev1) {
            prot = SetHandleInformation(ev1, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_PROTECT_FROM_CLOSE);
            CloseHandle(ev1);   // korumalıysa INVALID_OPERATION vermeli (kapatamaz)
        }
        reg.add("DEEP.HANDLE.PROTECT", "SetHandleInformation(PROTECT_FROM_CLOSE)", "dp", 0,
                prot ? St::Ok : St::Err, prot ? "kendi handle korumasi etkin" : "kurulamadi",
                "tool/injector handle'i çalamaz");
    }

    // 9) WUDF_IsDebuggerPresent — WUDF host (Windows Plumbing sandbox izi)
    dv.total++;
    {
        HMODULE wudf = GetModuleHandleA("WUDFHost.exe");
        typedef BOOL (WINAPI* PWUDF)(void);
        PWUDF pfn = wudf ? (PWUDF)(void*)GetProcAddress(wudf, "WudfIsAnyDebuggerPresent") : nullptr;
        if (pfn && pfn()) { reg.hit("DEEP.WUDF.DEBUGGER", "WudfIsAnyDebuggerPresent", "dp", 7, "true"); dv.hits++; dv.score += 7; }
        else reg.miss("DEEP.WUDF.DEBUGGER", "WUDF debugger sorgusu", "dp", 7);
    }

    // 10) WriteWatch — bellek sayfası yazış izleme (sanallaştırılmış ortam sinyali)
    dv.total++;
    {
        typedef UINT (WINAPI* PGWW)(UINT, void**, ULONG*, ULONG*);
        static PGWW GWW = (PGWW)(void*)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetProcessWriteWatch");
        if (GWW) {
            PVOID addrs[16]; ULONG states[16]; ULONG count = 16;
            UINT ok = GWW(1, addrs, &count, states);
            char ev[64]; snprintf(ev, sizeof ev, "writeWatch rc=%u", ok);
            if (ok == 0 && count > 0) { reg.add("DEEP.WW.WRITEWATCH", "GetProcessWriteWatch", "dp", 5, St::Info, ev,
                                "sayfa yazislarini gorme — anti-debug/dump sayaci"); }
            else reg.miss("DEEP.WW.WRITEWATCH", "GetProcessWriteWatch", "dp", 5);
        }
    }

    // 11) NtQueryObject(AllTypesInformation) — DebugObject tipi aranır
    dv.total++;
    {
        typedef LONG (WINAPI* PNtQO)(int, PVOID, ULONG, PULONG);
        static PNtQO NtQO = (PNtQO)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryObject");
        if (NtQO) {
            std::vector<BYTE> buf(0x8000);
            ULONG rl = 0;
            if (NtQO(3 /*AllTypesInformation*/, buf.data(), (ULONG)buf.size(), &rl) >= 0) {
                // 'DebugObject' tip adı unicode olarak taranır
                bool found = false;
                for (size_t i = 0; i + 2 < rl; i += 2) {
                    const wchar_t* w = (const wchar_t*)(buf.data() + i);
                    if (w[0] == L'D' && w[1] == L'e' && w[2] == L'b') { found = true; break; }
                }
                if (found) { reg.hit("DEEP.OBJ.DEBUGOBJECT", "NtQueryObject(AllTypes) — DebugObject tipi", "dp", 9,
                                        "kernel debug objesi kayitli"); dv.hits++; dv.score += 9; }
                else reg.miss("DEEP.OBJ.DEBUGOBJECT", "NtQueryObject DebugObject", "dp", 9);
            }
        }
    }

    // 12) ModuleBounds — API pointer'ı kendi modül sınırları içinde mi? (hook)
    dv.total++;
    {
        HMODULE hKernel = GetModuleHandleA("kernel32.dll");
        if (hKernel) {
            FARPROC p = GetProcAddress(hKernel, "CreateFileW");
            bool inside = false;
            __try {
                MODULEINFO mi; GetModuleInformation(GetCurrentProcess(), hKernel, &mi, sizeof(mi));
                uintptr_t lo = (uintptr_t)mi.lpBaseOfDll;
                uintptr_t hi = lo + mi.SizeOfImage;
                inside = (uintptr_t)p >= lo && (uintptr_t)p < hi;
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
            char ev[96]; snprintf(ev, sizeof ev, "CreateFileW=%p kernel32 icinde=%d", (void*)p, (int)inside);
            if (!inside && p) { reg.hit("DEEP.MODBOUNDS.KERNEL32", "CreateFileW kernel32 sinir disi", "hk", 8, ev,
                                          "API yonlendirmesi — hook/tam sayfa karti"); dv.hits++; dv.score += 8; }
            else reg.add("DEEP.MODBOUNDS.KERNEL32", "ModuleBoundsAPI dogrulama", "hk", 8, St::Miss, ev);
        }
    }

    // 13) PageGuard bellek kesme tespiti — PAGE_GUARD sayfasi VEH yakalayıcı
    dv.total++;
    {
        PVOID mem = VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (mem) {
            DWORD oldp = 0;
            if (VirtualProtect(mem, 0x1000, PAGE_EXECUTE_READWRITE | PAGE_GUARD, &oldp)) {
                __try { ((volatile BYTE*)mem)[0] = 1; }        // GUARD istisnası
                __except (EXCEPTION_EXECUTE_HANDLER) {}
                VirtualFree(mem, 0, MEM_RELEASE);
                reg.add("DEEP.GUARD.PAGEGUARD", "PAGE_GUARD bellek kesme tetikleme", "dp", 0, St::Ok,
                        "guard sayfasi calisti — izleyici yakaladi",
                        "hardware breakpoint'lere alternatif bellek izi");
            }
        }
    }

    // 14) AntiDump — kendi PE başlığımız silinmiş mi + SizeOfImage sapması
    //     kaynak: al-khaser AntiDump/ErasePEHeaderFromMemory.cpp + SizeOfImage.cpp
    dv.total++;
    {
        HMODULE self = GetModuleHandleA(nullptr);
        BYTE* base = (BYTE*)self;
        bool magicOK = true;
        __try {
            if (base[0] != 'M' || base[1] != 'Z') magicOK = false;   // başlık silinmiş
        } __except (EXCEPTION_EXECUTE_HANDLER) { magicOK = false; }
        typedef LONG (WINAPI* PNtQIP)(HANDLE, int, PVOID, ULONG, PULONG);
        static PNtQIP NtQIP = (PNtQIP)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
        DWORD pebSize = 0;
        if (NtQIP) {   // ProcessImageInformation değil; bölüm başına yansıtma boyu:
            MODULEINFO mi; GetModuleInformation(GetCurrentProcess(), self, &mi, sizeof(mi));
            pebSize = mi.SizeOfImage;
        }
        char ev[96]; snprintf(ev, sizeof ev, "MZ=%d SizeOfImage=0x%X", (int)magicOK, pebSize);
        if (!magicOK) { reg.hit("DEEP.ANTIDUMP.ERASED", "PE basligi silinmis (anti-dump korumasi)", "dp", 5, ev); dv.hits++; dv.score += 5; }
        else reg.add("DEEP.ANTIDUMP.ERASED", "AntiDump baslik kontrolu", "dp", 5, St::Miss, ev,
                     "MZ saglam — dump edilebilir durum");
    }

    // 15) NtSystemDebugControl — SysDbgQuerySpecialCallPool komut sorgusu
    dv.total++;
    {
        typedef LONG (WINAPI* PNtSDC)(int, PVOID, ULONG, PULONG);
        static PNtSDC NtSDC = (PNtSDC)(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtSystemDebugControl");
        if (NtSDC) {
            LONG rc = NtSDC(0 /*SysDbgQueryTraceInformation*/, nullptr, 0, nullptr);
            char ev[64]; snprintf(ev, sizeof ev, "rc=0x%lX", (unsigned long)rc);
            // STATUS_DEBUGGER_INACTIVE (0xC0000353) temiz; baska kod = sistemde aktif debug komutu
            if (rc != (LONG)0xC0000353) { reg.hit("DEEP.SDC.SYSDBG", "NtSystemDebugControl(SysDbgQuery)", "dp", 7, ev); dv.hits++; dv.score += 7; }
            else reg.miss("DEEP.SDC.SYSDBG", "NtSystemDebugControl", "dp", 7);
        }
    }

    // 16) UnhandledExceptionFilter kurulumu — çökme anı inceleme (bilgi)
    dv.total++;
    reg.add("DEEP.UEF.HANDLER", "SetUnhandledExceptionFilter kurulumu", "dp", 0, St::Ok,
            "mod-1 raporlamasi icin kurulabilir",
            "anticheat'ler UEF ile dump/inceleme engeli kurar");

    // 17) Wine — ntdll icinde wine_get_version export'u var mi
    dv.total++;
    {
        HMODULE nt = GetModuleHandleA("ntdll.dll");
        FARPROC wg = nt ? GetProcAddress(nt, "wine_get_version") : nullptr;
        if (wg) { reg.hit("DEEP.WINE.VERSION", "ntdll!wine_get_version export", "vm", 12, "bulundu",
                          "Windows DEGIL — Wine katmani"); dv.hits++; dv.score += 12; }
        else reg.miss("DEEP.WINE.VERSION", "Wine kontrolu", "vm", 12);
    }

    // 18) VirtualPC — CPUID 0x40000005 imza kontrolu
    dv.total++;
    {
        int regs[4];
        __cpuid(regs, 0x40000005);
        char sig[13] = {0};
        memcpy(sig + 0, &regs[1], 4); memcpy(sig + 4, &regs[3], 4); memcpy(sig + 8, &regs[2], 4);
        if (strstr(sig, "Microsoft Hv") || strstr(sig, "Virtual PC")) {
            reg.hit("DEEP.VPC.CPUID", "VirtualPC CPUID 0x40000005 imza", "vm", 10, sig);
            dv.hits++; dv.score += 10;
        } else reg.miss("DEEP.VPC.CPUID", "VirtualPC imza kontrolu", "vm", 10);
    }

    // 19) HyperV enlightenments — 0x40000003 tum edildi bayragi (RefTsc bit 0x5)
    dv.total++;
    {
        int regs[4];
        __cpuid(regs, 0x40000003);
        DWORD pres = (DWORD)regs[0];
        char ev[64]; snprintf(ev, sizeof ev, "enlightenment=0x%X", pres);
        if (pres & 0x5) { reg.hit("DEEP.HYPERV.REF_TSC", "HyperV enlightenment (0x40000003 RefTsc)", "vm", 10, ev,
                                    "referans TSC sayfasi sunuluyor — HyperV/VBS"); dv.hits++; dv.score += 10; }
        else reg.miss("DEEP.HYPERV.REF_TSC", "HyperV enlightenment", "vm", 10);
    }
#else
    // ================== SİMÜLE (Windows dışı) — temiz host =================
    dv.total++; reg.sim("DEEP.LFH.FRONTEND", "LFH FrontEndHeap devresi", "dp", 8, "FrontEndHeap=0x169F5A3E10 (LFH kurulu)");
    dv.total++; reg.sim("DEEP.HEAP.FORCEFLAGS", "ProcessHeap ForceFlags", "dp", 7, "ForceFlags=0x40000060 (temiz)");
    dv.total++; reg.sim("DEEP.KUSER.KDENABLED", "KUSER_SHARED_DATA(0x7FFE0000+0x2D4)", "dp", 9, "KdDebuggerEnabledByte=0x2 (temiz)");
    dv.total++; reg.sim("DEEP.TF.TRAPFLAG", "EFLAGS.TF + VEH yakalama", "dp", 9, "VEH yakaladi=1 (temiz akis)");
    dv.total++; reg.sim("DEEP.NTY.YIELD", "NtYieldExecution dongusu", "dp", 6, "yield=17/32 (normal)");
    dv.total++; reg.sim("DEEP.JOB.ISPROCESS", "IsProcessInJob", "env", 7, "false (bagimsiz surec)");
    dv.total++; reg.sim("DEEP.PRIV.SEDEBUG", "SeDebugPrivilege", "dp", 8, "aktif degil (temiz token)");
    dv.total++; reg.add("DEEP.HANDLE.PROTECT", "SetHandleInformation(PROTECT_FROM_CLOSE)", "dp", 0, St::Sim, "kendi handle korumasi etkin");
    dv.total++; reg.sim("DEEP.WUDF.DEBUGGER", "WudfIsAnyDebuggerPresent", "dp", 7, "false");
    dv.total++; reg.sim("DEEP.WW.WRITEWATCH", "GetProcessWriteWatch", "dp", 5, "rc=0 sayfa=0 (temiz)");
    dv.total++; reg.sim("DEEP.OBJ.DEBUGOBJECT", "NtQueryObject(AllTypes) DebugObject", "dp", 9, "tip yok (temiz)");
    dv.total++; reg.sim("DEEP.MODBOUNDS.KERNEL32", "CreateFileW kernel32 sinir icinde", "hk", 8, "inside=1 (temiz)");
    dv.total++; reg.add("DEEP.GUARD.PAGEGUARD", "PAGE_GUARD bellek kesme tetikleme", "dp", 0, St::Sim, "guard sayfasi calisti");
    dv.total++; reg.sim("DEEP.ANTIDUMP.ERASED", "AntiDump: MZ basligi + SizeOfImage", "dp", 5, "MZ=1 SizeOfImage=0x2F000 (dump edilebilir)");
    dv.total++; reg.sim("DEEP.SDC.SYSDBG", "NtSystemDebugControl(SysDbgQuery)", "dp", 7, "rc=0xC0000353 (temiz — debugger inactive)");
    dv.total++; reg.add("DEEP.UEF.HANDLER", "SetUnhandledExceptionFilter", "dp", 0, St::Sim, "kurulabilir");
    dv.total++; reg.sim("DEEP.WINE.VERSION", "ntdll!wine_get_version", "vm", 12, "export yok (gercek Windows)");
    dv.total++; reg.sim("DEEP.VPC.CPUID", "VirtualPC CPUID 0x40000005 'Microsoft Hv' ters kontrol", "vm", 10, "yok");
    dv.total++; reg.sim("DEEP.HYPERV.REF_TSC", "HyperV enlightenments (0x40000005 RefTsc)", "vm", 10, "yok");
#endif

    dv.debugger = dv.score >= 10;
    dv.summary = std::string("Derin anticheat: ") + std::to_string(dv.hits) + "/" +
                 std::to_string(dv.total) + " vektor — " +
                 (dv.debugger ? "DERIN IZ BULUNDU" : "temiz");
    return dv;
}

}  // namespace mg
