// vmd — family_artifacts.cpp
// Aile: artifacts — sanallaştırma dosya/sürücü/mimari artefaktları (Windows: dosya varlığı,
// Linux: PCI virtio/VMWARE cihazı taraması canlı).
// Kanıt kökenleri: al-khaser, pafish, sandbox-artifact-detector, Fern89.
#include "vmd/metric.h"
#include <cstdio>
#include <string>
#if defined(VMD_OS_LINUX)
  #include <dirent.h>   // POSIX (yalnız Linux eşlenikleri)
#endif
#include <vector>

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

const char* kArtifactFiles[] = {
    // D18: vmci.sys / vmnet*.sys / vmnetuserif.sys KONAK sürücüleridir (VMware
    // kuran gerçek PC'nin drivers dizininde yaşarlar) — çıkarıldılar.
    "C:\\Windows\\System32\\drivers\\VBoxMouse.sys",
    "C:\\Windows\\System32\\drivers\\VBoxGuest.sys",
    "C:\\Windows\\System32\\drivers\\VBoxVideo.sys",
    "C:\\Windows\\System32\\drivers\\vboxvideo.sys",
    "C:\\Windows\\System32\\drivers\\vmmouse.sys",
    "C:\\Windows\\System32\\drivers\\vmx_svga.sys",
    "C:\\Windows\\System32\\VBoxTray.exe",
    "C:\\Windows\\System32\\VBoxService.exe",
    "C:\\Windows\\System32\\vmtoolsd.exe",
    "C:\\Windows\\System32\\vmwaretray.exe",
    "C:\\Windows\\System32\\vmwareuser.exe",
    "C:\\Windows\\System32\\qemu-ga.exe",
    "C:\\Windows\\System32\\xenservice.exe",
    "C:\\Windows\\System32\\prl_tools.exe",
    "C:\\Windows\\System32\\prl_cc.exe",
    "C:\\Program Files\\VMware\\VMware Tools\\VMwareTray.exe",
    "C:\\Program Files\\Oracle\\VirtualBox Guest Additions\\",
    "C:\\Program Files\\QEMU-ga\\",
};

// Linux PCI cihaz vendor:device — virtio 0x1af4 (KVM/QEMU), VMware 0x15ad, VBox 0x80ee, Xen.
const char* kPciVendors[] = {"0x1af4", "0x15ad", "0x80ee"};

bool pci_vendor_present(std::string& found) {
    std::string devs = read_file_str("/proc/bus/pci/devices");
    if (devs.empty()) return false;
    // satır biçimi: "0000:00:03.0 1af4 1000 ..." — ilk iki bayt grubu vendor.
    for (const char* v : kPciVendors) {
        if (devs.find(v) != std::string::npos) { found = v; return true; }
    }
    return false;
}

} // namespace

    static void mb_artifacts_files(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        int n = 0;
        for (const char* p : kArtifactFiles) {
            if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
                Evidence e; e.detail = std::string("dosya var: ") + p;
                e.source = "manual:al-khaser/pafish"; e.weight = 9; r.evidence.push_back(e);
                ++n;
            }
        }
        if (n) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_artifacts_pci_vendor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        std::string found;
        if (pci_vendor_present(found)) {
            Evidence e; e.detail = "PCI vendor " + found + " (virtio/VMware/VBox cihazı)";
            e.source = "manual:qemu-anti-detection+hwid ailesi"; e.weight = 9;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux kanalı (Windows: setupapi cihaz numaralandırma D2)";
        e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_artifacts_device_handles(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: pafish vmware.c vmware_devices() — CreateFile("\\\\.\\HGFS"/"\\\\.\\vmci") başarılı
        // olur. Cihaz adı kanalı: sürücü varlığından bağımsız, doğrudan VM cihazına dokunur.
#if defined(VMD_OS_WINDOWS)
        const char* devs[] = {"\\\\.\\HGFS", "\\\\.\\vmci", "\\\\.\\VBoxGuest", "\\\\.\\VBoxTray",
                              "\\\\.\\VBoxMouse", "\\\\.\\qemu-ga", "\\\\.\\Xenevtchn"};
        for (const char* d : devs) {
            HANDLE h = CreateFileA(d, GENERIC_READ, FILE_SHARE_READ, nullptr,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (h != INVALID_HANDLE_VALUE) {
                CloseHandle(h);
                Evidence e; e.detail = std::string("cihaz açıldı: ") + d;
                e.source = "parti1:a0rtega/pafish"; e.weight = 9;
                r.evidence.push_back(e);
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı (pafish cihaz kanalı)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_artifacts_acpi_hardware_ids(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: splintersfury/kernel-vm-detection-techniques-by-drivers README vektör 5:
        // ACPI\QEMU0002 (GED — QEMU'ya özgü), ACPI\VMW0001 (VMware/Hyper-V Nesil Sayacı) — gerçek
        // donanımın ACPI ID'inde bu imzalar bulunmaz.
#if defined(VMD_OS_LINUX)
        // canlı kanal: /sys/bus/acpi/devices/*/hid
        const char* marks[] = {"QEMU", "VMW", "BOCHS", "VBOX", "XEN"};
        if (DIR* d = opendir("/sys/bus/acpi/devices")) {
            while (dirent* en = readdir(d)) {
                const std::string dev = en->d_name;
                if (dev == "." || dev == "..") continue;
                const std::string hid = read_file_str(
                    ("/sys/bus/acpi/devices/" + dev + "/hid").c_str());
                if (hid.empty()) continue;
                for (const char* m : marks) {
                    if (hid.find(m) != std::string::npos) {
                        Evidence e;
                        e.detail = "ACPI cihazı " + dev + " hid = \"" + hid + "\"";
                        e.source = "parti1:splintersfury/kernel-vm-detection-techniques-by-drivers";
                        e.weight = 9;
                        r.evidence.push_back(e);
                        break;
                    }
                }
            }
            closedir(d);
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#elif defined(VMD_OS_WINDOWS)
        // D2: Win32_PnPEntity / CM_Get_DevNode_Enum — ACPI\QEMU0002, ACPI\VMW0001 sorgusu.
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: Win32_PnPEntity D2 (vgk vektör 5)"; e.weight = 0;
        r.evidence.push_back(e);
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_artifacts_dmi_files(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const char* paths[] = {"/proc/xen", "/dev/vmmon", "/dev/vboxguest",
                               "/dev/vmblock", "/dev/kvm", "/dev/virtio-ports"};
        for (const char* p : paths) {
            std::FILE* f = std::fopen(p, "rb");
            if (f) {
                std::fclose(f);
                Evidence e; e.detail = std::string("cihaz düğümü var: ") + p;
                e.source = "manual:fern89/sandbox-detect"; e.weight = 7;
                r.evidence.push_back(e);
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

// D18: tek artefakt-dosyası sondası. Dönüş: 1=hit, 0=miss, -1=kanal yok.
static int probe_one_artifact(const char* p) {
#if defined(VMD_OS_WINDOWS)
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES ? 1 : 0;
#else
    (void)p;
    return -1;
#endif
}

void register_family_artifacts() {
    // D18: imza-metrik yükseltmesi — her artefakt dosyası ayrı tekniktir
    // (al-khaser sayım deseni).
    auto& reg = MetricRegistry::get();
    constexpr size_t kNFiles = sizeof(kArtifactFiles) / sizeof(kArtifactFiles[0]);
    for (size_t i = 0; i < kNFiles; ++i) {
        const char* p = kArtifactFiles[i];
        const std::string id = "art.file[" + std::to_string(i) + "] " + p;
        reg.add(id, "artifacts", 1.0f, [id, p](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "artifacts"; r.weight = 1.0f;
            const int rc = probe_one_artifact(p);
            if (rc == 1) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("dosya var: ") + p;
                e.source = "manual:al-khaser/pafish"; e.weight = 9;
                r.evidence.push_back(e);
            } else if (rc == 0) r.status = ObsStatus::Miss;
            else {
                r.status = ObsStatus::Unavailable;
                Evidence e; e.detail = "Windows kanalı"; e.weight = 0;
                r.evidence.push_back(e);
            }
            return r;
        });
    }

    VMD_METRIC_FN("artifacts.files", "artifacts", 1.2f, mb_artifacts_files);

    VMD_METRIC_FN("artifacts.pci_vendor", "artifacts", 1.1f, mb_artifacts_pci_vendor);

    VMD_METRIC_FN("artifacts.device_handles", "artifacts", 1.1f, mb_artifacts_device_handles);

    VMD_METRIC_FN("artifacts.acpi_hardware_ids", "artifacts", 1.2f, mb_artifacts_acpi_hardware_ids);

    VMD_METRIC_FN("artifacts.dmi_files", "artifacts", 0.8f, mb_artifacts_dmi_files);
}

} // namespace vmd
