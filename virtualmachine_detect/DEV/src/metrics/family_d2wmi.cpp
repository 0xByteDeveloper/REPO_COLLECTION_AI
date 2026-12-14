// vmd — family_d2wmi.cpp  (D2 kanal bloğu 2/3)
// Aile: wmi — D2 emri (guided.md §20) gerçeklemesi.
//   Kanal 1: WMI (Windows COM IWbemServices, ROOT\\CIMV2) — Win32_ComputerSystem,
//            Win32_BIOS, Win32_BaseBoard, Win32_DiskDrive, Win32_NetworkAdapter,
//            Win32_PnPEntity (ACPI/PCI kimlikleri), Win32_Service, Win32_VideoController.
//   Kanal 8: snapshot süreçler — Toolhelp32 (Windows) / /proc (Linux); parti beslemeli
//            süreç adı listesi (gParti1ProcessNames) kullanılır.
//   Kanal 9: GetUserNameA — bilinen VM kullanıcı adları.
// Linux eşdeğerleri: /sys/class/dmi/id, /sys/block, /sys/class/net (sürücü oku),
// /sys/bus/{acpi,pci}, /proc/modules, /proc/[pid]/comm, $USER.
// Kanıt kökenleri: pafish (process/username), al-khaser (WMI/hyperv), VMAware (WMI ailesi),
// parti-1 bulguları (generated_signatures.h beslemesi).
#include "vmd/metric.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if __has_include("generated_signatures.h")
#include "generated_signatures.h"
#define VMD_HAS_SIGS_WMI 1
#else
#define VMD_HAS_SIGS_WMI 0
#endif

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
  #include <tlhelp32.h>
  #include <lmcons.h>
  #include <wbemidl.h>
#else
  #include <unistd.h>
  #include <dirent.h>
  #include <pwd.h>
#endif

namespace vmd {
namespace {

std::string read_file_str(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::string out;
    char buf[256];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    std::fclose(f);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out;
}

std::string to_lower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

bool has_sub(const std::string& hay, const char* needle) {
    return to_lower(hay).find(needle) != std::string::npos;
}

const char* kWmiMarks[] = {
    "vmware", "virtualbox", "vbox", "qemu", "kvm", "xen", "parallels", "prl",
    "hyper-v", "virtual machine", "virtio", "bochs", "innotek", "oracle vm"
};

int wmi_mark_hit(const std::string& v) {
    std::string low = to_lower(v);
    for (const char* m : kWmiMarks)
        if (low.find(m) != std::string::npos) return 1;
    return 0;
}

#if defined(VMD_OS_LINUX)
std::vector<std::string> list_dir(const char* dir) {
    std::vector<std::string> out;
    DIR* d = opendir(dir);
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr)
        if (e->d_name[0] != '.')
            out.push_back(e->d_name);
    closedir(d);
    return out;
}
#endif

#if defined(VMD_OS_WINDOWS)
// ------------------------------------------------------------- WMI oturumu
std::string wide_to_narrow(const wchar_t* w) {
    if (!w) return {};
    int need = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (need <= 1) return {};
    std::string out((size_t)need - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, &out[0], need, nullptr, nullptr);
    return out;
}

struct WmiSession {
    IWbemLocator* loc = nullptr;
    IWbemServices* svc = nullptr;
    bool com_inited = false;
    bool ok = false;

    WmiSession() {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (SUCCEEDED(hr)) com_inited = true;
        else if (hr != RPC_E_CHANGED_MODE) return;
        hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                              IID_IWbemLocator, reinterpret_cast<void**>(&loc));
        if (FAILED(hr) || !loc) { cleanup(); return; }
        hr = loc->ConnectServer(L"ROOT\\CIMV2", nullptr, nullptr, nullptr, 0,
                                nullptr, nullptr, &svc);
        if (FAILED(hr) || !svc) { cleanup(); return; }
        CoSetProxyBlanket(svc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                          RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
                          nullptr, EOAC_NONE);
        ok = true;
    }

    void cleanup() {
        if (svc) { svc->Release(); svc = nullptr; }
        if (loc) { loc->Release(); loc = nullptr; }
        if (com_inited) { CoUninitialize(); com_inited = false; }
    }
    ~WmiSession() { cleanup(); }

    // Tek sütunlu sorgu — her satırdaki prop değerini dize olarak döndürür.
    std::vector<std::string> query_col(const wchar_t* wql, const wchar_t* prop) {
        std::vector<std::string> out;
        if (!ok) return out;
        IEnumWbemClassObject* en = nullptr;
        BSTR bq = SysAllocString(wql);
        if (!bq) return out;
        HRESULT hr = svc->ExecQuery((BSTR)L"WQL", bq,
                                    WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
                                    nullptr, &en);
        SysFreeString(bq);
        if (FAILED(hr) || !en) return out;
        IWbemClassObject* obj = nullptr;
        ULONG nret = 0;
        while (en->Next(WBEM_INFINITE, 1, &obj, &nret) == S_OK && nret == 1 && obj) {
            VARIANT v;
            VariantInit(&v);
            if (SUCCEEDED(obj->Get(prop, 0, &v, nullptr, nullptr))) {
                if (v.vt == VT_BSTR && v.bstrVal)
                    out.push_back(wide_to_narrow(v.bstrVal));
                else if (v.vt == VT_I4)
                    out.push_back(std::to_string((long long)v.lVal));
                else if (v.vt == VT_UI4)
                    out.push_back(std::to_string((long long)v.ulVal));
                else if (v.vt == VT_BSTR && !v.bstrVal) {
                    // boş
                }
            }
            VariantClear(&v);
            obj->Release();
        }
        en->Release();
        return out;
    }

    // Sayım sorgusu — satır sayısı döner.
    size_t query_count(const wchar_t* wql) {
        if (!ok) return (size_t)-1;
        IEnumWbemClassObject* en = nullptr;
        BSTR bq = SysAllocString(wql);
        if (!bq) return (size_t)-1;
        HRESULT hr = svc->ExecQuery((BSTR)L"WQL", bq,
                                    WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
                                    nullptr, &en);
        SysFreeString(bq);
        if (FAILED(hr) || !en) return (size_t)-1;
        size_t cnt = 0;
        IWbemClassObject* obj = nullptr;
        ULONG nret = 0;
        while (en->Next(WBEM_INFINITE, 1, &obj, &nret) == S_OK && nret == 1 && obj) {
            ++cnt;
            obj->Release();
        }
        en->Release();
        return cnt;
    }
};

// ------------------------------------------------------------- süreç anlık görüntüsü
std::vector<std::string> snapshot_process_names() {
    std::vector<std::string> out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return out;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof pe;
    if (Process32FirstW(snap, &pe)) {
        do {
            out.push_back(wide_to_narrow(pe.szExeFile));
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return out;
}

#else  // Linux ---------------------------------------------------------------

std::vector<std::string> snapshot_process_names() {
    std::vector<std::string> out;
    DIR* d = opendir("/proc");
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
        std::string p = std::string("/proc/") + e->d_name + "/comm";
        std::string comm = read_file_str(p.c_str());
        if (!comm.empty()) out.push_back(comm);
    }
    closedir(d);
    return out;
}

std::string current_username() {
    const char* u = std::getenv("USER");
    if (u && *u) return u;
    struct passwd* pw = getpwuid(getuid());
    if (pw && pw->pw_name) return pw->pw_name;
    return {};
}

#endif

} // namespace

    static void mb_wmi2_cs_manufacturer(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Manufacturer FROM Win32_ComputerSystem",
                              L"Manufacturer");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı açılamadı"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v[0])) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_ComputerSystem.Manufacturer = \"" + v[0] + "\"";
            e.source = "manual:VMAware/wmi+al-khaser"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        // eşlenik: DMI üreticisi (ayrı kanal — çapraz doğrulama)
        const std::string v = read_file_str("/sys/class/dmi/id/sys_vendor");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı bu ortamda yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "sysfs DMI üretici = \"" + v + "\"";
            e.source = "manual:VMAware/wmi"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "WMI ComputerSystem üreticisi";
    }

    static void mb_wmi2_cs_model(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Model FROM Win32_ComputerSystem", L"Model");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v[0])) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_ComputerSystem.Model = \"" + v[0] + "\"";
            e.source = "manual:VMAware/wmi"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        const std::string v = read_file_str("/sys/class/dmi/id/product_name");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "sysfs ürün adı = \"" + v + "\"";
            e.source = "manual:VMAware/wmi"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "WMI ComputerSystem modeli";
    }

    static void mb_wmi2_bios_manufacturer(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Manufacturer FROM Win32_BIOS", L"Manufacturer");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v[0])) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_BIOS.Manufacturer = \"" + v[0] + "\"";
            e.source = "manual:al-khaser/wmi_bios"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        const std::string v = read_file_str("/sys/class/dmi/id/bios_vendor");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "sysfs BIOS üreticisi = \"" + v + "\"";
            e.source = "manual:al-khaser/wmi_bios"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "WMI BIOS üreticisi";
    }

    static void mb_wmi2_baseboard_manufacturer(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Manufacturer FROM Win32_BaseBoard", L"Manufacturer");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v[0])) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_BaseBoard.Manufacturer = \"" + v[0] + "\"";
            e.source = "manual:pafish/wmi+VMAware"; e.weight = 8; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        const std::string v = read_file_str("/sys/class/dmi/id/board_vendor");
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (wmi_mark_hit(v)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "sysfs anakart üreticisi = \"" + v + "\"";
            e.source = "manual:pafish/wmi"; e.weight = 8; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "WMI BaseBoard üreticisi";
    }

    static void mb_wmi2_diskdrive_model(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Model FROM Win32_DiskDrive", L"Model");
        int hits = 0;
        std::string first;
        for (auto& m : v) {
            if (wmi_mark_hit(m)) { ++hits; if (first.empty()) first = m; }
        }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_DiskDrive.Model = \"" + first + "\"";
            e.source = "manual:VMAware/wmi_disk"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        int hits = 0;
        std::string first;
        for (auto& b : list_dir("/sys/block")) {
            std::string m = read_file_str(("/sys/block/" + b + "/device/model").c_str());
            if (m.empty()) m = read_file_str(("/sys/block/" + b + "/device/vendor").c_str());
            if (m.empty()) continue;
            if (b.rfind("vd", 0) == 0 || b.rfind("xvd", 0) == 0) {
                // virtio/xen blok cihazının adı doğrudan VM kanıtı
                ++hits;
                if (first.empty()) first = b + " (virtio/xen blk)";
            }
            if (wmi_mark_hit(m)) {
                ++hits;
                if (first.empty()) first = b + " " + m;
            }
        }
        if (list_dir("/sys/block").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/sys/block yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "blok cihaz modeli = \"" + first + "\"";
            e.source = "manual:VMAware/wmi_disk+virtio_blk"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "WMI/kanal disk modeli";
    }

    static void mb_wmi2_netadapter_description(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Description FROM Win32_NetworkAdapter", L"Description");
        int hits = 0;
        std::string first;
        for (auto& m : v)
            if (wmi_mark_hit(m)) { ++hits; if (first.empty()) first = m; }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_NetworkAdapter.Description = \"" + first + "\"";
            e.source = "manual:al-khaser/wmi_net"; e.weight = 8; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        // eşlenik: her net arayüzünün çekirdek sürücüsü (readlink)
        const char* vm_drivers[] = {"virtio_net", "vmxnet3", "vmxnet", "e1000", "8139cp",
                                    "8139too", "tulip", "pcnet32", "vmnet", "vboxnet",
                                    "xen_netfront", "hv_netvsc"};
        int hits = 0;
        std::string first;
        for (auto& n : list_dir("/sys/class/net")) {
            std::string link = "/sys/class/net/" + n + "/device/driver";
            char buf[512];
            ssize_t k = readlink(link.c_str(), buf, sizeof buf - 1);
            if (k <= 0) continue;
            buf[k] = 0;
            std::string drv(buf);
            size_t slash = drv.rfind('/');
            if (slash != std::string::npos) drv = drv.substr(slash + 1);
            for (const char* d : vm_drivers)
                if (drv == d) {
                    ++hits;
                    if (first.empty()) first = n + " → " + drv;
                    break;
                }
        }
        if (list_dir("/sys/class/net").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/sys/class/net yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "NIC sürücüsü = " + first;
            e.source = "manual:qemu/paravirt drivers"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Ağ bağdaştırıcı tanımı/sürücüsü";
    }

    static void mb_wmi2_netadapter_mac(MetricResult& r, const MetricContext& ctx) {
        const char* vm_ouis[] = {
            "00:0C:29", "00:50:56", "00:05:69",           // VMware OUI'leri
            "00:15:5D",                                       // Hyper-V
            "08:00:27",                                        // VirtualBox
            "52:54:00",                                        // QEMU/KVM
            "00:16:3E",                                        // Xen
            "00:1C:42"                                         // Parallels
        };
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT MACAddress FROM Win32_NetworkAdapter WHERE MACAddress IS NOT NULL",
                              L"MACAddress");
        int hits = 0;
        std::string first;
        for (auto& m : v) {
            std::string low = to_lower(m);
            for (const char* o : vm_ouis)
                if (low.rfind(to_lower(o), 0) == 0) {
                    ++hits;
                    if (first.empty()) first = m;
                    break;
                }
        }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "WMI MAC OUI = " + first;
            e.source = "manual:pafish/mac+parti1 gParti1MacPrefixes"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        int hits = 0;
        std::string first;
        for (auto& n : list_dir("/sys/class/net")) {
            if (n == "lo") continue;
            std::string mac = read_file_str(("/sys/class/net/" + n + "/address").c_str());
            if (mac.size() < 8) continue;
            std::string oui = to_lower(mac.substr(0, 8));
            for (const char* o : vm_ouis)
                if (oui == to_lower(o)) {
                    ++hits;
                    if (first.empty()) first = n + " " + mac;
                    break;
                }
        }
        if (list_dir("/sys/class/net").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/sys/class/net yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "MAC OUI eşleşti: " + first;
            e.source = "manual:pafish/mac+parti1"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Bağdaştırıcı MAC OUI'leri";
    }

    static void mb_wmi2_pnp_acpi_hid(MetricResult& r, const MetricContext& ctx) {
        // VM ACPI HID'leri: QEMU0002 (QEMU fallback RTC), VMW0001 (VMware VMCI),
        // VBOX0001, XEN0001... (PNP öneki gerçek donanımda da geçer — sayılmaz)
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT DeviceID FROM Win32_PnPEntity WHERE DeviceID LIKE 'ACPI%'",
                              L"DeviceID");
        int hits = 0;
        std::string first;
        const char* acpi_marks[] = {"QEMU", "VMW", "VBOX", "XEN", "LNRO0001"};
        for (auto& m : v) {
            std::string low = to_lower(m);
            for (const char* k : acpi_marks)
                if (low.find(to_lower(k)) != std::string::npos) {
                    ++hits;
                    if (first.empty()) first = m;
                    break;
                }
        }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "ACPI cihaz kimliği = " + first;
            e.source = "manual:vgk/sys_acpi+al-khaser"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        int hits = 0;
        std::string first;
        const char* hids[] = {"QEMU0002", "VMW0001", "VBOX", "XEN"};
        for (auto& dev : list_dir("/sys/bus/acpi/devices")) {
            std::string hid = read_file_str(("/sys/bus/acpi/devices/" + dev + "/hid").c_str());
            if (hid.empty()) continue;
            for (const char* k : hids) {
                if (to_lower(hid).rfind(to_lower(k), 0) == 0) {
                    ++hits;
                    if (first.empty()) first = dev + " " + hid;
                    break;
                }
            }
        }
        if (list_dir("/sys/bus/acpi/devices").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "ACPI aygıtları yok (konteyner)"; e.weight = 0;
            r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "ACPI HID = " + first;
            e.source = "manual:vgk/sys_acpi"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "ACPI cihaz HID'leri";
    }

    static void mb_wmi2_pnp_pci_ven(MetricResult& r, const MetricContext& ctx) {
        // 0x15ad VMware, 0x80EE VBox, 0x1B36 QEMU q35, 0x1AF4 virtio, 0x1237 i440fx QEMU
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT DeviceID FROM Win32_PnPEntity WHERE DeviceID LIKE 'PCI%'",
                              L"DeviceID");
        int hits = 0;
        std::string first;
        const char* vens[] = {"VEN_15AD", "VEN_80EE", "VEN_1B36", "VEN_1AF4", "VEN_1237"};
        for (auto& m : v) {
            std::string up = m;
            for (auto& c : up) if (c >= 'a' && c <= 'z') c -= 32;
            for (const char* k : vens)
                if (up.find(k) != std::string::npos) {
                    ++hits;
                    if (first.empty()) first = m;
                    break;
                }
        }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "PCI VEN = " + first;
            e.source = "manual:VMAware/pci+qemu-i440fx"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        int hits = 0;
        std::string first;
        const char* vens[] = {"0x15ad", "0x80ee", "0x1b36", "0x1af4", "0x1237"};
        for (auto& dev : list_dir("/sys/bus/pci/devices")) {
            std::string ven = read_file_str(("/sys/bus/pci/devices/" + dev + "/vendor").c_str());
            for (const char* k : vens)
                if (to_lower(ven) == k) {
                    ++hits;
                    if (first.empty()) first = dev + " " + ven;
                    break;
                }
        }
        if (list_dir("/sys/bus/pci/devices").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "PCI aygıtları görülmüyor"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "PCI satıcı = " + first;
            e.source = "manual:VMAware/pci"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "PCI satıcı kimlikleri";
    }

    static void mb_wmi2_service_vm(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Name FROM Win32_Service", L"Name");
        int hits = 0;
        std::string first;
        const char* svcs[] = {"vmtools", "vmware", "vboxservice", "vbox", "qemu-ga",
                               "xenservice", "prl_tools", "vmci"};
        for (auto& m : v) {
            std::string low = to_lower(m);
            for (const char* k : svcs)
                if (low.find(k) != std::string::npos) {
                    ++hits;
                    if (first.empty()) first = m;
                    break;
                }
        }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_Service = " + first;
            e.source = "manual:VMAware/services+parti1"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        const std::string md = read_file_str("/proc/modules");
        const char* kmods[] = {"vmw_vmci", "vmw_balloon", "vmwgfx", "vmxnet3", "vboxguest",
                               "vboxvideo", "virtio", "xen_", "hv_"};
        int hits = 0;
        std::string first;
        for (const char* k : kmods) {
            if (md.find(k) != std::string::npos) {
                ++hits;
                if (first.empty()) first = k;
            }
        }
        if (md.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc/modules okunamadı"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "çekirdek modülü = " + first;
            e.source = "manual:qemu/paravirt+VMAware"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "VM hizmet/modülleri";
    }

    static void mb_wmi2_video_name(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        auto v = w.query_col(L"SELECT Name FROM Win32_VideoController", L"Name");
        int hits = 0;
        std::string first;
        for (auto& m : v)
            if (wmi_mark_hit(m)) { ++hits; if (first.empty()) first = m; }
        if (v.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "Win32_VideoController.Name = \"" + first + "\"";
            e.source = "manual:VMAware/video"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        // eşlenik: DRM kartlarının PCI satıcısı
        int hits = 0;
        std::string first;
        const char* vens[] = {"0x15ad", "0x80ee", "0x1b36", "0x1af4"};
        for (auto& c : list_dir("/sys/class/drm")) {
            if (c.rfind("card", 0) != 0) continue;
            std::string ven = read_file_str(("/sys/class/drm/" + c + "/device/vendor").c_str());
            for (const char* k : vens)
                if (to_lower(ven) == k) {
                    ++hits;
                    if (first.empty()) first = c + " " + ven;
                    break;
                }
        }
        if (list_dir("/sys/class/drm").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DRM kartları yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "DRM kart satıcısı = " + first;
            e.source = "manual:VMAware/video"; e.weight = 8; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Video denetleyici adı";
    }

    static void mb_wmi2_username_vm(MetricResult& r, const MetricContext& ctx) {
        const char* vm_users[] = {"vagrant", "sandbox", "malware", "user", "malware-analysis",
                                  "virus", "john", "currentuser", "pc", "test"};
#if defined(VMD_OS_WINDOWS)
        char buf[UNLEN + 1] = {};
        DWORD sz = UNLEN + 1;
        std::string u;
        if (GetUserNameA(buf, &sz)) u = buf;
        if (u.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "kullanıcı adı alınamadı"; e.weight = 0; r.evidence.push_back(e);
        } else {
            std::string low = to_lower(u);
            bool hit = false;
            for (const char* k : vm_users)
                if (low == k) { hit = true; break; }
            if (hit) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "kullanıcı adı = \"" + u + "\"";
                e.source = "manual:pafish/username"; e.weight = 6; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
#elif defined(VMD_OS_LINUX)
        std::string u = current_username();
        if (u.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "kullanıcı adı yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            std::string low = to_lower(u);
            bool hit = false;
            for (const char* k : vm_users)
                if (low == k) { hit = true; break; }
            if (hit) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "kullanıcı adı = \"" + u + "\"";
                e.source = "manual:pafish/username"; e.weight = 6; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Bilinen VM kullanıcı adları";
    }

    static void mb_wmi2_process_vm(MetricResult& r, const MetricContext& ctx) {
        auto procs = snapshot_process_names();
        int hits = 0;
        std::string first;
        for (auto& p : procs) {
            std::string low = to_lower(p);
            for (const char* k : gParti1ProcessNames) {
                if (!k || !*k) continue;
                if (low.find(to_lower(k)) != std::string::npos) {
                    ++hits;
                    if (first.empty()) first = p;
                    break;
                }
            }
        }
        if (procs.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "süreç listesi alınamadı"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "VM süreci çalışıyor: " + first;
            e.source = "parti1:gParti1ProcessNames"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "Süreç anlık görüntüsü (parti beslemeli)";
    }

    static void mb_wmi2_process_count(MetricResult& r, const MetricContext& ctx) {
        auto procs = snapshot_process_names();
        if (procs.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "süreç listesi yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (procs.size() < 45) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "süreç sayısı = " + std::to_string(procs.size()) +
                                   " (< 45: sandbox örneği)";
            e.source = "manual:pafish/analysis_tools"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "Süreç sayısı eşiği";
    }

    static void mb_wmi2_computername_vm(MetricResult& r, const MetricContext& ctx) {
        const char* vm_names[] = {"sandbox", "malware", "analysis", "virus", "test",
                                  "cuckoo", "vbox", "vmware", "qemu", "sample", "malwarebox"};
#if defined(VMD_OS_WINDOWS)
        char buf[256] = {};
        DWORD sz = sizeof buf;
        std::string n;
        if (GetComputerNameA(buf, &sz)) n = buf;
        if (n.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "makine adı yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            std::string low = to_lower(n);
            bool hit = false;
            for (const char* k : vm_names)
                if (low.find(k) != std::string::npos) { hit = true; break; }
            if (hit) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "makine adı = \"" + n + "\"";
                e.source = "manual:pafish/computer_name"; e.weight = 6; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
#elif defined(VMD_OS_LINUX)
        char buf[256] = {};
        std::string n = gethostname(buf, sizeof buf - 1) == 0 ? buf : "";
        if (n.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "makine adı yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            std::string low = to_lower(n);
            bool hit = false;
            for (const char* k : vm_names)
                if (low.find(k) != std::string::npos) { hit = true; break; }
            if (hit) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "makine adı = \"" + n + "\"";
                e.source = "manual:pafish/computer_name"; e.weight = 6; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Bilinen VM makine adları";
    }

    static void mb_wmi2_thermal_count(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        size_t cnt = w.query_count(L"SELECT * FROM Win32_TemperatureProbe");
        if (cnt == (size_t)-1) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (cnt == 0) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "sıcaklık sondası sayısı = 0 (VM'de tipik)";
            e.source = "manual:al-khaser/thermal"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        auto zs = list_dir("/sys/class/thermal");
        if (zs.empty()) {
            // konteynerde thermal sysfs hiç olmayabilir — VM işareti sayılır
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "thermal bölge listesi boş (VM/konteyner tipik)";
            e.source = "manual:al-khaser/thermal"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Thermal bölge sayısı";
    }

    static void mb_wmi2_battery_absent(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        size_t cnt = w.query_count(L"SELECT * FROM Win32_Battery");
        if (cnt == (size_t)-1) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (cnt == 0) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "batarya yok (masaüstü VM'de tipik)";
            e.source = "manual:pafish/battery"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#elif defined(VMD_OS_LINUX)
        auto ps = list_dir("/sys/class/power_supply");
        if (ps.empty()) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "güç kaynağı sınıfı boş (VM'de tipik)";
            e.source = "manual:pafish/battery"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Batarya/pil varlığı";
    }

    static void mb_wmi2_sensor_classes_empty(MetricResult& r, const MetricContext& ctx) {
        // Kaynak: zhaodice/qemu-anti-detection — yamanın KAPATAMADIĞI delik: QEMU konuğunda
        // sensör sınıfları "No instance(s) available" döner (Win32_Fan, Win32_VoltageProbe,
        // Win32_CacheMemory, Win32_TemperatureProbe). DÖRDÜ birden boşsa + thermal da yoksa
        // zayıf VM ipucu (gerçek donanımda fan/cache tek tek boş olabilir ama dördü+nokta
        // birlikte boş nadirdir) — düşük ağırlık, çapraz doğrulama şart.
#if defined(VMD_OS_WINDOWS)
        WmiSession w;
        size_t fan = w.query_count(L"SELECT * FROM Win32_Fan");
        size_t volt = w.query_count(L"SELECT * FROM Win32_VoltageProbe");
        size_t cache = w.query_count(L"SELECT * FROM Win32_CacheMemory");
        size_t temp = w.query_count(L"SELECT * FROM Win32_TemperatureProbe");
        if (fan == (size_t)-1 || volt == (size_t)-1 || cache == (size_t)-1 ||
            temp == (size_t)-1) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "WMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (fan == 0 && volt == 0 && cache == 0 && temp == 0) {
            r.status = ObsStatus::Hit;
            Evidence e;
            e.detail = "Win32_Fan+VoltageProbe+CacheMemory+TemperatureProbe hepsi 0 örnek "
                       "(QEMU boşluğu — yama kapatamıyor)";
            e.source = "parti3:zhaodice/qemu-anti-detection README 'Flaws' bölümü";
            e.weight = 2; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
            Evidence e;
            e.detail = "sensör sınıfları dolu (fan=" + std::to_string((int)fan) +
                        " volt=" + std::to_string((int)volt) + " cache=" +
                        std::to_string((int)cache) + " temp=" + std::to_string((int)temp) + ")";
            e.weight = 1; r.evidence.push_back(e);
        }
#elif defined(VMD_OS_LINUX)
        // Eşlenik: hwmon + thermal birlikte boşsa zayıf ipucu (gerçek kutuda hwmon dolu).
        auto hw = list_dir("/sys/class/hwmon");
        auto th = list_dir("/sys/class/thermal");
        if (hw.empty() && th.empty()) {
            r.status = ObsStatus::Hit;
            Evidence e;
            e.detail = "hwmon+thermal sysfs ikisi de boş (QEMU/konteyner boşluğu)";
            e.source = "parti3:zhaodice/qemu-anti-detection";
            e.weight = 2; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Sensör sınıflarının toplu boşluğu";
    }

void register_family_d2wmi() {

    // ---- WMI: Win32_ComputerSystem ------------------------------------------
    VMD_METRIC_FN("wmi2.cs.manufacturer", "wmi", 1.5f, mb_wmi2_cs_manufacturer);

    VMD_METRIC_FN("wmi2.cs.model", "wmi", 1.4f, mb_wmi2_cs_model);

    // ---- WMI: Win32_BIOS -----------------------------------------------------
    VMD_METRIC_FN("wmi2.bios.manufacturer", "wmi", 1.4f, mb_wmi2_bios_manufacturer);

    // ---- WMI: Win32_BaseBoard ------------------------------------------------
    VMD_METRIC_FN("wmi2.baseboard.manufacturer", "wmi", 1.3f, mb_wmi2_baseboard_manufacturer);

    // ---- WMI: Win32_DiskDrive -------------------------------------------------
    VMD_METRIC_FN("wmi2.diskdrive.model", "wmi", 1.4f, mb_wmi2_diskdrive_model);

    // ---- WMI: Win32_NetworkAdapter açıklaması + sürücü ------------------------
    VMD_METRIC_FN("wmi2.netadapter.description", "wmi", 1.3f, mb_wmi2_netadapter_description);

    // ---- WMI: Win32_NetworkAdapter MAC OUI ------------------------------------
    VMD_METRIC_FN("wmi2.netadapter.mac", "wmi", 1.3f, mb_wmi2_netadapter_mac);

    // ---- WMI: Win32_PnPEntity ACPI HID ----------------------------------------
    VMD_METRIC_FN("wmi2.pnp.acpi_hid", "wmi", 1.4f, mb_wmi2_pnp_acpi_hid);

    // ---- WMI: PCI satıcı kimlikleri -------------------------------------------
    VMD_METRIC_FN("wmi2.pnp.pci_ven", "wmi", 1.4f, mb_wmi2_pnp_pci_ven);

    // ---- WMI: Win32_Service VM hizmetleri -------------------------------------
    VMD_METRIC_FN("wmi2.service.vm", "wmi", 1.3f, mb_wmi2_service_vm);

    // ---- WMI: Win32_VideoController --------------------------------------------
    VMD_METRIC_FN("wmi2.video.name", "wmi", 1.3f, mb_wmi2_video_name);

    // ---- Kanal 9: GetUserNameA --------------------------------------------------
    VMD_METRIC_FN("wmi2.username.vm", "wmi", 1.1f, mb_wmi2_username_vm);

    // ---- Kanal 8: süreç anlık görüntüsü + parti beslemesi ----------------------
#if VMD_HAS_SIGS_WMI
    VMD_METRIC_FN("wmi2.process.vm", "wmi", 1.4f, mb_wmi2_process_vm);
#endif

    // ---- süreç sayısı (sandbox zayıf sinyali) ------------------------------------
    VMD_METRIC_FN("wmi2.process.count", "wmi", 0.8f, mb_wmi2_process_count);

    // ---- bilinen VM makine adları -------------------------------------------------
    VMD_METRIC_FN("wmi2.computername.vm", "wmi", 0.8f, mb_wmi2_computername_vm);

    // ---- thermal bölge yokluğu (VM'lerde çoğunlukla 0) -----------------------------
    VMD_METRIC_FN("wmi2.thermal.count", "thermal", 0.8f, mb_wmi2_thermal_count);

    // ---- batarya yokluğu (masaüstü VM'lerde tipik) ---------------------------------
    VMD_METRIC_FN("wmi2.battery.absent", "thermal", 0.8f, mb_wmi2_battery_absent);

    // ---- sensör sınıfları toplu boş (QEMU yamasının kapatamadığı delik) ------------
    VMD_METRIC_FN("wmi2.sensor_classes_empty", "thermal", 0.7f, mb_wmi2_sensor_classes_empty);

} // register_family_d2wmi

} // namespace vmd
