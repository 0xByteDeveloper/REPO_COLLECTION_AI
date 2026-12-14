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
    if (!r.fp_note.empty())
        o << "[fp] " << r.fp_note << "\n";
    std::snprintf(s, sizeof s, "skor=%.3f  karar=%s  (%.1f ms)", r.score,
                  verdict_name(r.verdict), r.elapsed_ms);
    o << s << "\n";
    return o.str();
}

std::string format_json(const ScanReport& r) {
    std::ostringstream o;
    // JSON kaçış yardımcısı: tırnak/ters-bölü/kontrol karakterleri (kanıt metinlerinde
    // ham " tırnaklar olur — çıktı katı JSON olmalı).
    auto esc = [](const std::string& in) {
        std::string out;
        out.reserve(in.size() + 8);
        for (char ch : in) {
            switch (ch) {
                case '"':  out += "\\\"";  break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n";   break;
                case '\r': out += "\\r";   break;
                case '\t': out += "\\t";   break;
                default:
                    if ((unsigned char)ch < 0x20) { /* kontrol: at */ }
                    else out += ch;
            }
        }
        return out;
    };
    const std::string fpj = esc(r.fp_note);
    o << "{\"score\":" << r.score << ",\"verdict\":\"" << verdict_name(r.verdict)
      << "\",\"families_hit\":" << r.families_hit
      << ",\"fp_note\":\"" << fpj << "\""
      << ",\"elapsed_ms\":" << r.elapsed_ms
      << ",\"platform\":\"" << esc(r.host_platform) << "\",\"metrics\":[";
    bool first = true;
    for (const auto& m : r.results) {
        if (!first) o << ",";
        first = false;
        // D18: id/family de kaçışlanır — imza kimlikleri "HKLM\\SOFTWARE\\..." gibi
        // ters-bölü taşır; ham yazım JSON'u bozar (ölçümle yakalandı: \R geçersiz escape).
        o << "{\"id\":\"" << esc(m.id) << "\",\"family\":\"" << esc(m.family)
          << "\",\"status\":" << (int)m.status
          << ",\"contribution\":" << m.contribution() << ",\"evidence\":[";
        bool e1 = true;
        for (const auto& e : m.evidence) {
            if (!e1) o << ",";
            e1 = false;
            o << "{\"detail\":\"" << esc(e.detail.substr(0, 160)) << "\",\"weight\":" << e.weight << "}";
        }
        o << "]}";
    }
    o << "]}";
    return o.str();
}

} // namespace vmd
