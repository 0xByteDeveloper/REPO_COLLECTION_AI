// vmd — report.cpp
// Konsol: aileye göre gruplu tablo. JSON: dispatch/maske beslemesi için makine-okur.
#include "vmd/report.h"

#include <cstdio>
#include <sstream>

namespace vmd {

namespace {
const char* status_mark(ObsStatus s) {
    switch (s) {
        case ObsStatus::Hit: return "HIT ";
        case ObsStatus::Miss: return "miss";
        case ObsStatus::Unavailable: return "n/a ";
        case ObsStatus::Error: return "ERR ";
    }
    return "n/a ";
}
} // namespace

std::string format_console(const ScanReport& r) {
    std::ostringstream o;
    o << "vmd scan — " << r.host_platform << " — " << r.results.size() << " metrik, "
      << r.families_hit << " aile kanıtı\n";
    o << "--------------------------------------------------\n";
    std::string last_fam;
    for (const auto& m : r.results) {
        if (m.family != last_fam) {
            o << "[" << m.family << "]\n";
            last_fam = m.family;
        }
        char buf[72];
        std::snprintf(buf, sizeof buf, "%s %-28s w=%.2f", status_mark(m.status),
                      m.id.c_str(), m.weight);
        o << "  " << buf << (m.evidence.empty() ? "" : "  ") << (m.evidence.empty() ? ""
                : m.evidence.front().detail.substr(0, 70)) << "\n";
    }
    o << "--------------------------------------------------\n";
    char s[160];
    std::snprintf(s, sizeof s, "skor=%.3f  karar=%s  (%.1f ms)", r.score,
                  verdict_name(r.verdict), r.elapsed_ms);
    o << s << "\n";
    return o.str();
}

std::string format_json(const ScanReport& r) {
    std::ostringstream o;
    o << "{\"score\":" << r.score << ",\"verdict\":\"" << verdict_name(r.verdict)
      << "\",\"families_hit\":" << r.families_hit
      << ",\"elapsed_ms\":" << r.elapsed_ms
      << ",\"platform\":\"" << r.host_platform << "\",\"metrics\":[";
    bool first = true;
    for (const auto& m : r.results) {
        if (!first) o << ",";
        first = false;
        o << "{\"id\":\"" << m.id << "\",\"family\":\"" << m.family
          << "\",\"status\":" << (int)m.status
          << ",\"contribution\":" << m.contribution() << ",\"evidence\":[";
        bool e1 = true;
        for (const auto& e : m.evidence) {
            if (!e1) o << ",";
            e1 = false;
            o << "{\"detail\":\"" << e.detail.substr(0, 160) << "\",\"weight\":" << e.weight << "}";
        }
        o << "]}";
    }
    o << "]}";
    return o.str();
}

} // namespace vmd
