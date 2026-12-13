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
// D18 host-tarafı temizliği: VBoxDrv/VBoxUSB/vmci/vmnet/vmx86/vmware-vmci KONAK
// sürücü/anahtarlarıdır (VMware/VBox KURAN gerçek PC'de bulunur, misafirde değil) —
// "VM içinde miyim?" sorusunda yanlış-pozitif ürettikleri için çıkarıldılar; yerine
// kanonik MİSAFİR sinyalleri (VMTools/VBoxService) eklendi (pafish/vmaware kanon).
const char* kServiceKeys[] = {
    "SYSTEM\\CurrentControlSet\\Services\\VBoxMouse",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxVideo",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxGuest",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxSF",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxService",
    "SYSTEM\\CurrentControlSet\\Services\\vmmouse",
    "SYSTEM\\CurrentControlSet\\Services\\VMTools",
    "SYSTEM\\CurrentControlSet\\Services\\qemu-ga",
    "SYSTEM\\CurrentControlSet\\Services\\xenevtchn",
    "SYSTEM\\CurrentControlSet\\Services\\xennet",
    "SYSTEM\\CurrentControlSet\\Services\\xensvc",
    "SYSTEM\\CurrentControlSet\\Services\\prl_dd",
    "SYSTEM\\CurrentControlSet\\Services\\prl_tg",
};

// pafish kanonu: MİSAFİR-özel kurulum anahtarları (konakta asla yoktur)
const char* kPafishKeys[] = {
    "SOFTWARE\\VMware, Inc.\\VMware Tools",
    "SOFTWARE\\Microsoft\\Virtual Machine\\Guest\\Parameters",   // Hyper-V misafiri
    "SOFTWARE\\Oracle\\VirtualBox Guest Additions",
};

// D18 x3 entegrasyonu — firstscan hasadı (fra-sm/captainhook, puan 627):
// VirtualPC misafir sürücü hizmetleri (checkEmulationRegistry vpcbus/vpcuhub/
// vpc-s3/msvmmouf/ven_5333 deseni — anahtar sondası olarak kanonikleştirildi).
const char* kVpcServiceKeys[] = {
    "SYSTEM\\CurrentControlSet\\Services\\vpcbus",
    "SYSTEM\\CurrentControlSet\\Services\\vpcuhub",
    "SYSTEM\\CurrentControlSet\\Services\\vpc-s3",
    "SYSTEM\\CurrentControlSet\\Services\\msvmmouf",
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

// ------------------------------------------------------------------ D18: imza-metrik
// yükseltmesi (al-khaser sayım deseni: her anahtar denetimi AYRI tekniktir).
// Kanonik listelerin her öğesi kendi metriğine yükselir; familyler aynı kalır.
static void register_canonical_sig_metrics() {
    auto& reg = MetricRegistry::get();
    constexpr size_t kNSvc = sizeof(kServiceKeys) / sizeof(kServiceKeys[0]);
    for (size_t i = 0; i < kNSvc; ++i) {
        const char* k = kServiceKeys[i];
        const std::string id = "regc.svc[" + std::to_string(i) + "] " + k;
        reg.add(id, "registry", 1.2f, [id, k](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "registry"; r.weight = 1.2f;
            if (reg_key_exists(k)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("misafir hizmeti anahtari var: ") + k;
                e.source = "manual:al-khaser+pafish"; e.weight = 9; r.evidence.push_back(e);
            } else r.status = ObsStatus::Miss;
            return r;
        });
    }
    constexpr size_t kNPaf = sizeof(kPafishKeys) / sizeof(kPafishKeys[0]);
    for (size_t i = 0; i < kNPaf; ++i) {
        const char* k = kPafishKeys[i];
        const std::string id = "regc.pafish[" + std::to_string(i) + "] " + k;
        reg.add(id, "registry", 1.3f, [id, k](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "registry"; r.weight = 1.3f;
            if (reg_key_exists(k)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("pafish-kanonu misafir anahtari var: ") + k;
                e.source = "manual:pafish"; e.weight = 9; r.evidence.push_back(e);
            } else r.status = ObsStatus::Miss;
            return r;
        });
    }
    constexpr size_t kNVpc = sizeof(kVpcServiceKeys) / sizeof(kVpcServiceKeys[0]);
    for (size_t i = 0; i < kNVpc; ++i) {
        const char* k = kVpcServiceKeys[i];
        const std::string id = "regc.vpc[" + std::to_string(i) + "] " + k;
        reg.add(id, "registry", 1.2f, [id, k](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "registry"; r.weight = 1.2f;
            if (reg_key_exists(k)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("VirtualPC misafir hizmeti var: ") + k;
                e.source = "firstscan:fra-sm/captainhook"; e.weight = 9; r.evidence.push_back(e);
            } else r.status = ObsStatus::Miss;
            return r;
        });
    }
    constexpr size_t kNBios = sizeof(kBiosProbes) / sizeof(kBiosProbes[0]);
    for (size_t i = 0; i < kNBios; ++i) {
        const KeyProbe p = kBiosProbes[i];
        const std::string id = std::string("regc.bios[") + std::to_string(i) + "] " +
                               p.subkey + " → " + p.value;
        reg.add(id, "registry", 1.1f, [id, p](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "registry"; r.weight = 1.1f;
            std::string v;
            if (reg_has_value(p.subkey, p.value, v)) {
                const char* marks[] = {"VMware", "VMW", "VBox", "VirtualBox", "innotek",
                                       "QEMU", "Xen", "Parallels", "Bochs", "Hyper-V"};
                for (const char* m : marks) {
                    if (v.find(m) != std::string::npos) {
                        r.status = ObsStatus::Hit;
                        Evidence e; e.detail = std::string(p.value) + " = \"" + v + "\"";
                        e.source = "manual:al-khaser/registry"; e.weight = 9;
                        r.evidence.push_back(e);
                        return r;
                    }
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }
}

void register_family_registry() {
    register_canonical_sig_metrics();  // D18: önce imza-metrik yükseltmesi

    VMD_METRIC_FN("registry.services", "registry", 1.3f, mb_registry_services);

    VMD_METRIC_FN("registry.bios_fields", "registry", 1.1f, mb_registry_bios_fields);

    VMD_METRIC_FN("registry.scsi_identifier", "registry", 0.9f, mb_registry_scsi_identifier);

    VMD_METRIC_FN("registry.default_ttl", "registry", 0.9f, mb_registry_default_ttl);
}

} // namespace vmd
