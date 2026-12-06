#include "sigengine.hpp"
#include <cstdio>
#include <cctype>

namespace thanos {

// ----------------------------------------------------------------------------
// Aile normalizasyonu — "VMProtect v1.25 --> PolyTech" → "VMProtect"
// Sözlük kaynakları: PyPackerDetect PackerSectionNameDetector (56),
// FFRI/PackerDetectionToolEvaluation rce_label_convert.json, DIE meta adları,
// PackGenome 25 aile listesi (Upx, VMProtect, Obsidium, PECompact, Themida...)
// ----------------------------------------------------------------------------
static const struct { const char* needle; const char* family; } FAMILY_DICT[] = {
    {"vmprotect", "VMProtect"}, {"vmp", "VMProtect"},
    {"upx", "UPX"}, {"upolyx", "UPolyX"}, {"upack", "Upack"}, {"winupack", "Upack"},
    {"aspack", "ASPack"}, {"asprotect", "ASProtect"}, {"adata", "ASPack"},
    {"themida", "Themida"}, {"winlic", "WinLicense"},
    {"enigma", "Enigma Protector"}, {"enigmaprot", "Enigma Protector"},
    {"mpress", "MPRESS"}, {"pecompact", "PECompact"}, {"pec2", "PECompact"},
    {"nspack", "NSPack"}, {"nsp", "NSPack"},
    {"petite", "Petite"}, {"fsg", "FSG"}, {"mew", "MEW"},
    {"rlpack", "RLPack"}, {"obsidium", "Obsidium"}, {"pelock", "PELock"},
    {"telock", "TELock"}, {"armadillo", "Armadillo"}, {"molebox", "MoleBox"},
    {"neolite", "NeoLite"}, {"expressor", "eXpressor"}, {"exe32pack", "exe32pack"},
    {"jdpack", "JDPack"}, {"bero", "BeRoEXEPacker"}, {"packman", "Packman"},
    {"yoda", "Yoda"}, {"pespin", "PESpin"}, {"starforce", "StarForce"},
    {"svkp", "SVKP"}, {"wwpack", "WWPack"}, {"pebundle", "PEBundle"},
    {"pepack", "PEPack"}, {"pelocknt", "PELock"}, {"epack", "EPack"},
    {"nsis", "NSIS"}, {"nullsoft", "NSIS"}, {"installshield", "InstallShield"},
    {"inno setup", "Inno Setup"}, {"autoit", "AutoIt"},
    {"confuserex", "ConfuserEx"}, {"confuser", "ConfuserEx"},
    {"smartassembly", "SmartAssembly"}, {"reactor", ".NET Reactor"},
    {"eazfuscator", "Eazfuscator"}, {"agile", "Agile.NET"},
    {"babelobf", "Babel"}, {"babel", "Babel"}, {"crypto obfuscator", "Crypto Obfuscator"},
    {"spices", "Spices.Net"}, {"goliath", "Goliath.NET"}, {"dotnetsvc", ".NET (svc)"},
    {"crypter", "Unknown Crypter"}, {"protector", "Unknown Protector"},
    {"packer", "Unknown Packer"}, {"joiner", "Joiner"}, {"bundle", "Bundler"},
    {"nsis", "NSIS"}, {"7-zip", "7-Zip SFX"}, {"winzip", "WinZip SFX"},
    {"winrar", "WinRAR SFX"}, {"rar sfx", "WinRAR SFX"},
    {"petite", "Petite"}, {"krunchy", "kkrunchy"}, {"kkrun", "kkrunchy"},
    {"msvc", "MSVC"}, {"visual c", "MSVC"}, {"delphi", "Delphi"}, {"borland", "Borland"},
    {"mingw", "MinGW"}, {"gcc", "GCC"}, {"rust", "Rust"}, {"go compiler", "Go"},
    {"golang", "Go"}, {"nim", "Nim"}, {"autohotkey", "AutoHotKey"},
};

std::string normalizeFamily(const std::string& sigName) {
    std::string low = toLower(sigName);
    for (const auto& e : FAMILY_DICT)
        if (low.find(e.needle) != std::string::npos) return e.family;
    // adın sürüm/yazardan arındırılmış ilk kesimi
    std::string cut = sigName;
    for (const char* sep : {"->", " - ", " (", " [", " v", " V"}) {
        size_t p = cut.find(sep);
        if (p != std::string::npos && p > 2) cut = cut.substr(0, p);
    }
    while (!cut.empty() && (cut.back() == ' ' || cut.back() == '.')) cut.pop_back();
    if (cut.size() > 48) cut = cut.substr(0, 48);
    return cut.empty() ? sigName.substr(0, 48) : cut;
}

// ----------------------------------------------------------------------------
// userdb yükleme — packing-box regex yapısının C++ karşılığı
// ----------------------------------------------------------------------------
static bool hexToken(const std::string& t, uint16_t& out) {
    if (t.size() != 2) return false;
    if (t[0] == '?' && t[1] == '?') { out = 0x100; return true; }   // tam joker
    int v = 0;
    for (char c : t) {
        v <<= 4;
        if (c >= '0' && c <= '9') v |= c - '0';
        else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
        else return false;
    }
    out = (uint16_t)v;
    return true;
}

int SigEngine::load(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) return -1;
    records_.clear();
    root_ = std::make_unique<Node>();
    epCount_ = fullCount_ = maxDepth_ = 0;

    std::string name, src;
    std::vector<uint16_t> toks;
    bool epOnly = true, secStart = false, inBlock = false;

    auto flush = [&]() {
        if (!inBlock || toks.empty()) return;
        // sondaki jokerleri at (packing-box davranışı — trie prefix eşleşmesi zaten kapsar)
        while (!toks.empty() && toks.back() == 0x100) toks.pop_back();
        if (toks.empty()) return;
        SigRecord rec{name, toks, epOnly, secStart, src.empty() ? "master" : src};
        int idx = (int)records_.size();
        if (rec.epOnly) ++epCount_; else ++fullCount_;
        maxDepth_ = std::max(maxDepth_, toks.size());
        records_.push_back(std::move(rec));
        insert(records_.back(), idx);
    };

    char line[8192];
    while (fgets(line, sizeof line, f)) {
        std::string s(line);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
        if (s.empty() || s[0] == ';') {
            if (s.rfind("; src=", 0) == 0) src = s.substr(6);
            continue;
        }
        if (s.front() == '[' && s.back() == ']') {
            flush();
            name = s.substr(1, s.size() - 2);
            toks.clear(); src.clear(); epOnly = true; secStart = false; inBlock = true;
            continue;
        }
        if (!inBlock) continue;
        if (s.rfind("signature", 0) == 0 || s.rfind("Signature", 0) == 0) {
            size_t eq = s.find('=');
            if (eq == std::string::npos) continue;
            std::string hexpart = s.substr(eq + 1);
            uint16_t t;
            for (size_t i = 0; i < hexpart.size();) {
                while (i < hexpart.size() && hexpart[i] == ' ') ++i;
                size_t j = i;
                while (j < hexpart.size() && hexpart[j] != ' ') ++j;
                if (j > i && hexToken(hexpart.substr(i, j - i), t)) toks.push_back(t);
                i = j;
            }
            continue;
        }
        if (s.rfind("ep_only", 0) == 0) {
            size_t eq = s.find('=');
            if (eq != std::string::npos) epOnly = (s.find("true", eq) != std::string::npos ||
                                                   s.find("True", eq) != std::string::npos);
            continue;
        }
        if (s.rfind("section_start_only", 0) == 0) {
            size_t eq = s.find('=');
            if (eq != std::string::npos) secStart = (s.find("true", eq) != std::string::npos);
            continue;
        }
    }
    flush();
    fclose(f);
    return (int)records_.size();
}

void SigEngine::insert(const SigRecord& rec, int idx) {
    Node* cur = root_.get();
    for (uint16_t t : rec.tokens) {
        auto it = cur->children.find(t);
        if (it == cur->children.end())
            it = cur->children.emplace(t, std::make_unique<Node>()).first;
        cur = it->second.get();
    }
    cur->matches.push_back(idx);
}

// EP'den itibaren: her adımda hem gerçek bayt çocuğu hem joker çocuğu yürütülür
void SigEngine::walk(const uint8_t* d, size_t n, size_t startOff, std::vector<Match>& out) const {
    // yığın tabanlı DFS (derinlik ≤ 1024)
    struct Frame { const Node* node; size_t next; };
    std::vector<Frame> stack;
    if (startOff >= n) return;
    // kökten: ilk bayt için iki dal
    for (int pass = 0; pass < 2; ++pass) {
        uint16_t first = pass == 0 ? d[startOff] : (uint16_t)0x100;
        auto it = root_->children.find(first);
        if (it == root_->children.end()) continue;
        stack.clear();
        for (int m : it->second->matches)
            out.push_back({records_[m].name, normalizeFamily(records_[m].name),
                           60.0 + std::min(30.0, records_[m].tokens.size() * 2.0),
                           startOff, records_[m].tokens.size(), "EP imzası (peid_master)"});
        stack.push_back({it->second.get(), startOff + 1});
        while (!stack.empty()) {
            Frame fr = stack.back(); stack.pop_back();
            if (fr.next >= n) continue;
            uint8_t b = d[fr.next];
            for (int pass2 = 0; pass2 < 2; ++pass2) {
                uint16_t key = pass2 == 0 ? b : (uint16_t)0x100;
                auto ch = fr.node->children.find(key);
                if (ch == fr.node->children.end()) continue;
                for (int m : ch->second->matches)
                    out.push_back({records_[m].name, normalizeFamily(records_[m].name),
                                   60.0 + std::min(30.0, records_[m].tokens.size() * 2.0),
                                   startOff, records_[m].tokens.size(), "EP imzası (peid_master)"});
                if (fr.next + 1 < n) stack.push_back({ch->second.get(), fr.next + 1});
            }
        }
    }
}

std::vector<Match> SigEngine::matchEP(const BinaryInfo& bin, size_t extraBytes) const {
    std::vector<Match> out;
    const auto& d = bin.data;
    if (bin.entryFileOff == (uint64_t)-1 || bin.entryFileOff >= d.size()) return out;
    // EP'den maxDepth bayt yürüt (padding güvenli)
    walk(d.data(), d.size(), (size_t)bin.entryFileOff, out);
    // Deep modu: EP'yi içeren bölümün tamamı (neoz Mode::Deep)
    if (extraBytes && bin.entrySection >= 0 && (size_t)bin.entrySection < bin.sections.size()) {
        const auto& s = bin.sections[bin.entrySection];
        if (s.rawsize && s.rawoff < d.size()) {
            size_t lim = std::min<uint64_t>(s.rawsize, extraBytes);
            for (size_t off = s.rawoff; off + 1 < s.rawoff + lim; ++off) {
                size_t before = out.size();
                walk(d.data(), d.size(), off, out);
                if (out.size() > before) break;   // ilk eşleşme yeter (bölüm taraması pahalı)
            }
        }
    }
    return out;
}

std::vector<Match> SigEngine::matchFull(const BinaryInfo& bin, size_t maxScan) const {
    std::vector<Match> out;
    const auto& d = bin.data;
    if (!fullCount_) return out;
    size_t lim = std::min(d.size(), maxScan);
    for (size_t off = 0; off + 1 < lim; ++off) {
        // ilk bayt kök kontrolü — bucket optimizasyonu (neoz by_first)
        auto a = root_->children.find(d[off]);
        auto w = root_->children.find(0x100);
        if (a == root_->children.end() && w == root_->children.end()) continue;
        size_t before = out.size();
        walk(d.data(), d.size(), off, out);
        // tam-dosya imzaları: off != EP ve bölüm-başı olanları süz — sadece gerçek "anywhere" eşleşmeleri
        if (out.size() > before) {
            for (size_t i = before; i < out.size(); ) {
                // çok kısa (≤4 bayt) full-file imzaları gürültüdür → at (FFRI: PEiD FP %54.8)
                if (out[i].length <= 4) out.erase(out.begin() + i);
                else ++i;
            }
        }
    }
    // azami 200 eşleşme
    if (out.size() > 200) out.resize(200);
    return out;
}

std::vector<Match> SigEngine::matchSectionStarts(const BinaryInfo& bin) const {
    std::vector<Match> out;
    for (const auto& s : bin.sections) {
        if (!s.rawsize || s.rawoff >= bin.data.size()) continue;
        walk(bin.data.data(), bin.data.size(), (size_t)s.rawoff, out);
    }
    return out;
}

} // namespace thanos
