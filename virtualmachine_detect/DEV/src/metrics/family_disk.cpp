// vmd — family_disk.cpp
// Aile: disk — disk modeli/serisi/virtio kanalı (Windows: IOCTL_STORAGE_QUERY_PROPERTY, D2;
// Linux: /sys/block/*/device/{model,vendor} canlı). Kanıt: pafish disk_model, VMAware disk.
#include "vmd/metric.h"
#include <cstdio>
#include <string>
#include <vector>
#if defined(VMD_OS_LINUX)
  #include <dirent.h>   // POSIX (yalnız Linux eşlenikleri)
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

const char* kDiskMarks[] = {"VBOX", "VBOX HARDDISK", "VMWARE", "VMware Virtual",
                            "QEMU", "QEMU HARDDISK", "Virt", "virtio", "XEN",
                            "Virtual disk", "VMware, VMware Virtual disk"};

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(' ');
    size_t b = s.find_last_not_of(' ');
    if (a == std::string::npos) return {};
    return s.substr(a, b - a + 1);
}

} // namespace

    static void mb_disk_model(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        std::vector<std::string> devs = {"sda", "sdb", "vda", "vdb", "nvme0n1", "xvda", "hd0"};
        for (const std::string& d : devs) {
            std::string m = read_file_str(("/sys/block/" + d + "/device/model").c_str());
            if (m.empty()) m = read_file_str(("/sys/block/" + d + "/device/vendor").c_str());
            if (m.empty()) continue;
            for (const char* mk : kDiskMarks) {
                if (m.find(mk) != std::string::npos) {
                    Evidence e; e.detail = "/sys/block/" + d + " model = \"" + trim(m) + "\"";
                    e.source = "manual:pafish/disk_model"; e.weight = 8;
                    r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: STORAGE_PROPERTY_QUERY D2"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_disk_virtio_driver(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        // virtio_blk sürücüsü modül listesindeyse disk virtio kanalındandır (KVM/QEMU imzası).
        const std::string md = read_file_str("/proc/modules");
        const char* kdrivers[] = {"virtio_blk", "virtio_net", "virtio_scsi", "virtio_balloon",
                                  "virtio_console", "vmw_vmci", "vmw_balloon", "vmwgfx",
                                  "vboxvideo", "vboxguest"};
        for (const char* dr : kdrivers) {
            if (md.find(dr) != std::string::npos) {
                Evidence e; e.detail = std::string("çekirdek modülü yüklü: ") + dr;
                e.source = "manual:qemu-anti-detection+hwid"; e.weight = 8;
                r.evidence.push_back(e);
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: cihaz sürücü adları D2"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_disk_scsi_hosts(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        // /sys/class/scsi_host/host*/proc_name: "vmw_pvscsi"/"ata_piix"/"virtio"
        for (int h = 0; h < 8; ++h) {
            const std::string p = "/sys/class/scsi_host/host" + std::to_string(h) + "/proc_name";
            const std::string v = read_file_str(p.c_str());
            if (v.empty()) continue;
            if (v.find("vmw") == 0 || v.find("virtio") == 0 || v.find("vbox") == 0) {
                Evidence e; e.detail = "scsi_host host" + std::to_string(h) + " = " + v;
                e.source = "manual:VMAware/disk"; e.weight = 7;
                r.evidence.push_back(e);
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

void register_family_disk() {
    VMD_METRIC_FN("disk.model", "disk", 1.2f, mb_disk_model);

    VMD_METRIC_FN("disk.virtio_driver", "disk", 1.0f, mb_disk_virtio_driver);

    VMD_METRIC_FN("disk.scsi_hosts", "disk", 0.7f, mb_disk_scsi_hosts);
}

} // namespace vmd
