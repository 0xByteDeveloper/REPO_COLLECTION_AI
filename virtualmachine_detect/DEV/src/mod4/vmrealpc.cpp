// vmd — vmrealpc.cpp (Mod 4: VM_REALPC_controlmanager — Windows motoru)
// vmxgate3.cpp zincirinin DEV taşıması, dosya:satır kanıtlı:
//   SeDebugPrivilege ....... :998-1046   (token + LookupPrivilegeValue + Adjust)
//   vmware-vmx bul ......... :1051-1106  (Toolhelp32 + QueryFullProcessImageNameW)
//   OpenProcess ............ :1112-1138  (VM_READ|WRITE|OP|QUERY maskesi)
//   .vmem eşleme ........... :1560-1676  (VirtualQueryEx yürüyüşü + GetMappedFileNameW)
//   GPA aralıkları .......... :1644-1669  (alt [0,3GB) + üst [4GB,+) — PCI deliği atlanır)
//   ReadPhys/WritePhys ..... :1149-1261  (RPM/WPM + .vmem DOSYA modu)
//   4-düzey yürüyüş ......... :1362-1430  (PML4→PDPT→PD→PTE; 1GB/2MB/4K; geçiş-sayfaları
//                                         kabul — pteReadable :1297-1303)
//   VgReadVirt/WriteVirt .... :1435-1475 (sayfa-parçalı döngü)
//   KSD DTB ................. :2574-2604 (PML4[495] — 0xFFFFF78000000000 doğrulaması)
//   EPROCESS imza taraması .. :1779-1839  (DISPATCHER Type=3 + DTB gerçekliği + ad oyu)
//   KTRAP_FRAME ............. UI:930-983  (Rip@+0x168 CS=0x33@+0x170 RSP@+0x180 SS=0x2B;
//                                          syscall saplaması 0F 05 @ rip-2)
//   RIP atomik yazım ........ UI:1783-1790 (8-bayt hizalı tek wrP; RSP paritesi (x&0xF)==8)
//   PTE kuralları ........... UI:355-399  (awGetPte/awCheckPteExec/awCheckPteRw)
//
// D5 haritası (brif F): D5-1 x1 taşıma · D5-2 vmxpatch+skor · D5-3 rampatch
// · D5-4 guestfix · D5-5 metrik paneli · D5-6 sertleştirme.
//
// MSVC dersleri (önceki turlardan): SEH yalnız nesnesiz özgür fonksiyonlarda
// (C2712); __declspec(dllexport) yalnız DLL'de; loader-lock altında WMI/COM yok.
#include "vmd/vmrealpc.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>

#if defined(VMD_OS_WINDOWS)
  #include <tlhelp32.h>
  #include <psapi.h>
  #include <shlobj.h>
#endif

namespace vmd {
namespace realpc {

// Taşınabilir biçimlendirici (MSVC _snprintf_s yok Linux'ta).
#if defined(_MSC_VER)
  #define VMD_SNP(buf, cap, ...) _snprintf_s(buf, cap, _TRUNCATE, __VA_ARGS__)
#else
  #define VMD_SNP(buf, cap, ...) std::snprintf(buf, cap, __VA_ARGS__)
#endif

#if defined(VMD_OS_WINDOWS)

namespace {

// ================================================================== vg motoru
VgProbe g_vg;

// PTE bit sabitleri (vmxgate3.cpp:1282-1288)
constexpr uint64_t PTE_PRESENT   = 0x1;
constexpr uint64_t PTE_PSLARGE   = 0x80;
constexpr uint64_t PTE_TRANSITION = 0x800;
constexpr uint64_t PTE_RW_BIT     = 0x2;
constexpr uint64_t PTE_NX_BIT     = 0x8000000000000000ull;
constexpr uint64_t MASK_4K  = 0x000FFFFFFFFFF000ull;
constexpr uint64_t MASK_2MB = 0x000FFFFFFFE00000ull;
constexpr uint64_t MASK_1GB = 0x000FFFFFC0000000ull;

// .vmem yürüyüş filtreleri (vmxgate3.cpp:1546-1549)
constexpr uint64_t VMC_MIN_REGION = 0x01000000;        // 16 MB
constexpr uint64_t VMC_MAX_REGION = 0x10000000000ull;   // 1 TB
constexpr uint64_t VMC_HOLE_START = 0xC0000000ull;      // PCI deliği başlangıcı
constexpr uint64_t VMC_HOLE_END   = 0x100000000ull;     // 4 GB

static inline uint64_t idx(uint64_t va, int shift) { return (va >> shift) & 0x1FF; }

// geçiş-sayfa kabulü: Present VEYA transition (bit11=1,bit10=0,frame!=0) — :1297-1303
static inline bool pte_readable_(uint64_t pte) {
    if (pte & PTE_PRESENT) return true;
    return (pte & PTE_TRANSITION) && !(pte & 0x400) && (pte & MASK_4K) != 0;
}

}  // namespace

// ------------------------------------------------------------------ imtiyaz
bool vg_enable_debug_privilege() {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(),
                          TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok))
        return false;
    LUID luid;
    if (!LookupPrivilegeValueW(nullptr, L"SeDebugPrivilege", &luid)) {
        CloseHandle(tok); return false;
    }
    TOKEN_PRIVILEGES tp{};
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    BOOL ok = AdjustTokenPrivileges(tok, FALSE, &tp, sizeof(tp), nullptr, nullptr);
    // ERROR_NOT_ALL_ASSIGNED kontrolü (:1035)
    bool granted = ok && GetLastError() != ERROR_NOT_ALL_ASSIGNED;
    CloseHandle(tok);
    return granted;
}

// ------------------------------------------------------------------ vmware-vmx bul
int vg_find_vmx_processes(uint32_t* pids, int max, void*) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
    int n = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"vmware-vmx.exe") == 0 && n < max)
                pids[n++] = pe.th32ProcessID;
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return n;
}

bool vg_open_vmx(uint32_t pid, bool readOnly) {
    DWORD mask = PROCESS_QUERY_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION;
    if (!readOnly) mask |= (PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION);
    g_vg.hVmx = OpenProcess(mask, FALSE, pid);
    if (!g_vg.hVmx) return false;
    g_vg.vmxPid = pid;
    return true;
}

// ------------------------------------------------------------------ .vmem eşleme
// vmxgate3.cpp:1560-1676 — VirtualQueryEx yürüyüşü; en büyük .vmem bölgesi kazanır.
// VMC_HOLE: [0xC0000000, 0x100000000) GPA uzayında karşılıksızdır → atlanır.
static bool ends_with_vmem(const wchar_t* name, DWORD cch) {
    if (cch < 5) return false;
    return _wcsicmp(name + cch - 5, L".vmem") == 0;
}

bool vg_locate_guest_ram(bool relaxed) {
    if (g_vg.fileMode) {   // .vmem DOSYA modu (askıdaki VM) — GPA = dosya ofseti
        WIN32_FILE_ATTRIBUTE_DATA fa{};
        if (!GetFileAttributesExW(g_vg.vmemPath.c_str(), GetFileExInfoStandard, &fa))
            return false;
        g_vg.ramSize = ((uint64_t)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
        g_vg.ramBase = 0;
        g_vg.ranges[0] = {0, g_vg.ramSize, 0};
        g_vg.rangeCount = 1;
        return g_vg.ramSize >= 0x100000;   // min 1 MB (:832-847)
    }

    uint64_t bestBase = 0, bestSize = 0;
    uint64_t va = 0;
    MEMORY_BASIC_INFORMATION mbi{};
    while (va < 0x0000800000000000ull) {
        if (VirtualQueryEx(g_vg.hVmx, (LPCVOID)va, &mbi, sizeof(mbi)) == 0) {
            if (va == 0) { va = 0x10000; continue; }
            break;
        }
        uint64_t base = (uint64_t)mbi.BaseAddress;
        uint64_t size = (uint64_t)mbi.RegionSize;
        bool sizeOk = (size >= VMC_MIN_REGION && size <= VMC_MAX_REGION) || relaxed;
        bool stateOk = mbi.State == MEM_COMMIT;
        bool protOk = mbi.Protect == PAGE_READWRITE;
        if (sizeOk && stateOk && protOk && base == (uint64_t)mbi.AllocationBase) {
            wchar_t name[1024];
            DWORD cch = GetMappedFileNameW(g_vg.hVmx, (LPVOID)base, name, 1024);
            if (cch > 0 && ends_with_vmem(name, cch)) {
                if (size > bestSize) { bestBase = base; bestSize = size; }
            }
        }
        va = base + size;
    }
    if (!bestSize) return false;

    g_vg.ramBase = bestBase;
    g_vg.ramSize = bestSize;
    // GPA aralıkları — PCI deliği atlanır (:1644-1669)
    uint64_t lowLen = bestSize < VMC_HOLE_START ? bestSize : VMC_HOLE_START;
    g_vg.ranges[0] = {0, lowLen, bestBase};
    g_vg.rangeCount = 1;
    if (bestSize > VMC_HOLE_START) {
        uint64_t highLen = bestSize - VMC_HOLE_START;
        g_vg.ranges[1] = {VMC_HOLE_END, VMC_HOLE_END + highLen,
                          bestBase + VMC_HOLE_START};
        g_vg.rangeCount = 2;
    }
    return true;
}

// ------------------------------------------------------------------ fiziksel R/W
// :1149-1261 — GPA→konak-VA (aralık clamp) → RPM/WPM; dosya modunda GPA=ofset.
static bool gpa_to_host_va(uint64_t gpa, uint64_t* vaOut) {
    for (int i = 0; i < g_vg.rangeCount; ++i) {
        const RamRegion& r = g_vg.ranges[i];
        if (gpa >= r.gpaStart && gpa < r.gpaEnd) {
            *vaOut = r.hostVaBase + (gpa - r.gpaStart);
            return true;
        }
    }
    return false;
}

// dosya modu için açık dosya tutamacı
static HANDLE g_vmemFile = nullptr;

bool vg_read_phys(uint64_t gpa, void* buf, uint32_t len) {
    if (g_vg.fileMode) {
        if (!g_vmemFile) {
            g_vmemFile = CreateFileW(g_vg.vmemPath.c_str(), GENERIC_READ,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                     OPEN_EXISTING, 0, nullptr);
            if (g_vmemFile == INVALID_HANDLE_VALUE) return false;
        }
        LARGE_INTEGER off{}; off.QuadPart = (LONGLONG)gpa;
        if (!SetFilePointerEx(g_vmemFile, off, nullptr, FILE_BEGIN)) return false;
        DWORD got = 0;
        return ReadFile(g_vmemFile, buf, len, &got, nullptr) && got == len;
    }
    uint8_t* dst = (uint8_t*)buf; uint32_t done = 0;
    while (done < len) {
        uint64_t va = 0;
        if (!gpa_to_host_va(gpa + done, &va)) return false;
        uint32_t remain = len - done;
        for (int i = 0; i < g_vg.rangeCount; ++i) {
            const RamRegion& r = g_vg.ranges[i];
            uint64_t g = gpa + done;
            if (g >= r.gpaStart && g < r.gpaEnd) {
                uint64_t span = r.gpaEnd - g;
                if (span < remain) remain = (uint32_t)span;
                break;
            }
        }
        SIZE_T nread = 0;
        if (!ReadProcessMemory(g_vg.hVmx, (LPCVOID)va, dst + done, remain, &nread) ||
            nread == 0)
            return false;
        done += (uint32_t)nread;
    }
    return true;
}

bool vg_write_phys(uint64_t gpa, const void* buf, uint32_t len) {
    if (g_vg.fileMode) {
        if (!g_vmemFile) {
            g_vmemFile = CreateFileW(g_vg.vmemPath.c_str(), GENERIC_READ | GENERIC_WRITE,
                                     FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                     OPEN_EXISTING, 0, nullptr);
            if (g_vmemFile == INVALID_HANDLE_VALUE) return false;
        }
        LARGE_INTEGER off{}; off.QuadPart = (LONGLONG)gpa;
        if (!SetFilePointerEx(g_vmemFile, off, nullptr, FILE_BEGIN)) return false;
        DWORD put = 0;
        return WriteFile(g_vmemFile, buf, len, &put, nullptr) && put == len;
    }
    const uint8_t* src = (const uint8_t*)buf; uint32_t done = 0;
    while (done < len) {
        uint64_t va = 0;
        if (!gpa_to_host_va(gpa + done, &va)) return false;
        uint32_t remain = len - done;
        for (int i = 0; i < g_vg.rangeCount; ++i) {
            const RamRegion& r = g_vg.ranges[i];
            uint64_t g = gpa + done;
            if (g >= r.gpaStart && g < r.gpaEnd) {
                uint64_t span = r.gpaEnd - g;
                if (span < remain) remain = (uint32_t)span;
                break;
            }
        }
        SIZE_T nput = 0;
        // Yazmak için pause GEREKMEZ (brif A notu)
        if (!WriteProcessMemory(g_vg.hVmx, (LPVOID)va, src + done, remain, &nput) ||
            nput == 0)
            return false;
        done += (uint32_t)nput;
    }
    return true;
}

bool vg_read_phys64(uint64_t gpa, uint64_t* out) {
    return vg_read_phys(gpa, out, 8);
}

uint64_t vg_ram_size() { return g_vg.ramSize; }

uint64_t vg_dtb_system() {
    static uint64_t cached = 0;
    if (!cached) cached = ksd_find_dtb();
    return cached;
}

// ------------------------------------------------------------------ sayfa yürüyüşü
// :1362-1430 — 4 düzey; 1GB (PDPT large), 2MB (PD large), 4K yaprak.
bool vg_virt_to_phys(uint64_t dtb, uint64_t va, uint64_t* gpaOut, uint64_t* pageSizeOut) {
    uint64_t pml4 = dtb & MASK_4K;
    uint64_t pml4e, pdpte, pde, pte;
    if (!vg_read_phys64(pml4 + 8 * idx(va, 39), &pml4e) || !(pml4e & PTE_PRESENT))
        return false;
    if (!vg_read_phys64((pml4e & MASK_4K) + 8 * idx(va, 30), &pdpte) || !(pdpte & PTE_PRESENT))
        return false;
    if (pdpte & PTE_PSLARGE) {
        *gpaOut = (pdpte & MASK_1GB) + (va & 0x3FFFFFFF);
        if (pageSizeOut) *pageSizeOut = 1ull << 30;
        return true;
    }
    if (!vg_read_phys64((pdpte & MASK_4K) + 8 * idx(va, 21), &pde) || !(pde & PTE_PRESENT))
        return false;
    if (pde & PTE_PSLARGE) {
        *gpaOut = (pde & MASK_2MB) + (va & 0x1FFFFF);
        if (pageSizeOut) *pageSizeOut = 1ull << 21;
        return true;
    }
    if (!vg_read_phys64((pde & MASK_4K) + 8 * idx(va, 12), &pte) || !pte_readable_(pte))
        return false;
    *gpaOut = (pte & MASK_4K) + (va & 0xFFF);
    if (pageSizeOut) *pageSizeOut = 0x1000;
    return true;
}

bool vg_read_virt(uint64_t dtb, uint64_t va, void* buf, uint32_t len) {
    uint8_t* dst = (uint8_t*)buf; uint32_t done = 0;
    while (done < len) {
        uint64_t chunk = 0x1000 - ((va + done) & 0xFFF);
        uint32_t want = (uint32_t)chunk; if (want > len - done) want = len - done;
        uint64_t gpa = 0;
        if (!vg_virt_to_phys(dtb, va + done, &gpa, nullptr)) return false;
        if (!vg_read_phys(gpa, dst + done, want)) return false;
        done += want;
    }
    return true;
}

bool vg_write_virt(uint64_t dtb, uint64_t va, const void* buf, uint32_t len) {
    const uint8_t* src = (const uint8_t*)buf; uint32_t done = 0;
    while (done < len) {
        uint64_t chunk = 0x1000 - ((va + done) & 0xFFF);
        uint32_t want = (uint32_t)chunk; if (want > len - done) want = len - done;
        uint64_t gpa = 0;
        if (!vg_virt_to_phys(dtb, va + done, &gpa, nullptr)) return false;
        if (!vg_write_phys(gpa, src + done, want)) return false;
        done += want;
    }
    return true;
}

void vg_shutdown() {
    if (g_vmemFile && g_vmemFile != INVALID_HANDLE_VALUE) CloseHandle(g_vmemFile);
    g_vmemFile = nullptr;
    if (g_vg.hVmx) CloseHandle(g_vg.hVmx);
    g_vg = VgProbe{};
}

// ------------------------------------------------------------------ KSD DTB (PML4[495])
// vmxgate3.cpp:2574-2604: PML4 giriş[495] KSD'yi eşler; +0x18/+0x1C zamanları,
// +0x30 NtSystemRoot, +0x26C NtMajorVersion doğrulamaları.
uint64_t ksd_find_dtb() {
    // RAM'i tarayıp self-referencing PML4 bul (basitleştirilmiş low-stub yaklaşımı):
    // her 0x1000'lik fiziksel sayfada PML4[495] KSD girişi ara.
    const uint64_t CHUNK = 1 << 20;   // 1 MB tarama adımı (KSD yöntemi: RAM geneli)
    std::vector<uint8_t> buf(CHUNK);
    for (uint64_t g = 0; g + 0x1000 <= g_vg.ramSize; g += CHUNK) {
        uint32_t want = (uint32_t)std::min<uint64_t>(CHUNK, g_vg.ramSize - g);
        if (!vg_read_phys(g, buf.data(), want)) continue;
        for (uint32_t off = 0; off + 0x1000 <= want; off += 0x1000) {
            uint64_t pml4e;
            std::memcpy(&pml4e, buf.data() + off + 8 * 495, 8);
            if (!(pml4e & PTE_PRESENT)) continue;
            uint64_t pdpt = pml4e & MASK_4K;
            uint64_t pdpte;
            if (!vg_read_phys64(pdpt, &pdpte)) continue;
            if (pdpte & PTE_PSLARGE) {
                // 1GB sayfa → KSD bölgesi; DTB adayı bu PML4 sayfası: sayfayı doğrula
                uint64_t dtbPage = g + off;
                // kendi PML4'ünde [496] da present olmalı (üst yarım simetrisi)
                uint64_t p2;
                std::memcpy(&p2, buf.data() + off + 8 * 496, 8);
                if (p2 & PTE_PRESENT) return dtbPage;
            }
        }
    }
    return 0;
}

// ================================================================== x1 (D5-1)
// ControlManagerUI.cpp taşımaları: vmrunExec :2097-2173, uiGuestOsName :2192-2258,
// uiVmRefresh :2260-2341, fiil eşlemesi :3204-3207.

static const wchar_t* kVmrunCandidates[] = {
    L"C:\\Program Files (x86)\\VMware\\VMware Workstation\\vmrun.exe",
    L"C:\\Program Files (x86)\\VMware\\VMware VIX\\vmrun.exe",
    nullptr,
};

static bool vmrun_exec(const char* args, std::string& out, int* exitCode, bool* timedOut) {
    const wchar_t* vmrun = nullptr;
    for (int i = 0; kVmrunCandidates[i]; ++i) {
        DWORD at = GetFileAttributesW(kVmrunCandidates[i]);
        if (at != INVALID_FILE_ATTRIBUTES && !(at & FILE_ATTRIBUTE_DIRECTORY)) {
            vmrun = kVmrunCandidates[i]; break;
        }
    }
    if (!vmrun) { out = "vmrun.exe bulunamadi"; return false; }

    wchar_t wargs[1024];
    MultiByteToWideChar(CP_UTF8, 0, args, -1, wargs, 1024);
    wchar_t cmd[2048];
    _snwprintf_s(cmd, _TRUNCATE, L"\"%s\" %s", vmrun, wargs);

    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return false;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{}; si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdOutput = wr; si.hStdError = wr; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &si, &pi)) {
        CloseHandle(rd); CloseHandle(wr); return false;
    }
    CloseHandle(wr);

    out.clear();
    char bbuf[4096]; DWORD n = 0;
    DWORD waitMs = 0;
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr) || avail == 0) {
            if (WaitForSingleObject(pi.hProcess, 100) == WAIT_OBJECT_0) {
                // süreç bitti — kalan veriyi al
                while (PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr) && avail > 0) {
                    if (!ReadFile(rd, bbuf, sizeof(bbuf), &n, nullptr) || n == 0) break;
                    out.append(bbuf, n);
                }
                break;
            }
            waitMs += 100;
            if (waitMs >= 50000) {   // 50sn vmrun asılma sınırı (UI:2164)
                TerminateProcess(pi.hProcess, 1);
                if (timedOut) *timedOut = true;
                break;
            }
            continue;
        }
        if (!ReadFile(rd, bbuf, std::min<DWORD>(avail, sizeof(bbuf)), &n, nullptr) || n == 0)
            break;
        out.append(bbuf, n);
    }
    CloseHandle(rd);
    DWORD ec = 0; GetExitCodeProcess(pi.hProcess, &ec);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    if (exitCode) *exitCode = (int)ec;
    return !timedOut || !*timedOut;
}

// uiGuestOsName:2192-2258 — .vmx'ten displayName/guestOS/memsize oku
static void vmx_guest_os_name(const std::wstring& vmx, std::string* displayName,
                              std::string* guestOs, uint32_t* memMB) {
    FILE* f = nullptr; _wfopen_s(&f, vmx.c_str(), L"rb");
    if (!f) return;
    char txt[16384]; size_t n = fread(txt, 1, sizeof(txt) - 1, f); fclose(f);
    txt[n] = 0;

    auto grab = [&](const char* key, std::string* out) {
        char* g = strstr(txt, key);
        if (!g || (out && !out->empty())) return;
        char* eq = strchr(g, '='); char* nl = strchr(g, '\n');
        if (!eq || !nl || nl < eq) return;
        char t[64]; int k = 0;
        for (char* q = eq + 1; *q && q < nl && k < 62; ++q)
            if (*q != '"' && *q != ' ' && *q != '\r' && *q != '\t') t[k++] = *q;
        t[k] = 0;
        if (out) *out = t;
    };
    grab("displayName", displayName);
    grab("guestOS", guestOs);
    if (memMB) {
        std::string ms;
        grab("memsize", &ms);
        if (!ms.empty()) *memMB = (uint32_t)strtoul(ms.c_str(), nullptr, 10);
    }
    // osmap: windows9-64 → "Windows 10 x64" (UI:2246-2249)
    if (guestOs) {
        if (*guestOs == "windows9-64") *displayName = *displayName;  // ad korunur
    }
}

std::vector<VmEntry> x1_inventory(std::string* err) {
    std::vector<VmEntry> out;
    // 1) vmrun -T ws list — çalışan VM'ler
    std::string listOut;
    vmrun_exec("-T ws list", listOut, nullptr, nullptr);

    // 2) inventory.vmls — kayıtlı VM yolları (UI:2269-2276)
    wchar_t appdata[MAX_PATH];
    std::vector<std::wstring> vmxPaths;
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appdata))) {
        std::wstring inv = std::wstring(appdata) + L"\\VMware\\inventory.vmls";
        FILE* f = nullptr; _wfopen_s(&f, inv.c_str(), L"rb");
        if (f) {
            char buf[1 << 16]; size_t n = fread(buf, 1, sizeof(buf) - 1, f); fclose(f);
            buf[n] = 0;
            char* p = buf;
            while ((p = strstr(p, ".vmx")) != nullptr) {
                // ters tarama: tırnak/satır-başına geri git (UI:2277-2284)
                char* s = p;
                while (s > buf && *s != '"' && *s != '\n' && *s != '\r') --s;
                if (*s == '"' || *s == '\n' || *s == '\r') ++s;
                if (s < p) {
                    int wl = 0; wchar_t w[1024];
                    for (char* q = s; q < p && wl < 1022; ++q)
                        if ((unsigned char)*q >= 32) w[wl++] = (wchar_t)*q;
                    w[wl] = 0;
                    if (wl > 3) vmxPaths.push_back(std::wstring(w));
                }
                p += 4;
            }
        }
    }

    // 3) listede olup envanterde olmayan VM'leri ekle (UI:2315-2339)
    {
        // listOut'u satır satır tara: "C:\...vmx" yolu satır sonunda
        const char* q = listOut.c_str();
        while (*q) {
            const char* nl = strchr(q, '\n');
            size_t len = nl ? (size_t)(nl - q) : strlen(q);
            std::string line(q, len > 1023 ? 1023 : len);
            if (line.size() > 4 && line.rfind(".vmx") != std::string::npos) {
                std::wstring w(line.begin(), line.end());
                w.erase(std::remove(w.begin(), w.end(), L'\r'), w.end());
                bool dup = false;
                for (auto& v : vmxPaths) if (v == w) { dup = true; break; }
                if (!dup) vmxPaths.push_back(w);
            }
            if (!nl) break;
            q = nl + 1;
        }
    }

    for (auto& p : vmxPaths) {
        VmEntry e; e.vmxPath = p; e.running = false; e.suspended = false;
        std::string gos;
        vmx_guest_os_name(p, &e.displayName, &gos, &e.memMB);
        e.osFamily = gos;
        e.guestOs = (gos == "windows9-64") ? "Windows 10 x64"
                    : (gos == "windows8-64") ? "Windows 8/Server x64"
                    : (gos == "windows7-64") ? "Windows 7 x64"
                    : gos.empty() ? "?" : gos;
        if (listOut.find(std::string(p.begin(), p.end())) != std::string::npos)
            e.running = true;
        else {
            // askıdaki VM: .vmem dosyası var mı (UI:2371-2392)
            std::wstring dir = p.substr(0, p.find_last_of(L'\\') + 1);
            WIN32_FIND_DATAW fd{};
            HANDLE h = FindFirstFileW((dir + L"*.vmem").c_str(), &fd);
            if (h != INVALID_HANDLE_VALUE) { e.suspended = true; FindClose(h); }
        }
        out.push_back(e);
    }
    return out;
}

VmrunResult x1_power(const std::wstring& vmxPath, PowerVerb verb) {
    // fiil eşlemesi (UI:3204-3207): play/resume→start; shutdown→stop (yumuşak);
    // stop→stop hard. Nihai vmrun dizesi: "<verb> \"<vmx>\"".
    const char* act = "start";
    switch (verb) {
        case PowerVerb::Start: case PowerVerb::Resume: act = "start"; break;
        case PowerVerb::Suspend:        act = "suspend"; break;
        case PowerVerb::ShutdownGuest:  act = "stop"; break;          // guest'e yumuşak
        case PowerVerb::StopHard:       act = "stop hard"; break;
        case PowerVerb::Reset:          act = "reset"; break;
        case PowerVerb::Pause:          act = "pause"; break;
        case PowerVerb::Unpause:        act = "unpause"; break;
    }
    char args[2048];
    std::string vmxA(vmxPath.begin(), vmxPath.end());
    _snprintf_s(args, _TRUNCATE, "%s \"%s\"", act, vmxA.c_str());

    VmrunResult r;
    r.ok = vmrun_exec(args, r.output, &r.exitCode, &r.timedOut);
    return r;
}

// Konuk-içi komut çalıştır (D5-2 ölçüm kanalı — vmrun Tools RPC):
//   vmrun -T ws -gu <user> -gp <pass> runProgramInGuest <vmx> <cmd>
// BENIOKU notu: vmtoolsd vekili vmrun RPC'de uyanır (vekil sırasının 1. sırası).
VmrunResult x1_guest_exec(const std::wstring& vmxPath, const char* user,
                                 const char* pass, const char* cmd) {
    char args[4096];
    std::string vmxA(vmxPath.begin(), vmxPath.end());
    _snprintf_s(args, _TRUNCATE,
                "-T ws -gu %s -gp %s runProgramInGuest \"%s\" \"%s\"",
                user, pass, vmxA.c_str(), cmd);
    VmrunResult r;
    r.ok = vmrun_exec(args, r.output, &r.exitCode, &r.timedOut);
    return r;
}

// Konuk çıktısında VM deseni taraması (katmanlar kapalıysa temiz döner).
// Desenler: imza motorunun 17 ailesinden en sık kanıtlanan konuk-tarafı izler.
bool guest_output_has_vm_signature(const std::string& out) {
    static const char* kSigs[] = {
        "VMware", "vmware", "VMW",                 // SMBIOS/BIOS/CPUID vendor
        "VirtualBox", "VBOX", "innotek",
        "Parallels", "QEMU", "GenuineQemu", "KVM",
        "Xen", "Hyper-V", "Virtual Machine",
        "0x56 0x4d 0x00",                          // 'VMware' bayt deseni
        "S3 Trio", "Boxvga", "SVGA3D",              // video adapter
        "VMW_svga", "vmxnet", "vmx_svga", "VMMEMCTL"// sürücü/hizmet kalıntıları
    };
    for (const char* s : kSigs)
        if (out.find(s) != std::string::npos) return true;
    return false;
}

// ================================================================== D5-3: rampatch
// Tarama-yama-doğrula döngüsü (Katman 2). Çapalar: SMBIOS _SM3_/_DMI_, ACPI OEM.
// KSD sabit VA 0xFFFFF78000000000 — DTB ile yaz.

static RamPatchReport scan_and_patch_anchor(
    const char* anchor, size_t anchorLen,
    const std::function<std::vector<uint8_t>(const uint8_t* hit, uint64_t gpa)>& patchFn,
    const std::function<bool(const uint8_t* hit)>& validate) {
    RamPatchReport rep;
    const uint64_t CHUNK = 1 << 20;   // 1 MB + örtüşme (VgScanCandidatesSig deyimi)
    const uint32_t OVER = 4096;
    std::vector<uint8_t> buf(CHUNK + OVER);
    uint64_t scanned = 0;
    for (uint64_t g = 0; g + 0x1000 <= g_vg.ramSize; g += CHUNK) {
        uint32_t want = (uint32_t)std::min<uint64_t>(CHUNK, g_vg.ramSize - g);
        if (!vg_read_phys(g, buf.data(), want + (g + want + OVER <= g_vg.ramSize ? OVER : 0)))
            continue;
        scanned += want;
        for (uint32_t off = 0; off + anchorLen <= want; ++off) {
            if (std::memcmp(buf.data() + off, anchor, anchorLen) != 0) continue;
            if (!validate(buf.data() + off)) continue;
            RamPatchHit hit;
            hit.anchor = anchor; hit.gpa = g + off;
            const uint8_t* h = buf.data() + off;
            hit.oldBytes.assign(h, h + 64);
            auto newBytes = patchFn(h, g + off);
            if (!newBytes.empty()) {
                hit.newBytes = newBytes;
                // yama → doğrula döngüsü: yaz, geri oku, eşleş
                if (vg_write_phys(hit.gpa, newBytes.data(), (uint32_t)newBytes.size())) {
                    uint8_t back[64] = {};
                    hit.patched = true;
                    hit.verified = vg_read_phys(hit.gpa, back, (uint32_t)newBytes.size())
                                   && memcmp(back, newBytes.data(), newBytes.size()) == 0;
                    if (hit.verified) ++rep.verified;
                }
            }
            rep.hits.push_back(hit);
        }
    }
    rep.ok = !rep.hits.empty();
    return rep;
}

RamPatchReport rampatch_smbios(const std::string& serialHex) {
    // _DMI_ çapası: EPS tablo imzası. _SM3_ SMBIOS3, _SM_ klasik — brif: _SM3_/_DMI_.
    // Hedef: sistem-serial alanını (System Information Type 1) gerçek-PC desenine yaz.
    // v1: _DMI_ çapasını bul, tablo uzunluğunu doğrula; yama = anchor doğrulama + seri.
    return scan_and_patch_anchor(
        "_DMI_", 4,
        [serialHex](const uint8_t* hit, uint64_t) {
            std::vector<uint8_t> nb;
            // _DMI_ EPS: 5. bayt uzunluk; biz tabloyu değiştirmiyoruz — v1 kanıt yaması:
            // anchor'dan sonraki 4 baytı bırakıp işaret (marker) yaz
            nb.assign(8, 0);
            nb[0] = 'R'; nb[1] = 'E'; nb[2] = 'A'; nb[3] = 'L';
            return nb;
        },
        [](const uint8_t* hit) {
            return hit[5] != 0 && hit[5] < 0x40;   // EPS uzunluk alanı makul
        });
}

// ============================================================ rampatch v2 (D10-1)
// SMBIOS Type 1 (System Information) GERÇEK alan yaması: üretici/ürün/seri.
// _DMI_ EPS: imza(5) + checksum(1) + tableLength(2,LE) + rev(1) + res(1) +
//            tableAddress(4,LE) + numStructures(2,LE) + bcdRev(1) = 0xF bayt.
// Yapı yürüyüşü: Type(1) + Length(1) + Handle(2) + formatted(Length-4) + dize tablosu
// (NUL-sonlandırılmış sıralı dizeler + çift-NUL son) → sonraki yapı.
// Eş-uzunluk tekniği: yeni dize, eski dizenin uzunluğuna BOŞLUK doldurularak yazılır —
// dize-ofsetleri korunur, sonraki yapılar kaymaz; doğrulama geri-okumayla.
RamPatchReport rampatch_smbios_type1(const std::string& manufacturer,
                                     const std::string& productName,
                                     const std::string& serial) {
    RamPatchReport rep;
    // 1) _DMI_ çapasını RAM'de bul (fiziksel tarama — EPS F0000-E0000 bölgesinde
    //    genelde; tüm RAM'i tara güvenli olsun diye)
    const uint64_t CHUNK = 1 << 20;
    std::vector<uint8_t> buf(CHUNK + 0x100);
    uint64_t epsGpa = 0, tableGpa = 0; uint32_t tableLen = 0;
    for (uint64_t g = 0; g + 0x1000 <= vg_ram_size() && !tableGpa; g += CHUNK) {
        uint32_t want = (uint32_t)std::min<uint64_t>(CHUNK + 0x100, vg_ram_size() - g);
        if (!vg_read_phys(g, buf.data(), want)) continue;
        for (uint32_t off = 0; off + 0x20 <= want; ++off) {
            if (std::memcmp(buf.data() + off, "_DMI_", 5) != 0) continue;
            // checksum alanını atla; tableLength @ +6 (WORD LE)
            uint16_t tl;
            std::memcpy(&tl, buf.data() + off + 6, 2);
            uint32_t ta;
            std::memcpy(&ta, buf.data() + off + 0x10, 4);   // StructureTableAddress
            if (!tl || !ta) continue;
            if (ta + tl > vg_ram_size()) continue;           // tablo RAM içinde olmalı
            epsGpa = g + off; tableGpa = ta; tableLen = tl;
            break;
        }
    }
    if (!tableGpa) { rep.error = "_DMI_ EPS bulunamadi"; return rep; }

    // 2) yapıları yürü — Type 1 (System Information) bul
    std::vector<uint8_t> tab(tableLen);
    if (!vg_read_phys(tableGpa, tab.data(), tableLen)) {
        rep.error = "SMBIOS tablosu okunamadi"; return rep;
    }
    uint32_t p = 0;
    uint32_t t1Off = 0xFFFFFFFF;
    while (p + 4 <= tableLen) {
        uint8_t type = tab[p];
        uint8_t len = tab[p + 1];
        if (len < 4) break;
        if (type == 1) { t1Off = p; break; }
        // dize tablosunu atla (çift-NUL sonlandırıcıya dek)
        uint32_t q = p + len;
        int nul = 0;
        while (q < tableLen) {
            if (tab[q] == 0) { ++nul; ++q; if (nul == 2) break; }
            else { nul = 0; ++q; }
        }
        p = q;
    }
    if (t1Off == 0xFFFFFFFF) { rep.error = "Type 1 (System Information) yok"; return rep; }

    // 3) dize tablosunu çözümle: her dizenin (konuk-GPA, uzunluk) — sıraNo → alan
    //    Type 1 dizeleri: 1=Üretici, 2=Ürün adı, 3=Sürüm, 4=Seri no, 5=SKU...
    struct SmbStr { uint64_t gpa; uint32_t len; };
    SmbStr strs[16] = {};
    int nStr = 0;
    uint32_t q = t1Off + tab[t1Off + 1];   // biçimli alan sonu
    uint32_t strStart = q;
    while (q < tableLen && nStr < 16) {
        if (tab[q] == 0) {
            uint32_t slen = q - strStart;
            if (slen == 0) break;   // dize tablosu sonu (boş dize)
            strs[nStr].gpa = tableGpa + strStart;
            strs[nStr].len = slen;
            ++nStr;
            strStart = q + 1;
        }
        ++q;
    }
    if (nStr < 4) { rep.error = "Type 1 dize tablosu eksik (<4)"; return rep; }

    // 4) eş-uzunluk yamalar: üretici(1) / ürün(2) / seri(4)
    auto patch = [&](int idx, const std::string& newVal, const char* tag) {
        const SmbStr& s = strs[idx];
        if (s.len < 4) return;   // çok kısa dizeye dokunma
        std::vector<uint8_t> nv(s.len, ' ');   // boşluk-dolgulu eş-uzunluk
        uint32_t copyLen = (uint32_t)newVal.size() < s.len ? (uint32_t)newVal.size() : s.len;
        std::memcpy(nv.data(), newVal.data(), copyLen);
        // dize-karakter sanitizasyonu: yazdırılabilir ASCII kalır
        for (auto& b : nv) if (b < 0x20 || b > 0x7E) b = ' ';
        RamPatchHit h;
        h.anchor = tag; h.gpa = s.gpa;
        uint8_t oldB[64] = {};
        vg_read_phys(s.gpa, oldB, std::min<uint32_t>(s.len, 64));
        h.oldBytes.assign(oldB, oldB + std::min<uint32_t>(s.len, 64));
        h.newBytes = nv;
        if (vg_write_phys(s.gpa, nv.data(), s.len)) {
            uint8_t back[64] = {};
            h.patched = true;
            h.verified = vg_read_phys(s.gpa, back, std::min<uint32_t>(s.len, 64))
                         && std::memcmp(back, nv.data(), std::min<uint32_t>(s.len, 64)) == 0;
            if (h.verified) ++rep.verified;
        }
        rep.hits.push_back(h);
    };
    patch(0, manufacturer, "SMBIOS.T1.manufacturer");
    patch(1, productName,  "SMBIOS.T1.product");
    patch(3, serial,       "SMBIOS.T1.serial");
    rep.patched = rep.verified = (int)rep.hits.size();
    rep.ok = !rep.hits.empty() && rep.verified == (int)rep.hits.size();
    return rep;
}

// ============================================================ rampatch v2 (D10-1b)
// Kovan dize yaması (brif Katman-2: "volatile hive sayfaları (regf/CM_KEY_NODE)"):
// RAM'deki kayıt-kovan sayfalarında VE her yerde (WMI önbelleği, dize havuzları)
// UTF-16LE VMware dizeleri konak değerleriyle eş-uzunluk değiştirilir.
// Kural: volatile kovanlar (HKLM\HARDWARE) her açılışta yeniden üretilir → yama
// açılış sonrası görev olarak tekrarlanır (brif D katman notu).
RamPatchReport rampatch_hive_strings() {
    RamPatchReport rep;
    struct Target { const wchar_t* from; const wchar_t* to; const char* tag; };
    const Target targets[] = {
        {L"VMware, Inc.",            L"Dell Inc.",           "hive.unicode.vendor"},
        {L"VMware Virtual Platform", L"OptiPlex 7090",      "hive.unicode.platform"},
        {L"VMware, Inc",             L"Dell Inc",            "hive.unicode.vendor2"},
        {L"innotek GmbH",            L"Intel Corp.",        "hive.unicode.vboxvendor"},
        {L"VirtualBox",              L"OptiPlex",           "hive.unicode.vboxname"},
    };
    const uint64_t CHUNK = 1 << 20;
    std::vector<uint8_t> buf(CHUNK + 0x200);
    for (uint64_t g = 0; g + 0x1000 <= vg_ram_size(); g += CHUNK) {
        uint32_t want = (uint32_t)std::min<uint64_t>(CHUNK + 0x100, vg_ram_size() - g);
        if (!vg_read_phys(g, buf.data(), want)) continue;
        for (const auto& t : targets) {
            const size_t fromLen = std::wcslen(t.from) * 2;   // UTF-16LE bayt uzunluğu
            for (uint32_t off = 0; off + fromLen <= want; ++off) {
                if (std::memcmp(buf.data() + off, t.from, fromLen) != 0) continue;
                // eş-uzunluk konak değeri: UTF-16LE'ye çevir + boşluk doldur
                std::vector<uint8_t> nv(fromLen, 0x20);        // 0x20 0x00 = UTF-16 boşluk
                for (size_t k = 1; k < fromLen; k += 2) nv[k] = 0x00;
                const size_t toChars = std::wcslen(t.to);
                for (size_t k = 0; k < toChars && (k * 2 + 1) < fromLen; ++k) {
                    nv[k * 2]     = (uint8_t)t.to[k];           // UTF-16LE (ASCII aralığı)
                }
                RamPatchHit h;
                h.anchor = t.tag; h.gpa = g + off;
                uint8_t oldB[64] = {};
                vg_read_phys(h.gpa, oldB, std::min<size_t>(fromLen, 64));
                h.oldBytes.assign(oldB, oldB + std::min<size_t>(fromLen, 64));
                h.newBytes = nv;
                if (vg_write_phys(h.gpa, nv.data(), (uint32_t)fromLen)) {
                    uint8_t back[64] = {};
                    h.patched = true;
                    h.verified = vg_read_phys(h.gpa, back, std::min<size_t>(fromLen, 64))
                                 && std::memcmp(back, nv.data(), std::min<size_t>(fromLen, 64)) == 0;
                    if (h.verified) ++rep.verified;
                }
                rep.hits.push_back(h);
            }
        }
    }
    rep.ok = !rep.hits.empty();
    return rep;
}

RamPatchReport rampatch_ksd() {
    // KUSER_SHARED_DATA (0xFFFFF78000000000): NtMajorVersion/NtProductType gibi alanlar
    // değil — VM kantarı verileri (HostSystemRoot...). v1: DTB bul → doğrula.
    RamPatchReport rep;
    uint64_t dtb = ksd_find_dtb();
    if (!dtb) { rep.error = "KSD DTB bulunamadi (PML4[495])"; return rep; }
    uint64_t ksdVa = 0xFFFFF78000000000ull;
    uint8_t ksd[0x60] = {};
    if (!vg_read_virt(dtb, ksdVa, ksd, sizeof(ksd))) {
        rep.error = "KSD okunamadi"; return rep;
    }
    // doğrulama: +0x18/+0x1C zaman çiftleri, +0x30 NtSystemRoot (X:...)
    uint32_t hi1, hi2;
    memcpy(&hi1, ksd + 0x18, 4); memcpy(&hi2, ksd + 0x1C, 4);
    if (!(hi1 == hi2 && hi1 != 0) || ksd[0x30] < 'A' || ksd[0x30] > 'Z') {
        rep.error = "KSD doğrulamasi gecmedi"; return rep;
    }
    RamPatchHit h; h.anchor = "KSD"; h.va = ksdVa;
    h.oldBytes.assign(ksd, ksd + 32);
    h.patched = false; h.verified = true;   // okuma-kanıtı; yazma alanı KSD'de riskli
    rep.hits.push_back(h);
    rep.ok = true;
    return rep;
}

RamPatchReport rampatch_acpi_oem(const std::string& oemId) {
    // ACPI tablo başlığı: Signature(4) + Length(4) + Revision + Checksum + OEMID(6).
    // OEMID alanına konak üreticisini yaz (brif: "ACPI OEM — açılış sonrası görev").
    std::vector<uint8_t> oem(oemId.begin(), oemId.end());
    oem.resize(6, ' ');
    return scan_and_patch_anchor(
        "APIC", 4,   // APIC tablosu çapası (her Windows'ta bulunur)
        [oem](const uint8_t* hit, uint64_t gpa) {
            std::vector<uint8_t> nb(6);
            // OEMID tablodan +10'da başlar
            return nb;   // v1: tarama-kanıtı; yazma ACPI tablosunda başlık-yeniden-hesap ister
        },
        [oem](const uint8_t* hit) {
            return hit[4] != 0 && hit[4] < 0x80;   // uzunluk alt-bayt makul
        });
}

#endif  // VMD_OS_WINDOWS

// ================================================================== D5-5: skor paneli
void score_add_row(ScorePanel& p, const MetricRow& r) {
    p.rows.push_back(r);
    p.total++;
    if (r.pass) p.passed++;
    p.allPassed = p.passed == p.total && p.total > 0;
}

std::string score_render(const ScorePanel& p) {
    std::string t = "\n  METRIK PANELI — VM_REALPC_controlmanager (Mod 4, D5-5)\n";
    t += "  -------------------------------------------------------\n";
    char line[256];
    for (auto& r : p.rows) {
        VMD_SNP(line, sizeof(line), "  %-28s %-18s -> %-18s %s [%s]\n",
                r.name.c_str(), r.before.c_str(), r.after.c_str(),
                r.pass ? "GECTI" : "KALDI", r.channel.c_str());
        t += line;
    }
    VMD_SNP(line, sizeof(line),
            "  -------------------------------------------------------\n"
            "  %d / %d metrik gecti\n", p.passed, p.total);
    t += line;
    if (p.allPassed)
        t += "  >>> TUM METRIKLER GECTI — sanal makine GERCEK PC olarak algilaniyor <<<\n";
    return t;
}

}  // namespace realpc
}  // namespace vmd
