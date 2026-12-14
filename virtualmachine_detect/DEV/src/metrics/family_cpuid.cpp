// vmd — family_cpuid.cpp
// Aile: cpuid — CPUID tabanlı hipervizör kanıt (yaprak 0x40000000 imzaları, yaprak 1 ECX.31,
// marka dizisi, Hyper-V kök-partisyon istisnası — VMP runtime/core.cc deseni).
// Kanıt kökenleri: al-khaser, VMAware, pafish, IgorKorkin/HypervisorsDetection, vmp_core.
#include "vmd/metric.h"
#include <cstring>

#if defined(VMD_ARCH_X86)
  #if defined(VMD_OS_WINDOWS)
    #include <intrin.h>
  #else
    #include <cpuid.h>
  #endif
#endif

namespace vmd {
namespace {

// Kaynak md bölüm 30 kataloğu + parti beslemesi (generated_signatures.h, D3+).
struct VendorSig { const char* sig; const char* name; float w; };
const VendorSig kHypervisorSigs[] = {
    // tohumlar (bölüm 30):
    {"VMwareVMware", "VMware", 10},
    {"KVMKVMKVM",    "KVM",    10},
    {"XenVMMXenVMM", "Xen",    10},
    {"VBoxVBoxVBox", "VirtualBox", 10},
    {"Microsoft Hv",  "Hyper-V", 10},
    {"prl hyperv",   "Parallels", 10},
    {"VrVrVrVr",     "QEMU(TCG)", 10},
    {"TCGTCGTCGTCG", "QEMU(TCG)", 10},
    {"lrpepyh vr",   "Parallels", 10},
    {"TCGTCG",       "QEMU", 8},
    // PARTİ 1 öğrenimi — kanıt: NotRequiem/VMAwear src/vmaware.hpp brand_table (12 bayt padding dahil):
    {"Linux KVM Hv", "KVM+HyperV-enlightenment", 10},
    {"bhyve bhyve ", "bhyve", 10},
    {"BHyVE BHyVE ", "bhyve", 10},
    {"ACRNACRNACRN", "ACRN", 10},
    {" QNXQVMBSQG ", "QNX hypervisor", 10},
    {"QXNQSBMV",    "QNX hypervisor", 9},
    {"___ NVMM ___", "NVMM", 10},
    {"OpenBSDVMM58", "OpenBSD VMM", 10},
    {"HAXMHAXMHAXM", "Intel HAXM", 10},
    {"UnisysSpar64", "Unisys s-Par", 10},
    {"SRESRESRESRE", "LMHS", 10},
    {"Jailhouse",    "Jailhouse", 9},
    {"EVMMEVMMEVMM", "Intel KGT", 10},
    {"Barevisor!",   "Barevisor", 10},
    {"MiniVisor",    "MiniVisor", 9},
    {"IntelTDX",     "Intel TDX", 10},
    {"LKVMLKVMLKVM", "LKVM", 10},
    {"Neko Project", "Neko Project II", 10},
    {"NoirVisor ZT", "NoirVisor", 10},
    {"Compaq FX!32", "Compaq FX!32", 10},
    {"Insignia 586", "Insignia", 10},
    {"ConnectixCPU", "Connectix", 10},
    {"Apple VZ",     "Apple VZ", 10},
};

bool raw_cpuid(unsigned leaf, unsigned sub, int out[4]) {
#if defined(VMD_ARCH_X86)
    #if defined(VMD_OS_WINDOWS)
        __cpuidex(out, (int)leaf, (int)sub);
        return true;
    #else
        return __get_cpuid_count(leaf, sub,
            (unsigned*)&out[0], (unsigned*)&out[1], (unsigned*)&out[2], (unsigned*)&out[3]);
    #endif
#else
    (void)leaf; (void)sub; (void)out;
    return false;
#endif
}

void append_hit(MetricResult& r, const std::string& detail, const char* repo, int w) {
    Evidence e; e.detail = detail; e.source = repo; e.weight = w;
    r.evidence.push_back(e);
    r.status = ObsStatus::Hit;
}

} // namespace

    static void mb_cpuid_hv_leaf(MetricResult& r, const MetricContext& ctx) {
        int c[4] = {0, 0, 0, 0};
        if (!raw_cpuid(0x40000000u, 0, c)) { r.status = ObsStatus::Unavailable; }
        else {
            char sig[13]; std::memcpy(sig, &c[1], 4); std::memcpy(sig + 4, &c[2], 4);
            std::memcpy(sig + 8, &c[3], 4); sig[12] = 0;
            const std::string s = sig;
            bool hit = !s.empty();
            for (const auto& v : kHypervisorSigs) {
                if (s.find(v.sig) != std::string::npos) {
                    append_hit(r, "CPUID 0x40000000 = \"" + s + "\" (" + v.name + ")",
                               "manual:al-khaser+VMAware", v.w);
                    hit = true;
                }
            }
            if (!hit) {
                r.status = ObsStatus::Miss;
                Evidence e; e.detail = "hipervizör yaprağı imzası yok (\"" + s + "\" boş/yabancı)";
                e.weight = 1; r.evidence.push_back(e);
            }
        }
    }

    static void mb_cpuid_ecx31_hypervisor_bit(MetricResult& r, const MetricContext& ctx) {
        int c[4] = {0, 0, 0, 0};
        if (!raw_cpuid(1u, 0, c)) { r.status = ObsStatus::Unavailable; }
        else if (c[2] & (1 << 31)) {
            append_hit(r, "CPUID.1 ECX bit31=1 — hipervizör mevcut", "manual:pafish", 8);
        } else {
            r.status = ObsStatus::Miss;
            Evidence e; e.detail = "ECX bit31=0"; e.weight = 1; r.evidence.push_back(e);
        }
    }

    static void mb_cpuid_brand_string(MetricResult& r, const MetricContext& ctx) {
        int c[4] = {0, 0, 0, 0};
        char brand[49];
        std::memset(brand, 0, sizeof brand);
        bool ok = raw_cpuid(0x80000002u, 0, c); std::memcpy(brand + 0, c, 16);
        ok = ok && raw_cpuid(0x80000003u, 0, c); std::memcpy(brand + 16, c, 16);
        ok = ok && raw_cpuid(0x80000004u, 0, c); std::memcpy(brand + 32, c, 16);
        if (!ok) { r.status = ObsStatus::Unavailable; }
        else {
            const std::string b = brand;
            const char* names[] = {"VMware", "Virtual", "QEMU", "KVM", "VirtualBox",
                                  "Xen", "Parallels", "Hyper-V", "Bochs", "TCG", "innotek"};
            for (const char* n : names) {
                if (b.find(n) != std::string::npos) {
                    append_hit(r, "marka: \"" + std::string(brand) + "\"", "manual:VMAware", 6);
                    break;
                }
            }
            if (r.status != ObsStatus::Hit) {
                r.status = ObsStatus::Miss;
                Evidence e; e.detail = "marka: \"" + std::string(brand) + "\""; e.weight = 1;
                r.evidence.push_back(e);
            }
        }
    }

    static void mb_cpuid_hv_leaf_size(MetricResult& r, const MetricContext& ctx) {
        int c[4] = {0, 0, 0, 0};
        if (!raw_cpuid(0x40000000u, 0, c)) { r.status = ObsStatus::Unavailable; }
        else {
            const unsigned n = (unsigned)c[0];
            if (n >= 0x40000001u && n <= 0x4000ffffu) {
                append_hit(r, "hipervizör yaprak alanı var (EAX=0x" + std::to_string(n) + ")",
                           "manual:IgorKorkin/HypervisorsDetection", 5);
            } else { r.status = ObsStatus::Miss; }
        }
    }

    // Hyper-V kök-partisyon istisnası (VMP core.cc:271-281): imza "Microsoft Hv" VE
    // 0x40000003.EBX bit0 → hipervizör mevcuttur ama konak KÖKTÜR (VBS/Hyper-V sunucu) —
    // yanlış-pozitif bastırma sinyali (motor istisnası bunu okur).
    static void mb_cpuid_hyperv_root_partition(MetricResult& r, const MetricContext& ctx) {
        (void)ctx;
        int c[4] = {0, 0, 0, 0};
        if (!raw_cpuid(0x40000000u, 0, c)) { r.status = ObsStatus::Unavailable; return; }
        // imza: EBX:ECX:EDX (üç yazmaç) — "Microsoft Hv"
        std::string sig;
        for (int i = 1; i <= 3; ++i) {
            const char* bytes = reinterpret_cast<const char*>(&c[i]);
            for (int b = 0; b < 4; ++b)
                sig.push_back(bytes[b]);
        }
        if (sig.find("Microsoft Hv") == std::string::npos) {
            r.status = ObsStatus::Miss;
            Evidence e; e.detail = "hipervizör imzası Hyper-V değil (kök-partisyon testi uygulanamaz)";
            e.weight = 1; r.evidence.push_back(e);
            return;
        }
        int h[4] = {0, 0, 0, 0};
        if (!raw_cpuid(0x40000003u, 0, h)) { r.status = ObsStatus::Unavailable; return; }
        if (h[1] & 1) {
            append_hit(r, "Hyper-V KÖK-PARTİSYON (0x40000003.EBX bit0=1) — konak-rolü, VM değil",
                       "vmp:runtime/core.cc:271-281", 9);
        } else {
            r.status = ObsStatus::Miss;
            Evidence e; e.detail = "Hyper-V konuk-partisyon (EBX bit0=0) — kök değil";
            e.weight = 2; r.evidence.push_back(e);
        }
    }

void register_family_cpuid() {
    VMD_METRIC_FN("cpuid.hyperv_root_partition", "cpuid", 1.3f, mb_cpuid_hyperv_root_partition);

    VMD_METRIC_FN("cpuid.hv_leaf", "cpuid", 1.5f, mb_cpuid_hv_leaf);

    VMD_METRIC_FN("cpuid.ecx31_hypervisor_bit", "cpuid", 1.2f, mb_cpuid_ecx31_hypervisor_bit);

    VMD_METRIC_FN("cpuid.brand_string", "cpuid", 1.0f, mb_cpuid_brand_string);

    VMD_METRIC_FN("cpuid.hv_leaf_size", "cpuid", 0.6f, mb_cpuid_hv_leaf_size);
}

} // namespace vmd
