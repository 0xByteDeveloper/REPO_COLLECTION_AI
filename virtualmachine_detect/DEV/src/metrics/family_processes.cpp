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

const char* kProcNames[] = {
    "vmtoolsd", "vmwaretray", "vmwareuser", "vmnat", "vmnetdhcp",
    "vboxservice", "vboxtray", "qemu-ga", "xenservice", "prl_tools",
    "prl_cc", "prl_disp_service", "vmware-vmx",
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

} // namespace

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
    VMD_METRIC_FN("processes.vm_helpers", "processes", 1.3f, mb_processes_vm_helpers);

    VMD_METRIC_FN("processes.count_anomaly", "processes", 0.8f, mb_processes_count_anomaly);

    VMD_METRIC_FN("processes.sandbox_users", "processes", 0.9f, mb_processes_sandbox_users);
}

} // namespace vmd
