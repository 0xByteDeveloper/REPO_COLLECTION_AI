// ============================================================================
//  hwid.cpp — HWID / parmak izi bileşenleri + SHA-256 bileşim
// ============================================================================
#include "mg/checks.h"
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <iphlpapi.h>
#include <intrin.h>
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "iphlpapi.lib")
#else
#include <cpuid.h>
#endif

namespace mg {

static std::string cpuBrandReal() {
    // CPUID 0x80000002..4 — her iki derlemede de GERCEK okunur
    int regs[4];
    char brand[49] = {0};
#ifdef _WIN32
    __cpuid(regs, 0x80000002); memcpy(brand + 0, regs, 16);
    __cpuid(regs, 0x80000003); memcpy(brand + 16, regs, 16);
    __cpuid(regs, 0x80000004); memcpy(brand + 32, regs, 16);
#else
    unsigned int a, b, c, d;
    if (__get_cpuid(0x80000002, &a, &b, &c, &d)) memcpy(brand + 0, &a, 4), memcpy(brand + 4, &b, 4), memcpy(brand + 8, &c, 4), memcpy(brand + 12, &d, 4);
    if (__get_cpuid(0x80000003, &a, &b, &c, &d)) memcpy(brand + 16, &a, 4), memcpy(brand + 20, &b, 4), memcpy(brand + 24, &c, 4), memcpy(brand + 28, &d, 4);
    if (__get_cpuid(0x80000004, &a, &b, &c, &d)) memcpy(brand + 32, &a, 4), memcpy(brand + 36, &b, 4), memcpy(brand + 40, &c, 4), memcpy(brand + 44, &d, 4);
#endif
    std::string s(brand);
    while (!s.empty() && s.front() == ' ') s.erase(s.begin());
    return s;
}

#ifdef _WIN32
// ---- batch-6 (P3_hwid) beslemesi: SMBIOS BaseBoard seri no -----------------
// 141 repoda gorulen 'hwid_smbios_board' ailesi: RSMB tablosundan Type 2
// (Base Board Information) kaydinin Serial Number stringini cozer.
static std::string smbiosBoardSerialWin() {
    DWORD need = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
    if (!need || need > (1 << 22)) return "-";
    std::vector<uint8_t> fw(need);
    GetSystemFirmwareTable('RSMB', 0, fw.data(), need);
    const uint8_t* p = fw.data() + 8;   // Microsoft RawSMBIOSData basligini atla
    const uint8_t* end = fw.data() + fw.size();
    while (p + 4 <= end) {
        uint8_t type = p[0], len = p[1];
        if (len < 4) break;
        const uint8_t* body = p + len;
        if (type == 0 && p != fw.data() + 8) break;  // tablo sonu
        if (type == 2 && len >= 8) {
            // offset 4=Manufacturer, 5=Product, 6=Version, 7=Serial (string idx)
            int idxSer = p[7], idxMan = p[4];
            std::string ser = "-", man = "-";
            const char* s = (const char*)body;
            const char* send = (const char*)end;
            for (int cur = 1; s < send; ) {
                if (!*s) break;                    // cift \0 = struct string alani bitti
                if (cur == idxSer) ser = s;
                if (cur == idxMan) man = s;
                s += strlen(s) + 1; cur++;
            }
            return man + " | " + ser;
        }
        // sonraki struct: string alanini (cift \0) atla
        const uint8_t* q = body;
        while (q + 1 < end && !(*q == 0 && *(q + 1) == 0)) q++;
        p = q + 2;
    }
    return "-";
}

// registry string okuma yardimcisi (MachineGuid/ProductId/GPU adi)
static std::string regStr(HKEY root, const char* key, const char* val) {
    char b[256] = {0}; DWORD n = sizeof(b) - 1;
    if (RegGetValueA(root, key, val, RRF_RT_REG_SZ, b, &n) == ERROR_SUCCESS && n) return b;
    return "-";
}
#endif

HwidResult computeHwid(Registry& reg) {
    HwidResult res;
    std::string concat;

#ifdef _WIN32
    // MachineGuid (kayıt defteri)
    char mgbuf[128] = {0}; DWORD msz = sizeof(mgbuf) - 1;
    std::string machineGuid = "-";
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography",
                     "MachineGuid", RRF_RT_REG_SZ, mgbuf, &msz) == ERROR_SUCCESS)
        machineGuid = mgbuf;
    // Volume serial
    DWORD vs = 0;
    GetVolumeInformationA("C:\\", nullptr, 0, &vs, nullptr, nullptr, nullptr);
    char vsb[32]; snprintf(vsb, sizeof vsb, "%08X", vs);
    // MAC (GetAdaptersAddresses — vm_detect ile aynı API ailesi)
    std::string mac = "-";
    {
        ULONG sz = 0;
        if (GetAdaptersAddresses(AF_UNSPEC, 0, nullptr, nullptr, &sz) == ERROR_BUFFER_OVERFLOW && sz) {
            std::vector<uint8_t> abuf(sz);
            auto* aa = (IP_ADAPTER_ADDRESSES*)abuf.data();
            if (GetAdaptersAddresses(AF_UNSPEC, 0, nullptr, aa, &sz) == NO_ERROR) {
                for (auto* a2 = aa; a2; a2 = a2->Next) {
                    if (a2->OperStatus == IfOperStatusUp && a2->PhysicalAddressLength == 6) {
                        char mb[32];
                        snprintf(mb, sizeof mb, "%02X:%02X:%02X:%02X:%02X:%02X",
                                 a2->PhysicalAddress[0], a2->PhysicalAddress[1], a2->PhysicalAddress[2],
                                 a2->PhysicalAddress[3], a2->PhysicalAddress[4], a2->PhysicalAddress[5]);
                        mac = mb;
                        break;
                    }
                }
            }
        }
    }
    // Disk seri (IOCTL_STORAGE_QUERY_PROPERTY)
    std::string diskSerial = "n/a";
    {
        HANDLE h = CreateFileA("\\\\.\\PhysicalDrive0", 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            struct SQ { DWORD len, code; };
            uint8_t buf[1024] = {0};
            auto* q = (SQ*)buf; q->len = sizeof(buf); q->code = 0x2D140 /*IOCTL_STORAGE_QUERY_PROPERTY*/;
            DWORD br = 0;
            if (DeviceIoControl(h, 0x2D140, buf, sizeof(SQ) + 0, buf, sizeof(buf), &br, nullptr)) {
                char* serial = (char*)(buf + 24);  // STORAGE_DEVICE_DESCRIPTOR offset kabaca
                diskSerial = serial;
            }
            CloseHandle(h);
        }
    }
    res.parts.push_back({"HW.REG.MACHINEGUID", "HKLM Cryptography MachineGuid", "hw", 0, St::Ok, machineGuid});
    res.parts.push_back({"HW.FS.VOLUME_SERIAL", "C: birim seri no", "hw", 0, St::Ok, vsb});
    res.parts.push_back({"HW.DISK.SERIAL", "PhysicalDrive0 seri no", "hw", 0, St::Ok, diskSerial});
    res.parts.push_back({"HW.NIC.MAC", "MAC adresi", "hw", 0, St::Ok, mac});
    // ---- batch-6 beslemesi: P3_hwid katmanindan 3 gercek bilesen daha ----
    std::string boardSerial = smbiosBoardSerialWin();          // hwid_smbios_board (141 repo)
    std::string productId = regStr(HKEY_LOCAL_MACHINE,
        "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "ProductId");
    std::string gpuName = regStr(HKEY_LOCAL_MACHINE,
        "SYSTEM\\CurrentControlSet\\Services\\nvlddmkm\\Devices\\00008073", "Device Description");
    if (gpuName == "-")
        gpuName = regStr(HKEY_LOCAL_MACHINE,
            "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000",
            "DriverDesc");
    res.parts.push_back({"HW.SMBIOS.SERIAL", "SMBIOS BaseBoard seri no (RSMB Type 2)", "hw", 0, St::Ok, boardSerial});
    res.parts.push_back({"HW.OS.PRODUCTID", "Windows ProductId", "hw", 0, St::Ok, productId});
    res.parts.push_back({"HW.GPU.NAME", "GPU adi", "hw", 0, St::Ok, gpuName});
    concat = machineGuid + "|" + vsb + "|" + diskSerial + "|" + mac + "|" +
             boardSerial + "|" + productId + "|" + gpuName;
#else
    res.parts.push_back({"HW.REG.MACHINEGUID", "HKLM Cryptography MachineGuid", "hw", 0, St::Sim,
                         "2f3a9c1e-77d4-4b18-9e02-6c5f4d3b1a7e"});
    res.parts.push_back({"HW.FS.VOLUME_SERIAL", "C: birim seri no", "hw", 0, St::Sim, "1A2B3C4D"});
    res.parts.push_back({"HW.DISK.SERIAL", "PhysicalDrive0 seri no", "hw", 0, St::Sim,
                         "VMware Virtual disk 2020v42"});
    res.parts.push_back({"HW.NIC.MAC", "MAC adresi", "hw", 0, St::Sim, "00:0C:29:1A:2B:3C"});
    res.parts.push_back({"HW.SMBIOS.SERIAL", "SMBIOS sistem seri no", "hw", 0, St::Sim,
                         "VMware-42 1a 9f 6b c5 44 3e 9d"});
    res.parts.push_back({"HW.OS.PRODUCTID", "Windows ProductId", "hw", 0, St::Sim,
                         "00330-00000-00000-AA512"});
    res.parts.push_back({"HW.GPU.NAME", "GPU adi", "hw", 0, St::Sim,
                         "VMware SVGA 3D (WDDM)"});
    concat = "2f3a9c1e-77d4-4b18-9e02-6c5f4d3b1a7e|1A2B3C4D|VMware Virtual disk 2020v42|"
             "00:0C:29:1A:2B:3C|VMware-42 1a 9f 6b c5 44 3e 9d|00330-00000-00000-AA512|VMware SVGA 3D";
#endif

    std::string brand = cpuBrandReal();  // GERÇEK ölçüm (host CPU)
    res.parts.push_back({"HW.CPU.BRAND", "CPUID marka stringi (gercek)", "hw", 0, St::Ok, brand});
    concat += "|" + brand;

    for (auto& p : res.parts) {
        reg.add(p.id, p.name, "hw", p.weight, p.status, p.evidence);
    }

    res.composite = sha256Hex(concat);
    reg.add("HW.COMPOSITE.SHA256", "Bilesik HWID (SHA-256)", "hw", 0, St::Ok,
            res.composite.substr(0, 32) + "...",
            "makine kimligi: birlesik bilesenlerin SHA-256 ozeti");
    return res;
}

}  // namespace mg
