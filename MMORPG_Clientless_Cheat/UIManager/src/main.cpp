// UIManager — MMORPG Oyun Katalogu WebGUI sunucusu.
//
// C++ -> HTML -> C++ dongusu:
//   1) C++ katmani: oyun katalogu (data.hpp, gomulu) + oyun detaylari (detail/uim_detail.json)
//      + oyun logolari (web/logos/*.png) HTTP sunar.
//   2) HTML katmani: Controller.html (controller_html.hpp icine gomulu) tarayicida calisir.
//   3) HTML, veriyi C++'a geri sorar (/api/* uc noktalari) — dongu tamamlanir.
//
// Derleme:
//   Linux : g++ -std=c++17 -O2 src/main.cpp -o bin/UIManager
//   MinGW : x86_64-w64-mingw32-g++ -std=c++17 -O2 -static src/main.cpp -o bin/UIManager.exe -lws2_32 -lshell32
//   MSVC  : cl /utf-8 /std:c++17 /EHsc /O2 src\main.cpp /Fe:bin\UIManager.exe ws2_32.lib shell32.lib
//
// Veri dosyalari (binary yaninda aranir):
//   detail/uim_detail.json  — oyun adi → repo listesi (21 MB, gomulmez)
//   web/logos/*.png         — oyun logolari (96x96)

#include "http_server.hpp"
#include "data.hpp"
#include "controller_html.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
  #include <windows.h>
  #include <shellapi.h>
#else
  #include <dirent.h>
  #include <sys/stat.h>
  #include <sys/types.h>
  #include <unistd.h>
#endif

using uim::HttpRequest;
using uim::HttpResponse;

namespace {

// ------------------------------------------------------------------ crash kaydi
// Windows'ta exe cokerse konsol aninda kapanir; kullanici sadece "actim, calismadi"
// gorur. Iz birakmak icin: (a) uim_last_run.log dosyasina asama asama yaz,
// (b) SetUnhandledExceptionFilter ile erisim ihlali gibi hatalari yakala, kaydet ve bekle.
std::string g_runLogPath;
std::string nowStamp();  // ileri tanim (asagida tanimli)

void runLog(const char* step);
void logLine(const std::string& msg);  // ileri tanim (asagida tanimli)

void runLog(const char* step) {
    if (g_runLogPath.empty()) return;
    std::ofstream f(g_runLogPath, std::ios::app);
    if (!f) return;
    f << nowStamp() << "  " << step << "\n";
}

#ifdef _WIN32
LONG crashFilter(EXCEPTION_POINTERS* ep) {
    char b[160];
    snprintf(b, sizeof(b), "CRASH  kod=0x%08X  adres=0x%08llX",
             ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0,
             (unsigned long long)(ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionAddress : nullptr));
    logLine(std::string(b) + "  — detay: uim_last_run.log");
    if (!g_runLogPath.empty()) {
        std::ofstream f(g_runLogPath, std::ios::app);
        if (f) f << b << "\n";
    }
    // mesaji gorebilsin diye 8 sn bekle, sonra kapan
    Sleep(8000);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

// ------------------------------------------------------------------ yardimcilar
std::string toLower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
    return s;
}

// Turkce/Ozel karakterler icin ASCII benzeri normalizasyon (arama icin)
// c->c, o->o, u->u, i/I->i, g->g, s->s vb.
std::string foldAscii(const std::string& s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (unsigned char c : s) {
        switch (c) {
            case 0xC3: break;  // UTF-8 on eki — sonraki bayt asil karakter (asagida ele alinir)
            default: out += (char)c;
        }
    }
    // yaygin UTF-2-bayt dizileri: ğ ç ş ı ö ü Ğ Ç Ş İ Ö Ü
    std::string t = out;
    auto rep = [&](const char* from, const char* to) {
        size_t pos;
        while ((pos = t.find(from)) != std::string::npos) t.replace(pos, strlen(from), to);
    };
    rep("\xC4\x9F", "g"); rep("\xC4\x9E", "g");   // ğ Ğ
    rep("\xC3\xA7", "c"); rep("\xC3\x87", "c");   // ç Ç
    rep("\xC5\x9F", "s"); rep("\xC5\x9E", "s");   // ş Ş
    rep("\xC4\xB1", "i"); rep("\xC4\xB0", "i");   // ı İ
    rep("\xC3\xB6", "o"); rep("\xC3\x96", "o");   // ö Ö
    rep("\xC3\xBC", "u"); rep("\xC3\x9C", "u");   // ü Ü
    rep("\xC3\xA9", "e"); rep("\xC3\xA1", "a"); rep("\xC3\xB1", "n");
    std::string res;
    for (unsigned char c : t) {
        if (c < 0x80) res += (char)c;
    }
    return res;
}

bool containsFold(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    return foldAscii(toLower(hay)).find(foldAscii(toLower(needle))) != std::string::npos;
}

// basit turkce-benzeri baslangic: "met" → "metin2" baslangic olarak say (prefix match)
bool startsWithFold(const std::string& hay, const std::string& prefix) {
    if (prefix.empty()) return true;
    std::string h = foldAscii(toLower(hay));
    std::string p = foldAscii(toLower(prefix));
    return h.compare(0, p.size(), p) == 0;
}

std::string jstr(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
                else o += (char)c;
        }
    }
    return o + "\"";
}

template <typename T>
std::string jnum(T v) { return std::to_string(v); }

// ------------------------------------------------------------------ veri modeli
struct GameCat { std::string name; int count = 0; };

struct Game {
    std::string name;       // oyun adi (gosterim)
    std::string slug;       // logo dosya anahtari (ascii-kucuk)
    int repos = 0;
    long long stars = 0;
    std::vector<GameCat> cats;   // azalan sayi sirali
    std::string nameFold;        // arama icin onceden katlanmis
};

struct Catalog {
    int totalGames = 0, totalRepos = 0;
    std::vector<Game> games;
} g_cat;

// oyun adi → slug (logo anahtari)
std::string makeSlug(const std::string& name) {
    std::string s = toLower(name);
    std::string out;
    static const std::string ok = "abcdefghijklmnopqrstuvwxyz01234567890-";
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = s[i];
        if (c < 0x80 && ok.find((char)c) != std::string::npos) out += (char)c;
        else if (c < 0x80 && out.size() && out.back() != '-') out += '-';
    }
    while (out.size() && out.back() == '-') out.pop_back();
    while (out.size() && out.front() == '-') out.erase(out.begin());
    return out;
}

// GAME<TAB>isim<TAB>repo<TAB>yildiz<TAB>cat:val,cat:val
bool parseGameLine(const std::string& line, Game& g) {
    std::vector<std::string> f;
    size_t pos = 0;
    while (pos <= line.size()) {
        size_t tab = line.find('\t', pos);
        if (tab == std::string::npos) { f.push_back(line.substr(pos)); break; }
        f.push_back(line.substr(pos, tab - pos));
        pos = tab + 1;
    }
    if (f.size() < 5 || f[0] != "GAME") return false;
    g.name = f[1];
    g.repos = atoi(f[2].c_str());
    g.stars = strtoll(f[3].c_str(), nullptr, 10);
    // kategoriler
    std::string cats = f[4];
    size_t cpos = 0;
    while (cpos < cats.size()) {
        size_t comma = cats.find(',', cpos);
        if (comma == std::string::npos) comma = cats.size();
        std::string pair = cats.substr(cpos, comma - cpos);
        cpos = comma + 1;
        size_t colon = pair.find(':');
        if (colon == std::string::npos) continue;
        GameCat gc;
        gc.name = pair.substr(0, colon);
        gc.count = atoi(pair.substr(colon + 1).c_str());
        if (gc.count > 0) g.cats.push_back(gc);
    }
    std::sort(g.cats.begin(), g.cats.end(),
              [](const GameCat& a, const GameCat& b) { return a.count > b.count; });
    g.slug = makeSlug(g.name);
    g.nameFold = foldAscii(toLower(g.name));
    return true;
}

void loadCatalog() {
    size_t n = uim::raw::CATALOG_COUNT;
    for (size_t i = 0; i < n; ++i) {
        std::string line = uim::raw::CATALOG[i];
        if (!line.empty() && line.back() == '\n') line.pop_back();
        if (line.rfind("UIM1\t", 0) == 0) {
            // UIM1\t<oyun>\t<repo>
            size_t t1 = line.find('\t');
            size_t t2 = line.find('\t', t1 + 1);
            if (t2 != std::string::npos)
                g_cat.totalGames = atoi(line.substr(t1 + 1, t2 - t1 - 1).c_str());
            g_cat.totalRepos = atoi(line.substr(t2 + 1).c_str());
            continue;
        }
        Game g;
        if (parseGameLine(line, g)) g_cat.games.push_back(g);
    }
    // en cok repo'ya gore sirali zaten; emin olalim
    std::sort(g_cat.games.begin(), g_cat.games.end(),
              [](const Game& a, const Game& b) { return a.repos > b.repos; });
}

// ------------------------------------------------------------------ detay (JSON dosya servis)
std::string g_detailText;   // ham dosya (21 MB) — parca parca arama yapmak yerine
                            // basit bir oyun-basligi index'i turetip oradan kesit veriyoruz
struct DetailEntry { size_t offset; size_t length; std::string key; };
std::unordered_map<std::string, size_t> g_detailByName;  // fold(name) → index
std::vector<DetailEntry> g_details;

void loadDetails(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return;
    // dosya yapisi: {"Oyun Adi": [ {...}, ... ], "Oyun2": [...] }
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    g_detailText = text;
    // basliklari bul: seviye-1 anahtarlar "..." : [
    size_t pos = 0;
    // dosya {" ile baslar; ilk { atla
    while (pos < text.size()) {
        size_t q1 = text.find('"', pos);
        if (q1 == std::string::npos) break;
        // anahtar: q1..kapanis tirnagi
        size_t q2 = q1 + 1;
        while (q2 < text.size()) {
            if (text[q2] == '\\') { q2 += 2; continue; }
            if (text[q2] == '"') break;
            ++q2;
        }
        std::string key = text.substr(q1 + 1, q2 - q1 - 1);
        // kapanistan sonra : [ mi?
        size_t p = q2 + 1;
        while (p < text.size() && (text[p] == ' ' || text[p] == '\n' || text[p] == '\r' || text[p] == '\t')) ++p;
        // ':' sonrasi beyaz bosluklari atla, sonra deger baslamali ([ veya {)
        size_t vp = p + 1;
        while (vp < text.size() && (text[vp] == ' ' || text[vp] == '\n' || text[vp] == '\r' || text[vp] == '\t')) ++vp;
        if (p < text.size() && text[p] == ':' && vp < text.size() && (text[vp] == '[' || text[vp] == '{')) {
            // deger baslangici vp; kapanisini bul (parantez dengesi, string farkinda)
            size_t vpos = vp;
            int depth = 0; bool inStr = false;
            size_t vstart = vpos;
            while (vpos < text.size()) {
                char c = text[vpos];
                if (inStr) {
                    if (c == '\\') { vpos += 2; continue; }
                    if (c == '"') inStr = false;
                    ++vpos; continue;
                }
                if (c == '"') { inStr = true; ++vpos; continue; }
                if (c == '[' || c == '{') { ++depth; ++vpos; continue; }
                if (c == ']' || c == '}') {
                    --depth;
                    if (depth == 0) { ++vpos; break; }
                    ++vpos; continue;
                }
                ++vpos;
            }
            DetailEntry e;
            e.key = key;
            e.offset = vstart;
            e.length = vpos - vstart;
            g_detailByName[foldAscii(toLower(key))] = g_details.size();
            g_details.push_back(e);
            pos = vpos;
            // siradaki , veya } atla
            while (pos < text.size() && (text[pos] == ',' || text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\r')) ++pos;
            continue;
        }
        pos = q2 + 1;
    }
}

std::string exeDir() {
    char buf[1024];
#ifdef _WIN32
    GetModuleFileNameA(nullptr, buf, sizeof(buf));
    std::string p = buf;
    size_t slash = p.find_last_of("\\/");
    return p.substr(0, slash);
#else
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return ".";
    buf[n] = 0;
    std::string p = buf;
    size_t slash = p.find_last_of('/');
    return p.substr(0, slash);
#endif
}

// ------------------------------------------------------------------ logo kurulumu
// Istek: exe'nin yaninda logos/ yoksa GitHub'dan BIR KEZ indirilsin; sonraki
// acilislarda hicbir sey indirilmesin. Indirilen logos.zip (STORED, sikistir-
// masiz) exe'nin yanina acilir → bin/logos/<slug>.png. GitHub'dan logo URL:
// raw.githubusercontent.com/.../main/MMORPG_Clientless_Cheat/UIManager/web/logos.zip
const char* kLogoZipUrl =
    "https://raw.githubusercontent.com/0xByteDeveloper/REPO_COLLECTION_AI/main/"
    "MMORPG_Clientless_Cheat/UIManager/web/logos.zip";

bool dirExists(const std::string& p) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

bool makeDirOne(const std::string& p) {
#ifdef _WIN32
    return CreateDirectoryA(p.c_str(), nullptr) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
#else
    return mkdir(p.c_str(), 0755) == 0 || errno == EEXIST;
#endif
}

// STORED zip cikarici: zlib yok. PK\x03\x04 lokal kayitlari sirayla tara;
// method==0 (STORED) ise ham blok kopyala. (logos.zip STORED uretilir —
// scripts/make_logos_zip.py)
bool extractStoredZip(const std::string& zipPath, const std::string& destDir) {
    std::ifstream z(zipPath, std::ios::binary);
    if (!z) return false;
    char h[30];
    int extracted = 0;
    while (z.read(h, 30) && z.gcount() == 30) {
        if (memcmp(h, "PK\x03\x04", 4) != 0) break;
        unsigned method = (unsigned char)h[8] | ((unsigned char)h[9] << 8);
        unsigned csize = (unsigned char)h[18] | ((unsigned char)h[19] << 8)
                        | ((unsigned char)h[20] << 16) | ((unsigned char)h[21] << 24);
        unsigned nameLen = (unsigned char)h[26] | ((unsigned char)h[27] << 8);
        unsigned extraLen = (unsigned char)h[28] | ((unsigned char)h[29] << 8);
        if (nameLen == 0 || nameLen > 260) break;
        char name[262];
        z.read(name, nameLen);
        name[nameLen] = 0;
        if (extraLen) z.seekg(extraLen, std::ios::cur);
        if (method != 0 || csize > 3 * 1024 * 1024) {  // bilinmeyen yöntem/dev boyut: atla
            z.seekg((std::streamoff)csize, std::ios::cur);
            continue;
        }
        std::string fn(name);
        if (fn.find("..") != std::string::npos || fn.find('/') != std::string::npos
            || fn.find('\\') != std::string::npos)
            continue;  // sadece duz dosya adlari
        std::ofstream out(destDir + "/" + fn, std::ios::binary);
        if (!out) break;
        unsigned left = csize;
        char b[65536];
        while (left) {
            unsigned chunk = left > sizeof(b) ? sizeof(b) : left;
            z.read(b, chunk);
            if (z.gcount() != (std::streamsize)chunk) { out.close(); return false; }
            out.write(b, chunk);
            left -= chunk;
        }
        out.close();
        ++extracted;
        // veri sonrasi olasi data descriptor (PK\x07\x08, sinyal biti h[3] üst bit) atla:
        // STORED'da csize dogrudur; genel imza taramasiyla ilerle
        std::streampos cur = z.tellg();
        z.seekg(0, std::ios::end);
        std::streamoff total = z.tellg();
        z.clear();
        z.seekg(cur);
        (void)total;
        // sonraki PK\x03\x04'u bul (arada descriptor olabilir): 64KB pencereyle tara
        char w[65536];
        std::streampos start = cur;
        bool found = false;
        for (int round = 0; round < 8 && !found; ++round) {
            z.read(w, sizeof(w));
            std::streamsize got = z.gcount();
            if (got <= 4) break;
            for (std::streamsize i = 0; i + 4 <= got; ++i) {
                if (memcmp(w + i, "PK\x03\x04", 4) == 0) {
                    z.seekg(start + i);
                    found = true;
                    break;
                }
            }
            if (!found) {
                // overlap icin 3 bayt geri sar (imza sinirda bolunebilir)
                start = z.tellg();
                z.seekg(start - std::streamoff(3));
                start = z.tellg();
            }
        }
        if (!found) break;
    }
    return extracted > 0;
}

// logos.zip indirici — platform bagimsiz, harici curl cagrisi.
// Windows 10 1803+ uzerinde curl.exe YERLESIK olarak gelir (C:\Windows\System32);
// yoksa (Win7/8) PowerShell Invoke-WebRequest fallback devreye girer.
// Ekstra DLL bagimliligi uretmez: exe ws2_32/kernel32 disina genislemez.
bool downloadZip(const std::string& url, const std::string& destPath) {
#ifdef _WIN32
    // 1) yerlesik curl
    std::string cmd = "curl -fsSL --max-time 120 -o \"" + destPath + "\" \"" + url + "\"";
    if (system(cmd.c_str()) == 0) {
        std::ifstream t(destPath, std::ios::binary | std::ios::ate);
        if (t && t.tellg() > 100000) return true;
    }
    // 2) PowerShell fallback (Win7/8): TLS 1.2 zorunlu
    std::string ps = "powershell -NoProfile -ExecutionPolicy Bypass -Command "
                     "\"[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; "
                     "Invoke-WebRequest -UseBasicParsing -Uri '" + url + "' -OutFile '" + destPath + "'\"";
    if (system(ps.c_str()) != 0) return false;
    std::ifstream t2(destPath, std::ios::binary | std::ios::ate);
    return t2 && t2.tellg() > 100000;
#else
    std::string cmd = "curl -fsSL --max-time 120 -o '" + destPath + "' '" + url + "'";
    return system(cmd.c_str()) == 0;
#endif
}

std::string mimeType(const std::string& path) {
    if (path.size() >= 4 && path.compare(path.size()-4, 4, ".png") == 0) return "image/png";
    if (path.size() >= 4 && path.compare(path.size()-4, 4, ".jpg") == 0) return "image/jpeg";
    if (path.size() >= 5 && path.compare(path.size()-5, 5, ".json") == 0) return "application/json; charset=utf-8";
    if (path.size() >= 4 && path.compare(path.size()-4, 4, ".svg") == 0) return "image/svg+xml";
    if (path.size() >= 4 && path.compare(path.size()-4, 4, ".txt") == 0) return "text/plain; charset=utf-8";
    return "application/octet-stream";
}

HttpResponse serveFile(const std::string& base, const std::string& rel) {
    // yol gecisi engelle (..)
    if (rel.find("..") != std::string::npos) return HttpResponse::notFound();
    std::string full = base + "/" + rel;
    std::ifstream f(full, std::ios::binary);
    if (!f) {
        HttpResponse r;
        r.status = 404;
        r.contentType = "text/plain";
        r.body = "not found";
        return r;
    }
    std::string body((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    HttpResponse r;
    r.status = 200;
    r.contentType = mimeType(rel);
    r.body = std::move(body);
    return r;
}

// ------------------------------------------------------------------ API
HttpResponse apiStats() {
    std::string o = "{\"games\":" + jnum(g_cat.games.size());
    o += ",\"totalGames\":" + jnum(g_cat.totalGames);
    o += ",\"totalRepos\":" + jnum(g_cat.totalRepos);
    o += ",\"detailEntries\":" + jnum((long long)g_details.size());
    o += "}";
    return HttpResponse::json(o);
}

// /api/games?q=met&p=1&n=50&cat=clientless → arama + sayfalama + kategori filtresi (v1.8)
HttpResponse apiGames(const HttpRequest& req) {
    std::string q = req.get("q");
    std::string cat = req.get("cat");   // bos = tumu
    int page = req.getInt("p", 1);
    int per = req.getInt("n", 50);
    if (per < 1) per = 50;
    if (per > 200) per = 200;
    if (page < 1) page = 1;

    // secim: once prefix-match (M → Metin2 gibi), sonra contains
    std::vector<const Game*> prefix, contains;
    for (const Game& g : g_cat.games) {
        // kategori filtresi: oyunun cats listesinde bu kategori olmali
        if (!cat.empty()) {
            bool has = false;
            for (const GameCat& c : g.cats) if (c.name == cat) { has = true; break; }
            if (!has) continue;
        }
        if (!q.empty()) {
            if (startsWithFold(g.name, q)) prefix.push_back(&g);
            else if (containsFold(g.name, q)) contains.push_back(&g);
            else continue;
        } else {
            prefix.push_back(&g);
        }
    }
    std::vector<const Game*> sel;
    sel.reserve(prefix.size() + contains.size());
    sel.insert(sel.end(), prefix.begin(), prefix.end());
    sel.insert(sel.end(), contains.begin(), contains.end());

    size_t pages = (sel.size() + per - 1) / per;
    if (pages == 0) pages = 1;
    if ((size_t)page > pages) page = (int)pages;
    size_t from = (size_t)(page - 1) * per;
    size_t to = from + per < sel.size() ? from + per : sel.size();

    std::string o = "{\"q\":" + jstr(q) + ",\"cat\":" + jstr(cat);
    o += ",\"page\":" + jnum(page) + ",\"pages\":" + jnum((long long)pages);
    o += ",\"matched\":" + jnum((long long)sel.size()) + ",\"games\":[";
    for (size_t k = from; k < to; ++k) {
        const Game& g = *sel[k];
        if (k > from) o += ",";
        o += "{\"name\":" + jstr(g.name) + ",\"slug\":" + jstr(g.slug);
        o += ",\"repos\":" + jnum(g.repos) + ",\"stars\":" + jnum(g.stars);
        o += ",\"cats\":[";
        for (size_t c = 0; c < g.cats.size() && c < 16; ++c) {
            if (c) o += ",";
            o += "{\"n\":" + jstr(g.cats[c].name) + ",\"c\":" + jnum(g.cats[c].count) + "}";
        }
        o += "]}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

// /api/catcount → kategori listesi + kac oyunda o kategoriden depo var (v1.8)
HttpResponse apiCatCount() {
    // oyun sayisina gore azalan; her kategorinin oyun ve depo toplami
    std::map<std::string, std::pair<int,int>> agg;  // cat → (oyun sayisi, depo toplami)
    for (const Game& g : g_cat.games)
        for (const GameCat& c : g.cats) {
            auto& a = agg[c.name];
            a.first += 1;
            a.second += c.count;
        }
    std::vector<std::pair<std::string, std::pair<int,int>>> v(agg.begin(), agg.end());
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b){
        return a.second.first != b.second.first ? a.second.first > b.second.first : a.second.second > b.second.second;
    });
    std::string o = "{\"cats\":[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) o += ",";
        o += "{\"n\":" + jstr(v[i].first) + ",\"games\":" + jnum(v[i].second.first) + ",\"repos\":" + jnum(v[i].second.second) + "}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

// /api/game?name=Metin2 → detay: kategori sayilari + repo listesi (ilk 300)
HttpResponse apiGame(const HttpRequest& req) {
    std::string name = req.get("name");
    if (name.empty()) return HttpResponse::notFound("{\"error\":\"name gerekli\"}");
    std::string key = foldAscii(toLower(name));
    const Game* found = nullptr;
    for (const Game& g : g_cat.games)
        if (foldAscii(toLower(g.name)) == key) { found = &g; break; }
    if (!found) return HttpResponse::notFound("{\"error\":\"oyun bulunamadi\"}");
    const Game& g = *found;

    // detay JSON kesiti
    std::string detailJson = "[]";
    auto it = g_detailByName.find(key);
    if (it != g_detailByName.end()) {
        const DetailEntry& e = g_details[it->second];
        detailJson = g_detailText.substr(e.offset, e.length);
        // 2MB siniri: diziyi ORTASINDAN kirpmak gecersiz JSON uretir.
        // String-farkinda tarayici: son tamamlanmis ust-duzey } objesinin SONUNDA kes,
        // ']' ile kapat. ('}' string icinde olabilir — bu yuzden inString takibi sart)
        const size_t CAP = 2 * 1024 * 1024;
        if (detailJson.size() > CAP) {
            std::string capped = detailJson.substr(0, CAP);
            size_t cut = std::string::npos;   // son gecerli } sonrasi pozisyonu
            bool inStr = false;
            int depth = 0;
            for (size_t i = 0; i < capped.size(); ++i) {
                char ch = capped[i];
                if (inStr) {
                    if (ch == '\\') { ++i; continue; }   // kacis: sonraki karakteri atla
                    if (ch == '"') inStr = false;
                    continue;
                }
                if (ch == '"') { inStr = true; continue; }
                if (ch == '{') ++depth;
                else if (ch == '}') {
                    --depth;
                    if (depth == 0) cut = i + 1;         // ust-duzey obje tamamlandi
                }
            }
            if (cut != std::string::npos && cut > 1)
                detailJson = capped.substr(0, cut) + "]";
            else
                detailJson = "[]";
        }
    }

    std::string o = "{\"name\":" + jstr(g.name) + ",\"slug\":" + jstr(g.slug);
    o += ",\"repos\":" + jnum(g.repos) + ",\"stars\":" + jnum(g.stars);
    o += ",\"cats\":[";
    for (size_t c = 0; c < g.cats.size(); ++c) {
        if (c) o += ",";
        o += "{\"n\":" + jstr(g.cats[c].name) + ",\"c\":" + jnum(g.cats[c].count) + "}";
    }
    o += "],\"repos_list\":" + detailJson + "}";
    return HttpResponse::json(o);
}

// /api/search?q=... → sadece oyun adi (one-cikarilan 10) — arama kutusu dropdown'u
HttpResponse apiSearch(const HttpRequest& req) {
    std::string q = req.get("q");
    if (q.empty()) return HttpResponse::json("{\"games\":[]}");
    std::vector<const Game*> hits;
    for (const Game& g : g_cat.games) {
        if (startsWithFold(g.name, q) || containsFold(g.name, q)) {
            hits.push_back(&g);
            if (hits.size() >= 10) break;
        }
    }
    std::string o = "{\"games\":[";
    for (size_t k = 0; k < hits.size(); ++k) {
        if (k) o += ",";
        o += "{\"name\":" + jstr(hits[k]->name) + ",\"repos\":" + jnum(hits[k]->repos) + "}";
    }
    o += "]}";
    return HttpResponse::json(o);
}

std::string g_htmlCache;

// logos/ klasoru eksikse (ve yaninda web/logos da yoksa): GitHub'dan tek seferlik
// kurulum. Sonraki acilislarda hicbir istek yapilmaz — klasor var, atlanir.
// Basari: logos/ altinda >=100 png var. Kismi/bozuk indirme: sil ve sonraki
// acilista tekrar dene.
bool ensureLogos(const std::string& binDir) {
    std::string logosDir = binDir + "/logos";
    // 1) kaynak agacinda web/logos var mi? (gelistirici kurulumu — indirmeye gerek yok)
    if (dirExists(binDir + "/../web/logos")) {
        runLog("logos: kaynak agacinda web/logos bulundu — kurulum gerekmiyor");
        return true;
    }
    // 2) kurulu logos/ yeterli mi?
    int have = 0;
    if (dirExists(logosDir)) {
#ifdef _WIN32
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((logosDir + "\\*.png").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do { ++have; } while (FindNextFileA(h, &fd));
            FindClose(h);
        }
#else
        DIR* d = opendir(logosDir.c_str());
        if (d) {
            while (struct dirent* e = readdir(d))
                if (strstr(e->d_name, ".png")) ++have;
            closedir(d);
        }
#endif
    }
    if (have >= 100) {
        runLog("logos: kurulu — indirme atlandi");
        return true;  // kurulum tamam — GitHub'a dokunma
    }
    runLog("logos: kurulum basliyor (GitHub'dan tek seferlik)");
    logLine("Logo paketi bulunamadi — GitHub'dan indiriliyor (tek seferlik)...");
    std::string zipPath = binDir + "/logos.zip";
    if (!downloadZip(kLogoZipUrl, zipPath)) {
        runLog("logos: INDIRME BASARISIZ");
        logLine("UYARI: logo paketi indirilemedi (internet?). UI logolar olmadan acilacak.");
        return false;
    }
    if (!makeDirOne(logosDir)) { runLog("logos: mkdir hatasi"); return false; }
    if (!extractStoredZip(zipPath, logosDir)) {
        runLog("logos: zip acilamadi — klasor silinip sonraki acilista tekrar denenecek");
        std::remove((logosDir + "/../logos.zip").c_str());
        return false;
    }
    std::remove(zipPath.c_str());  // zip'i birakma; disk yerinde kalmasin
    // kurulumu say — dogrulama
    int n = 0;
#ifdef _WIN32
    {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((logosDir + "\\*.png").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do { ++n; } while (FindNextFileA(h, &fd));
            FindClose(h);
        }
    }
#else
    {
        DIR* d = opendir(logosDir.c_str());
        if (d) {
            while (struct dirent* e = readdir(d)) if (strstr(e->d_name, ".png")) ++n;
            closedir(d);
        }
    }
#endif
    char b[96];
    snprintf(b, sizeof(b), "logos: kuruldu — %d png", n);
    runLog(b);
    logLine(std::string("Logo paketi kuruldu: ") + std::to_string(n) + " logo → " + logosDir);
    return n >= 100;
}

HttpResponse route(const HttpRequest& req) {
    const std::string& p = req.path;
    if (p == "/" || p == "/index.html" || p == "/Controller.html")
        return HttpResponse::html(g_htmlCache);
    if (p == "/api/stats") return apiStats();
    if (p == "/api/games") return apiGames(req);
    if (p == "/api/game") return apiGame(req);
    if (p == "/api/search") return apiSearch(req);
    if (p == "/api/catcount") return apiCatCount();
    if (p.rfind("/logo/", 0) == 0) {
        // oncelik: (1) exe yanindaki logos/ (GitHub'dan kurulan paket),
        // (2) bir ust dizindeki web/logos (kaynak/paket agaci), (3) exe yanindaki web/logos
        std::string fn = p.substr(6);
        HttpResponse r = serveFile(exeDir(), "logos/" + fn);
        if (r.status == 200) return r;
        r = serveFile(exeDir() + "/..", "web/logos/" + fn);
        if (r.status == 200) return r;
        return serveFile(exeDir(), "web/logos/" + fn);
    }
    if (p.rfind("/detail.json", 0) == 0) {
        HttpResponse r = serveFile(exeDir() + "/..", "detail/uim_detail.json");
        if (r.status == 200) return r;
        return serveFile(exeDir(), "detail/uim_detail.json");
    }
    if (p == "/favicon.ico") {
        HttpResponse r;
        r.status = 204;
        r.body = "";
        return r;
    }
    return HttpResponse::notFound();
}

// ------------------------------------------------------------------ log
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
    // crash izi: exe'nin yanina uim_last_run.log — "actim, calismadi" derdine ilac
    g_runLogPath = exeDir() + "/uim_last_run.log";
    {
        std::ofstream f(g_runLogPath, std::ios::trunc);
        if (f) f << "UIManager baslatiliyor " __DATE__ " " __TIME__ "\n";
    }
    SetUnhandledExceptionFilter(crashFilter);
    runLog("konsol+log hazir");
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        logLine("FATAL: WinSock baslatilamadi");
        runLog("FATAL: WinSock baslatilamadi");
        return 1;
    }
    runLog("winsock ok");
#endif
    runLog("kod akisi: main");

    // logo kurulumu: exe yaninda logos/ yoksa GitHub'dan TEK SEFERLIK indir;
    // kuruluysa hicbir istek yapilmaz (her acilista indirmez)
    ensureLogos(exeDir());
    runLog("logos asamasi gecti");

    // Veriyi yukle
    loadCatalog();
    if (g_cat.games.empty()) {
        logLine("FATAL: gomulu oyun katalogu bos (tools/embed.py yeniden calistirin)");
        runLog("FATAL: katalog bos");
        return 1;
    }
    runLog("katalog yuklendi");
    // detay dosyasi: UIManager kokundeki detail/uim_detail.json (bin/ icinden ../ ile)
    loadDetails(exeDir() + "/../detail/uim_detail.json");
    if (g_details.empty())
        loadDetails(exeDir() + "/detail/uim_detail.json");
    runLog("detay yuklendi");

    // Gomulu HTML
    {
        std::string html;
        size_t total = 0;
        for (size_t i = 0; i < uim::raw::HTML_COUNT; ++i) total += strlen(uim::raw::HTML[i]);
        html.reserve(total);
        for (size_t i = 0; i < uim::raw::HTML_COUNT; ++i) html += uim::raw::HTML[i];
        g_htmlCache = html;
    }
    runLog("html hazir");


    // Port: 8800'den basla, doluysa sonraki bos porta gec
    const int kPreferredPort = 8800;
    uim::HttpServer server;
    int port = server.bindFirstFree(kPreferredPort, 100);
    if (port < 0) {
        logLine("FATAL: 8800-8899 araliginda baglanilabilir port yok");
        return 1;
    }

    std::string url = "http://127.0.0.1:" + std::to_string(port) + "/";
    logLine("UIManager v1.0 — MMORPG Oyun Katalogu WebGUI");
    logLine("Veri: " + std::to_string(g_cat.games.size()) + " oyun / " +
            std::to_string(g_cat.totalRepos) + " repo (detay: " +
            std::to_string(g_details.size()) + " oyun)");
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
