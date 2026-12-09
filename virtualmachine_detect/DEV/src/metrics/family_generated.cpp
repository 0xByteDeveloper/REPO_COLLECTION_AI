// vmd — family_generated.cpp
// Aile: generated — PARTİ BESLEME hattının C++ ucu.
// feed_dev.py, parti bulgularından generated_signatures.h üretir (her parti yenilenir);
// bu dosya tabloları gerçek kanallarda sınar: parti → bulgu → C++ metrik döngüsü tamam.
#include "vmd/metric.h"

#if defined(VMD_ARCH_X86) && !defined(VMD_OS_WINDOWS)
  #include <cpuid.h>   // __get_cpuid_count (GCC)
#elif defined(VMD_ARCH_X86) && defined(VMD_OS_WINDOWS)
  #include <intrin.h>  // __cpuidex (MSVC)
#endif

#if __has_include("generated_signatures.h")
#include "generated_signatures.h"
#define VMD_HAS_PARTI1_SIGS 1
#else
#define VMD_HAS_PARTI1_SIGS 0
#endif

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#if defined(VMD_OS_LINUX)
  #include <dirent.h>   // POSIX dizin tarama (yalnız Linux eşlenikleri)
#endif

#if defined(VMD_OS_WINDOWS)
  #include <winreg.h>
  #include <windows.h>
#endif

namespace vmd {
namespace {

#if defined(VMD_OS_LINUX)
std::string read_file_str(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::string out;
    char buf[256];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    std::fclose(f);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' '))
        out.pop_back();
    return out;
}
std::string to_lower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}
#endif

} // namespace

    static void mb_generated_registry_keys(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        int n = 0;
        for (const char* k : gParti1RegistryKeys) {
            HKEY h = nullptr;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, k, 0, KEY_READ, &h) == ERROR_SUCCESS) {
                RegCloseKey(h);
                Evidence e; e.detail = std::string("parti bulgusu anahtarı var: ") + k;
                e.source = "parti1"; e.weight = 9; r.evidence.push_back(e);
                ++n;
            }
        }
        if (n) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı (parti beslemesi)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_generated_artifact_files(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        int n = 0;
        for (const char* f : gParti1ArtifactFiles) {
            const char* dirs[] = {"C:\\Windows\\System32\\drivers\\",
                                  "C:\\Windows\\System32\\",
                                  "C:\\Program Files\\VMware\\VMware Tools\\"};
            for (const char* d : dirs) {
                const std::string p = std::string(d) + f;
                if (GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES) {
                    Evidence e; e.detail = "parti bulgusu dosyası var: " + p;
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    ++n;
                    break;
                }
            }
        }
        if (n) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı (parti beslemesi)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_generated_process_names(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        std::vector<std::string> comms;
        if (DIR* d = opendir("/proc")) {
            while (dirent* en = readdir(d)) {
                const std::string nm = en->d_name;
                if (nm.empty() || nm[0] < '0' || nm[0] > '9') continue;
                const std::string c = to_lower(read_file_str(("/proc/" + nm + "/comm").c_str()));
                if (!c.empty()) comms.push_back(c);
            }
            closedir(d);
        }
        for (const char* want : gParti1ProcessNames) {
            const std::string w = to_lower(want);
            for (const std::string& c : comms) {
                if (c.find(w) != std::string::npos) {
                    Evidence e; e.detail = "parti bulgusu süreci: " + c;
                    e.source = "parti1"; e.weight = 9; r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: snapshot D2 (parti beslemesi)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_generated_mac_prefixes(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        std::vector<std::string> ifs = {"eth0", "ens3", "enp0s3", "enp0s2", "ens2", "wlan0", "ens18"};
        for (const std::string& i : ifs) {
            const std::string a = read_file_str(("/sys/class/net/" + i + "/address").c_str());
            if (a.size() < 8) continue;
            const std::string up = to_lower(a.substr(0, 8));
            for (const char* p : gParti1MacPrefixes) {
                if (up == to_lower(std::string(p))) {
                    Evidence e; e.detail = i + " MAC " + a.substr(0, 17) + " (parti OUI)";
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GetAdaptersInfo D2 (parti beslemesi)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_generated_disk_models(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        std::vector<std::string> devs = {"sda", "sdb", "vda", "vdb", "nvme0n1", "xvda"};
        for (const std::string& d : devs) {
            std::string m = read_file_str(("/sys/block/" + d + "/device/model").c_str());
            if (m.empty()) continue;
            const std::string ml = to_lower(m);
            for (const char* mk : gParti1DiskModels) {
                if (ml.find(to_lower(std::string(mk))) != std::string::npos) {
                    Evidence e; e.detail = "/sys/block/" + d + " model = \"" + m + "\" (parti)";
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: STORAGE_QUERY D2 (parti beslemesi)"; e.weight = 0;
        r.evidence.push_back(e);
#endif
    }

    static void mb_generated_vendor_strings(MetricResult& r, const MetricContext& ctx) {
        // CPUID hipervizör imzasını parti bulgusu tablosuyla karşılaştır (veri-eşlikli cpuid).
#if defined(VMD_ARCH_X86)
        int c[4] = {0, 0, 0, 0};
        bool ok = false;
        #if defined(VMD_OS_WINDOWS)
        __cpuidex(c, (int)0x40000000, 0);
        ok = true;
        #else
        unsigned a = 0, b = 0, d0 = 0, d1 = 0;
        ok = __get_cpuid_count(0x40000000u, 0u, &a, &b, &d0, &d1);
        if (ok) { c[0] = (int)a; c[1] = (int)b; c[2] = (int)d0; c[3] = (int)d1; }
        #endif
        if (ok) {
            char sig[13];
            std::memcpy(sig, &c[1], 4); std::memcpy(sig + 4, &c[2], 4);
            std::memcpy(sig + 8, &c[3], 4); sig[12] = 0;
            const std::string s = sig;
            for (const char* v : gParti1VendorStrings) {
                if (s.find(v) != std::string::npos) {
                    Evidence e; e.detail = std::string("CPUID 0x40000000 = \"") + s +
                                           "\" (parti tablosu: " + v + ")";
                    e.source = "parti1"; e.weight = 10; r.evidence.push_back(e);
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
#endif
    }

void register_family_generated() {
#if VMD_HAS_PARTI1_SIGS

    VMD_METRIC_FN("generated.registry_keys", "generated", 1.2f, mb_generated_registry_keys);

    VMD_METRIC_FN("generated.artifact_files", "generated", 1.0f, mb_generated_artifact_files);

    VMD_METRIC_FN("generated.process_names", "generated", 1.0f, mb_generated_process_names);

    VMD_METRIC_FN("generated.mac_prefixes", "generated", 0.9f, mb_generated_mac_prefixes);

    VMD_METRIC_FN("generated.disk_models", "generated", 0.8f, mb_generated_disk_models);

    VMD_METRIC_FN("generated.vendor_strings", "generated", 1.3f, mb_generated_vendor_strings);

#endif // VMD_HAS_PARTI1_SIGS
}

} // namespace vmd
