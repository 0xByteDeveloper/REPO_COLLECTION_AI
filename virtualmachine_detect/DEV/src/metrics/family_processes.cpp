// vmd — family_processes.cpp
// Aile: processes — VM yardımcı süreçleri ve sandbox kullanıcı davranışı
// (vmtoolsd/vboxtray/qemu-ga/xenservice; kullanıcı adları, süreç yoğunluğu).
// Windows: CreateToolhelp32Snapshot (D2 tam liste); Linux: /proc taraması canlı.
// Kanıt kökenleri: al-khaser, arxhr007, sandbox-artifact-detector.
#include "vmd/metric.h"
#include <cstdio>
#include <string>
#include <vector>
#if defined(VMD_OS_LINUX)
  #include <dirent.h>   // POSIX (yalnız Linux eşlenikleri)
#endif

namespace vmd {
namespace {

// D18: vmnat/vmnetdhcp/vmware-vmx KONAK süreçleridir (VM ÇALIŞTIRAN gerçek
// Linux kutusunda yaşarlar) — misafir sinyali değiller, çıkarıldılar.
const char* kProcNames[] = {
    "vmtoolsd", "vmwaretray", "vmwareuser",
    "vboxservice", "vboxtray", "qemu-ga", "xenservice", "prl_tools",
    "prl_cc", "prl_disp_service",
};
const char* kUserNames[] = {"sandbox", "maltest", "virus", "cuckoo", "john", "test"};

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

#if defined(VMD_OS_LINUX)
// D18: imza-metrik önbelleği — /proc tek okuma, N metrik karşılaştırma.
// (Guard D18-CI: POSIX dirent yalnız Linux eşleniğinde — MSVC'de yok.
//  family_generated.cpp cached_comms() ile aynı desen.)
std::vector<std::string>& cached_comms() {
    static std::vector<std::string> v;
    if (v.empty()) {
        if (DIR* d = opendir("/proc")) {
            while (dirent* e = readdir(d)) {
                const std::string n = e->d_name;
                if (n.empty() || n[0] < '0' || n[0] > '9') continue;
                const std::string c = to_lower(read_file_str(("/proc/" + n + "/comm").c_str()));
                if (!c.empty()) v.push_back(c);
            }
            closedir(d);
        }
    }
    return v;
}
#endif

} // namespace

// D18: tek süreç-adı sondası. Dönüş: 1=hit, 0=miss, -1=kanal yok.
static int probe_one_proc(const char* want, std::string& out_comm) {
#if defined(VMD_OS_LINUX)
    for (const std::string& c : cached_comms()) {
        if (c.find(want) != std::string::npos) {
            out_comm = c;
            return 1;
        }
    }
    return 0;
#else
    (void)want; (void)out_comm;
    return -1;
#endif
}

    static void mb_processes_vm_helpers(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        std::vector<std::string> comms;
        if (DIR* d = opendir("/proc")) {
            while (dirent* e = readdir(d)) {
                const std::string n = e->d_name;
                if (n.empty() || n[0] < '0' || n[0] > '9') continue;
                const std::string c = to_lower(read_file_str(("/proc/" + n + "/comm").c_str()));
                if (!c.empty()) comms.push_back(c);
            }
            closedir(d);
        }
        for (const std::string& c : comms) {
            for (const char* m : kProcNames) {
                if (c.find(m) != std::string::npos) {
                    Evidence e; e.detail = "süreç: " + c;
                    e.source = "manual:al-khaser/processes"; e.weight = 9;
                    r.evidence.push_back(e);
                    break;
                }
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        // Windows: CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS) + Process32FirstW
        // + kProcNames eşlemesi D2'de (al-khaser check_processes birebir).
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı D2"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_processes_count_anomaly(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        int n = 0;
        if (DIR* d = opendir("/proc")) {
            while (dirent* e = readdir(d)) {
                if (e->d_name[0] >= '0' && e->d_name[0] <= '9') ++n;
            }
            closedir(d);
        }
        // Yeni açılmış analiz VM'lerinde süreç sayısı bariz az olur (< 40).
        if (n > 0 && n < 40) {
            Evidence e; e.detail = "yalnız " + std::to_string(n) + " süreç";
            e.source = "manual:sandbox heuristics"; e.weight = 5;
            r.evidence.push_back(e);
            r.status = ObsStatus::Hit;
        } else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows kanalı D2"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_processes_sandbox_users(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string user = to_lower(read_file_str("/proc/self/status"));
        // Uid satırından kullanıcı adını çekemeyiz; kullanıcıyı /etc/passwd üzerinden yoklarız.
        const std::string passwd = read_file_str("/etc/passwd");
        for (const char* u : kUserNames) {
            const std::string pat = "\n" + std::string(u) + ":";
            if (passwd.find(pat) != std::string::npos) {
                Evidence e; e.detail = "kullanıcı hesabı: " + std::string(u);
                e.source = "manual:pafish/username"; e.weight = 6;
                r.evidence.push_back(e);
            }
        }
        if (!r.evidence.empty()) r.status = ObsStatus::Hit; else r.status = ObsStatus::Miss;
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows: GetUserNameA D2"; e.weight = 0; r.evidence.push_back(e);
#endif
    }

void register_family_processes() {
    // D18: imza-metrik yükseltmesi — her misafir süreç adı ayrı tekniktir
    // (al-khaser sayım deseni; Linux kanalı önbellekle canlı).
    auto& reg = MetricRegistry::get();
    constexpr size_t kNProc = sizeof(kProcNames) / sizeof(kProcNames[0]);
    for (size_t i = 0; i < kNProc; ++i) {
        const char* w = kProcNames[i];
        const std::string id = std::string("proc.name[") + std::to_string(i) + "] " + w;
        reg.add(id, "processes", 1.1f, [id, w](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "processes"; r.weight = 1.1f;
            std::string comm;
            const int rc = probe_one_proc(w, comm);
            if (rc == 1) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "misafir sureci: " + comm;
                e.source = "manual:al-khaser/processes"; e.weight = 9;
                r.evidence.push_back(e);
            } else if (rc == 0) {
                r.status = ObsStatus::Miss;
            } else {
                r.status = ObsStatus::Unavailable;
                Evidence e; e.detail = "Windows: snapshot D2"; e.weight = 0;
                r.evidence.push_back(e);
            }
            return r;
        });
    }

    VMD_METRIC_FN("processes.vm_helpers", "processes", 1.3f, mb_processes_vm_helpers);

    VMD_METRIC_FN("processes.count_anomaly", "processes", 0.8f, mb_processes_count_anomaly);

    VMD_METRIC_FN("processes.sandbox_users", "processes", 0.9f, mb_processes_sandbox_users);
}

} // namespace vmd
