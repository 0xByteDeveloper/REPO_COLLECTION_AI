// hata ayıklama: kabuk provasını adım adım izle
#include "vmd/vmrealpc.h"
#include <cstdio>
#include <cstring>
#include <vector>

// shellrun.cpp iç yapılarına erişim için tekrar derlemek yerine raporu incele
int main() {
    const wchar_t* kPath = L"\\Registry\\Machine\\HARDWARE\\DESCRIPTION\\System\\BIOS";
    const wchar_t* kName = L"SystemBiosVersion";
    const wchar_t* kData = L"Dell Inc.";
    auto S = vmd::realpc::guestfix_build_regshell(0x25, 0x117, 0x19, kPath, kName, kData);
    auto R = vmd::realpc::shellrun_rehearse(S, 0x25, 0x117, 0x19, false);
    std::printf("ok=%d nCalls=%d nSyscall=%d error='%s'\n", R.ok ? 1 : 0, R.nCalls,
                R.nSyscall, R.error);
    std::printf("retTo=%llX rspEntry=%llX rspExit=%llX parity=%d callee=%d\n",
                (unsigned long long)R.retTo, (unsigned long long)R.rspEntry,
                (unsigned long long)R.rspExit, R.parityOk ? 1 : 0,
                R.calleeSavedOk ? 1 : 0);
    for (int i = 0; i < R.nCalls && i < 8; ++i)
        std::printf("call[%d] ssn=0x%X name=%s path=%s val=%s data=%s\n", i,
                    R.calls[i].ssn, R.calls[i].name, R.calls[i].keyPath,
                    R.calls[i].valueName, R.calls[i].valueData);
    // ilk 160 baytı dök
    for (size_t i = 0; i < 160 && i < S.bytes.size(); ++i) {
        std::printf("%02X ", S.bytes[i]);
        if ((i & 15) == 15) std::printf("\n");
    }
    std::printf("\n");
    return 0;
}
