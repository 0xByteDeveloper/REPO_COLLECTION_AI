#include "heuristics.hpp"
#include <cstdio>

namespace thanos {

// ----------------------------------------------------------------------------
// Bölüm adı → packer ailesi sözlüğü
// (PyPackerDetect PackerSectionNameDetector 56 girişin tamamı + pe-anomaly 23 +
//  Spinel önek tablosu .vmp-digit kuralıyla)
// ----------------------------------------------------------------------------
static const struct { const char* section; const char* family; bool prefix; } PACKER_SECTIONS[] = {
    {".aspack", "ASPack", false}, {".adata", "ASPack", false}, {".ASPack", "ASPack", false},
    {"aspack", "ASPack", true},
    {"UPX0", "UPX", true}, {"UPX1", "UPX", true}, {"UPX2", "UPX", true},
    {".UPX0", "UPX", true}, {".UPX1", "UPX", true}, {".UPX2", "UPX", true}, {"UPX!", "UPX", true},
    {".vmp0", "VMProtect", true}, {".vmp1", "VMProtect", true}, {".vmp2", "VMProtect", true},
    {"Themida", "Themida", true}, {".Themida", "Themida", true}, {".themida", "Themida", true},
    {"WinLicen", "WinLicense", true},
    {".enigma1", "Enigma Protector", false}, {".enigma2", "Enigma Protector", false},
    {".MPRESS1", "MPRESS", false}, {".MPRESS2", "MPRESS", false},
    {"PEC2TO", "PECompact", false}, {"PECompact2", "PECompact", false}, {"PEC2", "PECompact", true},
    {"pec1", "PECompact", false}, {"pec2", "PECompact", false}, {"PEC2MO", "PECompact", false},
    {".nsp0", "NSPack", false}, {".nsp1", "NSPack", false}, {".nsp2", "NSPack", false},
    {"nsp0", "NSPack", true}, {"nsp1", "NSPack", true}, {"nsp2", "NSPack", true},
    {".neolite", "NeoLite", false}, {".neolit", "NeoLite", true},
    {".petite", "Petite", false}, {"Petite", "Petite", true},
    {"FSG!", "FSG", true},
    {"MEW", "MEW", true},
    {".RLPack", "RLPack", false}, {".packed", "RLPack", false},
    {"!EPack", "EPack", true},
    {"kkrunchy", "kkrunchy", true},
    {".Perplex", "Perplex", true},
    {"PESHiELD", "PEShield", true},
    {"ProCrypt", "ProCrypt", true},
    {".seau", "SeauSFX", true},
    {".sforce3", "StarForce", true},
    {".svkp", "SVKP", true},
    {".taz", "PESpin", true},
    {".tsuarch", "TSULoader", true}, {".tsustub", "TSULoader", true},
    {".Upack", "Upack", true}, {".ByDwing", "Upack", true},
    {"VProtect", "VProtect", true},
    {".WWPACK", "WWPack", true},
    {".yP", "Y0da", true}, {".y0da", "Y0da", true},
    {"_winzip_", "WinZip SFX", true},
    {".rmnet", "Ramnit (malware)", true},
    {".ccg", "CCG", true},
    {".boom", "Boom", true},
    {".charmve", "PIN tool", true}, {".pinclie", "PIN tool", true}, {".winapi", "PIN tool", true},
    {"BitArts", "Crunch", true},
    {"DAStub", "DAStub", true},
    {".gentee", "Gentee Installer", true},
    {".mackt", "ImpRec", true},
    {".MaskPE", "MaskPE", true},
    {"pebundle", "PEBundle", true}, {"PEBundle", "PEBundle", true},
    {"PEPACK!!", "PEPack", true},
    {"PELOCKnt", "PELock", true},
    {".obsidium", "Obsidium", true},
    {".pklstb", "PkList", true},
    {".xscript", "XScript", true},
    // ELF/Mach-O tarafı (Spinel + binscope)
    {"__upx", "UPX", true}, {"__packed", "Unknown Packer", true},
};

// İyi-niyetli bölüm adları (PyPackerDetect NonStandardSectionNameDetector beyaz listesi — 74)
static bool isWhitelistedSection(const std::string& n) {
    static const char* W[] = {
        ".00cfg",".arch",".autoload_text",".bindat",".bootdat",".bss",".BSS",".buildid",".CLR_UEF",
        ".code",".cormeta",".complua",".CRT",".cygwin_dll_common",".data",".DATA",".data1",".data2",
        ".data3",".debug",".debug$F",".debug$P",".debug$S",".debug$T",".drectve",".didat",".didata",
        ".edata",".eh_fram",".export",".fasm",".flat",".gfids",".giats",".gljmp",".glue_7t",".glue_7",
        ".idata",".idlsym",".impdata",".itext",".ndata",".orpc",".pdata",".reloc",".rodata",".rsrc",
        ".sbss",".script",".shared",".sdata",".srdata",".stab",".stabstr",".sxdata",".text",".text0",
        ".text1",".text2",".text3",".textbss",".tls",".tls$",".udata",".vsdata",".xdata",".wixburn",
        ".wpp_sf","BSS","CODE","DATA","DGROUP","edata","idata","INIT","minATL","PAGE","rdata","sdata",
        "shared","Shared","testdata","text","nv_fatb","nv_FatBi",
        // ELF yaygınları
        ".text",".rodata",".data.rel.ro",".tdata",".tbss",".init",".fini",".plt",".got",".got.plt",
        ".dynamic",".dynstr",".dynsym",".interp",".hash",".gnu.hash",".symtab",".strtab",".shstrtab",
        ".comment",".note",".note.gnu.property",".note.ABI-tag",".eh_frame",".eh_frame_hdr",".gcc_except_table",
        ".init_array",".fini_array",".rela.dyn",".rela.plt",".rel.dyn",".rel.plt",".gnu.version",
        ".gnu.version_r",".plt.got",".plt.sec",".riscv.attributes","PT_LOAD",
        // Mach-O
        "__TEXT","__DATA","__DATA_CONST","__OBJC","__LINK_EDIT","__IMPORT","__TEXT_EXEC","__AUTH",
        "__AUTH_CONST","__OBJC_CONST","__objc_catlist","__objc_classlist","__objc_imageinfo","__cstring",
        "__const","__unwind_info","__symbol_table","__module_info","__program_vars","__libc","__all_image_info",
    };
    for (const char* w : W) if (n == w) return true;
    // önek aileleri
    if (n.rfind(".debug", 0) == 0) return true;
    if (n.rfind(".note", 0) == 0) return true;
    if (n.rfind(".gnu", 0) == 0) return true;
    if (n.rfind(".rela", 0) == 0) return true;
    if (n.rfind(".rel.", 0) == 0) return true;
    if (n.rfind(".zdebug", 0) == 0) return true;
    if (n.rfind("__objc", 0) == 0) return true;
    if (n.rfind("__swift", 0) == 0) return true;
    // MinGW ölü bölümleri: "/4", "/29", "/41"... (uzun-ad string tablosu artıkları)
    if (n.size() >= 2 && n[0] == '/' && n.find_first_not_of("0123456789", 1) == std::string::npos) return true;
    return false;
}

static std::string findFamilyBySection(const std::string& name) {
    for (const auto& e : PACKER_SECTIONS) {
        if (e.prefix) {
            size_t p = name.find(e.section);
            if (p != std::string::npos) {
                // Spinel digit-kuralı: ".vmp" sonrasında digit gelmeli (.vmpx yanlış eşleşmesin)
                if (strcmp(e.section, ".vmp") == 0 || strncmp(e.section, ".vmp", 4) == 0) {
                    size_t after = p + strlen(e.section);
                    if (after >= name.size() || !isdigit((unsigned char)name[after])) continue;
                }
                return e.family;
            }
        } else if (name == e.section) return e.family;
    }
    return "";
}

EngineResult HeuristicsEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'H';
    r.key = "heuristics";
    r.name = "H — Heuristik Yapı Analizi";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string detail, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, detail, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    if (bin.isPE) {
        // ---- PyPackerDetect: EP bölüm analizi ----
        static const char* acceptable[] = {".text"};
        static const char* alternative[] = {".code", "text", ".text0", ".text1", ".text2", ".text3"};
        static const char* driverEntry[] = {"INIT"};
        static const char* delphiBss[] = {".BSS", "BSS", ".bss"};
        static const char* delphiEntry[] = {".itext", "CODE"};
        auto inList = [](const std::string& n, const char** lst, int cnt) {
            for (int i = 0; i < cnt; ++i) if (n == lst[i]) return true;
            return false;
        };
        bool hasText = false, hasDelphiBss = false;
        for (const auto& s : bin.sections) {
            if (s.name == ".text") hasText = true;
            if (inList(s.name, delphiBss, 3)) hasDelphiBss = true;
        }
        if (bin.entryRva == 0) {
            add("H.NULL_EP", "Boş giriş noktası", "AddressOfEntryPoint == 0", Sev::LOW, "", "PyPackerDetect");
        } else if (bin.entrySection == -1) {
            add("H.ORPHAN_ENTRY", "EP hiçbir bölüm içinde değil", "orphan entry point", Sev::CRITICAL, "", "pe-anomaly");
        } else {
            // EP birden fazla bölümde mi? (overlap — PyPackerDetect'e özgü)
            int overlap = 0;
            for (const auto& s : bin.sections)
                if (bin.entryRva >= s.vaddr && bin.entryRva < s.vaddr + std::max<uint64_t>(s.vsize, s.rawsize ? s.rawsize : s.vsize))
                    ++overlap;
            const std::string& en = bin.sections[(size_t)bin.entrySection].name;
            std::string fam = findFamilyBySection(en);
            if (overlap > 1)
                add("H.EP_OVERLAP", "EP çakışan bölümlerde", std::to_string(overlap) + " bölüm EP'yi kapsıyor", Sev::HIGH, "", "PyPackerDetect");
            if (!fam.empty()) {
                add("H.PACKER_ENTRY_SECTION", "EP packer bölümünde", "bölüm: " + en, Sev::HIGH, fam, "pe-anomaly");
            } else if (!inList(en, acceptable, 1)) {
                if (hasDelphiBss && inList(en, delphiEntry, 2)) { /* Delphi normal */ }
                else if (!hasText && inList(en, alternative, 6)) { /* alternatif normal */ }
                else if (hasText && inList(en, driverEntry, 1)) { /* sürücü normal */ }
                else if (!fam.empty()) {}
                else
                    add("H.EP_IRREGULAR", "EP olağan dışı bölümde", "bölüm: " + en, Sev::HIGH, "", "PyPackerDetect");
            }
            // entry-in-non-code (pe-anomaly)
            const auto& es = bin.sections[(size_t)bin.entrySection];
            if (!es.peCode && !es.peExec && es.name != ".text")
                add("H.EP_NON_CODE", "EP kod olmayan bölümde", "bölüm: " + es.name, Sev::MEDIUM, "", "pe-anomaly");
            // EP son bölümde mi (yaygın packer deseni)
            if (bin.entrySection == (int)bin.sections.size() - 1 && bin.sections.size() > 2)
                add("H.EP_LAST_SECTION", "EP son bölümde", "bölüm: " + en + " (packer stub deseni)", Sev::LOW, "", "yara-packer-detector cheat-sheet");
        }

        // ---- PyPackerDetect: import sayısı (mscoree guard'ıyla) ----
        bool isMsCorEE = false;
        for (const auto& d : bin.imports) if (toLower(d.name).find("mscoree") != std::string::npos) isMsCorEE = true;
        if (!isMsCorEE && !bin.isDotNet) {
            if (bin.totalImports == 0)
                add("H.NO_IMPORTS", "İçe aktarma tablosu yok/yok denecek kadar az", "import count = 0", Sev::HIGH, "", "packlab");
            else if (bin.totalImports <= 10)
                add("H.LOW_IMPORTS", "Çok az import", "toplam " + std::to_string(bin.totalImports) + " import (≤10)", Sev::MEDIUM, "", "PyPackerDetect");
        }
        // sparse imports (pe-anomaly iki kademe)
        if (!bin.imports.empty()) {
            size_t ndll = bin.imports.size(), nfn = bin.totalImports;
            if (ndll <= 3 && nfn <= 15)
                add("H.SPARSE_IMPORTS", "Seyrek import tablosu", std::to_string(ndll) + " DLL / " + std::to_string(nfn) + " fonksiyon", Sev::HIGH, "", "pe-anomaly");
            else if (ndll <= 5 && nfn <= 30)
                add("H.SPARSE_IMPORTS2", "Az sayıda import", std::to_string(ndll) + " DLL / " + std::to_string(nfn) + " fonksiyon", Sev::MEDIUM, "", "pe-anomaly");
        }
        // sadece çekirdek çözümleme API'leri (yara-packer-detector genel bulgu listesi)
        if (bin.totalImports > 0 && bin.totalImports <= 6) {
            static const char* CORE[] = {"LoadLibraryA", "LoadLibraryW", "GetProcAddress", "VirtualAlloc", "VirtualProtect", "VirtualFree"};
            int coreCnt = 0;
            for (const auto& d : bin.imports) for (const auto& f : d.funcs)
                for (const char* c : CORE) if (f == c) ++coreCnt;
            if (coreCnt >= 3)
                add("H.RESOLVER_IMPORTS", "Import tablosu yalnızca runtime çözümleme API'leri", "LoadLibrary/GetProcAddress/Virtual* ağırlıklı", Sev::HIGH, "", "yara-packer-detector");
        }

        // ---- bölüm adı taramaları ----
        int nonStd = 0, badNames = 0, execCnt = 0;
        bool hasTextSec = false;
        std::string sectionFam;
        for (const auto& s : bin.sections) {
            std::string fam = findFamilyBySection(s.name);
            if (!fam.empty()) {
                add("H.PACKER_SECTION", "Bilinen packer bölüm adı", "bölüm: " + s.name, Sev::HIGH, fam, "PyPackerDetect");
                if (sectionFam.empty()) sectionFam = fam;
            }
            if (s.name == ".text") hasTextSec = true;
            if (s.peExec) ++execCnt;
            bool printable = true;
            for (char c : s.name) if (c != 0 && (c < 0x20 || (unsigned char)c > 0x7E)) { printable = false; break; }
            if (!printable) ++badNames;
            else if (!isWhitelistedSection(s.name) && s.name.find(',') == std::string::npos && !s.name.empty())
                ++nonStd;
            // pe-anomaly kuralları
            if (s.rawsize == 0 && s.vsize > 0 && !s.peUninit)
                add("H.VIRTUAL_SECTION", "Yalnızca bellekte genişleyen bölüm", s.name + " (raw=0, vsize=" + std::to_string(s.vsize) + ")", Sev::HIGH, "", "pe-anomaly");
            if (s.peWrite && s.peExec && s.rawsize > 0)
                add("H.RWX_SECTION", "Yazılabilir + Çalıştırılabilir (RWX) bölüm", s.name, s.peCode ? Sev::MEDIUM : Sev::HIGH, "", "pe-anomaly");
            if (s.rawsize > 0 && s.vsize > s.rawsize * 5 && s.vsize > 0x100000)
                add("H.SIZE_MISMATCH", "Sanal boyut >> ham boyut", s.name + " vsize=" + std::to_string(s.vsize) + " raw=" + std::to_string(s.rawsize), Sev::MEDIUM, "", "pe-anomaly");
        }
        if (nonStd >= 3)
            add("H.NONSTD_SECTIONS", "Standart dışı bölüm adları", std::to_string(nonStd) + " bilinmeyen bölüm", Sev::HIGH, "", "PyPackerDetect");
        if (badNames >= 2)
            add("H.BAD_SECTION_NAMES", "Çözümlenemeyen bölüm adları", std::to_string(badNames) + " bölüm", Sev::HIGH, "", "PyPackerDetect");
        if (!hasTextSec && !bin.sections.empty() && !bin.isDotNet)
            add("H.NO_TEXT_SECTION", ".text bölümü yok", "PE dosyalarında olağan dışı", Sev::MEDIUM, "", "PE-Informer");
        if (execCnt > 5)
            add("H.MANY_EXEC", "Çok sayıda çalıştırılabilir bölüm", std::to_string(execCnt) + " exec bölüm (>5)", Sev::LOW, "", "pe-anomaly");
        if (bin.tlsCallbacks > 0)
            add("H.TLS_CALLBACKS", "TLS callback mevcut", std::to_string(bin.tlsCallbacks) + " callback", Sev::LOW, "", "pe-anomaly");
        // overlay (packlab)
        if (bin.overlay.present) {
            double ratio = bin.data.size() ? double(bin.overlay.size) / double(bin.data.size()) : 0;
            if (bin.overlay.size > 1024 * 1024 || ratio > 0.20)
                add("H.OVERLAY", "Büyük overlay", std::to_string(bin.overlay.size) + " bayt (%" + std::to_string(int(ratio * 100)) + ")", Sev::MEDIUM, "", "packlab");
            else if (bin.overlay.size > 4096)
                add("H.OVERLAY_SMALL", "Overlay mevcut", std::to_string(bin.overlay.size) + " bayt", Sev::INFO, "", "packlab");
        }
        // .NET + tek import (mscoree) → .NET packer şüphesi değil; ama .NET + yüksek entropy ayrı motorun işi
    } else if (bin.isELF) {
        // ---- ELF tarafı ----
        if (!bin.entryInSectionTable)
            add("H.ELF_NO_SECTIONS", "ELF bölüm tablosu yok", "UPX ile paketlenmiş ELF'lerin tipik özelliği", Sev::MEDIUM, "", "Spinel+lab");
        // UPX! magic ilk 4KiB'de (Spinel sections.zig:682-687)
        if (bin.data.size() >= 4096) {
            for (size_t i = 0; i + 4 < 4096; ++i)
                if (memcmp(&bin.data[i], "UPX!", 4) == 0) {
                    add("H.ELF_UPX_MAGIC", "UPX! imzası ilk 4KiB'de", "offset " + std::to_string(i), Sev::HIGH, "UPX", "Spinel");
                    break;
                }
        }
        for (const auto& s : bin.sections) {
            std::string fam = findFamilyBySection(s.name);
            if (!fam.empty())
                add("H.PACKER_SECTION", "Bilinen packer bölüm adı", "bölüm: " + s.name, Sev::HIGH, fam, "Spinel");
            if (s.peWrite && s.peExec && s.rawsize > 0 && s.name != ".text")
                add("H.RWX_SECTION", "RWX bölüm", s.name, Sev::MEDIUM, "", "pe-anomaly(ELF)");
        }
        if (bin.sections.size() && bin.sections.size() <= 5 && !bin.elfComment.empty() == false && !bin.entryInSectionTable)
            add("H.ELF_FEW_SECTIONS", "Çok az bölüm", std::to_string(bin.sections.size()) + " bölüm", Sev::LOW, "", "abhinavkishor9");
    } else if (bin.isMachO) {
        for (const auto& s : bin.sections) {
            std::string fam = findFamilyBySection(s.name);
            if (!fam.empty())
                add("H.PACKER_SECTION", "Bilinen packer bölüm adı", "bölüm: " + s.name, Sev::HIGH, fam, "binscope");
        }
    }

    r.score = std::min(100, score);
    bool hasStrong = false;
    for (const auto& f : r.findings)
        if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) hasStrong = true;
    r.verdict = hasStrong || r.score >= 45 ? Verdict::PACKED
              : r.score >= 20 ? Verdict::SUSPICIOUS
              : (bin.isPE || bin.isELF || bin.isMachO) ? Verdict::CLEAN : Verdict::UNKNOWN;
    r.ms = nowMs() - t0;
    return r;
}

} // namespace thanos
