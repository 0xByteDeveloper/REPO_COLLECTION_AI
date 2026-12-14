// vmd — family_kernel.cpp
// Aile: kernel — çekirdek/hiper yöneticiden gelen yanıt kanalları:
//  - Linux: /proc/cpuinfo "hypervisor" bayrağı (canlı), vmexit sayaçları
//  - Windows: NtQuerySystemInformation (SystemKernelDebuggerInformation, SystemFirmwareTable)
// Kanıt kökenleri: al-khaser, VMP (KernelDebugger), hzqst.
#include "vmd/metric.h"
#include <cstdio>
#include <string>

namespace vmd {
namespace {

std::string read_file_str(const char* path, size_t cap = 65536) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::string out;
    char buf[4096];
    size_t n, total = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0 && total < cap) {
        out.append(buf, n);
        total += n;
    }
    std::fclose(f);
    return out;
}

} // namespace

    static void mb_kernel_cpuinfo_hypervisor_flag(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string ci = read_file_str("/proc/cpuinfo");
        const bool has = ci.find("hypervisor") != std::string::npos;  // bayrak sütununda
        if (has) {
            Evidence e; e.detail = "/proc/cpuinfo flags içinde \"hypervisor\" bayrağı";
            e.source = "manual:VMAware+GoDefender"; e.weight = 9;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux kanalı (Windows: CPUID ailesi karşılığı)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_kernel_debugger_enabled(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        // VMP deseni: KdDebuggerEnabled/KdDebuggerNotPresent (SharedUserData + NtQSI).
        // D2: NtQuerySystemInformation(SystemKernelDebuggerInformation) tam gerçekleme.
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "NtQSI kanalı D2"; e.weight = 0; r.evidence.push_back(e);
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_kernel_hyperv_driver_objects(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: al-khaser AntiVM/HyperV.cpp — \Driver dizininde VMBusHID/vmbus/vmgid/
        // IndirectKmd/HyperVideo/hyperkbd; \GLOBAL?? içinde VMBUS#/VDRVROOT/VmGenerationCounter/VmGid.
#if defined(VMD_OS_WINDOWS)
        // D2: NtQueryDirectoryObject gerçeklemesi (al-khaser enumerate_object_directory birebir).
        // Sabitler burada kalıcı — besleme protokolüne göre kodlanacak kanal planı:
        //   \Driver    → VMBusHID, vmbus, vmgid, IndirectKmd, HyperVideo, hyperkbd
        //   \GLOBAL?? → VMBUS#*, VDRVROOT, VmGenerationCounter, VmGid
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "NtQueryDirectoryObject kanalı D2 (al-khaser HyperV.cpp sabitleri hazır)";
        e.weight = 0; r.evidence.push_back(e);
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_kernel_dmesg_firmware(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        // dmesg'de hypervisor/qemu/vmware başlangıç izleri (DMESG kısıtını gerektirir).
        const std::string d = read_file_str("/dev/kmsg");
        if (d.empty()) { r.status = ObsStatus::Miss; }
        else {
            const char* marks[] = {"Hypervisor", "hypervisor", "VMware", "VBOX", "qemu",
                                    "KVM", "Xen", "Hyper-V"};
            for (const char* m : marks) {
                if (d.find(m) != std::string::npos) {
                    Evidence e; e.detail = std::string("/dev/kmsg içinde \"") + m + "\"";
                    e.source = "manual:kernel ailesi"; e.weight = 5;
                    r.evidence.push_back(e);
                }
            }
            if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

void register_family_kernel() {
    VMD_METRIC_FN("kernel.cpuinfo_hypervisor_flag", "kernel", 1.4f, mb_kernel_cpuinfo_hypervisor_flag);

    VMD_METRIC_FN("kernel.debugger_enabled", "kernel", 1.0f, mb_kernel_debugger_enabled);

    VMD_METRIC_FN("kernel.hyperv_driver_objects", "kernel", 1.1f, mb_kernel_hyperv_driver_objects);

    VMD_METRIC_FN("kernel.dmesg_firmware", "kernel", 0.8f, mb_kernel_dmesg_firmware);
}

} // namespace vmd
