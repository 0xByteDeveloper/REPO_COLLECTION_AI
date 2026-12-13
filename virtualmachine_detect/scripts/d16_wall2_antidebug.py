#!/usr/bin/env python3
# d16_wall2_antidebug.py — wall2.cpp Anti-Debug Core'a D16 klasikleri:
#   (5) donanım kesme noktaları — GetThreadContext(CONTEXT_DEBUG_REGISTERS):
#       Dr0..Dr3 nonzero = x64dbg/Frida HWBP (VMP deseni; temiz süreçte sıfır)
#   (6) çekirdek hata-ayıklayıcı — NtQuerySystemInformation(
#       SystemKernelDebuggerInformation=0x23): KdDebuggerNotPresent=0 → KD'li önyükleme
p = '/home/z/my-project/download/DEV/src/wall/wall2.cpp'
s = open(p, encoding='utf-8').read()

anchor = '''    // (4) 0xCC giriş taraması (loader.cc:2113-2127).'''
insertion = '''    // (5) D16: donanım kesme noktaları — DR0..Dr3/DR7. x64dbg'ın HWBP'ı ve
    // Frida-tracing debug kayıtlarına yazma yapar; temiz süreçte hepsi sıfırdır
    // (VMP antidebug setinin klasik parçası — parti bulgularıyla çapraz kanıtlı).
    {
        CONTEXT ctx;
        std::memset(&ctx, 0, sizeof(ctx));
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (GetThreadContext(GetCurrentThread(), &ctx)) {
            if (ctx.Dr0 || ctx.Dr1 || ctx.Dr2 || ctx.Dr3 || (ctx.Dr7 & 0xFFull) != 0)
                return true;   // kurulu HWBP yok et — hata ayıklanıyor
        }
    }

    // (6) D16: çekirdek hata-ayıklayıcı — NtQSI(SystemKernelDebuggerInformation).
    //     KdDebuggerNotPresent=0 (veya KdDebuggerEnabled=1): /debug önyükleme —
    //     inceleme laboratuvarının klasik işareti; VMP ve pafish'in ortak kanalı.
    {
        typedef long (WINAPI *pNtQSI)(unsigned long, void*, unsigned long, unsigned long*);
        static pNtQSI ntqsi = []() -> pNtQSI {
            const HMODULE nt = GetModuleHandleA("ntdll.dll");
            return nt ? (pNtQSI)GetProcAddress(nt, "NtQuerySystemInformation") : nullptr;
        }();
        if (ntqsi) {
            struct { unsigned char KdDebuggerEnabled, KdDebuggerNotPresent; } kd = {0, 0};
            if (ntqsi(0x23 /*SystemKernelDebuggerInformation*/, &kd, sizeof(kd), nullptr) == 0) {
                if (kd.KdDebuggerNotPresent == 0 || kd.KdDebuggerEnabled != 0)
                    return true;
            }
        }
    }

''' + anchor
assert anchor in s, '0xCC anchor yok'
s = s.replace(anchor, insertion, 1)
open(p, 'w', encoding='utf-8').write(s)
print('wall2.cpp: D16 HWBP + KD eklendi')
