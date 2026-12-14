// vmd — metrics.cpp
// Aile kayıt birleştirici: motor ilk çalıştığında tüm aileleri kayda alır.
// Yeni aile = yeni kaynak dosya + buraya bir satır (parti besleme protokolü).
#include "vmd/metric.h"

namespace vmd {

void register_family_cpuid();
void register_family_ioport();
void register_family_timing();
void register_family_descriptor();
void register_family_registry();
void register_family_firmware();
void register_family_mac();
void register_family_artifacts();
void register_family_processes();
void register_family_disk();
void register_family_kernel();
void register_family_sandbox();
void register_family_generated();
// D2 kanal blokları (guided.md §20): firmware tabloları, WMI, sistem bilgisi
void register_family_d2firmware();
void register_family_d2wmi();
void register_family_d2sysinfo();

bool ensure_all_metrics_registered() {
    static bool done = false;
    if (done) return true;
    done = true;
    register_family_cpuid();
    register_family_ioport();
    register_family_timing();
    register_family_descriptor();
    register_family_registry();
    register_family_firmware();
    register_family_mac();
    register_family_artifacts();
    register_family_processes();
    register_family_disk();
    register_family_kernel();
    register_family_sandbox();
    register_family_generated();
    register_family_d2firmware();
    register_family_d2wmi();
    register_family_d2sysinfo();
    return true;
}

} // namespace vmd
