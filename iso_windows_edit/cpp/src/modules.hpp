// modules.hpp — modül API'leri (denetim/üretim/izleme/doğrulama/GUI)
#pragma once
#include "iwx.hpp"

namespace iwx {

// --- audit.cpp ---------------------------------------------------------------
namespace audit {

struct CheckResult {
    std::string module, id, status, detail;  // status: pass | fail | warn | skip
};
struct FingerprintHit {
    std::string distro; int score = 0, max_score = 0;
    std::string confidence;  // yüksek/orta/düşük
};
struct ClassifiedConn {
    NetConn conn;
    std::vector<std::string> services_in_pid;   // svchost içindeki servisler
    std::string attribution;                    // "DiagTrack (telemetri upload)"
    std::string verdict;                        // engelle / izle / beyaz liste
};
struct AuditReport {
    std::string target, profile, generated;
    std::vector<CheckResult> checks;
    std::vector<FingerprintHit> fingerprints;
    std::vector<ClassifiedConn> connections;
    int score = 0, passed = 0, failed = 0, warned = 0, total = 0;
};

AuditReport run_audit(SystemView& view, const std::string& profile);
JsonPtr report_json(const AuditReport& rep);
std::string report_html(const AuditReport& rep);
bool write_report(const AuditReport& rep, const fs::path& outdir);

}  // namespace audit

// --- apply_gen.cpp -------------------------------------------------------------
namespace gen {

std::string hosts(const std::string& scopes, bool include_caution = false);
std::string firewall(bool update_scope = false, bool include_edge = false);
std::string simplewall_xml();
std::string adguard_filter();
std::string powershell_full(const std::string& profile, bool permanent = false);
std::string reg_file(const std::string& profile);
std::string unattend_xml();
std::string ame_playbook(const std::string& profile);
std::string watchdog_ps1();

}  // namespace gen

// --- iso.cpp -------------------------------------------------------------------
namespace iso {

fs::path extract(const fs::path& iso, const fs::path& dest);
std::string wim_info(const fs::path& wim);
fs::path apply_wim(const fs::path& wim, const fs::path& dest, int index = 1);
fs::path esd_to_wim(const fs::path& esd, const fs::path& wim_out);
fs::path capture_wim(const fs::path& src_dir, const fs::path& wim_out,
                     const std::string& name);
fs::path capture_live(const fs::path& wim_out, const std::string& name);
fs::path rebuild_iso(const fs::path& src_dir, const fs::path& iso_out);
JsonPtr quick_scan(const fs::path& iso, const fs::path& workdir);

}  // namespace iso

// --- monitor.cpp ------------------------------------------------------------------
namespace monitor {
JsonPtr net_snapshot();
int wu_watchdog_loop(int interval_sec, bool once);
int etw_audit();
}  // namespace monitor

// --- verify.cpp ---------------------------------------------------------------------
namespace verify {
int tshark_verify(int seconds, const fs::path& from_tsv, const fs::path& out_json);
int sysdelta(SystemView& view, const fs::path& baseline, const fs::path& out);
}  // namespace verify

// --- http.cpp (gui.cpp kullanır) -----------------------------------------------------
namespace http {
struct Request {
    std::string method, path, query;
    std::map<std::string, std::string> headers;
};
struct Response {
    int status = 200;
    std::string content_type = "text/html; charset=utf-8";
    std::string body;
};
class Server {
public:
    using Handler = std::function<Response(const Request&)>;
    explicit Server(Handler handler);
    int listen_loop(uint16_t preferred_port = 0);
private:
    Handler handler_;
};
}  // namespace http

// --- gui.cpp --------------------------------------------------------------------------
namespace gui {
int run_gui(uint16_t preferred_port);
}  // namespace gui

}  // namespace iwx
