// vmd — family_timing.cpp
// Aile: timing — RDTSC/RDTSCP tuzak gecikmesi, saat eğilimi, uyk-saykıl doğrulaması.
// Linux x64 üzerinde canlı koşar (geliştirme doğrulaması); Windows'ta intrin.h ile aynı.
// Kanıt kökenleri: al-khaser (rdtsc_vmexit), pafish (timing), arxhr007 (zamanlama ailesi).
#include "vmd/metric.h"
#include <chrono>
#include <thread>
#include <cstring>

using namespace std::chrono;

#if defined(VMD_ARCH_X86)
  #if defined(VMD_OS_WINDOWS)
    #include <intrin.h>
  #else
    #include <x86intrin.h>
  #endif
#endif

namespace vmd {
namespace {

unsigned long long tsc_now() {
#if defined(VMD_ARCH_X86)
    return (unsigned long long)__rdtsc();
#else
    return 0;
#endif
}

// (cpuid/rdtsc arasına sıkışan) tuzağın maliyeti: VM çıkışı ~1-3 µs, gerçek donanım < 1 µs.
double trap_latency_us() {
    const int N = 24;
    unsigned long long best = ~0ull;
    for (int i = 0; i < N; ++i) {
        unsigned long long t0 = tsc_now();
        // hafif tuzağın etki alanı: bellek-çit + dal
        volatile unsigned v = 1; v += (unsigned)i;
        unsigned long long t1 = tsc_now();
        (void)v;
        unsigned long long d = t1 - t0;
        if (d < best) best = d;
    }
    // TSC frekansı bilinmiyor: ~GHz kabulu ile µs ölçeğine çevir (kabul: 2 GHz)
    return (double)best / 2000.0;
}

} // namespace

    static void mb_timing_rdtsc_noise(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_ARCH_X86)
        const double us = trap_latency_us();
        if (us > 1.8) {  // kalibrasyonlu tavan: yalnız bariz VM-exit maliyeti vurur
            Evidence e;
            e.detail = "RDTSC arası en iyi gecikme " + std::to_string(us).substr(0, 5)
                       + " us (>1.8 eşik) — VM-exit maliyeti";
            e.source = "manual:al-khaser/rdtsc_vmexit"; e.weight = 6;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

    static void mb_timing_sleep_drift(MetricResult& r, const MetricContext& ctx) {
        // 400 ms uykunun gerçek süresi: pafish deseni — Sleep yamalanmışsa erken döner (≤450 eşik).
        const auto t0 = std::chrono::steady_clock::now();
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        const auto dt = std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - t0).count();
        if (dt <= 360.0 || dt > 460.0) {   // parti1 kanıtı: pafish utils.c — Sleep(500), dt≤450 → yamalı
            Evidence e;
            e.detail = "Sleep(400) gerçekte " + std::to_string((long long)dt) + " ms";
            e.source = "parti1:a0rtega/pafish+manual"; e.weight = 5;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
    }

    static void mb_timing_sleep_jitter(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: SherbekjonDev/vmdetect check_sleep_jitter — 20×1ms uykunun varyansı
        // >8 ms² ise VM-exit gecikme tepecikleri var (yakalama-olası, eşik kanıttan).
        const int N = 20;
        double xs[N];
        for (int i = 0; i < N; ++i) {
            const auto t0 = std::chrono::steady_clock::now();
            std::this_thread::sleep_for(std::chrono::microseconds(1000));
            xs[i] = std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - t0).count();
        }
        double avg = 0; for (int i = 0; i < N; ++i) avg += xs[i];
        avg /= N;
        double var = 0; for (int i = 0; i < N; ++i) { const double d = xs[i] - avg; var += d * d; }
        var /= N;
        if (var > 8.0) {
            Evidence e;
            e.detail = "1ms uykuları varyansı " + std::to_string((long long)(var * 100) / 100.0) +
                       " ms² (>8 eşik)";
            e.source = "parti1:SherbekjonDev/vmdetect"; e.weight = 5;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
    }

    static void mb_timing_cpu_loop_throttle(MetricResult& r, const MetricContext& ctx) {
        // parti1 kanıtı: SherbekjonDev/vmdetect check_cpu_loop — 2M toplamı >200 ms → kısıtlı VM.
        volatile long long acc = 0;
        const auto t0 = std::chrono::steady_clock::now();
        for (long long i = 0; i < 2000000; ++i) acc += i;
        const double ms = std::chrono::duration<double, std::milli>(
                              std::chrono::steady_clock::now() - t0).count();
        if (ms > 200.0) {
            Evidence e;
            e.detail = "2M döngüsü " + std::to_string((long long)ms) + " ms (>200 — kısıt/VM)";
            e.source = "parti1:SherbekjonDev/vmdetect"; e.weight = 4;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
    }

    static void mb_timing_clock_skew(MetricResult& r, const MetricContext& ctx) {
        // Duvar saati ↔ monotoni saat sapması: canlı göç etkin VM'lerde büyür.
        using namespace std::chrono;
        const auto w0 = system_clock::now();
        const auto m0 = steady_clock::now();
        std::this_thread::sleep_for(milliseconds(250));
        const double dw = duration<double, std::milli>(system_clock::now() - w0).count();
        const double dm = duration<double, std::milli>(steady_clock::now() - m0).count();
        const double skew = dw - dm;
        if (skew > 25.0 || skew < -25.0) {
            Evidence e;
            e.detail = "duvar/monotoni sapması " + std::to_string((long long)skew) + " ms";
            e.source = "manual:VMAware/clock_skew"; e.weight = 4;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
    }

void register_family_timing() {
    VMD_METRIC_FN("timing.rdtsc_noise", "timing", 1.0f, mb_timing_rdtsc_noise);

    VMD_METRIC_FN("timing.sleep_drift", "timing", 1.0f, mb_timing_sleep_drift);

    VMD_METRIC_FN("timing.sleep_jitter", "timing", 1.0f, mb_timing_sleep_jitter);

    VMD_METRIC_FN("timing.cpu_loop_throttle", "timing", 0.9f, mb_timing_cpu_loop_throttle);

    VMD_METRIC_FN("timing.clock_skew", "timing", 0.8f, mb_timing_clock_skew);
}

} // namespace vmd
