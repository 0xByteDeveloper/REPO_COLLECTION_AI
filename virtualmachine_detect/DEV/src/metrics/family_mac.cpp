// vmd — family_mac.cpp
// Aile: mac — ağ kartı MAC adresi OUI önekleri (VMware 00:0C:29/00:50:56/00:05:69,
// VBox 08:00:27, Parallels 00:1C:42, QEMU/virtio 52:54:00, Hyper-V 00:15:5D).
// Windows: GetAdaptersInfo (D2); Linux: /sys/class/net/*/address (canlı).
#include "vmd/metric.h"
#include <cstdio>
#include <string>
#include <vector>
#include <cctype>

namespace vmd {
namespace {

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

struct Oui { const char* prefix; const char* vendor; int w; };
const Oui kOuis[] = {
    {"00:0C:29", "VMware", 9}, {"00:50:56", "VMware", 9}, {"00:05:69", "VMware", 9},
    {"00:1C:14", "VMware", 9},   // parti1 kanıtı: pafish vmware_mac()
    {"08:00:27", "VirtualBox", 9}, {"0A:00:27", "VirtualBox", 9},
    {"00:1C:42", "Parallels", 9}, {"52:54:00", "QEMU/virtio", 9},
    {"00:15:5D", "Hyper-V", 9}, {"00:03:FF", "Microsoft", 8},
    {"00:16:3E", "Xen", 9}, {"28:18:78", "VirtualBox", 7},
};

} // namespace

    static void mb_mac_oui_prefix(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        // /sys/class/net/*/address — konuk Linux'ta canlı kanal.
        const std::vector<std::string> ifs = {"eth0", "ens3", "enp0s3", "enp0s2", "ens2",
                                              "enp0s31f6", "wlan0", "ens18"};
        for (const std::string& i : ifs) {
            const std::string a = read_file_str(("/sys/class/net/" + i + "/address").c_str());
            if (a.size() < 17) continue;
            std::string up = a.substr(0, 8);
            for (auto& c : up) c = (char)std::toupper((unsigned char)c);
            for (const Oui& o : kOuis) {
                std::string p(o.prefix);
                for (auto& c : p) c = (char)std::toupper((unsigned char)c);
                if (up == p) {
                    Evidence e;
                    e.detail = i + " MAC " + a.substr(0, 17) + " → " + o.vendor;
                    e.source = "manual:al-khaser+VMAware/mac"; e.weight = o.w;
                    r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        // Windows: GetAdaptersInfo/GetAdaptersAddresses gerçeklemesi D2'de.
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GetAdaptersInfo D2"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

// D18: imza-metrik yükseltmesi yardımcısı — tek OUI sondası. Dönüş: 1=hit,
// 0=miss, -1=kanal yok (platform burada çözülür — lambda gövdesinde önişlemci yok).
static int probe_one_oui(const char* prefix, std::string& out_detail) {
#if defined(VMD_OS_LINUX)
    const std::vector<std::string> ifs = {"eth0", "ens3", "enp0s3", "enp0s2",
                                          "ens2", "enp0s31f6", "wlan0", "ens18"};
    for (const std::string& i : ifs) {
        const std::string a = read_file_str(("/sys/class/net/" + i + "/address").c_str());
        if (a.size() < 17) continue;
        std::string up = a.substr(0, 8);
        for (auto& c : up) c = (char)std::toupper((unsigned char)c);
        std::string p(prefix);
        for (auto& c : p) c = (char)std::toupper((unsigned char)c);
        if (up == p) {
            out_detail = i + " MAC " + a.substr(0, 17);
            return 1;
        }
    }
    return 0;
#else
    (void)prefix; (void)out_detail;
    return -1;
#endif
}

void register_family_mac() {
    // D18: imza-metrik yükseltmesi — her OUI denetimi ayrı tekniktir
    // (al-khaser sayım deseni).
    auto& reg = MetricRegistry::get();
    constexpr size_t kNOui = sizeof(kOuis) / sizeof(kOuis[0]);
    for (size_t i = 0; i < kNOui; ++i) {
        const Oui o = kOuis[i];
        const std::string id = std::string("mac.oui[") + std::to_string(i) + "] " +
                               o.prefix + " " + o.vendor;
        reg.add(id, "mac", 1.0f, [id, o](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "mac"; r.weight = 1.0f;
            std::string detail;
            const int rc = probe_one_oui(o.prefix, detail);
            if (rc == 1) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = detail + " → " + o.vendor;
                e.source = "manual:al-khaser+VMAware/mac"; e.weight = o.w;
                r.evidence.push_back(e);
            } else if (rc == 0) {
                r.status = ObsStatus::Miss;
            } else {
                r.status = ObsStatus::Unavailable;
                Evidence e; e.detail = "Windows: GetAdaptersInfo D2"; e.weight = 0;
                r.evidence.push_back(e);
            }
            return r;
        });
    }

    VMD_METRIC_FN("mac.oui_prefix", "mac", 1.2f, mb_mac_oui_prefix);
}

} // namespace vmd
