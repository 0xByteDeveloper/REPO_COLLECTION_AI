// vmd — family_firmware.cpp
// Aile: firmware — SMBIOS/DMI/ACPI tabloları (GetSystemFirmwareTable Windows;
// /sys/devices/virtual/dmi/id Linux — canlı). VMP'nin ExportedIsVirtualMachinePresent
// 3. kanalıyla aynı; imzalar bölüm 30 kataloğundan.
#include "vmd/metric.h"
#include <cstdio>
#include <string>

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
#endif

namespace vmd {
namespace {

std::string read_file_str(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::string out;
    char buf[512];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    std::fclose(f);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' '))
        out.pop_back();
    return out;
}

const char* kFwMarks[] = {"VMware", "VBox", "VirtualBox", "innotek", "QEMU", "Xen",
                           "Parallels", "Bochs", "Hyper-V", "KVM", "virt"};

} // namespace

    static void mb_firmware_dmi_vendor(MetricResult& r, const MetricContext& ctx) {
        // Linux: DMI sys_vendor/bios_vendor — konuk çekirdeği DMI'yı hiper yöneticiden alır.
#if defined(VMD_OS_LINUX)
        const char* files[] = {
            "/sys/devices/virtual/dmi/id/sys_vendor",
            "/sys/devices/virtual/dmi/id/bios_vendor",
            "/sys/devices/virtual/dmi/id/board_vendor",
            "/sys/devices/virtual/dmi/id/product_name",
        };
        for (const char* f : files) {
            const std::string v = read_file_str(f);
            if (v.empty()) continue;
            for (const char* m : kFwMarks) {
                std::string hay = v;
                for (auto& c : hay) c = (char)std::tolower((unsigned char)c);
                std::string needle(m);
                for (auto& c : needle) c = (char)std::tolower((unsigned char)c);
                if (hay.find(needle) != std::string::npos) {
                    Evidence e; e.detail = std::string(f) + " = \"" + v + "\"";
                    e.source = "manual:vmp_core/ExportedIsVirtualMachinePresent(Linux yolu)"; e.weight = 9;
                    r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit;
        else {
            r.status = ObsStatus::Miss;
            Evidence e; e.detail = "DMI satıcı dizisi sanallaştırma imzası taşımıyor";
            e.weight = 1; r.evidence.push_back(e);
        }
#elif defined(VMD_OS_WINDOWS)
        // SMBIOS tablosunu çek ve ham baytlarda imza ara (VMP deseni: GetSystemFirmwareTable).
        const DWORD prov[] = {'S', 'M', 'B', 'I'};  // "RSMB" gibi sağlayıcı imzaları
        (void)prov;
        // D2: GetSystemFirmwareTable('RSMB'/'RSDT') tam gerçekleme — burada tohum kaydı.
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "RSMB/RSDT kanalı D2'de (GetSystemFirmwareTable)";
        e.weight = 0; r.evidence.push_back(e);
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_firmware_acpi_oem(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string acpi = read_file_str("/sys/firmware/acpi/tables/DSDT");
        if (!acpi.empty()) {
            // ACPI tablosu başlığında OEM imzası bulunur; ham tarama yeterli kanıttır.
            for (const char* m : kFwMarks) {
                if (acpi.find(m) != std::string::npos) {
                    Evidence e; e.detail = std::string("DSDT içinde \"") + m + "\" imzası";
                    e.source = "manual:VMAware/acpi"; e.weight = 7;
                    r.evidence.push_back(e);
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux kanalı (Windows: EnumSystemFirmwareTables D2)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

void register_family_firmware() {
    VMD_METRIC_FN("firmware.dmi_vendor", "firmware", 1.4f, mb_firmware_dmi_vendor);

    VMD_METRIC_FN("firmware.acpi_oem", "firmware", 1.0f, mb_firmware_acpi_oem);
}

} // namespace vmd
