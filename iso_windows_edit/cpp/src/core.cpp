// core.cpp — JSON çözümleyici, yardımcılar, veri tabanı yükleme
#include "iwx.hpp"

namespace iwx {

// ---------------------------------------------------------------------------
// JSON çözümleyici
// ---------------------------------------------------------------------------
namespace {
struct JsonParser {
    const std::string& s;
    size_t i = 0;
    explicit JsonParser(const std::string& text) : s(text) {}

    [[noreturn]] static void fail(const std::string& msg) {
        throw std::runtime_error("JSON hatası: " + msg);
    }
    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' ||
                                        s[i] == '\n' || s[i] == '\r')) ++i; }
    char peek() {
        if (i >= s.size()) fail("beklenmedik dosya sonu");
        return s[i];
    }
    void expect(char c) {
        if (i >= s.size() || s[i] != c)
            fail(std::string("beklenen '") + c + "' konum " + std::to_string(i));
        ++i;
    }
    static void put_utf8(std::string& o, unsigned cp) {
        if (cp < 0x80) o += static_cast<char>(cp);
        else if (cp < 0x800) {
            o += static_cast<char>(0xC0 | (cp >> 6));
            o += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            o += static_cast<char>(0xE0 | (cp >> 12));
            o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            o += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }
    std::string parse_string() {
        expect('"');
        std::string o;
        while (true) {
            if (i >= s.size()) fail("kapanmamış dizge");
            char c = s[i++];
            if (c == '"') break;
            if (c == '\\') {
                char e = peek(); ++i;
                switch (e) {
                    case '"': o += '"'; break;
                    case '\\': o += '\\'; break;
                    case '/': o += '/'; break;
                    case 'n': o += '\n'; break;
                    case 'r': o += '\r'; break;
                    case 't': o += '\t'; break;
                    case 'b': o += '\b'; break;
                    case 'f': o += '\f'; break;
                    case 'u': {
                        if (i + 4 > s.size()) fail("kısa \\u");
                        unsigned cp = 0;
                        for (int k = 0; k < 4; ++k) {
                            char h = s[i++];
                            cp <<= 4;
                            if (h >= '0' && h <= '9') cp |= h - '0';
                            else if (h >= 'a' && h <= 'f') cp |= h - 'a' + 10;
                            else if (h >= 'A' && h <= 'F') cp |= h - 'A' + 10;
                            else fail("geçersiz \\u");
                        }
                        put_utf8(o, cp);
                        break;
                    }
                    default: fail("geçersiz kaçış");
                }
            } else {
                o += c;
            }
        }
        return o;
    }
    JsonPtr parse_value() {
        ws();
        char c = peek();
        auto j = std::make_shared<Json>();
        if (c == '{') {
            ++i; j->type = Json::Type::Obj; ws();
            if (peek() == '}') { ++i; return j; }
            while (true) {
                ws();
                std::string key = parse_string();
                ws(); expect(':');
                j->obj.emplace_back(std::move(key), parse_value());
                ws();
                char d = peek(); ++i;
                if (d == '}') break;
                if (d != ',') fail("objede ',' veya '}' bekleniyordu");
            }
        } else if (c == '[') {
            ++i; j->type = Json::Type::Arr; ws();
            if (peek() == ']') { ++i; return j; }
            while (true) {
                j->arr.push_back(parse_value());
                ws();
                char d = peek(); ++i;
                if (d == ']') break;
                if (d != ',') fail("dizide ',' veya ']' bekleniyordu");
            }
        } else if (c == '"') {
            j->type = Json::Type::Str; j->str = parse_string();
        } else if (c == 't') {
            j->type = Json::Type::Bool; j->b = true;
            i += 4;
        } else if (c == 'f') {
            j->type = Json::Type::Bool; j->b = false;
            i += 5;
        } else if (c == 'n') {
            i += 4;
        } else {
            std::string tok;
            while (i < s.size() && (std::isdigit(static_cast<unsigned char>(s[i])) ||
                   s[i] == '-' || s[i] == '+' || s[i] == '.' || s[i] == 'e' || s[i] == 'E'))
                tok += s[i++];
            if (tok.empty()) fail(std::string("beklenmedik karakter: '") + c + "'");
            j->type = Json::Type::Num;
            j->num = std::strtod(tok.c_str(), nullptr);
        }
        return j;
    }
};
}  // namespace

JsonPtr json_parse(const std::string& text) {
    try {
        JsonParser p(text);
        JsonPtr j = p.parse_value();
        p.ws();
        return j;
    } catch (const std::exception& e) {
        std::cerr << "[json] " << e.what() << std::endl;
        return nullptr;
    }
}

// ---------------------------------------------------------------------------
// util
// ---------------------------------------------------------------------------
namespace util {

std::string run_capture(const std::string& cmd, int* exit_code) {
    std::string out;
#ifdef _WIN32
    FILE* pipe = _popen(cmd.c_str(), "r");
#else
    FILE* pipe = popen(cmd.c_str(), "r");
#endif
    if (!pipe) { if (exit_code) *exit_code = -1; return ""; }
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, pipe)) > 0) out.append(buf, n);
#ifdef _WIN32
    int rc = _pclose(pipe);
#else
    int rc = pclose(pipe);
#endif
    if (exit_code) *exit_code = rc;
    return out;
}

bool have_tool(const std::string& name) {
#ifdef _WIN32
    std::string cmd = "where " + name + " >nul 2>&1";
    return std::system(cmd.c_str()) == 0;
#else
    std::string cmd = "command -v " + name + " >/dev/null 2>&1";
    return std::system(cmd.c_str()) == 0;
#endif
}

}  // namespace util

// ---------------------------------------------------------------------------
// data — gömülü dizgeler data_gen.cpp'de; burada ayrıştırılır
// ---------------------------------------------------------------------------
namespace data {

// data_gen.cpp'de tanımlı (üretim: scripts/gen_cpp_data.py)
extern const char* EMBED_SERVICES;
extern const char* EMBED_TASKS;
extern const char* EMBED_REGISTRY;
extern const char* EMBED_APPX;
extern const char* EMBED_FINGERPRINTS;
extern const char* EMBED_SVCHOST;
extern const char* EMBED_DRIVERS;
extern const char* EMBED_WATCHDOG;
extern const char* EMBED_VANILLA;
extern const char* EMBED_PERF;
extern const char* EMBED_DOMAINS_SPY;
extern const char* EMBED_DOMAINS_EXTRA;
extern const char* EMBED_DOMAINS_UPDATE;
extern const char* EMBED_THIRDPARTY;

const std::vector<std::string> PROFILES = {"safe", "aggressive", "maximum"};

static const std::map<std::string, std::vector<std::string>> PROFILE_TIERS = {
    {"safe",       {"safe"}},
    {"aggressive", {"safe", "aggressive", "perf"}},
    {"maximum",    {"safe", "aggressive", "perf", "choice", "update"}},
};

const std::vector<std::string>& profile_tiers(const std::string& profile) {
    auto it = PROFILE_TIERS.find(profile);
    if (it == PROFILE_TIERS.end()) throw std::runtime_error("bilinmeyen profil: " + profile);
    return it->second;
}

static JsonPtr parse_or_die(const char* embed, const char* what) {
    JsonPtr j = json_parse(embed);
    if (!j) throw std::runtime_error(std::string("gömülü veri çözümlenemedi: ") + what);
    return j;
}

bool Database::load() {
    try {
        services_j    = parse_or_die(EMBED_SERVICES, "services");
        tasks_j       = parse_or_die(EMBED_TASKS, "tasks");
        registry_j    = parse_or_die(EMBED_REGISTRY, "registry");
        appx_j        = parse_or_die(EMBED_APPX, "appx");
        fingerprints_j= parse_or_die(EMBED_FINGERPRINTS, "fingerprints");
        svchost_j     = parse_or_die(EMBED_SVCHOST, "svchost");
        drivers_j     = parse_or_die(EMBED_DRIVERS, "drivers");
        watchdog_j    = parse_or_die(EMBED_WATCHDOG, "wu_watchdog");
        vanilla_j     = parse_or_die(EMBED_VANILLA, "vanilla");
        perf_j        = parse_or_die(EMBED_PERF, "perf");
    } catch (const std::exception& e) {
        std::cerr << "[data] " << e.what() << std::endl;
        return false;
    }

    // alan adı listeleri (satır satır gömülü, JSON değil — boyut)
    auto split_lines = [](const char* p) {
        std::vector<std::string> out;
        std::istringstream ss(p);
        std::string line;
        while (std::getline(ss, line)) {
            line = util::trim(line);
            if (!line.empty() && line[0] != '#') out.push_back(line);
        }
        return out;
    };
    spy = split_lines(EMBED_DOMAINS_SPY);
    extra = split_lines(EMBED_DOMAINS_EXTRA);
    update = split_lines(EMBED_DOMAINS_UPDATE);
    // thirdparty: "domain|label|reason" biçimi
    for (auto& line : split_lines(EMBED_THIRDPARTY)) {
        auto parts = util::split(line, '|');
        if (!parts.empty()) {
            thirdparty_domains.push_back(parts[0]);
            thirdparty_labels.push_back(parts.size() > 1 ? parts[1] : "");
        }
    }

    // yapılandırılmış listeler
    if (services_j) for (auto* e : {services_j.get()}) {
        const Json* entries = e->get("entries");
        if (entries && entries->is_arr())
            for (auto& x : entries->arr) {
                Service s;
                s.name = x->get_str("name"); s.display = x->get_str("display");
                s.role = x->get_str("role"); s.tier = x->get_str("tier");
                s.risk = x->get_str("risk"); s.source = x->get_str("source");
                const Json* k = x->get("kill");
                s.permanent = k ? (k->get_num("permanent", 0) != 0) : false;
                services.push_back(std::move(s));
            }
    }
    if (tasks_j) {
        const Json* entries = tasks_j->get("entries");
        if (entries && entries->is_arr())
            for (auto& x : entries->arr)
                tasks.push_back({x->get_str("path"), x->get_str("purpose"),
                                 x->get_str("tier"), x->get_str("source")});
    }
    if (registry_j) {
        const Json* entries = registry_j->get("entries");
        if (entries && entries->is_arr())
            for (auto& x : entries->arr) {
                Policy p;
                p.hive = x->get_str("hive"); p.path = x->get_str("path");
                p.name = x->get_str("name"); p.type = x->get_str("type");
                p.value = x->get_long("value"); p.tier = x->get_str("tier");
                p.purpose = x->get_str("purpose"); p.source = x->get_str("source");
                policies.push_back(std::move(p));
            }
    }
    if (appx_j) {
        const Json* entries = appx_j->get("entries");
        if (entries && entries->is_arr())
            for (auto& x : entries->arr)
                appx.push_back({x->get_str("name"), x->get_str("display"),
                                x->get_str("tier", "remove")});
        // korunan set: isim listesi (display alanına 'korunan' yaz)
        for (auto& n : appx_j->get_str_list("protected"))
            appx.push_back({n, "korunan — ASLA silinmez", "protect"});
    }
    if (perf_j) {
        const Json* entries = perf_j->get("entries");
        if (entries && entries->is_arr())
            for (auto& x : entries->arr) {
                PerfEntry p;
                p.name = x->get_str("name"); p.kind = x->get_str("kind");
                p.action = x->get_str("action"); p.effect = x->get_str("effect");
                p.ram = x->get_str("ram"); p.tier = x->get_str("tier");
                p.risk = x->get_str("risk"); p.source = x->get_str("source");
                perf.push_back(std::move(p));
            }
    }
    if (svchost_j) {
        const Json* km = svchost_j->get("known_mappings");
        if (km && km->is_arr())
            for (auto& x : km->arr) {
                SvchostMap m;
                m.service = x->get_str("service"); m.group = x->get_str("svchost_group");
                m.endpoints = x->get_str_list("endpoints");
                m.what = x->get_str("what"); m.fix = x->get_str("fix");
                m.source = x->get_str("source");
                svchost.push_back(std::move(m));
            }
    }
    return true;
}

size_t Database::total_entries() const {
    return services.size() + tasks.size() + policies.size() + appx.size() +
           perf.size() + svchost.size() + spy.size() + extra.size() +
           update.size() + thirdparty_domains.size();
}

Database& db() {
    static Database instance;
    static bool loaded = false;
    if (!loaded) {
        if (!instance.load())
            std::cerr << "[data] yüklenemedi!" << std::endl;
        loaded = true;
    }
    return instance;
}

}  // namespace data
}  // namespace iwx
