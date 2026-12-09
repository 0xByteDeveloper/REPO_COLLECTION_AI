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

// Deskriptör okuma — üçlü-yol (GCC/clang asm · MSVC x86 satıriçi asm · MSVC x64 MASM):
// SIDT/SGDT ham 10 bayt yazı (limit:2 + base:8 x64; x86'ta 6 bayt) — raw tamponla güvenli.
#if defined(VMD_ARCH_X86) && (defined(__GNUC__) || defined(__clang__))
  #define VMD_DESC_OK 1
struct DtrRaw { unsigned char b[10]; };
Dtr parse_dtr(const DtrRaw& raw) {
    Dtr d{};
    d.limit = (unsigned short)(raw.b[0] | ((unsigned short)raw.b[1] << 8));
#if defined(__x86_64__)
    std::memcpy(&d.base, raw.b + 2, 8);
#else
    unsigned long b32 = 0;
    std::memcpy(&b32, raw.b + 2, 4);
    d.base = b32;
#endif
    return d;
}
Dtr read_idtr() { DtrRaw raw{}; __asm__ volatile("sidt %0" : "=m"(raw) : : "memory"); return parse_dtr(raw); }
Dtr read_gdtr() { DtrRaw raw{}; __asm__ volatile("sgdt %0" : "=m"(raw) : : "memory"); return parse_dtr(raw); }
unsigned short read_ldt_sel() { unsigned short v = 0; __asm__ volatile("sldt %0" : "=m"(v) : : "memory"); return v; }
unsigned short read_tr_sel()  { unsigned short v = 0; __asm__ volatile("str %0"  : "=m"(v) : : "memory"); return v; }
#elif defined(VMD_OS_WINDOWS) && (defined(__i386__) || defined(_M_IX86))
  #define VMD_DESC_OK 1
Dtr read_idtr() { Dtr d{}; unsigned char raw[10] = {};
    __asm { sidt raw }
    d.limit = (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
    unsigned long b32 = 0; std::memcpy(&b32, raw + 2, 4); d.base = b32;
    return d; }
Dtr read_gdtr() { Dtr d{}; unsigned char raw[10] = {};
    __asm { sgdt raw }
    d.limit = (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
    unsigned long b32 = 0; std::memcpy(&b32, raw + 2, 4); d.base = b32;
    return d; }
unsigned short read_ldt_sel() { unsigned short v = 0; __asm { sldt v } return v; }
unsigned short read_tr_sel()  { unsigned short v = 0; __asm { str v } return v; }
#elif defined(VMD_OS_WINDOWS) && (defined(_M_X64) || defined(__x86_64__)) && defined(VMD_HAVE_MASM)
  #define VMD_DESC_OK 1
extern "C" void vmd_sidt(void* p);           // vmd_backdoor_x64.asm
extern "C" void vmd_sgdt(void* p);
extern "C" unsigned short vmd_sldt(void);
extern "C" unsigned short vmd_str_sel(void);
Dtr read_idtr() { Dtr d{}; unsigned char raw[10] = {}; vmd_sidt(raw);
    d.limit = (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
    std::memcpy(&d.base, raw + 2, 8); return d; }
Dtr read_gdtr() { Dtr d{}; unsigned char raw[10] = {}; vmd_sgdt(raw);
    d.limit = (unsigned short)(raw[0] | ((unsigned short)raw[1] << 8));
    std::memcpy(&d.base, raw + 2, 8); return d; }
unsigned short read_ldt_sel() { return vmd_sldt(); }
unsigned short read_tr_sel()  { return vmd_str_sel(); }
#else
  #define VMD_DESC_OK 0
inline Dtr read_idtr() { return Dtr{}; }
inline Dtr read_gdtr() { return Dtr{}; }
inline unsigned short read_ldt_sel() { return 0; }
inline unsigned short read_tr_sel() { return 0; }
#endif

std::string hex(unsigned long long v) {
    char b[24]; std::snprintf(b, sizeof b, "0x%012llx", v);
    return b;
}

} // namespace

    static void mb_descriptor_sidt_base(MetricResult& r, const MetricContext& ctx) {
#if VMD_DESC_OK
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
#if VMD_DESC_OK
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
#if VMD_DESC_OK
        const unsigned short v = read_ldt_sel();
        if (v != 0) {  // gerçek Windows/Linux'ta LDT seçici = 0 (TebWindows kullanmıyor)
            Evidence e;
            e.detail = "LDT seçici " + std::to_string((int)v) + " (gerçekte 0 olur)";
            e.source = "manual:al-khaser/SLDT"; e.weight = 6;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_descriptor_tr(MetricResult& r, const MetricContext& ctx) {
#if VMD_DESC_OK
        const unsigned short v = read_tr_sel();
        const int sv = v;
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
