// vmd — family_registry.cpp
// Aile: registry — HKLM servis/sürücü/BIOS kayıt anahtarı sinyalleri (Windows).
// Kanıt kökenleri: al-khaser, pafish (registry_keys), VMAware, arxhr007, hzqst/VmwareHardenedLoader.
#include "vmd/metric.h"
#include <vector>
#include <cstdlib>
#include <string>

#if defined(VMD_OS_WINDOWS)
  #include <winreg.h>
#endif

namespace vmd {
namespace {

struct KeyProbe { const char* subkey; const char* value; };
const char* kRegRoot = "HARDWARE\\DESCRIPTION\\System";

// bölüm 30 kataloğu tohumu + parti beslemesiyle genişler (generated_signatures.h, D3+)
const char* kServiceKeys[] = {
    "SYSTEM\\CurrentControlSet\\Services\\VBoxDrv",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxMouse",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxVideo",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxGuest",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxSF",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxUSB",
    "SYSTEM\\CurrentControlSet\\Services\\vmci",
    "SYSTEM\\CurrentControlSet\\Services\\vmmouse",
    "SYSTEM\\CurrentControlSet\\Services\\vmnet",
    "SYSTEM\\CurrentControlSet\\Services\\vmx86",
    "SYSTEM\\CurrentControlSet\\Services\\vmware-vmci",
    "SYSTEM\\CurrentControlSet\\Services\\qemu-ga",
    "SYSTEM\\CurrentControlSet\\Services\\xenevtchn",
    "SYSTEM\\CurrentControlSet\\Services\\xennet",
    "SYSTEM\\CurrentControlSet\\Services\\xensvc",
    "SYSTEM\\CurrentControlSet\\Services\\prl_dd",
    "SYSTEM\\CurrentControlSet\\Services\\prl_tg",
};

const KeyProbe kBiosProbes[] = {
    {"HARDWARE\\DESCRIPTION\\System\\BIOS", "SystemManufacturer"},
    {"HARDWARE\\DESCRIPTION\\System\\BIOS", "SystemProductName"},
    {"HARDWARE\\DESCRIPTION\\System", "SystemBiosVersion"},
    {"HARDWARE\\DESCRIPTION\\System", "VideoBiosVersion"},
    // parti1 kanıtı: al-khaser VMWare.cpp vmware_reg_key_value — SystemManufacturer/Product:
    {"SYSTEM\\ControlSet001\\Control\\SystemInformation", "SystemManufacturer"},
    {"SYSTEM\\ControlSet001\\Control\\SystemInformation", "SystemProductName"},
};

bool reg_has_value(const char* subkey, const char* value, std::string& out) {
#if defined(VMD_OS_WINDOWS)
    HKEY h = nullptr;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, subkey, 0, KEY_READ, &h) != ERROR_SUCCESS)
        return false;
    char buf[256]; DWORD sz = sizeof buf; DWORD ty = 0;
    const bool ok = RegQueryValueExA(h, value, nullptr, &ty, (LPBYTE)buf, &sz) == ERROR_SUCCESS;
    RegCloseKey(h);
    if (ok) out.assign(buf, sz ? strnlen(buf, sz) : 0);
    return ok;
#else
    (void)subkey; (void)value; (void)out;
    return false;
#endif
}

bool reg_key_exists(const char* subkey) {
#if defined(VMD_OS_WINDOWS)
    HKEY h = nullptr;
    const bool ok = RegOpenKeyExA(HKEY_LOCAL_MACHINE, subkey, 0, KEY_READ, &h) == ERROR_SUCCESS;
    if (ok) RegCloseKey(h);
    return ok;
#else
    (void)subkey;
    return false;
#endif
}

} // namespace

    static void mb_registry_services(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        int n = 0;
        for (const char* k : kServiceKeys) {
            if (reg_key_exists(k)) {
                Evidence e; e.detail = std::string("anahtar var: ") + k;
                e.source = "manual:al-khaser+pafish"; e.weight = 9; r.evidence.push_back(e);
                ++n;
            }
        }
        if (n > 0) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_registry_bios_fields(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        const char* marks[] = {"VMware", "VMW", "VBox", "VirtualBox", "innotek",
                               "QEMU", "Xen", "Parallels", "Bochs", "Hyper-V"};
        for (const auto& p : kBiosProbes) {
            std::string v;
            if (reg_has_value(p.subkey, p.value, v)) {
                for (const char* m : marks) {
                    if (v.find(m) != std::string::npos) {
                        Evidence e; e.detail = std::string(p.value) + " = \"" + v + "\"";
                        e.source = "manual:al-khaser/registry"; e.weight = 9;
                        r.evidence.push_back(e);
                        break;
                    }
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_registry_scsi_identifier(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        // pafish: HARDWARE\DEVICEMAP\Scsi\...\Identifier → "VBOX"/"VMWARE"/"QEMU" disk modeli
        const char* marks[] = {"VBOX", "VMWARE", "QEMU", "VIRTIO"};
        for (int port = 0; port < 4; ++port) {
            char k[160];
            std::snprintf(k, sizeof k,
                "HARDWARE\\DEVICEMAP\\Scsi\\Scsi Port %d\\Scsi Bus 0\\Target Id 0\\Logical Unit Id 0",
                port);
            std::string v;
            if (reg_has_value(k, "Identifier", v)) {
                for (const char* m : marks) {
                    if (v.find(m) != std::string::npos) {
                        Evidence e; e.detail = "Scsi Identifier = \"" + v + "\"";
                        e.source = "manual:pafish/registry_scsi"; e.weight = 8;
                        r.evidence.push_back(e);
                    }
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_registry_default_ttl(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: SherbekjonDev/vmdetect check_ttl — DefaultTTL=64 Windows'ta Linux izi.
#if defined(VMD_OS_WINDOWS)
        std::string v;
        if (reg_has_value("SYSTEM\\CurrentControlSet\\Services\\Tcpip\\Parameters",
                          "DefaultTTL", v)) {
            const int ttl = std::atoi(v.c_str());
            if (ttl == 64) {
                Evidence e; e.detail = "DefaultTTL=64 — Windows'ta Linux varsayilanı (tunnel/çeviri izi)";
                e.source = "parti1:SherbekjonDev/vmdetect"; e.weight = 6;
                r.evidence.push_back(e);
                r.status = ObsStatus::Hit;
            } else if (ttl != 128) {
                Evidence e; e.detail = "DefaultTTL=" + std::to_string(ttl) + " (olağan dışı)";
                e.source = "parti1:SherbekjonDev/vmdetect"; e.weight = 3;
                r.evidence.push_back(e);
                r.status = ObsStatus::Hit;
            } else r.status = ObsStatus::Miss;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı (vmdetect TTL)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

void register_family_registry() {
    VMD_METRIC_FN("registry.services", "registry", 1.3f, mb_registry_services);

    VMD_METRIC_FN("registry.bios_fields", "registry", 1.1f, mb_registry_bios_fields);

    VMD_METRIC_FN("registry.scsi_identifier", "registry", 0.9f, mb_registry_scsi_identifier);

    VMD_METRIC_FN("registry.default_ttl", "registry", 0.9f, mb_registry_default_ttl);
}

} // namespace vmd
