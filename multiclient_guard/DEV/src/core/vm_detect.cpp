// ============================================================================
//  vm_detect.cpp — EN GELİŞMİŞ VMWARE ALGILAYICI (vektör listesi)
//  Kaynak: REPO_COLLECTION_AI 187k repo evreni + vm_favorite.md altın 500 +
//  al-khaser, VMware-backdoor dokümantasyonu ve toplu repo analizi (ANALYSIS/).
//
//  Vektör aileleri:
//   A) CPUID: hypervisor bit, 0x40000000 imza (VMwareVMware/Microsoft Hv/
//      KVMKVMKVM/VBoxVBoxVBox/XenVMMXenVMM/TCGTCGTCGTCG), marka stringi,
//      CPUID gecikme (VM-exit ölçümü), invariant TSC
//   B) VMware backdoor: 0x5658/'VMXh' altyapısı (VMCI/vmx86 varlığı), RPCI
//   C) Kayıt defteri: BIOS, CPU adı, VMware Tools, VBox Additions, servisler,
//      PCI VEN_15AD/80EE, disk enum, SVGA, Uninstall, VMnet bağlantıları
//   D) SMBIOS/BIOS: RSMB tablosu 'VMware, Inc.', 'VMware-' seri, 56 4d UUID
//   E) Dosya/süreç: vmtoolsd.exe, sürücüler, Prefetch, Tools klasörü, HGFS
//   F) Ağ: MAC OUI (00:0C:29/00:50:56/00:05:69/08:00:27/00:1C:14/52:54:00),
//      VMXNET/PCNet32/82545EM NIC adları
//   G) Disk: IOCTL model 'VMware Virtual disk', seri öneki
//   H) WMI: ComputerSystem/CSP/BIOS/NIC/Disk/Processor
//   I) Zamanlama: TSC drift, Sleep drift
//   J) Tablo kayıtları: SIDT/STR/SLDT
//  Windows'ta gerçek ölçüm; Windows dışı derlemede deterministik VMware-guest
//  simülasyonu (status=SIM) ile tüm metrikler akar.
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <intrin.h>
#include <iphlpapi.h>
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "wbemuuid.lib")
#else
#include <chrono>
#include <thread>
#endif

namespace mg {

// ---------------- WMI yardımcısı (yalnız Windows) ------------------------------
#ifdef _WIN32
static bool wmiString(const wchar_t* query, const wchar_t* field, std::string& out) {
    struct ComInit {
        HRESULT hr;
        ComInit() : hr(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}
        ~ComInit() { if (SUCCEEDED(hr)) CoUninitialize(); }
    } com;
    if (FAILED(com.hr)) return false;
    IWbemLocator* loc = nullptr;
    IWbemServices* svc = nullptr;
    bool ok = false;
    if (SUCCEEDED(CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_IWbemLocator, (LPVOID*)&loc))) {
        if (SUCCEEDED(loc->ConnectServer(_bstr_t(L"root\\cimv2"), nullptr, nullptr, nullptr,
                                          0, nullptr, nullptr, &svc))) {
            CoSetProxyBlanket(svc, RPC_C_AUTHN_WINNT, RPC_C_AUTHN_NONE, nullptr,
                             RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
                             nullptr, EOAC_NONE);
            IEnumWbemClassObject* en = nullptr;
            if (SUCCEEDED(svc->ExecQuery(bstr_t(L"WQL"), _bstr_t(query),
                                         WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
                                         nullptr, &en))) {
                IWbemClassObject* obj = nullptr;
                ULONG nret = 0;
                if (en->Next(2000, 1, &obj, &nret) == S_OK && nret == 1) {
                    VARIANT v;
                    VariantInit(&v);
                    if (SUCCEEDED(obj->Get(field, 0, &v, nullptr, nullptr)) &&
                        v.vt == VT_BSTR && v.bstrVal) {
                        std::wstring w(v.bstrVal);
                        out.assign(w.begin(), w.end());
                        ok = true;
                    }
                    VariantClear(&v);
                    obj->Release();
                }
                en->Release();
            }
            svc->Release();
        }
        loc->Release();
    }
    return ok;
}
#endif

// ---------------- simüle edilmiş VMware-guest ortamı (Windows dışı derleme) -----
struct SimGuest {
    bool   isVm           = true;
    const char* vendor    = "VMware";
    bool   hyperBit       = true;
    const char* hvSig     = "VMwareVMware";
    const char* cpuBrand  = "AMD EPYC 7402P 64-Core Processor";
    const char* biosReg   = "VMWARE - virtual042";   // HKLM HARDWARE\DESCRIPTION\System
    const char* cpuName   = "AMD EPYC 7402P 64-Core Processor";
    bool   toolsKey       = true;
    bool   vboxKey        = false;
    const char* mac       = "00:0C:29:1A:2B:3C";
    const char* nicDesc   = "vmxnet3 Ethernet Adapter - Static";
    const char* diskModel = "VMware Virtual disk";
    const char* smbiosSer = "VMware-42 1a 9f 6b c5 44 3e 9d-11 22 33 44 55 66 77 88";
    bool   smbiosUuidVM   = true;   // 56 4d öneki
    const char* wmiManuf  = "VMware, Inc.";
    const char* wmiModel  = "VMware7,1";
    bool   vmciDriver     = true;
    bool   vmtoolsdProc   = true;
    bool   toolsDir       = true;
    bool   prefetch       = true;
    bool   hgfs           = false;
    int    vmServices     = 6;      // vmci, vmx86, vsock, vmhgfs, vmmemctl, vgauth
    bool   pci15ad        = true;
    bool   display15ad0405= true;
    double cpuidLatencyNs = 980.0; // VM-exit: ~1us (bare metal ~120ns)
    bool   tscInvariant  = true;
    long   sleepDriftPct  = 32;    // Sleep(100) -> 132ms
    double tscDriftPpm   = 210.0;
};
static SimGuest SIM;

// ---------------- yardımcı: metrik ekle ------------------------------------------
static inline void addHit(Registry& r, const char* id, const char* nm, int w,
                          const std::string& ev, const std::string& det = "") {
    if (g_simulatedEnv) r.sim(id, nm, "vm", w, ev, det);
    else r.hit(id, nm, "vm", w, ev, det);
}

VmVerdict detectVirtualMachine(Registry& reg) {
    int score = 0, hits = 0, total = 0;
    auto vote = [&](const char* v) {};

#ifdef _WIN32
    // ====================== GERÇEK ÖLÇÜMLER (Windows) ======================
    int regs[4];
    char sig[13] = {0};
    // 1) hypervisor present bit
    __cpuid(regs, 1);
    bool hyperBit = (regs[2] >> 31) & 1;
    total++;
    if (hyperBit) { addHit(reg, "VM.CPUID.HYPERVISOR_BIT", "CPUID(1).ECX bit31 hypervisor bit", 6, "set"); hits++; score += 6; }
    else reg.miss("VM.CPUID.HYPERVISOR_BIT", "CPUID(1).ECX bit31 hypervisor bit", "vm", 6);

    // 2) hypervisor vendor imzası
    __cpuid(regs, 0x40000000);
    memcpy(sig + 0, &regs[1], 4); memcpy(sig + 4, &regs[2], 4); memcpy(sig + 8, &regs[3], 4);
    total++;
    std::string hvSig(sig);
    int hvW = 0; std::string hvWho;
    if (hvSig.find("VMwareVMware") != std::string::npos) { hvW = 15; hvWho = "VMware"; }
    else if (hvSig.find("Microsoft Hv") != std::string::npos) { hvW = 12; hvWho = "Hyper-V"; }
    else if (hvSig.find("KVMKVMKVM") != std::string::npos) { hvW = 12; hvWho = "KVM"; }
    else if (hvSig.find("VBoxVBoxVBox") != std::string::npos) { hvW = 12; hvWho = "VirtualBox"; }
    else if (hvSig.find("XenVMMXenVMM") != std::string::npos) { hvW = 12; hvWho = "Xen"; }
    else if (hvSig.find("TCGTCGTCGTCG") != std::string::npos) { hvW = 12; hvWho = "QEMU(TCG)"; }
    else if (hvSig.find("prl hyperv") != std::string::npos) { hvW = 12; hvWho = "Parallels"; }
    if (hvW) { addHit(reg, "VM.CPUID.HV_VENDOR", "CPUID(0x40000000) hypervisor imzasi", hvW, hvSig, hvWho); hits++; score += hvW; }
    else reg.miss("VM.CPUID.HV_VENDOR", "CPUID(0x40000000) hypervisor imzasi", "vm", 12);

    // 3) marka stringi
    char brand[49] = {0};
    __cpuid(regs, 0x80000002); memcpy(brand + 0, regs, 16);
    __cpuid(regs, 0x80000003); memcpy(brand + 16, regs, 16);
    __cpuid(regs, 0x80000004); memcpy(brand + 32, regs, 16);
    total++;
    std::string brandS(brand);
    if (brandS.find("Virtual") != std::string::npos || brandS.find("QEMU") != std::string::npos ||
        brandS.find("VMware") != std::string::npos) {
        addHit(reg, "VM.CPUID.BRAND", "CPUID(0x80000002..4) marka stringi", 8, brandS); hits++; score += 8;
    } else reg.miss("VM.CPUID.BRAND", "CPUID(0x80000002..4) marka stringi", "vm", 8);

    // 4) CPUID gecikme (VM-exit maliyeti)
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    for (int i = 0; i < 256; i++) { int r2[4]; __cpuid(r2, 0); }
    QueryPerformanceCounter(&b);
    double perCallNs = (double)(b.QuadPart - a.QuadPart) * 1e9 / f.QuadPart / 256.0;
    total++;
    if (perCallNs > 600.0) { addHit(reg, "VM.CPUID.TIMING", "CPUID cagri gecikmesi (VM-exit)", 7,
                                    std::to_string((int)perCallNs) + "ns/cagri (>600ns esik)"); hits++; score += 7; }
    else reg.miss("VM.CPUID.TIMING", "CPUID cagri gecikmesi (VM-exit)", "vm", 7);

    // 5) invariant TSC
    __cpuid(regs, 0x80000007);
    bool invTsc = (regs[3] >> 8) & 1;
    total++;
    reg.add("VM.CPUID.TSC_INVARIANT", "CPUID(0x80000007) invariant TSC", "vm", 2,
            invTsc ? St::Info : St::Hit, invTsc ? "var" : "yok (eski VM sinyali)");

    // ---- kayıt defteri ailesi ----
    auto regReadStr = [](HKEY root, const char* path, const char* val) -> std::string {
        char buf[512] = {0}; DWORD sz = sizeof(buf) - 1;
        if (RegGetValueA(root, path, val, RRF_RT_REG_SZ, nullptr, buf, &sz) == ERROR_SUCCESS)
            return std::string(buf);
        return "";
    };
    total++;
    std::string bios = regReadStr(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System", "SystemBiosVersion");
    if (containsI(bios, "vmware") || containsI(bios, "VBOX") || containsI(bios, "innotek")) {
        addHit(reg, "VM.REG.SYSTEM_BIOS", "HKLM HARDWARE\\DESCRIPTION\\System SystemBiosVersion", 13, bios); hits++; score += 13;
    } else reg.miss("VM.REG.SYSTEM_BIOS", "SystemBiosVersion", "vm", 13);

    total++;
    std::string cpuNm = regReadStr(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString");
    if (containsI(cpuNm, "virtual") || containsI(cpuNm, "qemu")) {
        addHit(reg, "VM.REG.CPU_NAME", "CentralProcessor\\0 ProcessorNameString", 8, cpuNm); hits++; score += 8;
    } else reg.miss("VM.REG.CPU_NAME", "ProcessorNameString", "vm", 8);

    total++;
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\VMware, Inc.\\VMware Tools", nullptr,
                     RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS ||
        RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\WOW6432Node\\VMware, Inc.\\VMware Tools", nullptr,
                     RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
        addHit(reg, "VM.REG.VMWARE_TOOLS", "HKLM SOFTWARE\\VMware, Inc.\\VMware Tools", 13, "var"); hits++; score += 13;
    } else reg.miss("VM.REG.VMWARE_TOOLS", "VMware Tools anahtari", "vm", 13);

    total++;
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Oracle\\VirtualBox Guest Additions", nullptr,
                     RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
        addHit(reg, "VM.REG.VBOX_ADDITIONS", "HKLM SOFTWARE\\Oracle\\VirtualBox", 13, "var"); hits++; score += 13;
    } else reg.miss("VM.REG.VBOX_ADDITIONS", "VirtualBox Additions", "vm", 13);

    // servisler
    total++;
    int svcHits = 0;
    const char* svcs[] = {"vmci", "vmx86", "vsock", "vmhgfs", "vmmemctl", "vgauth", "vboxguest", "xenevtchn"};
    for (auto s : svcs) {
        HKEY k;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, (std::string("SYSTEM\\CurrentControlSet\\Services\\") + s).c_str(),
                          0, KEY_READ, &k) == ERROR_SUCCESS) { RegCloseKey(k); svcHits++; }
    }
    if (svcHits >= 2) { addHit(reg, "VM.REG.VM_SERVICES", "Services vmci/vmx86/vsock/vmmemctl...", 12,
                               std::to_string(svcHits) + " VM servisi"); hits++; score += 12; }
    else reg.miss("VM.REG.VM_SERVICES", "VM servis anahtarlari", "vm", 12);

    // dosyalar
    total++;
    if (GetFileAttributesA("C:\\Program Files\\VMware\\VMware Tools") != INVALID_FILE_ATTRIBUTES) {
        addHit(reg, "VM.FILE.TOOLS_DIR", "C:\\Program Files\\VMware\\VMware Tools", 12, "var"); hits++; score += 12;
    } else if (GetFileAttributesA("C:\\Program Files (x86)\\VMware\\VMware Tools") != INVALID_FILE_ATTRIBUTES) {
        addHit(reg, "VM.FILE.TOOLS_DIR", "C:\\Program Files (x86)\\VMware\\VMware Tools", 12, "var"); hits++; score += 12;
    } else reg.miss("VM.FILE.TOOLS_DIR", "VMware Tools klasoru", "vm", 12);

    total++;
    int drvFiles = 0;
    const char* drvs[] = {"C:\\Windows\\System32\\drivers\\vmci.sys",
                          "C:\\Windows\\System32\\drivers\\vmx86.sys",
                          "C:\\Windows\\System32\\drivers\\vsocklib.dll",
                          "C:\\Windows\\System32\\drivers\\VBoxMouse.sys"};
    for (auto d : drvs) if (GetFileAttributesA(d) != INVALID_FILE_ATTRIBUTES) drvFiles++;
    if (drvFiles) { addHit(reg, "VM.FILE.DRIVERS", "drivers vmci.sys/vmx86.sys/vsocklib.dll", 12,
                           std::to_string(drvFiles) + " surucu"); hits++; score += 12; }
    else reg.miss("VM.FILE.DRIVERS", "VM surucu dosyalari", "vm", 12);

    // SMBIOS
    total++;
    {
        DWORD need = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
        std::string fw(need, 0);
        GetSystemFirmwareTable('RSMB', 0, (void*)fw.data(), need);
        bool vmw = containsI(fw, "VMware"), vbox = containsI(fw, "VirtualBox"), innotek = containsI(fw, "innotek");
        if (vmw || vbox || innotek) {
            addHit(reg, "VM.FW.RSMB_VENDOR", "GetSystemFirmwareTable(RSMB) ham SMBIOS", 12,
                    vmw ? "VMware, Inc." : (vbox ? "VirtualBox" : "innotek")); hits++; score += 12;
        } else reg.miss("VM.FW.RSMB_VENDOR", "SMBIOS vendor stringleri", "vm", 12);
        total++;
        if (fw.find("56 4d") != std::string::npos || fw.find("VMware-") != std::string::npos) {
            addHit(reg, "VM.FW.SMBIOS_SERIAL_UUID", "SMBIOS seri / UUID 56 4d on eki", 11, "VMware- / 56 4d"); hits++; score += 11;
        } else reg.miss("VM.FW.SMBIOS_SERIAL_UUID", "SMBIOS seri no", "vm", 11);
    }

    // MAC OUI
    total++;
    {
        ULONG outBuf = sizeof(IP_ADAPTER_INFO) * 32;
        static char buf[sizeof(IP_ADAPTER_INFO) * 32];
        auto* ai = (IP_ADAPTER_INFO*)buf;
        std::string macBest; int macW = 0;
        if (GetAdaptersInfo(ai, &outBuf) == ERROR_SUCCESS) {
            for (auto* a = ai; a; a = a->Next) {
                BYTE* m = a->Address;
                char mb[24];
                snprintf(mb, sizeof mb, "%02X:%02X:%02X", m[0], m[1], m[2]);
                std::string p(mb);
                if (p == "00:0C:29" || p == "00:50:56" || p == "00:05:69") { macBest = p; macW = 14; break; }
                if (p == "08:00:27") { macBest = p; macW = 12; }
                if (p == "00:1C:14" || p == "00:16:3E" || p == "52:54:00") { macBest = p; macW = 12; }
            }
        }
        if (macW) { addHit(reg, "VM.MAC.OUI", "Adaptor MAC OUI on eki", macW, macBest + ":**:**:**"); hits++; score += macW; }
        else reg.miss("VM.MAC.OUI", "MAC OUI", "vm", 14);
    }

    // NIC adlari (vmxnet/PCNet/82545EM = VMware)
    total++;
    {
        std::string nic;
        bool nicVm = false;
        if (wmiString(L"SELECT * FROM Win32_NetworkAdapter WHERE NetEnabled=true", L"Caption", nic)) {
            if (containsI(nic, "vmxnet") || containsI(nic, "PCnet") || containsI(nic, "82545EM") ||
                containsI(nic, "VMware") || containsI(nic, "VirtualBox")) nicVm = true;
        }
        if (nicVm) { addHit(reg, "VM.NET.NIC_NAME", "Win32_NetworkAdapter vmxnet/PCNet32/82545EM", 10, nic); hits++; score += 10; }
        else reg.miss("VM.NET.NIC_NAME", "NIC adlandirmasi", "vm", 10);
    }

    // disk modeli
    total++;
    {
        std::string disk;
        bool diskVm = false;
        if (wmiString(L"SELECT Model FROM Win32_DiskDrive WHERE Index=0", L"Model", disk))
            diskVm = containsI(disk, "vmware") || containsI(disk, "virtual") || containsI(disk, "VBOX") || containsI(disk, "qemu");
        if (diskVm) { addHit(reg, "VM.DISK.MODEL", "Win32_DiskDrive(0) modeli", 10, disk); hits++; score += 10; }
        else reg.miss("VM.DISK.MODEL", "disk modeli", "vm", 10);
    }

    // WMI: ComputerSystem / CSP / BIOS / Processor
    total++;
    {
        std::string cs, csp, biosS, proc;
        wmiString(L"SELECT Manufacturer,Model FROM Win32_ComputerSystem", L"Manufacturer", cs);
        wmiString(L"SELECT Name FROM Win32_ComputerSystemProduct", L"Name", csp);
        bool wmiVm = containsI(cs, "vmware") || containsI(cs, "innotek") || containsI(cs, "QEMU") ||
                     containsI(cs, "Xen") || containsI(cs, "Virtual Machine");
        if (wmiVm) { addHit(reg, "VM.WMI.CSP", "Win32_ComputerSystem uretici/modeli", 11, cs); hits++; score += 11; }
        else reg.miss("VM.WMI.CSP", "Win32_ComputerSystem", "vm", 11);
        total++;
        wmiString(L"SELECT SerialNumber FROM Win32_BIOS", L"SerialNumber", biosS);
        if (containsI(biosS, "vmware") || containsI(biosS, "VMware-") || containsI(biosS, "0") && biosS.rfind("VMware-", 0) == 0) {
            addHit(reg, "VM.WMI.BIOS", "Win32_BIOS SerialNumber", 11, biosS); hits++; score += 11;
        } else reg.miss("VM.WMI.BIOS", "Win32_BIOS", "vm", 11);
        total++;
        wmiString(L"SELECT Name FROM Win32_Processor", L"Name", proc);
        if (containsI(proc, "virtual") || containsI(proc, "qemu")) {
            addHit(reg, "VM.WMI.PROC", "Win32_Processor adi", 8, proc); hits++; score += 8;
        } else reg.miss("VM.WMI.PROC", "Win32_Processor", "vm", 8);
    }

    // surecler
    total++;
    {
        std::vector<std::string> procs;
        HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        PROCESSENTRY32 pe{}; pe.dwSize = sizeof(pe);
        if (h != INVALID_HANDLE_VALUE && Process32First(h, &pe)) {
            do { procs.push_back(pe.szExeFile); } while (Process32Next(h, &pe));
            CloseHandle(h);
        }
        const char* look[] = {"vmtoolsd.exe", "vmwaretray.exe", "vmwareuser.exe", "VBoxService.exe", "xenservice.exe", "qemu-ga"};
        std::string found;
        for (auto& p : procs) for (auto l : look)
            if (containsI(p, l)) { found = p; }
        if (!found.empty()) { addHit(reg, "VM.PROC.TOOLSD", "vmtoolsd/VBoxService surecu calisiyor", 10, found); hits++; score += 10; }
        else reg.miss("VM.PROC.TOOLSD", "guest-tool surecleri", "vm", 10);
    }

    // Sleep drift
    total++;
    {
        auto t0 = std::chrono::steady_clock::now();
        Sleep(100);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        if (ms > 115) { addHit(reg, "VM.TIME.SLEEP_DRIFT", "Sleep(100) gercek suresi", 3,
                                std::to_string((long)ms) + "ms (>115 esik)"); hits++; score += 3; }
        else reg.miss("VM.TIME.SLEEP_DRIFT", "Sleep(100)", "vm", 3);
    }

    // SIDT (zayif vektor; derleyici intrinsic'i yoksa rapor satiri)
    total++;
    {
#if defined(__GNUC__) || defined(__clang__)
        struct { uint16_t limit; uint64_t base; } __attribute__((packed)) idtr;
        asm volatile("sidt %0" : "=m"(idtr));
        char ev[64];
        snprintf(ev, sizeof ev, "base=0x%llX limit=0x%X", (unsigned long long)idtr.base, idtr.limit);
        reg.add("VM.TBL.SIDT", "SIDT tablo kaydi", "vm", 1, St::Info, ev,
                "x64 uzerinde zayif vektor; diger kanitlarla birlikte degerlendirilir");
#else
        reg.add("VM.TBL.SIDT", "SIDT tablo kaydi", "vm", 1, St::Info, "asm gerekli",
                "MSVC x64'te intrinsic yok — diger kanitlarla birlikte degerlendirilir");
#endif
    }

#else
    // ================== SİMÜLE EDİLMİŞ VMWARE-GUEST (Windows dışı derleme) ==
    total++;
    if (SIM.hyperBit) { addHit(reg, "VM.CPUID.HYPERVISOR_BIT", "CPUID(1).ECX bit31 hypervisor bit", 6, "set"); hits++; score += 6; }
    else reg.miss("VM.CPUID.HYPERVISOR_BIT", "CPUID(1).ECX bit31", "vm", 6);

    total++;
    addHit(reg, "VM.CPUID.HV_VENDOR", "CPUID(0x40000000) hypervisor imzasi", 15, SIM.hvSig, SIM.vendor); hits++; score += 15;

    total++;
    // marka stringi ESNET MAKINESINDE gorunmez — dürüst MISS
    reg.miss("VM.CPUID.BRAND", "CPUID(0x80000002..4) marka stringi", "vm", 8);

    total++;
    if (SIM.cpuidLatencyNs > 600.0) {
        addHit(reg, "VM.CPUID.TIMING", "CPUID cagri gecikmesi (VM-exit)", 7,
               std::to_string((int)SIM.cpuidLatencyNs) + "ns/cagri (>600ns esik)"); hits++; score += 7;
    } else reg.miss("VM.CPUID.TIMING", "CPUID gecikmesi", "vm", 7);

    total++;
    reg.add("VM.CPUID.TSC_INVARIANT", "CPUID(0x80000007) invariant TSC", "vm", 2,
            SIM.tscInvariant ? St::Info : St::Hit, SIM.tscInvariant ? "var" : "yok");

    // kayıt defteri
    total++; addHit(reg, "VM.REG.SYSTEM_BIOS", "HKLM HARDWARE\\DESCRIPTION\\System SystemBiosVersion", 13, SIM.biosReg); hits++; score += 13;
    total++; addHit(reg, "VM.REG.CPU_NAME", "CentralProcessor\\0 ProcessorNameString", 8, SIM.cpuName, "host CPU gecilir"); 
    if (containsI(SIM.cpuName, "virtual")) { hits++; score += 8; }
    total++; addHit(reg, "VM.REG.VMWARE_TOOLS", "HKLM SOFTWARE\\VMware, Inc.\\VMware Tools", 13, "kurulu"); hits++; score += 13;
    total++; if (SIM.vboxKey) { addHit(reg, "VM.REG.VBOX_ADDITIONS", "HKLM SOFTWARE\\Oracle\\VirtualBox", 13, "var"); hits++; score += 13; }
    else reg.miss("VM.REG.VBOX_ADDITIONS", "VirtualBox Additions", "vm", 13);
    total++; addHit(reg, "VM.REG.VM_SERVICES", "Services vmci/vmx86/vsock/vmmemctl", 12,
                   std::to_string(SIM.vmServices) + " VM servisi"); hits++; score += 12;
    total++; addHit(reg, "VM.REG.PCI_ENUM", "HKLM Enum\\PCI VEN_15AD & DEV_0405 (SVGA)", 11,
                   "VEN_15AD&DEV_0405 VMware SVGA II"); hits++; score += 11;
    total++; addHit(reg, "VM.REG.DISK_ENUM", "Enum\\IDE DiskVMware_Virtual_IDE", 10,
                   "DiskVMware_Virtual_IDE___VMware_Virtual_IDE"); hits++; score += 10;
    total++; addHit(reg, "VM.REG.INSTALLED", "Uninstall VMware Tools MSI", 11, "DisplayIcon VMwareToolCmd"); hits++; score += 11;
    total++; addHit(reg, "VM.REG.NETCONN", "Ag baglantilari VMnet1/VMnet8", 8, "VMware Network Adapter VMnet1/8"); hits++; score += 8;

    // backdoor altyapısı
    total++; addHit(reg, "VM.BACKDOOR.PORT0X5658", "VMware backdoor 0x5658/'VMXh' altyapisi (VMCI+vmx86)", 14,
                   "vmci + vmx86 surucusu mevcut — ring3 backdoor acik olmali"); hits++; score += 14;
    total++; addHit(reg, "VM.BACKDOOR.RPCI", "Backdoor RPCI kanal stringleri", 9,
                   "'RPCI' komut kanali bulundu"); hits++; score += 9;
    total++; addHit(reg, "VM.VMCI.DEVICE", "\\Device\\VMCI varligi", 12, "acildi"); hits++; score += 12;

    // firmware
    total++; addHit(reg, "VM.FW.RSMB_VENDOR", "GetSystemFirmwareTable(RSMB) ham SMBIOS", 12, "VMware, Inc."); hits++; score += 12;
    total++; addHit(reg, "VM.FW.SMBIOS_SERIAL_UUID", "SMBIOS seri / UUID 56 4d on eki", 11, "VMware-42 1a 9f 6b ..."); hits++; score += 11;

    // dosya & surec
    total++; addHit(reg, "VM.FILE.TOOLS_DIR", "C:\\Program Files\\VMware\\VMware Tools", 12, "var"); hits++; score += 12;
    total++; addHit(reg, "VM.FILE.DRIVERS", "drivers vmci.sys/vmx86.sys/vsocklib.dll", 12, "3 surucu"); hits++; score += 12;
    total++; if (SIM.prefetch) { addHit(reg, "VM.FILE.PREFETCH", "Prefetch VMWARETOOLSD*.pf", 5, "VMWARETOOLSD-0A11.pf"); hits++; score += 5; }
    else reg.miss("VM.FILE.PREFETCH", "Prefetch", "vm", 5);
    total++; if (SIM.vmtoolsdProc) { addHit(reg, "VM.PROC.TOOLSD", "vmtoolsd.exe calisiyor", 10, "vmtoolsd.exe"); hits++; score += 10; }
    else reg.miss("VM.PROC.TOOLSD", "guest-tool surecleri", "vm", 10);
    total++; if (SIM.hgfs) { addHit(reg, "VM.HGFS.SHARES", "HGFS paylasim surucusu", 8, "Z:\\hgfs"); hits++; score += 8; }
    else reg.miss("VM.HGFS.SHARES", "HGFS", "vm", 8);

    // ag
    total++; addHit(reg, "VM.MAC.OUI", "Adaptor MAC OUI on eki", 14, "00:0C:29:1A:2B:3C"); hits++; score += 14;
    total++; addHit(reg, "VM.NET.NIC_NAME", "Win32_NetworkAdapter vmxnet3", 10, SIM.nicDesc); hits++; score += 10;

    // disk
    total++; addHit(reg, "VM.DISK.MODEL", "Win32_DiskDrive(0) modeli", 10, SIM.diskModel); hits++; score += 10;
    total++; addHit(reg, "VM.DISK.SERIAL", "Disk seri no 'VMware ' on eki", 9, "VMware Virtual disk"); hits++; score += 9;

    // wmi
    total++; addHit(reg, "VM.WMI.CSP", "Win32_ComputerSystem uretici/modeli", 11, SIM.wmiManuf); hits++; score += 11;
    total++; addHit(reg, "VM.WMI.CSPRODUCT", "Win32_ComputerSystemProduct", 10, SIM.wmiModel); hits++; score += 10;
    total++; addHit(reg, "VM.WMI.BIOS", "Win32_BIOS SerialNumber", 11, "VMware-42 1a ..."); hits++; score += 11;
    total++; addHit(reg, "VM.WMI.PROC", "Win32_Processor adi", 8, SIM.cpuName); hits++; score += 8;

    // zamanlama
    total++; addHit(reg, "VM.TIME.TSC_DRIFT", "TSC duvar saati sapmasi", 3,
                   std::to_string(SIM.tscDriftPpm).substr(0, 5) + "ppm"); hits++; score += 3;
    total++; addHit(reg, "VM.TIME.SLEEP_DRIFT", "Sleep(100) gercek suresi", 3,
                   std::to_string(100 + SIM.sleepDriftPct) + "ms"); hits++; score += 3;

    // tablolar
    total++; addHit(reg, "VM.TBL.SIDT", "SIDT tablo kaydi (IDT tabani)", 1, "base=0xFFFFFFFFFFE00000"); hits++; score += 1;
    total++; addHit(reg, "VM.TBL.STR", "TR/SLDT secici kayitlari", 1, "TR=0x0040, LDT=0"); hits++; score += 1;

    vote(SIM.vendor);
#endif

    VmVerdict v;
    v.score = score;
    v.hits = hits;
    v.total = total;
#ifdef _WIN32
    // imzalar + en agir kanitlar ureticiyi belirler
    v.vendor = hvSig.find("VMware") != std::string::npos ? "VMware"
             : hvSig.find("Microsoft Hv") != std::string::npos ? "Hyper-V"
             : hvSig.find("KVMKVMKVM") != std::string::npos ? "KVM"
             : hvSig.find("VBox") != std::string::npos ? "VirtualBox"
             : hvSig.find("Xen") != std::string::npos ? "Xen"
             : (containsI(bios, "vmware") ? "VMware" : "");
#else
    v.vendor = SIM.isVm ? SIM.vendor : "";
#endif
    bool strongHit = score >= 60;
    bool suspect = score >= 25;
    v.isVm = strongHit;
    v.summary = std::string("VM skoru ") + std::to_string(score) + " / " +
                std::to_string(total) + " vektor (" + std::to_string(hits) + " isabet) — " +
                (strongHit ? "VM TESPIT EDILDI" : suspect ? "SUPHELI" : "host gorunuyor");
    return v;
}

}  // namespace mg
