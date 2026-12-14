// vmd — family_sandbox.cpp
// Aile: sandbox — davranışsal ortam sezgileri (açık süre, RAM boyutu, IRQ sessizliği).
// Kanıt kökenleri: pafish, al-khaser (user_interaction), sandbox sezgileri.
#include "vmd/metric.h"
#include <cstdio>
#include <string>
#include <thread>
#include <chrono>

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

} // namespace

    static void mb_sandbox_uptime(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string up = read_file_str("/proc/uptime");
        const double s = up.empty() ? -1.0 : std::atof(up.c_str());
        // parti1 kanıtı: pafish utils.c — GetTickCount() < 0xAFE74 (720564 ms) → taze analiz kutusu
        if (s >= 0.0 && s < 720.564) {  // 720564 ms = 720,564 sn ≈ 12 dk — pafish eşiği
            Evidence e; e.detail = "açık süre " + std::to_string((long long)s) + " sn (<720564 ms, pafish eşiği)";
            e.source = "parti1:a0rtega/pafish"; e.weight = 5;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GetTickCount64 < 0xAFE64 (pafish) D2"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_sandbox_ram_size(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string mi = read_file_str("/proc/meminfo");
        const size_t p = mi.find("MemTotal:");
        long kb = -1;
        if (p != std::string::npos) kb = std::atol(mi.c_str() + p + 9);
        if (kb > 0 && kb < 2 * 1024 * 1024) {  // < 2 GB RAM → analiz kutusu tipik
            Evidence e; e.detail = "RAM " + std::to_string(kb / 1024) + " MB (<2048)";
            e.source = "manual:sandbox heuristics"; e.weight = 4;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GlobalMemoryStatusEx D2"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_sandbox_module_path(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: pafish gensandbox.c gensandbox_path() — yolda SAMPLE/VIRUS/SANDBOX geçiyor.
#if defined(VMD_OS_LINUX)
        char path[512] = {};
        const ssize_t n = readlink("/proc/self/exe", path, sizeof path - 1);
        if (n > 0) {
            const std::string p = path;
            const char* marks[] = {"sample", "virus", "sandbox", "cuckoo", "quarantine"};
            for (const char* m : marks) {
                if (p.find(m) != std::string::npos) {
                    Evidence e; e.detail = std::string("yol imzası [") + m + "]: " + p;
                    e.source = "parti1:a0rtega/pafish"; e.weight = 6;
                    r.evidence.push_back(e);
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GetModuleFileNameA (pafish) D2"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_sandbox_headless_mouse(MetricResult& r, const MetricContext& ctx) {
        // 300 ms içinde hiç fare/kbd kesmesi gelmiyorsa (Linux: /proc/interrupts karşılaştır)
        // çok kısa süreli istasyon — bilgisayar odaklı sezgi; gürültülü → düşük ağırlık.
#if defined(VMD_OS_LINUX)
        const std::string i0 = read_file_str("/proc/interrupts");
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        const std::string i1 = read_file_str("/proc/interrupts");
        const bool no_mouse_key = i0 == i1;
        if (no_mouse_key) {
            Evidence e; e.detail = "400 ms içinde hiç IRQ gelmedi (kilitli giriş)";
            e.source = "manual:mouse_movement"; e.weight = 2;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GetCursorPos D2"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

void register_family_sandbox() {
    VMD_METRIC_FN("sandbox.uptime", "sandbox", 1.0f, mb_sandbox_uptime);

    VMD_METRIC_FN("sandbox.ram_size", "sandbox", 0.8f, mb_sandbox_ram_size);

    VMD_METRIC_FN("sandbox.module_path", "sandbox", 0.9f, mb_sandbox_module_path);

    VMD_METRIC_FN("sandbox.headless_mouse", "sandbox", 0.7f, mb_sandbox_headless_mouse);
}

} // namespace vmd
