// iz.cpp — JSON çözümleyici + bilgi bankası yükleyici
#include "iz.hpp"

namespace iz {

// ---------------------------------------------------------------------------
// Recursive-descent JSON (IWX motoruyla aynı tarz)
// ---------------------------------------------------------------------------
namespace {
struct Parser {
    const std::string& s;
    size_t i = 0;
    explicit Parser(const std::string& src) : s(src) {}
    void ws() { while (i < s.size() && (s[i]==' '||s[i]=='\t'||s[i]=='\n'||s[i]=='\r')) ++i; }
    bool eat(char c) { ws(); if (i < s.size() && s[i]==c) { ++i; return true; } return false; }
    bool peek(char c) { ws(); return i < s.size() && s[i]==c; }

    std::string parse_str() {
        std::string out;
        if (!eat('"')) throw std::runtime_error("string bekleniyordu");
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return out;
            if (c == '\\') {
                if (i >= s.size()) break;
                char e = s[i++];
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        if (i + 4 > s.size()) throw std::runtime_error("bad \\u");
                        unsigned cp = 0;
                        for (int k = 0; k < 4; ++k) {
                            char h = s[i++];
                            cp <<= 4;
                            if (h >= '0' && h <= '9') cp |= (h - '0');
                            else if (h >= 'a' && h <= 'f') cp |= (h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') cp |= (h - 'A' + 10);
                            else throw std::runtime_error("bad \\u hex");
                        }
                        // UTF-8 (surrogate çiftleri dahil — basit yol)
                        if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 <= s.size()
                            && s[i]=='\\' && s[i+1]=='u') {
                            unsigned lo = 0; size_t j = i + 2;
                            for (int k = 0; k < 4; ++k) {
                                char h = s[j++];
                                lo <<= 4;
                                if (h >= '0' && h <= '9') lo |= (h - '0');
                                else if (h >= 'a' && h <= 'f') lo |= (h - 'a' + 10);
                                else if (h >= 'A' && h <= 'F') lo |= (h - 'A' + 10);
                            }
                            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                                i = j;
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            }
                        }
                        if (cp < 0x80) out += static_cast<char>(cp);
                        else if (cp < 0x800) {
                            out += static_cast<char>(0xC0 | (cp >> 6));
                            out += static_cast<char>(0x80 | (cp & 0x3F));
                        } else if (cp < 0x10000) {
                            out += static_cast<char>(0xE0 | (cp >> 12));
                            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                            out += static_cast<char>(0x80 | (cp & 0x3F));
                        } else {
                            out += static_cast<char>(0xF0 | (cp >> 18));
                            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
                            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                            out += static_cast<char>(0x80 | (cp & 0x3F));
                        }
                        break;
                    }
                    default: throw std::runtime_error("bad escape");
                }
            } else out += c;
        }
        throw std::runtime_error("kapanmamış string");
    }

    JsonPtr parse_val() {
        ws();
        if (i >= s.size()) throw std::runtime_error("boş");
        char c = s[i];
        if (c == '{') {
            auto j = std::make_shared<Json>(); j->type = Json::Type::Obj;
            ++i;
            if (peek('}')) { ++i; return j; }
            while (true) {
                std::string key = parse_str();
                if (!eat(':')) throw std::runtime_error("':' bekleniyordu");
                auto v = parse_val();
                j->obj.emplace_back(std::move(key), std::move(v));
                if (eat(',')) continue;
                if (eat('}')) return j;
                throw std::runtime_error("'}' bekleniyordu");
            }
        }
        if (c == '[') {
            auto j = std::make_shared<Json>(); j->type = Json::Type::Arr;
            ++i;
            if (peek(']')) { ++i; return j; }
            while (true) {
                auto v = parse_val();
                j->arr.push_back(std::move(v));
                if (eat(',')) continue;
                if (eat(']')) return j;
                throw std::runtime_error("']' bekleniyordu");
            }
        }
        if (c == '"') { auto j = std::make_shared<Json>(); j->type = Json::Type::Str; j->str = parse_str(); return j; }
        if (c == 't') { if (s.compare(i, 4, "true")==0) { i += 4; auto j=std::make_shared<Json>(); j->type=Json::Type::Bool; j->b=true; return j; } throw std::runtime_error("true değil"); }
        if (c == 'f') { if (s.compare(i, 5, "false")==0) { i += 5; auto j=std::make_shared<Json>(); j->type=Json::Type::Bool; j->b=false; return j; } throw std::runtime_error("false değil"); }
        if (c == 'n') { if (s.compare(i, 4, "null")==0) { i += 4; auto j=std::make_shared<Json>(); return j; } throw std::runtime_error("null değil"); }
        // sayı
        {
            size_t start = i;
            if (s[i]=='-'||s[i]=='+') ++i;
            while (i < s.size() && (isdigit((unsigned char)s[i])||s[i]=='.'||s[i]=='e'||s[i]=='E'||s[i]=='-'||s[i]=='+')) ++i;
            if (i == start) throw std::runtime_error("sayı değil");
            auto j = std::make_shared<Json>();
            j->type = Json::Type::Num;
            j->num = std::strtod(s.substr(start, i - start).c_str(), nullptr);
            return j;
        }
    }
};
}  // namespace

JsonPtr json_parse(const std::string& text) {
    try {
        Parser p(text);
        auto v = p.parse_val();
        p.ws();
        return v;
    } catch (...) {
        return nullptr;
    }
}

// ---------------------------------------------------------------------------
// Bilgi bankası — gömülü dizge (EMBED_DB) veya yanındaki dosya
// Build: make embed → tools/embed_db.py src/db_data.cpp üretir
// ---------------------------------------------------------------------------
namespace data {
Db* g_db = nullptr;

// db_data.cpp'de tanımlı (üretilecek):
extern const char* EMBEDDED_DB_JSON();

bool Db::load(const fs::path& json_path) {
    JsonPtr root;
    // 1) dosya varsa dosyadan (geliştirici modu; db_canlı güncelleme)
    if (!json_path.empty() && fs::exists(json_path)) {
        root = json_load(json_path);
    }
    // 2) yoksa gömülü
    if (!root) {
        std::string emb(EMBEDDED_DB_JSON());
        root = json_parse(emb);
    }
    if (!root || !root->is_obj()) {
        error = "izleyici_db.json çözümlenemedi";
        return false;
    }
    this->root = root;
    if (auto* a = root->get("services"); a && a->is_arr()) services = a->arr;
    if (auto* a = root->get("tasks"); a && a->is_arr()) tasks = a->arr;
    if (auto* a = root->get("registry"); a && a->is_arr()) registry = a->arr;
    if (auto* a = root->get("etw_autologgers"); a && a->is_arr()) autologgers = a->arr;
    if (auto* a = root->get("drivers"); a && a->is_arr()) drivers = a->arr;
    if (auto* a = root->get("net_classification"); a && a->is_arr()) net_class = a->arr;
    if (auto* a = root->get("appx"); a && a->is_arr()) appx_pkgs = a->arr;          // derin analiz: appx paketleri
    if (auto* a = root->get("processes"); a && a->is_arr()) processes = a->arr;     // derin analiz: süreçler
    if (auto* a = root->get("identifiers"); a && a->is_arr()) identifiers = a->arr; // x4: GDID/kimlik bankası
    if (auto* a = root->get("ports"); a && a->is_arr()) ports = a->arr;             // x4: telemetri port bankası
    if (auto* a = root->get("startup"); a && a->is_arr()) startup = a->arr;         // x5: başlangıç katmanı
    if (auto* a = root->get("wmi"); a && a->is_arr()) wmi = a->arr;                 // x5: WMI abonelikleri
    if (auto* a = root->get("infra"); a && a->is_arr()) infra = a->arr;             // x6: altyapı katmanı
    if (auto* a = root->get("firewall"); a && a->is_arr()) firewall = a->arr;       // x8: giden ikili engelleri
    if (const Json* d = root->get("domains"))
        domains = std::shared_ptr<Json>(root, const_cast<Json*>(d));  // alias: root hayatta kaldıkça geçerli
    if (const Json* w = root->get("wu_resilience"))
        wu_res = std::shared_ptr<Json>(root, const_cast<Json*>(w));
    if (const Json* t = root->get("thirdparty_deep"))
        thirdparty = std::shared_ptr<Json>(root, const_cast<Json*>(t));
    if (const Json* g = root->get("svchost_groups"))
        svchost_groups = std::shared_ptr<Json>(root, const_cast<Json*>(g));
    if (const Json* m = root->get("ms_ip_ranges"))   // x11: resmî MS aralıkları + hayati servisler
        msip = std::shared_ptr<Json>(root, const_cast<Json*>(m));
    return true;
}

const Db& db() {
    if (!g_db) {
        g_db = new Db();
        fs::path p = fs::path("data") / "izleyici_db.json";
        // 1) çalışma dizini 2) ikili yanında data/ 3) gömülü
        if (!g_db->load(p) && !g_db->load(fs::path("izleyici_db.json")))
            std::cerr << "UYARI: " << g_db->error << " (gömülü denenecek)\n";
    }
    return *g_db;
}
}  // namespace data

}  // namespace iz
