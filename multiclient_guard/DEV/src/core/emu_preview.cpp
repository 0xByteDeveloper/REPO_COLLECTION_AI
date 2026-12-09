// ============================================================================
//  emu_preview.cpp — MOD 3 dinamik yarısı: Unicorn emülasyon planı üret/koş
//  Dosya AÇILMAZ: plan (.mgemu.json) yazılır; tools/unicorn_preview.py
//  section'ları belleğe map eder, stack kurar, importları semantik stub'larla
//  taklit eder ve giriş noktasını N adım koşturarak "process belleği nasıl
//  görünürdü" görünümü + --bypass ile korumanın etkisiz halini gösterir.
// ============================================================================
#include "mg/checks.h"
#include <fstream>
#include <cstdlib>

namespace mg {

static std::string jstr(const std::string& s) {  // basit JSON string kacisi
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o.push_back('\\');
        if ((unsigned char)c < 0x20) continue;
        o.push_back(c);
    }
    return o + "\"";
}

bool writeEmuPlan(const PEInfo& pe, const std::string& outPath, int steps, bool bypassMode) {
    if (!pe.valid) return false;
    std::ofstream o(outPath);
    if (!o) return false;
    o << "{\n";
    o << "  \"file\": " << jstr(pe.file) << ",\n";
    o << "  \"imageBase\": " << pe.imageBase << ",\n";
    o << "  \"entryRva\": " << pe.entryRva << ",\n";
    o << "  \"is64\": " << (pe.is64 ? "true" : "false") << ",\n";
    o << "  \"isDll\": " << (pe.isDll ? "true" : "false") << ",\n";
    o << "  \"steps\": " << steps << ",\n";
    o << "  \"bypass\": " << (bypassMode ? "true" : "false") << ",\n";
    o << "  \"sections\": [\n";
    for (size_t i = 0; i < pe.sections.size(); i++) {
        auto& s = pe.sections[i];
        o << "    {\"name\": " << jstr(s.name) << ", \"va\": " << s.va
          << ", \"vsize\": " << std::max<uint64_t>(s.vsize, s.rawSize)
          << ", \"rawPtr\": " << s.rawPtr << ", \"rawSize\": " << s.rawSize
          << ", \"perms\": " << jstr(s.perms) << "}" << (i + 1 < pe.sections.size() ? "," : "") << "\n";
    }
    o << "  ],\n";
    o << "  \"imports\": [\n";
    for (size_t i = 0; i < pe.imports.size(); i++) {
        auto& im = pe.imports[i];
        o << "    {\"dll\": " << jstr(im.dll) << ", \"funcs\": [";
        for (size_t k = 0; k < im.funcs.size(); k++)
            o << jstr(im.funcs[k]) << (k + 1 < im.funcs.size() ? ", " : "");
        o << "], \"iat\": [";
        for (size_t k = 0; k < im.iatSlots.size(); k++)
            o << im.iatSlots[k] << (k + 1 < im.iatSlots.size() ? ", " : "");
        o << "]}" << (i + 1 < pe.imports.size() ? "," : "") << "\n";
    }
    o << "  ],\n";
    o << "  \"tlsCallbacks\": [";
    for (size_t i = 0; i < pe.tlsCallbacks.size(); i++)
        o << pe.tlsCallbacks[i] << (i + 1 < pe.tlsCallbacks.size() ? ", " : "");
    o << "],\n";
    o << "  \"findings\": [\n";
    for (size_t i = 0; i < std::min<size_t>(pe.findings.size(), 40); i++) {
        auto& f = pe.findings[i];
        o << "    {\"kind\": " << jstr(f.kind) << ", \"value\": " << jstr(f.value)
          << ", \"rva\": " << f.rva << "}" << (i + 1 < std::min<size_t>(pe.findings.size(), 40) ? "," : "") << "\n";
    }
    o << "  ]\n}\n";
    return true;
}

int runUnicornPreview(const std::string& planPath) {
    // arac yerini bul: kaynak agacindaki tools/unicorn_preview.py
    const char* candidates[] = {
        getenv("MCG_UNICORN_TOOLS"),
        "/home/z/my-project/download/multiclient_guard/DEV/tools/unicorn_preview.py",
        "tools/unicorn_preview.py",
        "unicorn_preview.py",
    };
    std::string tool;
    for (auto c : candidates) {
        if (!c || !*c) continue;
        std::ifstream f(c);
        if (f.good()) { tool = c; break; }
    }
    if (tool.empty()) {
        fprintf(stderr, "[emu] unicorn_preview.py bulunamadi (MCG_UNICORN_TOOLS ortam degiskeniyle goster)\n");
        return 127;
    }
    std::string cmd = std::string("python3 \"") + tool + "\" --plan \"" + planPath + "\"";
    printf("\n  --- UNİCORN ÖNİZLEME (%s) ---\n", tool.c_str());
    fflush(stdout);
    return system(cmd.c_str());
}

}  // namespace mg
