// report.cpp — konsol (renkli) + JSON + HTML + plan.bat çıktıları
#include "iz.hpp"
#include <cstdio>

namespace iz {
namespace report {
namespace {

const char* C_RESET = "\033[0m";
const char* C_RED = "\033[1;91m";     // KAN EMİCİ
const char* C_YELLOW = "\033[1;93m";  // ŞÜPHELİ
const char* C_CYAN = "\033[1;96m";    // BİLGİ
const char* C_GREEN = "\033[1;92m";   // TEMİZ

const char* color_of(Verdict v) {
    switch (v) {
        case Verdict::KAN_EMICI: return C_RED;
        case Verdict::SUPHELI: return C_YELLOW;
        case Verdict::BILGI: return C_CYAN;
        default: return C_GREEN;
    }
}

JsonPtr finding_json(const Finding& f) {
    auto j = std::make_shared<Json>();
    j->type = Json::Type::Obj;
    auto put_s = [&](const std::string& k, const std::string& v) {
        auto s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = v;
        j->obj.emplace_back(k, s);
    };
    put_s("modul", f.module);
    put_s("id", f.id);
    put_s("baslik", f.title);
    put_s("hukum", verdict_str(f.verdict));
    auto sev = std::make_shared<Json>(); sev->type = Json::Type::Num; sev->num = f.severity;
    j->obj.emplace_back("onem", sev);
    put_s("detay", f.detail);
    put_s("neden", f.why);
    put_s("kapatma", f.fix);
    put_s("kaynak", f.source);
    return j;
}

}  // namespace

// ---------------------------------------------------------------------------
// Konsol raporu
// ---------------------------------------------------------------------------
int console(const find::Result& r, const std::string& mode) {
    std::cout << "\n" << C_CYAN
              << "╔══════════════════════════════════════════════════════════════╗\n"
              << "║   izleyiciFinder — CANLI Windows kan emici tarayıcısı        ║\n"
              << "║   GOD SSS TIER MVP · ISO'suz, çalışan sistemde              ║\n"
              << "╚══════════════════════════════════════════════════════════════╝" << C_RESET << "\n";
    std::cout << "Mod: " << mode << "\n";
    std::cout << "Bulgular: " << C_RED << r.kan_emici << " kan emici" << C_RESET
              << " · " << C_YELLOW << r.supheli << " şüpheli" << C_RESET
              << " · " << C_CYAN << r.bilgi << " bilgi" << C_RESET
              << " · " << C_GREEN << r.temiz << " temiz" << C_RESET << "\n";
    std::cout << "GOD skoru: " << (r.score >= 90 ? C_GREEN : r.score >= 50 ? C_YELLOW : C_RED)
              << r.score << "/100" << C_RESET
              << (r.score == 100 ? "  — TÜM KAN EMİCİLER KAPALI (GOD SSS TIER)" : "") << "\n\n";
    // en kritik 15
    auto sorted = r.findings;
    std::sort(sorted.begin(), sorted.end(), [](const Finding& a, const Finding& b) {
        if (a.verdict != b.verdict) return (int)a.verdict < (int)b.verdict;
        return a.severity > b.severity;
    });
    int shown = 0;
    for (auto& f : sorted) {
        if (f.verdict == Verdict::TEMIZ) continue;
        if (++shown > 25) break;
        std::cout << color_of(f.verdict) << "[" << verdict_str(f.verdict) << "]" << C_RESET
                  << " (" << f.severity << "/10) " << f.title << "\n"
                  << "      · durum: " << f.detail << "\n"
                  << "      · neden: " << f.why << "\n"
                  << (f.fix.empty() ? "" : std::string("      · kapat: ") + C_CYAN + f.fix + C_RESET + "\n")
                  << "\n";
    }
    std::cout << "Sonraki adım: " << C_CYAN << "izleyici kapat --dry" << C_RESET
              << " (planı gör) → " << C_CYAN << "izleyici kapat --uygula" << C_RESET
              << " (admin, uygular)\n";
    return 0;
}

// ---------------------------------------------------------------------------
// Dosya raporları: rapor.json + rapor.html + plan.cmd
// ---------------------------------------------------------------------------
bool write_all(const find::Result& r, const closer::Plan& plan, const fs::path& outdir) {
    std::error_code ec;
    fs::create_directories(outdir, ec);
    // --- JSON ---
    {
        auto root = std::make_shared<Json>();
        root->type = Json::Type::Obj;
        auto put = [&](const std::string& k, JsonPtr v) { root->obj.emplace_back(k, v); };
        auto mk_s = [](const std::string& s) {
            auto j = std::make_shared<Json>(); j->type = Json::Type::Str; j->str = s; return j;
        };
        auto mk_n = [](double n) {
            auto j = std::make_shared<Json>(); j->type = Json::Type::Num; j->num = n; return j;
        };
        put("arac", mk_s("izleyiciFinder"));
        put("surum", mk_s(VERSION));
        put("kod_ad", mk_s(CODENAME));
        put("uretim", mk_s([] {
            char b[40];
            time_t now = time(nullptr);
            struct tm lt{};
#ifdef _WIN32
            localtime_s(&lt, &now);
#else
            localtime_r(&now, &lt);
#endif
            strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &lt);
            return std::string(b);
        }()));
        auto ozet = std::make_shared<Json>(); ozet->type = Json::Type::Obj;
        ozet->obj.emplace_back("kan_emici", mk_n(r.kan_emici));
        ozet->obj.emplace_back("supheli", mk_n(r.supheli));
        ozet->obj.emplace_back("bilgi", mk_n(r.bilgi));
        ozet->obj.emplace_back("temiz", mk_n(r.temiz));
        ozet->obj.emplace_back("god_skoru", mk_n(r.score));
        put("ozet", ozet);
        auto arr = std::make_shared<Json>(); arr->type = Json::Type::Arr;
        // x8: 500k+ bulgu — rapora ilk 3000 + özet notu (dosya boyutu guard'ı)
        size_t kept = 0;
        for (auto& f : r.findings) {
            if (kept >= 3000) break;
            arr->arr.push_back(finding_json(f));
            ++kept;
        }
        if (kept < r.findings.size()) {
            auto note = std::make_shared<Json>(); note->type = Json::Type::Str;
            note->str = "özet: toplam " + std::to_string(r.findings.size()) +
                        " bulgu — ilk " + std::to_string(kept) + " kayda alındı (uç katmanı 466k)";
            arr->arr.push_back(note);
        }
        put("bulgular", arr);
        auto pl = std::make_shared<Json>(); pl->type = Json::Type::Arr;
        for (auto& it : plan.items) {
            auto j = std::make_shared<Json>(); j->type = Json::Type::Obj;
            auto s1 = std::make_shared<Json>(); s1->type = Json::Type::Str; s1->str = it.kind;
            auto s2 = std::make_shared<Json>(); s2->type = Json::Type::Str; s2->str = it.cmd;
            auto s3 = std::make_shared<Json>(); s3->type = Json::Type::Str; s3->str = it.explain;
            j->obj.emplace_back("tur", s1);
            j->obj.emplace_back("komut", s2);
            j->obj.emplace_back("aciklama", s3);
            pl->arr.push_back(j);
        }
        put("god_plani", pl);
        std::ofstream f(outdir / "rapor.json");
        f << root->dump(1) << "\n";
    }
    // --- plan.cmd (Windows bat) ---
    {
        std::ofstream f(outdir / "plan.cmd");
        f << "@echo off\nREM izleyiciFinder GOD SSS TIER plani — otomatik uretildi\n"
          << "REM Yonetici olarak calistir\n\n";
        for (auto& it : plan.items) {
            if (it.kind == "note") { f << "REM " << it.cmd << "\n"; continue; }
            if (it.kind == "hosts") { f << "REM HOSTS: " << it.cmd << "\n"; continue; }
            if (it.kind == "watchdog") { f << "REM " << it.cmd << "\n"; continue; }
            f << "echo [izleyici] " << it.explain << "\n" << it.cmd << "\n";
        }
        f << "\necho GOD SSS TIER plani tamam.\n";
    }
    // --- HTML ---
    {
        std::ofstream f(outdir / "rapor.html");
        f << "<!doctype html><html lang=\"tr\"><head><meta charset=\"utf-8\">"
          << "<title>izleyiciFinder raporu</title><style>"
          << "body{font-family:Segoe UI,sans-serif;background:#0d1117;color:#e6edf3;margin:0;padding:24px}"
          << "h1{color:#58a6ff}h2{color:#c9d1d9;margin-top:28px}"
          << ".card{border:1px solid #30363d;border-radius:8px;padding:12px 16px;margin:8px 0}"
          << ".kan{border-color:#f85149;background:#160f0f}.sup{border-color:#d29922;background:#161309}"
          << ".bilgi{border-color:#58a6ff;background:#0f1620}.temiz{border-color:#3fb950;background:#0f1611}"
          << "code{background:#161b22;padding:2px 6px;border-radius:4px;color:#79c0ff}"
          << ".muted{color:#8b949e}.fix{color:#7ee787}"
          << "table{border-collapse:collapse;width:100%}td,th{border:1px solid #30363d;padding:6px 10px;text-align:left}"
          << "</style></head><body>"
          << "<h1>izleyiciFinder — GOD SSS TIER raporu</h1>"
          << "<p class=\"muted\">Üretim: " << time(nullptr) << " · v" << VERSION << " · " << CODENAME << "</p>"
          << "<h2>Özet</h2><table>"
          << "<tr><th>KAN EMİCİ</th><td style=\"color:#f85149;font-size:20px\"><b>" << r.kan_emici << "</b></td>"
          << "<th>ŞÜPHELİ</th><td style=\"color:#d29922;font-size:20px\"><b>" << r.supheli << "</b></td></tr>"
          << "<tr><th>BİLGİ</th><td>" << r.bilgi << "</td><th>TEMİZ</th><td style=\"color:#3fb950\">" << r.temiz << "</td></tr>"
          << "<tr><th>GOD skoru</th><td colspan=\"3\"><b style=\"font-size:22px\">" << r.score << "/100</b>"
          << (r.score == 100 ? " — TÜM KAN EMİCİLER KAPALI" : "") << "</td></tr></table>"
          << "<h2>Bulgular</h2>";
        static const char* cls[] = {"kan", "kan", "sup", "bilgi", "temiz"};
        // x8: HTML'e ilk 500 bulgu + kalan sayısı
        size_t html_shown = 0;
        for (auto& fd : r.findings) {
            if (++html_shown > 500) break;
            int ci = (int)fd.verdict;
            f << "<div class=\"card " << (ci >= 0 && ci <= 4 ? cls[ci] : "temiz") << "\"><b>"
              << fd.title << "</b> <span class=\"muted\">[" << verdict_str(fd.verdict)
              << " · " << fd.severity << "/10 · " << fd.module << "]</span><br>"
              << "<span class=\"muted\">durum:</span> " << fd.detail;
            if (!fd.why.empty()) f << "<br><span class=\"muted\">neden:</span> " << fd.why;
            if (!fd.fix.empty()) f << "<br><span class=\"muted\">kapat:</span> <code class=\"fix\">" << fd.fix << "</code>";
            f << "</div>";
        }
        if (r.findings.size() > 500)
            f << "<p class=\"muted\">… ve " << (r.findings.size() - 500) << " bulgu daha (özet: "
              << r.kan_emici << " kan emici / " << r.temiz << " temiz)</p>";
        f << "<h2>GOD SSS TIER planı</h2><ol>";
        for (auto& it : plan.items)
            f << "<li><code>" << it.cmd << "</code><br><span class=\"muted\">"
              << it.explain << "</span></li>";
        f << "</ol><p class=\"muted\">izleyiciFinder — REPO_COLLECTION_AI/iso_windows_edit/izleyiciFinder · "
          << "bilgi bankası: 211.351 repo taraması (x9.1 birleşik) · 1.144.765 giriş (x11: +316 resmî MS IP aralığı + 7 hayati servis) · demo 1.134.802 kan emici</p></body></html>";
    }
    return true;
}

// ---------------------------------------------------------------------------
// x10 LOG — bulgu listesini kullanıcı seçimi dosyaya yaz (TXT/CSV/JSON)
// ---------------------------------------------------------------------------
namespace {

std::string bicim_coz(std::string bicim, const fs::path& yol) {
    std::string b = util::lower(bicim);
    if (b != "txt" && b != "csv" && b != "json") {
        std::string u = util::lower(yol.extension().string());
        if (u == ".csv") b = "csv";
        else if (u == ".json") b = "json";
        else b = "txt";
    }
    return b;
}

void csv_hucre(std::string& cikti, const std::string& s) {
    bool tirnak = s.find(';') != std::string::npos || s.find('"') != std::string::npos ||
                  s.find('\n') != std::string::npos;
    if (!tirnak) { cikti += s; return; }
    cikti += '"';
    for (char ch : s) {
        if (ch == '"') cikti += "\"\"";
        else cikti += ch;
    }
    cikti += '"';
}

}  // namespace

long save_log_akis(const find::Result& r, const std::string& bicim_istenen,
                   const std::function<void(const std::string&)>& parca_yaz) {
    const std::string bicim = bicim_coz(bicim_istenen, "");
    long satir = 0;
    std::string buf;
    buf.reserve(65536);
    auto akit = [&](const std::string& parca) {
        buf += parca;
        if (buf.size() >= 32768) { parca_yaz(buf); buf.clear(); buf.reserve(65536); }
    };
    auto hucre = [&](const std::string& k, const std::string& v) {
        akit(k); akit(": "); akit(v); akit("\n"); ++satir;
    };

    if (bicim == "txt") {
        akit("izleyiciFinder — KAN EMİCİ RAPORU\n");
        akit("sürüm: " + std::string(VERSION) + " (" + CODENAME + ")\n");
        hucre("üretim", ([] {
            char b[40];
            time_t now = time(nullptr);
            struct tm lt{};
#ifdef _WIN32
            localtime_s(&lt, &now);
#else
            localtime_r(&now, &lt);
#endif
            strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &lt);
            return std::string(b);
        })());
        akit("özet: " + std::to_string(r.kan_emici) + " kan emici · " +
             std::to_string(r.supheli) + " şüpheli · " + std::to_string(r.bilgi) +
             " bilgi · " + std::to_string(r.temiz) + " temiz · GOD skoru " +
             std::to_string(r.score) + "/100\n");
        akit("toplam bulgu: " + std::to_string(r.findings.size()) + "\n");
        akit(std::string(72, '=') + "\n\n");
        satir += 6;
        for (auto& f : r.findings) {
            akit("[" + std::string(verdict_str(f.verdict)) + "] (" +
                 std::to_string(f.severity) + "/10) " + f.title + "\n");
            ++satir;
            if (!f.module.empty()) hucre("    katman", f.module);
            if (!f.detail.empty()) hucre("    durum", f.detail);
            if (!f.why.empty())    hucre("    neden", f.why);
            if (!f.fix.empty())    hucre("    kapat", f.fix);
            akit("\n");
            ++satir;
        }
    } else if (bicim == "csv") {
        akit("hukum;onem;modul;baslik;detay;neden;kapat;id\n");
        ++satir;
        for (auto& f : r.findings) {
            csv_hucre(buf, verdict_str(f.verdict)); buf += ";";
            csv_hucre(buf, std::to_string(f.severity)); buf += ";";
            csv_hucre(buf, f.module); buf += ";";
            csv_hucre(buf, f.title); buf += ";";
            csv_hucre(buf, f.detail); buf += ";";
            csv_hucre(buf, f.why); buf += ";";
            csv_hucre(buf, f.fix); buf += ";";
            csv_hucre(buf, f.id); buf += "\n";
            ++satir;
            if (buf.size() >= 32768) { parca_yaz(buf); buf.clear(); buf.reserve(65536); }
        }
    } else {   // json — 1,1M satır taşmasın diye kayıt sınırı + özet notu
        const size_t JSON_SINIR = 50000;
        akit("{\"arac\":\"izleyiciFinder\",\"surum\":\"" + std::string(VERSION) +
             "\",\"kod_ad\":\"" + CODENAME + "\",");
        akit("\"ozet\":{\"kan_emici\":" + std::to_string(r.kan_emici) +
             ",\"supheli\":" + std::to_string(r.supheli) +
             ",\"bilgi\":" + std::to_string(r.bilgi) +
             ",\"temiz\":" + std::to_string(r.temiz) +
             ",\"god_skoru\":" + std::to_string(r.score) + "},");
        akit("\"bulgular\":[");
        size_t n = 0;
        for (auto& f : r.findings) {
            if (n >= JSON_SINIR) break;
            if (n) akit(",");
            akit(finding_json(f)->dump());
            ++n;
            ++satir;
        }
        akit("],\"not\":\"");
        if (r.findings.size() > JSON_SINIR)
            akit("toplam " + std::to_string(r.findings.size()) + " bulgunun ilk " +
                 std::to_string(JSON_SINIR) + " kaydı yazıldı — tam liste için TXT/CSV");
        else akit("tam liste");
        akit("\"}");
        ++satir;
    }
    if (!buf.empty()) parca_yaz(buf);
    return satir;
}

std::tuple<bool, long, long, std::string> save_log(const find::Result& r,
                                                   const fs::path& yol,
                                                   const std::string& bicim) {
    if (yol.empty())
        return {false, 0, 0, "dosya yolu boş"};
    // üst dizin yoksa oluştur (kullanıcı istediği yere kaydedebilsin)
    std::error_code ec;
    if (yol.has_parent_path()) {
        fs::create_directories(yol.parent_path(), ec);
        if (ec) return {false, 0, 0, "dizin oluşturulamadı: " + yol.parent_path().string()};
    }
    std::ofstream f(yol, std::ios::binary | std::ios::trunc);
    if (!f) return {false, 0, 0, "dosya açılamadı: " + yol.string()};
    long boyut = 0;
    long satir = save_log_akis(r, bicim_coz(bicim, yol), [&](const std::string& p) {
        f.write(p.data(), p.size());
        boyut += (long)p.size();
    });
    f.flush();
    if (!f.good()) return {false, satir, boyut, "yazma hatası: " + yol.string()};
    return {true, satir, boyut, ""};
}

}  // namespace report
}  // namespace iz
