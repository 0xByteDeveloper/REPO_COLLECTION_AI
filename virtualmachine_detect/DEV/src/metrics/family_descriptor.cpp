// vmd — family_descriptor.cpp
// Aile: descriptor — SIDT/SGDT/SLDT/SMSW/STR (red pill). Bu komutlar kullanıcı modunda
// ayrıcalıklı DEĞİLDIR — sanal makine monitörleri taban adreslerini ötelemez → klasik sinyal.
// Kanıt kökenleri: al-khaser (SIDT/SLDT/SMSW/STR), red-pill literatürü, ShellCode33/VM-Detection.
#include "vmd/metric.h"
#include <cstdio>
#include <cstring>

#if defined(VMD_ARCH_X86)
  #if defined(VMD_OS_WINDOWS)
    #include <intrin.h>
  #else
    #include <x86intrin.h>
  #endif
#endif

namespace vmd {
namespace {

struct Dtr { unsigned long long base; unsigned short limit; };
struct Sel { unsigned short val; };

#if defined(VMD_ARCH_X86)
Dtr read_idtr() { Dtr d{}; unsigned long long b; unsigned short l;
    __asm__ volatile("sidt %0" : "=m"(b) :: "memory"); (void)l;
    std::memcpy(&d.base, &b, 8); return d; }
Dtr read_gdtr() { Dtr d{}; unsigned long long b;
    __asm__ volatile("sgdt %0" : "=m"(b) :: "memory");
    std::memcpy(&d.base, &b, 8); return d; }
Sel read_ldt() { Sel s{}; __asm__ volatile("sldt %0" : "=m"(s.val) :: "memory"); return s; }
Sel read_tr()  { Sel s{}; __asm__ volatile("str %0"  : "=m"(s.val) :: "memory"); return s; }
#endif

std::string hex(unsigned long long v) {
    char b[24]; std::snprintf(b, sizeof b, "0x%012llx", v);
    return b;
}

} // namespace

    static void mb_descriptor_sidt_base(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_ARCH_X86)
        const Dtr d = read_idtr();
        // Kural (red pill): gerçek donanımda IDT tabanı üst bellek bölgesinde; VM'lerde ötelenmiş.
        const unsigned long long base = d.base;
        if (base < 0xFFFF0000ull && base > 0x0000000000000000ull) {
            Evidence e;
            e.detail = "IDT tabanı " + hex(base) + " (beklenen aralık dışı)";
            e.source = "manual:al-khaser/SIDT+red-pill"; e.weight = 5;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_descriptor_sgdt_base(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_ARCH_X86)
        const Dtr d = read_gdtr();
        const unsigned long long base = d.base;
        if (base < 0xFFFF0000ull && base != 0ull) {
            Evidence e;
            e.detail = "GDT tabanı " + hex(base);
            e.source = "manual:al-khaser/SGDT"; e.weight = 4;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_descriptor_ldt(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_ARCH_X86)
        const Sel s = read_ldt();
        if (s.val != 0) {  // gerçek Windows/Linux'ta LDT seçici = 0 (TebWindows kullanmıyor)
            Evidence e;
            e.detail = "LDT seçici " + std::to_string((int)s.val) + " (gerçekte 0 olur)";
            e.source = "manual:al-khaser/SLDT"; e.weight = 6;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_descriptor_tr(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_ARCH_X86)
        const Sel s = read_tr();
        const int v = s.val;
        if (v == 0x0040 || v == 0x0080 || v == 0x00b8) {  // VM'lerde 0x0040 desenleri
            Evidence e;
            e.detail = "TR seçici 0x" + [&]{ char b[8]; std::snprintf(b, sizeof b, "%04X", v);
                return std::string(b); }();
            e.source = "manual:al-khaser/STR"; e.weight = 4;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

void register_family_descriptor() {
    VMD_METRIC_FN("descriptor.sidt_base", "descriptor", 1.0f, mb_descriptor_sidt_base);

    VMD_METRIC_FN("descriptor.sgdt_base", "descriptor", 0.8f, mb_descriptor_sgdt_base);

    VMD_METRIC_FN("descriptor.ldt", "descriptor", 0.9f, mb_descriptor_ldt);

    VMD_METRIC_FN("descriptor.tr", "descriptor", 0.7f, mb_descriptor_tr);
}

} // namespace vmd
