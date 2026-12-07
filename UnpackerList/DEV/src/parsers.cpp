#include "parsers.hpp"
#include <cstdio>
#include <cstdlib>
#include <set>

namespace thanos {

// ----------------------------------------------------------------------------
// yardımcılar
// ----------------------------------------------------------------------------
static uint16_t rd16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
static uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint64_t rd64(const uint8_t* p) { uint64_t v; memcpy(&v, p, 8); return v; }

static std::string readAsciiZ(const uint8_t* p, size_t maxLen) {
    std::string s;
    for (size_t i = 0; i < maxLen && p[i]; ++i) {
        char c = (char)p[i];
        s.push_back((c >= 0x20 && c < 0x7F) ? c : '.');
    }
    return s;
}

static std::string readUtf16(const uint8_t* p, size_t maxChars) {
    std::string s;
    for (size_t i = 0; i + 1 < maxChars * 2; i += 2) {
        uint16_t ch = rd16(p + i);
        if (!ch) break;
        if (ch >= 0x20 && ch < 0x7F) s.push_back((char)ch);
        else if (ch == 0xE9 || ch == 0xFC) s.push_back('?');
        else if (ch < 0x20) s.push_back(' ');
        else s.push_back('?');
    }
    return s;
}

// PackiD hizalama yardımcıları (PackiD.cpp getExecSection)
static inline uint32_t roundDownTo(uint32_t v, uint32_t align) {
    return align ? (v / align) * align : v;
}
static inline uint32_t roundUpTo(uint32_t v, uint32_t align) {
    if (!align) return v;
    return ((v + align - 1) / align) * align;
}

// ============================================================================
// PE ayrıştırma — THANOS+ v2
// ============================================================================
static bool parsePE(const Bytes& d, BinaryInfo& b) {
    b.isPE = true;
    if (d.size() < 0x40) { b.error = "PE: dosya çok küçük"; return false; }
    uint32_t lfanew = rd32(&d[0x3C]);
    if (lfanew + 24 > d.size()) { b.error = "PE: e_lfanew dosya dışında"; return false; }
    const uint8_t* coff = &d[lfanew + 4];
    uint16_t machine = rd16(coff);
    uint16_t numSections = rd16(coff + 2);
    b.machine = machine;
    b.timestamp = rd32(coff + 4);
    uint16_t optSize = rd16(coff + 16);
    uint16_t chars = rd16(coff + 18);
    b.isDLL = (chars & 0x2000) != 0;
    b.sizeOfOptHeader = optSize;
    b.arch = machine == 0x8664 ? "x64" : machine == 0x14C ? "x86"
           : machine == 0xAA64 ? "aarch64" : machine == 0x1C0 ? "arm thumb"
           : machine == 0x1C4 ? "armv7 thumb" : machine == 0x5064 ? "riscv64" : "bilinmeyen";
    b.is64 = (machine == 0x8664 || machine == 0xAA64 || machine == 0x5064);

    const uint8_t* opt = coff + 20;
    if (opt + 64 > d.data() + d.size()) { b.error = "PE: optional header kesik"; return false; }
    uint16_t magic = rd16(opt);
    bool plus = (magic == 0x20B);
    b.majorLinker = opt[2];                       // THANOS+ v2: linker sürümü (PE-Informer fallback)
    b.minorLinker = opt[3];
    b.sizeOfCode = rd32(opt + 4);
    b.sizeOfInitData = rd32(opt + 8);
    b.sizeOfUninitData = rd32(opt + 12);
    b.entryRva = rd32(opt + 16);
    b.baseOfCode = rd32(opt + 20);
    b.imageBase = plus ? rd64(opt + 24) : rd32(opt + 28);
    b.sectionAlignment = rd32(opt + 32);
    b.fileAlignment = rd32(opt + 36);
    b.sizeOfImage = rd32(opt + 56);
    b.sizeOfHeaders = rd32(opt + 60);
    b.checksum = rd32(opt + 64);
    b.subsystem = rd16(opt + 68);
    b.dllChars = rd16(opt + 70);
    // binscope koruma bayrakları
    b.aslrOn = (b.dllChars & 0x0040) != 0;        // DYNAMIC_BASE
    b.nxOn   = (b.dllChars & 0x0100) != 0;        // NX_COMPAT
    b.cfgOn  = (b.dllChars & 0x4000) != 0;        // GUARD_CF
    b.sehOff = (b.dllChars & 0x0400) != 0;        // NO_SEH
    if (!b.fileAlignment) b.fileAlignment = 0x200;    // PackiD: 0 → 0x200 varsayımı
    uint32_t numRva = rd32(opt + (plus ? 108 : 92));
    if (numRva > 16) numRva = 16;
    struct DD { uint32_t rva, size; };
    DD dd[16] = {};
    const uint8_t* ddBase = opt + (plus ? 112 : 96);
    for (uint32_t i = 0; i < numRva && ddBase + i * 8 + 8 <= d.data() + d.size(); ++i) {
        dd[i] = { rd32(ddBase + i * 8), rd32(ddBase + i * 8 + 4) };
    }
    b.isDotNet = dd[14].rva != 0 && dd[14].size != 0;
    b.relocsPresent = dd[5].rva != 0;
    b.securityDirPresent = dd[4].rva != 0 || dd[4].size != 0;
    // güvenlik dizini: VA = dosya ofseti (neoz authenticode.rs)
    b.securityDirOff = dd[4].rva;
    b.securityDirSize = dd[4].size;
    b.hasDebugDir = dd[6].rva != 0;

    // bölüm tablosu
    const uint8_t* secTab = opt + optSize;
    if (secTab + (size_t)numSections * 40 > d.data() + d.size()) {
        b.error = "PE: bölüm tablosu dosya dışında";
        numSections = (uint16_t)std::max<int>((int)((d.data() + d.size() - secTab) / 40), 0);
    }
    const uint8_t* strTab = secTab + (size_t)numSections * 40;
    size_t strTabSize = 0;
    if (strTab + 4 <= d.data() + d.size()) strTabSize = rd32(strTab);

    b.sections.reserve(numSections);
    uint64_t maxRawEnd = 0;
    std::set<std::string> seenNames;
    for (int i = 0; i < numSections; ++i) {
        const uint8_t* s = secTab + i * 40;
        SectionInfo si;
        char nm[9]; memcpy(nm, s, 8); nm[8] = 0;
        if (nm[0] == '/' && strTabSize) {
            int off = atoi(nm + 1);
            if (off >= 0 && (size_t)off + 4 <= strTabSize &&
                strTab + 4 + off < d.data() + d.size()) {
                si.name = readAsciiZ(strTab + 4 + off, 64);
            } else si.name = nm;
        } else si.name = std::string(nm);
        // THANOS+ v2: boş / yinelenen bölüm adı sayacı (DosX DuplicateSectionNames)
        if (si.name.empty()) ++b.emptySectionNames;
        else {
            std::string key = toLower(si.name);
            if (!seenNames.insert(key).second) ++b.duplicateSectionNames;
        }
        si.vsize = rd32(s + 8);
        si.vaddr = rd32(s + 12);
        si.rawsize = rd32(s + 16);
        si.rawoff = rd32(s + 20);
        si.flags = rd32(s + 36);
        si.peCode = (si.flags & 0x20) != 0;
        si.peExec = (si.flags & 0x20000000) != 0;
        si.peRead = (si.flags & 0x40000000) != 0;
        si.peWrite = (si.flags & 0x80000000) != 0;
        si.peUninit = (si.flags & 0x80) != 0;
        if (si.rawoff + si.rawsize > d.size()) { si.truncated = true; }
        if (si.rawsize && si.rawoff + si.rawsize <= d.size())
            maxRawEnd = std::max<uint64_t>(maxRawEnd, si.rawoff + si.rawsize);
        if (toLower(si.name) == ".rsrc") { b.hasResources = true; b.rsrcSectionSize = si.rawsize; }
        b.sections.push_back(si);
    }

    // EP → dosya offseti — THANOS+ v2: PackiD hizalama düzeltmesiyle
    //   EPSizeOfRawData = min(roundUp(rawsize, align), vsize)
    //   EPPointerToRaw  = roundDown(rawoff, align)
    if (b.entryRva) {
        for (size_t i = 0; i < b.sections.size(); ++i) {
            const auto& s = b.sections[i];
            if (b.entryRva >= s.vaddr && b.entryRva < s.vaddr + std::max<uint64_t>(s.vsize, s.rawsize ? s.rawsize : s.vsize)) {
                if (s.rawsize == 0) { b.entrySection = (int)i; break; }
                uint32_t align = b.fileAlignment;
                uint32_t ptrRaw = roundDownTo((uint32_t)s.rawoff, align);
                uint32_t szRaw = roundUpTo((uint32_t)s.rawsize, align);
                if (s.vsize) szRaw = std::min<uint32_t>(szRaw, (uint32_t)s.vsize);
                uint64_t off = ptrRaw + (b.entryRva - s.vaddr);
                if (off + 1 <= d.size() && off < (uint64_t)ptrRaw + (szRaw ? szRaw : (uint32_t)s.rawsize)) {
                    b.entryFileOff = off; b.entrySection = (int)i;
                } else if (s.rawoff + (b.entryRva - s.vaddr) < d.size()) {
                    b.entryFileOff = s.rawoff + (b.entryRva - s.vaddr);   // klasik fallback
                    b.entrySection = (int)i;
                }
                break;
            }
        }
    }

    // overlay (packlab analyzer.go)
    if (maxRawEnd && d.size() > maxRawEnd) {
        b.overlay.present = true;
        b.overlay.offset = maxRawEnd;
        b.overlay.size = d.size() - maxRawEnd;
    }

    // ---- import dizini — THANOS+ v2: OriginalFirstThunk (INT) öncelikli ----
    auto rvaToOff = [&](uint32_t rva) -> uint64_t {
        for (const auto& s : b.sections)
            if (rva >= s.vaddr && rva < s.vaddr + std::max<uint64_t>(s.vsize, s.rawsize) && s.rawsize)
                return s.rawoff + (rva - s.vaddr);
        return (uint64_t)-1;
    };
    if (dd[1].rva) {
        uint64_t impOff = rvaToOff(dd[1].rva);
        if (impOff != (uint64_t)-1) {
            for (uint32_t e = 0; e < 4096; ++e) {
                const uint8_t* desc = d.data() + impOff + e * 20;
                if (desc + 20 > d.data() + d.size()) break;
                uint32_t oft = rd32(desc);            // OriginalFirstThunk (INT)
                uint32_t nameRva = rd32(desc + 12);
                uint32_t firstThunk = rd32(desc + 16);
                if (!nameRva && !firstThunk) break;
                ImportDll dll;
                uint64_t nameOff = rvaToOff(nameRva);
                if (nameOff != (uint64_t)-1 && nameOff < d.size())
                    dll.name = readAsciiZ(&d[nameOff], 64);
                uint32_t thunkRva = oft ? oft : firstThunk;   // INT yoksa IAT
                uint64_t tOff = rvaToOff(thunkRva);
                if (tOff != (uint64_t)-1) {
                    for (uint32_t k = 0; k < 512; ++k) {
                        uint64_t ent = tOff + (uint64_t)k * (b.is64 ? 8 : 4);
                        if (ent + (b.is64 ? 8 : 4) > d.size()) break;
                        uint64_t val = b.is64 ? rd64(&d[ent]) : rd32(&d[ent]);
                        if (!val) break;
                        if (val & (b.is64 ? 0x8000000000000000ull : 0x80000000u)) {
                            dll.funcs.push_back("#" + std::to_string(val & 0xFFFF));  // ordinal (pe-anomaly gösterimi)
                            continue;
                        }
                        uint64_t fnOff = rvaToOff((uint32_t)val);
                        if (fnOff != (uint64_t)-1 && fnOff + 2 < d.size())
                            dll.funcs.push_back(readAsciiZ(&d[fnOff + 2], 96));
                    }
                }
                b.totalImports += dll.funcs.size();
                b.imports.push_back(std::move(dll));
            }
        }
    }

    // ---- Rich header (PE-Informer algoritması — ölü döngü hatası düzeltildi) ----
    if (lfanew > 0x40 && lfanew <= d.size()) {
        const uint8_t* richPtr = nullptr;
        for (size_t off = lfanew - 4; off >= 0x40; off -= 4) {
            if (rd32(&d[off]) == 0x68636952u) { richPtr = &d[off]; break; }
        }
        if (richPtr) {
            uint32_t key = rd32(richPtr + 4);
            const uint8_t* p = richPtr - 4;
            bool foundDanS = false;
            while (p >= d.data() + 0x40) {
                if ((rd32(p) ^ key) == 0x536E6144u) { foundDanS = true; break; }
                p -= 4;
            }
            if (foundDanS) {
                b.hasRich = true;
                b.richKey = key;
                const uint8_t* cur = p + 8;
                while (cur + 8 <= richPtr) {
                    uint32_t v1 = rd32(cur) ^ key, v2 = rd32(cur + 4) ^ key;
                    if (v1 == 0x536E6144u) { cur += 8; continue; }
                    b.richEntries.emplace_back(v1 >> 16, (uint16_t)(v1 & 0xFFFF), v2);
                    cur += 8;
                }
            }
        }
    }

    // ---- TLS — THANOS+ v2 DÜZELTME: AddressOfCallbacks alanından dizi okunur ----
    // IMAGE_TLS_DIRECTORY32: Start(0) End(4) Index(8) Callbacks(12) ...
    // IMAGE_TLS_DIRECTORY64: Start(0) End(8) Index(16) Callbacks(24) ...
    if (dd[9].rva) {
        b.hasTLS = true;
        uint64_t tlsOff = rvaToOff(dd[9].rva);
        if (tlsOff != (uint64_t)-1 && tlsOff + (b.is64 ? 40 : 24) <= d.size()) {
            uint64_t cbArrayRva = b.is64 ? rd64(&d[tlsOff + 24]) : rd32(&d[tlsOff + 12]);
            uint64_t cbOff = rvaToOff((uint32_t)cbArrayRva);
            if (cbArrayRva && cbOff != (uint64_t)-1) {
                size_t cnt = 0;
                for (uint32_t k = 0; k < 64; ++k) {           // en fazla 64 callback
                    uint64_t ent = cbOff + (uint64_t)k * (b.is64 ? 8 : 4);
                    if (ent + (b.is64 ? 8 : 4) > d.size()) break;
                    uint64_t v = b.is64 ? rd64(&d[ent]) : rd32(&d[ent]);
                    if (!v) break;
                    ++cnt;
                }
                b.tlsCallbacks = cnt;
            }
        }
    }

    // ---- Debug dizini + PDB yolu ----
    if (dd[6].rva) {
        uint64_t dbgOff = rvaToOff(dd[6].rva);
        if (dbgOff != (uint64_t)-1 && dbgOff + 28 <= d.size()) {
            uint32_t rawPtr = rd32(&d[dbgOff + 24]);
            if (rawPtr + 24 <= d.size() && memcmp(&d[rawPtr], "RSDS", 4) == 0)
                b.pdbPath = readAsciiZ(&d[rawPtr + 24], 260);
        }
    }

    // ---- Kaynaklar: VersionInfo + manifest ----
    const SectionInfo* rsrc = nullptr;
    for (auto& s : b.sections) if (s.name == ".rsrc" || s.name == ".rdata") { rsrc = &s; break; }
    if (rsrc && rsrc->rawsize && rsrc->rawoff + rsrc->rawsize <= d.size()) {
        const uint8_t* base = &d[rsrc->rawoff];
        size_t len = rsrc->rawsize;
        static const uint8_t VSIG[30] = {'V',0,'S',0,'_',0,'V',0,'E',0,'R',0,'S',0,'I',0,'O',0,'N',0,'_',0,'I',0,'N',0,'F',0,'O',0};
        for (size_t i = 0; i + 200 < len; ++i) {
            if (memcmp(base + i, VSIG, 30) == 0) {
                static const char* KEYS[] = {"CompanyName","FileDescription","FileVersion","InternalName",
                    "OriginalFilename","ProductName","ProductVersion","LegalCopyright","Comments"};
                for (size_t j = i + 30; j + 4 < len; j += 2) {
                    std::string k = readUtf16(base + j, 40);
                    bool hit = false;
                    for (const char* kk : KEYS) if (k == kk) { hit = true; break; }
                    if (!hit) continue;
                    size_t klen = k.size();
                    size_t vpos = j + klen * 2 + 2;
                    vpos = (vpos + 1) & ~(size_t)1;
                    if (vpos + 4 < len) {
                        std::string v = readUtf16(base + vpos, 80);
                        if (!v.empty()) { b.versionInfo.emplace_back(k, v); j = vpos + v.size() * 2; }
                    }
                }
                break;
            }
        }
        for (size_t i = 0; i + 16 < len; ++i) {
            if (memcmp(base + i, "<assembly", 9) == 0) {
                size_t end = std::min(len, i + 8192);
                b.manifest.assign((const char*)base + i, (const char*)base + end);
                break;
            }
        }
    }

    // ---- PE sağlama toplamı (DosX ChecksumMismatch) ----
    if (b.checksum) {
        uint32_t sum = 0;
        uint32_t ckOff = (uint32_t)(&d[lfanew + 4 + 20 + 64] - d.data());
        for (size_t i = 0; i + 1 < d.size(); i += 2) {
            uint32_t w = rd16(&d[i]);
            if (i <= ckOff && ckOff < i + 2) continue;      // başlıktaki checksum alanı atlanır
            sum = (sum + w) & 0xFFFF;
            sum = (sum + (sum >> 16)) & 0xFFFF;
        }
        if (d.size() & 1) { sum = (sum + d[d.size() - 1]) & 0xFFFF; sum = (sum + (sum >> 16)) & 0xFFFF; }
        sum = (sum + d.size()) & 0xFFFF;
        b.computedChecksum = sum;
    }
    return true;
}

// ============================================================================
// ELF (Spinel sections.zig + packlab + THANOS+ v2: dinamik bölüm + PT_GNU_STACK)
// ============================================================================
static void parseELF(const Bytes& d, BinaryInfo& b) {
    b.isELF = true;
        b.elfSectionInfoValid = true;
    bool is64 = d[4] == 2;
    bool isLE = d[5] != 2;
    b.is64 = is64;
    b.arch = d[18] == 0x3E ? "x64" : d[18] == 0x03 ? "x86" : d[18] == 0xB7 ? "aarch64"
           : d[18] == 0x28 ? "arm" : d[18] == 0xF3 ? "riscv64" : "bilinmeyen";
    size_t ehsize = is64 ? 64 : 52;
    if (d.size() < ehsize) { b.error = "ELF: başlık kesik"; return; }
    b.entryRva = is64 ? rd64(&d[24]) : rd32(&d[24]);
    uint16_t etype = rd16(&d[16]);
    b.elfPIE = (etype == 3);                                   // ET_DYN (binscope)
    uint64_t phoff = is64 ? rd64(&d[32]) : rd32(&d[28]);
    uint64_t shoff = is64 ? rd64(&d[40]) : rd32(&d[32]);
    uint16_t phentsize = rd16(&d[is64 ? 54 : 42]), phnum = rd16(&d[is64 ? 56 : 44]);
    uint16_t shentsize = rd16(&d[is64 ? 58 : 46]), shnum = rd16(&d[is64 ? 60 : 48]);
    uint16_t shstrndx = rd16(&d[is64 ? 62 : 50]);

    b.entryInSectionTable = (shoff != 0 && shnum != 0);

    // ---- program başlıkları: PT_GNU_STACK (ExecStack) + PT_LOAD EP fallback ----
    std::vector<std::tuple<uint64_t, uint64_t, uint64_t, uint32_t>> loads;
    if (phoff && phnum) {
        for (uint16_t i = 0; i < phnum; ++i) {
            size_t po = (size_t)phoff + (size_t)i * phentsize;
            if (po + phentsize > d.size()) break;
            uint32_t pType = rd32(&d[po]);
            uint32_t pFlags = rd32(&d[po + 4]);
            uint64_t pOff = is64 ? rd64(&d[po + 8]) : rd32(&d[po + 4]);
            uint64_t pVaddr = is64 ? rd64(&d[po + 16]) : rd32(&d[po + 8]);
            uint64_t pFilesz = is64 ? rd64(&d[po + 32]) : rd32(&d[po + 16]);
            if (pType == 0x6474E551)                            // PT_GNU_STACK
                b.elfExecStack = (pFlags & 0x1) != 0;
            if (pType == 1) loads.emplace_back(pOff, pVaddr, pFilesz, pFlags);
        }
    }

    // bölüm adları
    std::string shstr;
    if (shoff && shnum && shstrndx < shnum &&
        shoff + (size_t)shstrndx * shentsize + shentsize <= d.size()) {
        const uint8_t* sh = &d[shoff + (size_t)shstrndx * shentsize];
        uint64_t off = is64 ? rd64(sh + 24) : rd32(sh + 16);
        uint64_t sz = is64 ? rd64(sh + 32) : rd32(sh + 20);
        if (off + sz <= d.size()) shstr.assign((const char*)&d[off], (size_t)sz);
    }
    bool hasSymtab = false;
    if (shoff && shnum) {
        for (uint16_t i = 0; i < shnum; ++i) {
            size_t so = (size_t)shoff + (size_t)i * shentsize;
            if (so + shentsize > d.size()) break;
            const uint8_t* sh = &d[so];
            uint32_t nmOff = rd32(sh);
            uint32_t shType = rd32(sh + 4);
            uint64_t shAddr = is64 ? rd64(sh + 16) : rd32(sh + 12);
            uint64_t shOff = is64 ? rd64(sh + 24) : rd32(sh + 16);
            uint64_t shSize = is64 ? rd64(sh + 32) : rd32(sh + 20);
            uint64_t shFlags = is64 ? rd64(sh + 8) : rd32(sh + 4);
            uint32_t shLink = rd32(sh + (is64 ? 40 : 24));
            SectionInfo si;
            si.name = (nmOff < shstr.size()) ? std::string(shstr.c_str() + nmOff) : "";
            si.vaddr = shAddr; si.vsize = shSize; si.rawoff = shOff;
            si.rawsize = (shType == 8) ? 0 : shSize;           // THANOS+ v2: SHT_NOBITS → 0 bayt (packlab)
            si.flags = (uint32_t)shFlags;
            si.peExec = (shFlags & 0x4) != 0;
            si.peWrite = (shFlags & 0x1) != 0;
            si.peUninit = (shType == 8);
            if (shOff + shSize > d.size() && shType != 8) si.truncated = true;
            if (si.name == ".symtab") hasSymtab = true;
            if (si.name == ".comment" && shOff + std::min<uint64_t>(shSize, 4096) <= d.size())
                b.elfComment = readAsciiZ(&d[shOff], (size_t)std::min<uint64_t>(shSize, 4096));
            // ---- THANOS+ v2: dinamik bölüm → DT_NEEDED (binscope/neoz) ----
            if (si.name == ".dynamic" && shType == 6 && shOff < d.size()) {
                size_t ent = is64 ? 16 : 8;
                size_t cnt = std::min<uint64_t>(shSize / ent, 64);
                // .dynstr bul
                std::string dynstr;
                for (uint16_t j = 0; j < shnum; ++j) {
                    size_t so2 = (size_t)shoff + (size_t)j * shentsize;
                    if (so2 + shentsize > d.size()) break;
                    uint32_t nm2 = rd32(&d[so2]);
                    std::string nm = (nm2 < shstr.size()) ? std::string(shstr.c_str() + nm2) : "";
                    if (nm == ".dynstr") {
                        uint64_t o2 = is64 ? rd64(&d[so2 + 24]) : rd32(&d[so2 + 16]);
                        uint64_t s2 = is64 ? rd64(&d[so2 + 32]) : rd32(&d[so2 + 20]);
                        if (o2 + s2 <= d.size()) dynstr.assign((const char*)&d[o2], (size_t)s2);
                        break;
                    }
                }
                for (size_t k = 0; k < cnt; ++k) {
                    size_t eo = (size_t)shOff + k * ent;
                    if (eo + ent > d.size()) break;
                    uint64_t tag = is64 ? rd64(&d[eo]) : rd32(&d[eo]);
                    uint64_t val = is64 ? rd64(&d[eo + 8]) : rd32(&d[eo + 4]);
                    if (!tag) break;
                    if (tag == 1 && val < dynstr.size())       // DT_NEEDED
                        b.neededLibs.push_back(std::string(dynstr.c_str() + val));
                }
            }
            b.sections.push_back(si);
        }
        b.elfStripped = !hasSymtab;                             // binscope Stripped
        for (size_t i = 0; i < b.sections.size(); ++i) {
            const auto& s = b.sections[i];
            if (b.entryRva >= s.vaddr && b.entryRva < s.vaddr + s.vsize && s.rawsize) {
                b.entryFileOff = s.rawoff + (b.entryRva - s.vaddr);
                b.entrySection = (int)i;
                break;
            }
        }
    } else if (!loads.empty()) {
        for (auto& [pOff, pVaddr, pFilesz, pFlags] : loads) {
            SectionInfo si;
            si.name = "PT_LOAD";
            si.vaddr = pVaddr; si.vsize = pFilesz; si.rawoff = pOff; si.rawsize = pFilesz;
            si.peExec = (pFlags & 1) != 0; si.peWrite = (pFlags & 2) != 0; si.peRead = (pFlags & 4) != 0;
            if (b.entryRva >= pVaddr && b.entryRva < pVaddr + pFilesz)
                b.entryFileOff = pOff + (b.entryRva - pVaddr);
            b.sections.push_back(si);
        }
    }
}

// ============================================================================
// Mach-O — THANOS+ v2: bölüm dosya-ofsetleri düzeltildi (v1 hep 0'dan okuyordu)
// ============================================================================
static void parseMachO(const Bytes& d, BinaryInfo& b, size_t base) {
    b.isMachO = true;
    uint32_t magic = rd32(&d[base]);
    bool is64 = (magic == 0xFEEDFACFu || magic == 0xCFFAEDFEu);
    b.is64 = is64;
    b.arch = "mach-o";
    size_t off = base + (is64 ? 32 : 28);
    uint32_t ncmds = rd32(&d[base + 16]);
    for (uint32_t c = 0; c < ncmds && off + 8 <= d.size(); ++c) {
        uint32_t cmd = rd32(&d[off]), sz = rd32(&d[off + 4]);
        if (!sz || off + sz > d.size()) break;
        if (cmd == (is64 ? 0x19 : 0x1)) {                          // LC_SEGMENT(_64)
            char seg[17]; memcpy(seg, &d[off + 8], 16); seg[16] = 0;
            uint32_t nsects = rd32(&d[off + (is64 ? 64 : 48)]);
            size_t sectBase = off + (is64 ? 72 : 56);
            for (uint32_t s = 0; s < nsects; ++s) {
                size_t so = sectBase + (size_t)s * (is64 ? 80 : 68);
                if (so + (is64 ? 80 : 68) > off + sz) break;
                char sn[17]; memcpy(sn, &d[so], 16); sn[16] = 0;
                SectionInfo si;
                si.name = std::string(seg) + "," + sn;
                si.vaddr = is64 ? rd64(&d[so + 32]) : rd32(&d[so + 32]);
                si.vsize = is64 ? rd64(&d[so + 40]) : rd32(&d[so + 36]);
                // v2 DÜZELTME: rawoff bölüm başlığındaki offset alanından
                si.rawoff = is64 ? rd32(&d[so + 48]) : rd32(&d[so + 40]);
                si.rawsize = std::min<uint64_t>(si.vsize, d.size() > si.rawoff ? d.size() - si.rawoff : 0);
                uint32_t fl = rd32(&d[so + (is64 ? 64 : 56)]);
                si.peExec = (fl & 0x80000000u) != 0;
                si.peWrite = (fl & 0x80000000u) && (fl & 0x1);
                b.sections.push_back(si);
            }
        }
        off += sz;
    }
}

// ============================================================================
// ayrıştırıcı girişi
// ============================================================================
void parseBinary(const std::string& path, const Bytes& data, BinaryInfo& bin) {
    bin.path = path;
    bin.data = data;
    bin.fmt = detectFormat(data);
    switch (bin.fmt) {
        case FileFormat::PE32:
        case FileFormat::PE32_PLUS:
            parsePE(data, bin);
            break;
        case FileFormat::ELF32:
        case FileFormat::ELF64:
            parseELF(data, bin);
            break;
        case FileFormat::MACHO32:
        case FileFormat::MACHO64:
            parseMachO(data, bin, 0);
            break;
        case FileFormat::MACHO_FAT: {
            uint32_t m; memcpy(&m, data.data(), 4);
            uint32_t n = (m == 0xCAFEBABEu) ? ((uint32_t)data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]) : rd32(&data[4]);
            if ((m == 0xBFBAFECAu) && n < 64) {
                for (uint32_t i = 0; i < n && 8 + i * 20 + 8 <= data.size(); ++i) {
                    uint32_t sub = rd32(&data[8 + i * 20 + 8]);
                    uint32_t sm; memcpy(&sm, &data[sub], 4);
                    if (sm == 0xFEEDFACFu || sm == 0xCFFAEDFEu || sm == 0xCEFAEDFEu || sm == 0xFEEDFACEu)
                        { parseMachO(data, bin, sub); break; }
                }
            }
            break;
        }
        default: break;
    }
}

} // namespace thanos
