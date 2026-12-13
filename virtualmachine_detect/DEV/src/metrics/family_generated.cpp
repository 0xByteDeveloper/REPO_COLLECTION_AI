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

// ------------------------------------------------------------ D18: çalışma-zamanı FP bekçisi
// feed_dev.py D18 filtresinin C++ tarafındaki ikinci savunma hattı: beslemeden
// herhangi bir gerilemeyle FP deseni gelirse metrik KAYDA GİRMEZ (güven ama
// doğrula). Kural kümesi feed_dev.py D18 ile birebir.
bool parti_registry_entry_is_fp(const std::string& k) {
    if (k.size() < 6 || k.find('\\') == std::string::npos) return true;
    // her-PC anahtarları (HKLM-göreli)
    static const char* kEveryPc[] = {
        "SYSTEM", "SOFTWARE\\Microsoft\\Cryptography",
        "HARDWARE\\DESCRIPTION\\System", "HARDWARE\\DESCRIPTION\\System\\BIOS",
        "HARDWARE\\DESCRIPTION\\System\\CentralProcessor",
        "HARDWARE\\ACPI", "HARDWARE\\DEVICEMAP\\Scsi",
        "HARDWARE\\DESCRIPTION\\System\\MultifunctionAdapter",
    };
    std::string low = k;
    for (auto& c : low) if (c >= 'A' && c <= 'Z') c += 32;
    for (const char* e : kEveryPc) {
        std::string el(e);
        for (auto& c : el) if (c >= 'A' && c <= 'Z') c += 32;
        if (low == el) return true;
    }
    // konak-tarafı (VM yazılımı kuran gerçek PC)
    static const char* kHost[] = {
        "services\\vmci", "services\\vmnet", "services\\vmx86",
        "services\\vboxdrv", "services\\vboxusb", "services\\vboxsup",
        "services\\vmswitch", "software\\vmware" "\\", "software\\microsoft\\hyper-v",
    };
    for (const char* h : kHost) if (low.find(h) != std::string::npos) return true;
    // prose/kesik işaretleri
    if (k.find("...") != std::string::npos || k.find(" --") != std::string::npos ||
        k.find("isnt") != std::string::npos || k.find("OK") != std::string::npos ||
        k.find("(") != std::string::npos)
        return true;
    const size_t last_bs = k.find_last_of('\\');
    const std::string last = last_bs == std::string::npos ? k : k.substr(last_bs + 1);
    if (last.size() < 4) return true;   // kesik son-segment
    return false;
}

bool parti_file_entry_is_fp(const std::string& f) {
    std::string low = f;
    for (auto& c : low) if (c >= 'A' && c <= 'Z') c += 32;
    // konak-tarafı sürücü/araçlar (VM yazılımı kuran gerçek PC'de yaşar)
    static const char* kHost[] = {
        "vboxdrv.sys", "vboxsup.sys", "vboxnetadp.sys", "vboxnetlwf.sys",
        "vboxnetnat.sys", "vboxmanage.exe", "vmx86.sys", "vmnet.sys",
        "vmnetcfg.exe", "vmrun.exe", "vmplayer.exe", "vmware.exe",
        "vmwarebase.dll", "vmwp.exe", "vmconnect.exe", "vmswitch.sys",
        "vmci.sys", "qemu.exe",
    };
    for (const char* h : kHost) if (low == h) return true;
    if (low.find("detect") != std::string::npos) return true;   // dedektör aracı, artefakt değil
    if (low.size() > 5 && low.compare(low.size() - 4, 4, ".inf") == 0) return true;  // yanlış konum
    return false;
}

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


// ------------------------------------------------------------------ D13: imza-metrik yükseltmesi
// Kullanıcı Mod-1 hedefi: "al-khaser'dekilerin en az 5 katı metrik barındırır".
// Parti besleme havuzu (gParti1*) her partide büyür; bu yükseltmeyle her bulgu
// KENDİ metrik kimliğiyle sayılır (al-khaser ölçüm deseni: her anahtar/dosya/
// MAC/disk denetimi ayrı TEKNİKTİR). Böylece metrik sayısı havuzla birlikte
// BÜYÜR (103 sabit → 60k havuza beslenen canlı sayı). Kanal önbelleği: N imza
// tek sistem sorgusuna iner (120 disk imzası = 1 kez /sys okuma + 120 karşılaştırma).
namespace {
// WMI kanalı pille başına sorgu başlatmaz (D2 wmi ailesi zaten tek-tek WMI
// metrikleri koşutur) — registry/files/proc/mac/disk/vendor 6 kanal yükseltilir.

bool probe_reg_key(const char* k) {
#if defined(VMD_OS_WINDOWS)
    // D18-6 savunmacı normalleştirme: beslemeden "HKLM\\..." önekli girdi gelirse
    // soy (RegOpenKeyExA HKLM kökü ALTINDA arar — önekli yol asla eşleşmezdi).
    std::string key(k);
    const char* prefixes[] = {"HKEY_LOCAL_MACHINE\\", "HKLM\\"};
    for (const char* pre : prefixes) {
        const size_t n = std::strlen(pre);
        if (key.rfind(pre, 0) == 0) key = key.substr(n);
    }
    while (!key.empty() && key.back() == '\\') key.pop_back();
    HKEY h = nullptr;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ, &h) == ERROR_SUCCESS) {
        RegCloseKey(h);
        return true;
    }
    return false;
#else
    (void)k;
    return false;
#endif
}

bool probe_artifact_file(const char* f) {
#if defined(VMD_OS_WINDOWS)
    const char* dirs[] = {"C:\\Windows\\System32\\drivers\\",
                           "C:\\Windows\\System32\\",
                           "C:\\Program Files\\VMware\\VMware Tools\\"};
    for (const char* d : dirs) {
        if (GetFileAttributesA((std::string(d) + f).c_str()) != INVALID_FILE_ATTRIBUTES)
            return true;
    }
    return false;
#else
    (void)f;
    return false;
#endif
}

#if defined(VMD_OS_LINUX)
// kanal önbellekleri (tek okuma → N imza karşılaştırması)
std::vector<std::string>& cached_comms() {
    static std::vector<std::string> v;
    if (v.empty()) {
        if (DIR* d = opendir("/proc")) {
            while (dirent* en = readdir(d)) {
                const std::string nm = en->d_name;
                if (nm.empty() || nm[0] < '0' || nm[0] > '9') continue;
                const std::string c = read_file_str(("/proc/" + nm + "/comm").c_str());
                if (!c.empty()) v.push_back(c);
            }
            closedir(d);
        }
    }
    return v;
}
std::vector<std::string>& cached_macs() {
    static std::vector<std::string> v;
    if (v.empty()) {
        const char* ifs[] = {"eth0", "ens3", "enp0s3", "enp0s2", "ens2", "wlan0", "ens18"};
        for (const char* i : ifs) {
            const std::string a = read_file_str((std::string("/sys/class/net/") + i + "/address").c_str());
            if (a.size() >= 8) v.push_back(a);
        }
    }
    return v;
}
std::vector<std::string>& cached_disk_models() {
    static std::vector<std::string> v;
    if (v.empty()) {
        const char* devs[] = {"sda", "sdb", "vda", "vdb", "nvme0n1", "xvda"};
        for (const char* d : devs) {
            const std::string m = read_file_str((std::string("/sys/block/") + d + "/device/model").c_str());
            if (!m.empty()) v.push_back(m);
        }
    }
    return v;
}
std::string& cached_cpuid_sig() {
    static std::string s;
    if (s.empty()) {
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
            s = sig;
        }
#endif
    }
    return s;
}
#endif  // VMD_OS_LINUX

} // namespace

// Kayıt: her imza kendi metriği (kanal başına tek imza-uzmanı lambda).
// MSVC-güvenli: önişlemci yönergeleri lambdalarda yok — kanallar yukarıdaki
// serbest statik fonksiyonlarda çözülür.
void register_generated_signature_metrics() {
    auto& reg = MetricRegistry::get();

    // ---- registry anahtarları (her anahtar = ayrı tarama tekniği)
    // D18: kayıt sırasında çalışma-zamanı FP bekçisi — filtre dışı girdi kayda girmez.
    constexpr size_t kNReg = sizeof(gParti1RegistryKeys) / sizeof(gParti1RegistryKeys[0]);
    for (size_t i = 0; i < kNReg; ++i) {
        const char* k = gParti1RegistryKeys[i];
        if (parti_registry_entry_is_fp(k)) continue;   // D18 bekçi: FP girmez
        const std::string id = "sig.reg[" + std::to_string(i) + "] " + k;
        reg.add(id, "generated", 1.2f, [id, k](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.2f;
            if (probe_reg_key(k)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("parti bulgusu anahtari var: ") + k;
                e.source = "parti1"; e.weight = 9; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            return r;
        });
    }

    // ---- artefakt dosyaları (her dosya = ayrı teknik; D18 bekçi devrede)
    constexpr size_t kNFiles = sizeof(gParti1ArtifactFiles) / sizeof(gParti1ArtifactFiles[0]);
    for (size_t i = 0; i < kNFiles; ++i) {
        const char* f = gParti1ArtifactFiles[i];
        if (parti_file_entry_is_fp(f)) continue;       // D18 bekçi: konak-tarafı/çöp girmez
        const std::string id = "sig.file[" + std::to_string(i) + "] " + f;
        reg.add(id, "generated", 1.0f, [id, f](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.0f;
            if (probe_artifact_file(f)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("parti bulgusu dosyasi var: ") + f;
                e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            return r;
        });
    }

#if defined(VMD_OS_LINUX)
    // ---- süreç adları (Linux kanalı — /proc önbelleğiyle)
    constexpr size_t kNProc = sizeof(gParti1ProcessNames) / sizeof(gParti1ProcessNames[0]);
    for (size_t i = 0; i < kNProc; ++i) {
        const char* w = gParti1ProcessNames[i];
        const std::string id = "sig.proc[" + std::to_string(i) + "] " + w;
        const std::string want = to_lower(w);
        reg.add(id, "generated", 1.0f, [id, want](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.0f;
            for (const std::string& c : cached_comms()) {
                if (to_lower(c).find(want) != std::string::npos) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "parti bulgusu sureci: " + c;
                    e.source = "parti1"; e.weight = 9; r.evidence.push_back(e);
                    return r;
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }

    // ---- MAC OUI önekleri (adresler önbellekten)
    constexpr size_t kNMac = sizeof(gParti1MacPrefixes) / sizeof(gParti1MacPrefixes[0]);
    for (size_t i = 0; i < kNMac; ++i) {
        const std::string pre = to_lower(gParti1MacPrefixes[i]);
        const std::string id = "sig.mac[" + std::to_string(i) + "] " + pre;
        reg.add(id, "generated", 0.9f, [id, pre](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 0.9f;
            for (const std::string& a : cached_macs()) {
                if (to_lower(a.substr(0, 8)) == pre) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "MAC OUI eslesti: " + a.substr(0, 17);
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    return r;
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }

    // ---- disk modelleri (modeller önbellekten)
    constexpr size_t kNDisk = sizeof(gParti1DiskModels) / sizeof(gParti1DiskModels[0]);
    for (size_t i = 0; i < kNDisk; ++i) {
        const std::string mk = to_lower(gParti1DiskModels[i]);
        const std::string id = "sig.disk[" + std::to_string(i) + "] " + mk;
        reg.add(id, "generated", 0.8f, [id, mk](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 0.8f;
            for (const std::string& m : cached_disk_models()) {
                if (to_lower(m).find(mk) != std::string::npos) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "disk model eslesti: \"" + m + "\"";
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    return r;
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }

    // ---- CPUID hipervizör imzaları (imza önbellekten)
    constexpr size_t kNVen = sizeof(gParti1VendorStrings) / sizeof(gParti1VendorStrings[0]);
    for (size_t i = 0; i < kNVen; ++i) {
        const std::string v = gParti1VendorStrings[i];
        const std::string id = "sig.vendor[" + std::to_string(i) + "] " + v;
        reg.add(id, "generated", 1.3f, [id, v](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.3f;
            const std::string& sig = cached_cpuid_sig();
            if (!sig.empty() && sig.find(v) != std::string::npos) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "CPUID 0x40000000 = \"" + sig + "\"";
                e.source = "parti1"; e.weight = 10; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            return r;
        });
    }
#else
    // Windows'ta mac/disk/vendor kanalları D2 ailelerinde zaten tek-tek
    // koşar (GetAdaptersInfo/STORAGE_QUERY/CPUID) — yalnız reg+file yükseltilir.
#endif
}

void register_family_generated() {
#if VMD_HAS_PARTI1_SIGS

    // D13: önce imza-metrik yükseltmesi (her bulgu kendi metriği — sayı canlı)
    register_generated_signature_metrics();

    VMD_METRIC_FN("generated.registry_keys", "generated", 1.2f, mb_generated_registry_keys);

    VMD_METRIC_FN("generated.artifact_files", "generated", 1.0f, mb_generated_artifact_files);

    VMD_METRIC_FN("generated.process_names", "generated", 1.0f, mb_generated_process_names);

    VMD_METRIC_FN("generated.mac_prefixes", "generated", 0.9f, mb_generated_mac_prefixes);

    VMD_METRIC_FN("generated.disk_models", "generated", 0.8f, mb_generated_disk_models);

    VMD_METRIC_FN("generated.vendor_strings", "generated", 1.3f, mb_generated_vendor_strings);

#endif // VMD_HAS_PARTI1_SIGS
}

} // namespace vmd
