// DEEP — ReverseAll Unpacker Kataloğu WebGUI sunucusu.
//
// C++ -> HTML -> C++ döngüsü:
//   1) C++ katmanı: katalog verisi (data.hpp) + öğretici bilgi tabanı
//      (knowledge.hpp) gömülüdür; HTTP sunar.
//   2) HTML katmanı: Controller.html (controller_html.hpp içine gömülü)
//      tarayıcıda çalışır, arayüzü çizer.
//   3) HTML, veriyi C++'a geri sorar (/api/* uçları) — döngü tamamlanır.
//
// Derleme:
//   Linux : g++ -std=c++17 -O2 src/main.cpp -o bin/DEEP
//   MinGW : x86_64-w64-mingw32-g++ -std=c++17 -O2 -static src/main.cpp -o bin/DEEP.exe -lws2_32 -lshell32
//   MSVC  : cl /utf-8 /std:c++17 /EHsc /O2 src\main.cpp /Fe:bin\DEEP.exe ws2_32.lib shell32.lib

#include "http_server.hpp"
#include "knowledge.hpp"
#include "data.hpp"
#include "controller_html.hpp"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
  #include <shellapi.h>
#endif

using deep::HttpRequest;
using deep::HttpResponse;

namespace {

// ------------------------------------------------------------------ veri modeli
struct Row {
    std::string hedef;   // hedef koruyucu etiketi
    std::string fn;      // owner/repo
    std::string desc;    // açıklama
    int stars = 0;
    std::string date;    // son güncelleme
    int tier = 5;        // 0..5 => S+,S,A,B,C,D
};

struct Cat {
    int idx = 0;
    std::string name;
    std::string desc;
    int expected = 0;
    std::vector<Row> rows;
    int tierCnt[6] = {0, 0, 0, 0, 0, 0};
};

struct Catalog {
    std::string scanDate;
    int total = 0;
    std::vector<Cat> cats;
    std::unordered_map<std::string, std::pair<int, size_t>> byFn;  // fn -> (catIdx, rowIdx)
} g_cat;

int tierOf(int stars) {
    if (stars >= 5000) return 0;
    if (stars >= 1000) return 1;
    if (stars >= 100) return 2;
    if (stars >= 20) return 3;
    if (stars >= 1) return 4;
    return 5;
}

// Gömülü parçaları tek string'e birleştir (parçalar kayıt sınırlarında
// bölündü ve her parça sonda \n taşıdığından düz ekleme yeterlidir).
std::string joinChunks(const char* const* chunks, size_t count) {
    std::string out;
    size_t total = 0;
    for (size_t i = 0; i < count; ++i) total += strlen(chunks[i]);
    out.reserve(total);
    for (size_t i = 0; i < count; ++i) out += chunks[i];
    return out;
}

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos <= s.size()) {
        size_t nl = s.find('\n', pos);
        if (nl == std::string::npos) {
            if (pos < s.size()) lines.push_back(s.substr(pos));
            break;
        }
        lines.push_back(s.substr(pos, nl - pos));
        pos = nl + 1;
    }
    return lines;
}

std::vector<std::string> splitTab(const std::string& s) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        size_t t = s.find('\t', pos);
        if (t == std::string::npos) { out.push_back(s.substr(pos)); break; }
        out.push_back(s.substr(pos, t - pos));
        pos = t + 1;
    }
    return out;
}

void loadCatalog() {
    std::string raw = joinChunks(deep::raw::DATA_CHUNKS_ptr(), deep::raw::DATA_CHUNKS_count());
    auto lines = splitLines(raw);
    size_t li = 0;

    // META satırı
    if (li < lines.size()) {
        auto f = splitTab(lines[li++]);
        if (f.size() >= 5) {
            g_cat.scanDate = f[2];
            // f[3] kategori sayısı, f[4] toplam
        }
    }
    while (li < lines.size()) {
        const std::string& line = lines[li++];
        if (line.empty()) continue;
        if (line.rfind("CAT\t", 0) == 0) {
            auto f = splitTab(line);
            if (f.size() < 5) continue;
            Cat c;
            c.idx = atoi(f[1].c_str());
            c.name = f[2];
            c.expected = atoi(f[3].c_str());
            c.desc = f[4];
            g_cat.cats.push_back(std::move(c));
            continue;
        }
        auto f = splitTab(line);
        if (f.size() < 5 || g_cat.cats.empty()) continue;
        Row r;
        r.hedef = f[0];
        r.fn = f[1];
        r.stars = atoi(f[2].c_str());
        r.date = f[3];
        r.desc = f[4];
        r.tier = tierOf(r.stars);
        Cat& c = g_cat.cats.back();
        c.tierCnt[r.tier]++;
        g_cat.byFn[r.fn] = {c.idx, c.rows.size()};
        c.rows.push_back(std::move(r));
    }
    g_cat.total = 0;
    for (auto& c : g_cat.cats) g_cat.total += (int)c.rows.size();

    // MD içinde yıldıza göre sıralıydı; garanti altına al.
    for (auto& c : g_cat.cats) {
        std::stable_sort(c.rows.begin(), c.rows.end(),
                         [](const Row& a, const Row& b) {
                             if (a.stars != b.stars) return a.stars > b.stars;
                             return a.fn < b.fn;
                         });
        for (size_t i = 0; i < c.rows.size(); ++i)
            g_cat.byFn[c.rows[i].fn] = {c.idx, i};
    }
}

// ------------------------------------------------------------------ JSON yardımcıları
void jsonEsc(const std::string& s, std::string& out) {
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char b[8];
                    snprintf(b, sizeof(b), "\\u%04x", c);
                    out += b;
                } else {
                    out += (char)c;  // UTF-8 olduğu gibi
                }
        }
    }
}

std::string jstr(const std::string& s) {
    std::string out = "\"";
    jsonEsc(s, out);
    out += "\"";
    return out;
}

std::string jnum(long long v) {
    char b[32];
    snprintf(b, sizeof(b), "%lld", v);
    return b;
}

bool containsCI(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    if (needle.size() > hay.size()) return false;
    for (size_t i = 0; i + needle.size() <= hay.size(); ++i) {
        size_t j = 0;
        for (; j < needle.size(); ++j) {
            char a = hay[i + j], b = needle[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            if (a != b) break;
        }
        if (j == needle.size()) return true;
    }
    return false;
}

// Basit sürüm tarayıcı: "3.10", "2.x", "1.0.0", "4.x–6.x" gibi kalıpları toplar.
void collectVersions(const std::string& text, std::vector<std::string>& out) {
    size_t i = 0;
    while (i < text.size()) {
        if (text[i] >= '0' && text[i] <= '9') {
            // sayı kalıbı dene: \d+(\.\d+|\.\d+|\.\d+)?(\.x)?
            size_t start = i, j = i;
            int dots = 0;
            while (j < text.size()) {
                char c = text[j];
                if (c >= '0' && c <= '9') { ++j; continue; }
                if (c == '.' && j + 1 < text.size() &&
                    ((text[j + 1] >= '0' && text[j + 1] <= '9') || text[j + 1] == 'x') &&
                    dots < 2) {
                    ++dots; ++j;
                    if (text[j] == 'x') { ++j; break; }
                    continue;
                }
                break;
            }
            std::string tok = text.substr(start, j - start);
            bool plausible = tok.size() >= 3 && tok != "0.0" && tok[0] != '0';
            if (plausible && tok.find('.') != std::string::npos) {
                // 1900-2100 yıl aralığını at
                int first = atoi(tok.c_str());
                if (!(first >= 1900 && first <= 2100)) {
                    if (std::find(out.begin(), out.end(), tok) == out.end())
                        out.push_back(tok);
                }
            }
            i = j > i ? j : i + 1;
        } else {
            ++i;
        }
    }
}

std::string repoUrl(const std::string& fn) { return "https://github.com/" + fn; }

// ------------------------------------------------------------------ API uçları
HttpResponse apiStats() {
    std::string o = "{";
    o += "\"date\":" + jstr(g_cat.scanDate);
    o += ",\"total\":" + jnum(g_cat.total);
    o += ",\"cats\":" + jnum((long long)g_cat.cats.size());
    o += "}";
    return HttpResponse::json(o);
}

HttpResponse apiCategories() {
    std::string o = "{\"cats\":[";
    for (size_t ci = 0; ci < g_cat.cats.size(); ++ci) {
        const Cat& c = g_cat.cats[ci];
        if (ci) o += ",";
        o += "{\"i\":" + jnum(c.idx) + ",\"name\":" + jstr(c.name);
        o += ",\"count\":" + jnum((long long)c.rows.size());
        o += ",\"desc\":" + jstr(c.desc);
        o += ",\"tiers\":[";
        for (int t = 0; t < 6; ++t) o += (t ? "," : "") + jnum(c.tierCnt[t]);
        o += "],\"top\":[";
        size_t n = c.rows.size() < 3 ? c.rows.size() : 3;
        for (size_t k = 0; k < n; ++k) {
            const Row& r = c.rows[k];
            if (k) o += ",";
            o += "{\"fn\":" + jstr(r.fn) + ",\"stars\":" + jnum(r.stars) + "}";
        }
        o += "]}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

HttpResponse apiCat(const HttpRequest& req) {
    int i = req.getInt("i", -1);
    int page = req.getInt("p", 1);
    int per = req.getInt("n", 200);
    std::string q = req.get("q");
    int tier = req.getInt("t", -1);
    if (i < 0 || i >= (int)g_cat.cats.size())
        return HttpResponse::notFound("{\"error\":\"gecersiz kategori\"}");
    if (per < 1) per = 200;
    if (per > 500) per = 500;
    if (page < 1) page = 1;

    const Cat& c = g_cat.cats[i];

    // Filtreli satır listesi (yıldız sırası korunur)
    std::vector<const Row*> sel;
    sel.reserve(c.rows.size());
    for (const Row& r : c.rows) {
        if (tier >= 0 && tier <= 5 && r.tier != tier) continue;
        if (!q.empty() && !containsCI(r.fn + " " + r.desc + " " + r.hedef, q)) continue;
        sel.push_back(&r);
    }

    size_t pages = (sel.size() + per - 1) / per;
    if (pages == 0) pages = 1;
    if ((size_t)page > pages) page = (int)pages;
    size_t from = (size_t)(page - 1) * per;
    size_t to = from + per < sel.size() ? from + per : sel.size();

    std::string o = "{\"i\":" + jnum(i) + ",\"name\":" + jstr(c.name);
    o += ",\"desc\":" + jstr(c.desc);
    o += ",\"count\":" + jnum((long long)c.rows.size());
    o += ",\"tiers\":[";
    for (int t = 0; t < 6; ++t) o += (t ? "," : "") + jnum(c.tierCnt[t]);
    o += "],\"page\":" + jnum(page) + ",\"pages\":" + jnum((long long)pages);
    o += ",\"matched\":" + jnum((long long)sel.size());
    o += ",\"kb\":{";
    {
        const deep::kb::KbEntry& kb = deep::kb::ENTRIES[i < 24 ? i : 23];
        o += "\"what\":" + jstr(kb.what) + ",\"how\":" + jstr(kb.how) + ",\"ver\":" + jstr(kb.ver);
    }
    o += "},\"rows\":[";
    for (size_t k = from; k < to; ++k) {
        const Row& r = *sel[k];
        if (k > from) o += ",";
        o += "{\"h\":" + jstr(r.hedef) + ",\"fn\":" + jstr(r.fn);
        o += ",\"s\":" + jnum(r.stars) + ",\"d\":" + jstr(r.date);
        o += ",\"t\":" + jnum(r.tier) + ",\"desc\":" + jstr(r.desc) + "}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

HttpResponse apiRepo(const HttpRequest& req) {
    std::string fn = req.get("fn");
    if (fn.empty()) return HttpResponse::notFound("{\"error\":\"fn gerekli\"}");
    auto it = g_cat.byFn.find(fn);
    if (it == g_cat.byFn.end())
        return HttpResponse::notFound("{\"error\":\"depo bulunamadi\"}");
    int ci = it->second.first;
    size_t ri = it->second.second;
    const Cat& c = g_cat.cats[ci];
    const Row& r = c.rows[ri];

    // Sürüm kalıpları
    std::vector<std::string> versions;
    collectVersions(r.hedef, versions);
    collectVersions(r.fn, versions);
    collectVersions(r.desc, versions);
    if (versions.size() > 8) versions.resize(8);

    // Bakım durumu: veri kesimi 2026-12; 2 yıl içinde güncellenmişse aktif
    bool maintained = r.date >= "2024-12-01";

    std::string o = "{\"fn\":" + jstr(r.fn) + ",\"url\":" + jstr(repoUrl(r.fn));
    o += ",\"h\":" + jstr(r.hedef) + ",\"s\":" + jnum(r.stars);
    o += ",\"d\":" + jstr(r.date) + ",\"t\":" + jnum(r.tier);
    o += ",\"desc\":" + jstr(r.desc);
    o += ",\"cat\":" + jnum(ci) + ",\"catName\":" + jstr(c.name);
    o += ",\"catDesc\":" + jstr(c.desc);
    o += ",\"maintained\":" + std::string(maintained ? "true" : "false");
    o += ",\"versions\":[";
    for (size_t k = 0; k < versions.size(); ++k)
        o += (k ? "," : "") + jstr(versions[k]);
    o += "]";
    {
        const deep::kb::KbEntry& kb = deep::kb::ENTRIES[ci < 24 ? ci : 23];
        o += ",\"kb\":{\"what\":" + jstr(kb.what) + ",\"how\":" + jstr(kb.how) + ",\"ver\":" + jstr(kb.ver) + "}";
    }
    // Aynı kategoriden öne çıkanlar
    o += ",\"related\":[";
    size_t n = 0;
    for (const Row& x : c.rows) {
        if (x.fn == r.fn) continue;
        if (n >= 5) break;
        if (++n > 1) o += ",";
        o += "{\"fn\":" + jstr(x.fn) + ",\"s\":" + jnum(x.stars) + ",\"t\":" + jnum(x.tier) + "}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

HttpResponse apiSearch(const HttpRequest& req) {
    std::string q = req.get("q");
    if (q.empty()) return HttpResponse::json("{\"rows\":[],\"total\":0}");
    struct Hit { const Cat* c; const Row* r; };
    std::vector<Hit> hits;
    for (const Cat& c : g_cat.cats) {
        for (const Row& r : c.rows) {
            if (containsCI(r.fn + " " + r.desc + " " + r.hedef, q)) {
                hits.push_back({&c, &r});
                if (hits.size() >= 300) goto done;
            }
        }
    }
done:
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {
        return a.r->stars > b.r->stars;
    });
    std::string o = "{\"total\":" + jnum((long long)hits.size()) + ",\"rows\":[";
    for (size_t k = 0; k < hits.size(); ++k) {
        const Hit& h = hits[k];
        if (k) o += ",";
        o += "{\"fn\":" + jstr(h.r->fn) + ",\"s\":" + jnum(h.r->stars);
        o += ",\"d\":" + jstr(h.r->date) + ",\"t\":" + jnum(h.r->tier);
        o += ",\"h\":" + jstr(h.r->hedef) + ",\"desc\":" + jstr(h.r->desc);
        o += ",\"cat\":" + jnum(h.c->idx) + ",\"catName\":" + jstr(h.c->name) + "}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

std::string g_htmlCache;

HttpResponse route(const HttpRequest& req) {
    const std::string& p = req.path;
    if (p == "/" || p == "/index.html" || p == "/Controller.html")
        return HttpResponse::html(g_htmlCache);
    if (p == "/api/stats") return apiStats();
    if (p == "/api/categories") return apiCategories();
    if (p == "/api/cat") return apiCat(req);
    if (p == "/api/repo") return apiRepo(req);
    if (p == "/api/search") return apiSearch(req);
    if (p == "/favicon.ico") {
        HttpResponse r;
        r.status = 204;
        r.body = "";
        return r;
    }
    return HttpResponse::notFound();
}

// ------------------------------------------------------------------ yardımcılar
std::string nowStamp() {
    time_t t = time(nullptr);
    struct tm lt;
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    char b[32];
    strftime(b, sizeof(b), "%H:%M:%S", &lt);
    return b;
}

void logLine(const std::string& msg) {
    printf("[%s] %s\n", nowStamp().c_str(), msg.c_str());
    fflush(stdout);
}

void openBrowser(const std::string& url) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    std::string cmd = "xdg-open '" + url + "' >/dev/null 2>&1 &";
    int rc = system(cmd.c_str());
    (void)rc;
#endif
}

}  // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);  // UTF-8 konsol
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        logLine("FATAL: WinSock baslatilamadi");
        return 1;
    }
#endif

    // Veriyi yükle
    loadCatalog();
    if (g_cat.cats.empty()) {
        logLine("FATAL: gomulu katalog verisi bos (data.hpp yeniden uretin)");
        return 1;
    }

    // Gömülü HTML
    g_htmlCache = joinChunks(deep::raw::HTML_CHUNKS_ptr(), deep::raw::HTML_CHUNKS_count());

    // Port: 8775'ten başla, doluysa sonraki boş porta geç
    const int kPreferredPort = 8775;
    deep::HttpServer server;
    int port = server.bindFirstFree(kPreferredPort, 100);
    if (port < 0) {
        logLine("FATAL: 8775-8874 araliginda baglanilabilir port yok");
        return 1;
    }

    std::string url = "http://127.0.0.1:" + std::to_string(port) + "/";
    logLine("DEEP v1.0 — ReverseAll Unpacker Katalogu");
    logLine("Veri: " + std::to_string(g_cat.total) + " depo / " +
            std::to_string(g_cat.cats.size()) + " kategori (tarama: " +
            g_cat.scanDate + ")");
    if (port != kPreferredPort)
        logLine("Port " + std::to_string(kPreferredPort) + " dolu, otomatik secildi: " +
                std::to_string(port));
    logLine("WebGUI : " + url);
    logLine("Cikmak icin Ctrl+C");
    openBrowser(url);

    server.serve(route);

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
