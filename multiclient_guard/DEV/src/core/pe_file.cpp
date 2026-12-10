// ============================================================================
//  pe_file.cpp — MOD 3 (statik yarısı): dosyayı ÇALIŞTIRMADAN
//  "Windows yükleyicisi bellekte nasıl gösterirdi" görünümü + koruma tespiti
//  + etkisizleştirme (bypass) planı. i4MConsoleLoader'ın PEManualMapper
//  konseptinin konsol-DEV uyarlaması (harici bağımlılık yok, saf C++).
//
//  Ne yapar:
//   - DOS/NT headers, section tablosu -> VİRTUEL bellek haritası (base+VA)
//   - Import (IAT slot adresleri dahil), Export, TLS callback RVA'ları, reloc
//   - ASCII + UTF-16 string madenciliği: mutex adayları, VM izleri, anti-debug izleri
//   - Çalıştırılabilir sectionlarda byte imzaları: cpuid 0F A2, rdtsc 0F 31,
//     rdtscp, SIDT/SGDT/SLDT/STR, 'VMXh' & 0x564D5868, port 0x5658 imm,
//     INT3 blokları, GS:[60] PEB erişim kalıbı
//   - Korumalı mı? kararı + somut adresli bypass planı
// ============================================================================
#include "mg/checks.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdio>

namespace mg {

// ---------------- yardımcılar --------------------------------------------------
static bool rd16(const std::vector<uint8_t>& b, size_t off, uint16_t& out) {
    if (off + 2 > b.size()) return false;
    memcpy(&out, &b[off], 2); return true;
}
static bool rd32(const std::vector<uint8_t>& b, size_t off, uint32_t& out) {
    if (off + 4 > b.size()) return false;
    memcpy(&out, &b[off], 4); return true;
}
static bool rd64(const std::vector<uint8_t>& b, size_t off, uint64_t& out) {
    if (off + 8 > b.size()) return false;
    memcpy(&out, &b[off], 8); return true;
}
static std::string cstrAt(const std::vector<uint8_t>& b, size_t off, size_t cap = 256) {
    std::string s;
    for (size_t i = off; i < b.size() && s.size() < cap; i++) {
        if (b[i] == 0) break;
        s.push_back((char)b[i]);
    }
    return s;
}

PEInfo parsePE(const std::string& path) {
    PEInfo pe;
    pe.file = path;
    std::ifstream f(path, std::ios::binary);
    if (!f) return pe;
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (b.size() < 0x100) return pe;

    uint16_t mz; rd16(b, 0, mz);
    if (mz != 0x5A4D) return pe;
    uint32_t peOff; rd32(b, 0x3C, peOff);
    if (peOff + 24 > b.size() || memcmp(&b[peOff], "PE\0\0", 4) != 0) return pe;

    size_t coff = peOff + 4;
    uint16_t machine, nsec, szOpt, chars;
    rd16(b, coff, machine); rd16(b, coff + 2, nsec);
    rd16(b, coff + 16, szOpt); rd16(b, coff + 18, chars);
    pe.machine = machine;
    pe.isDll = (chars & 0x2000) != 0;

    size_t opt = coff + 20;
    uint16_t magic; rd16(b, opt, magic);
    pe.is64 = (magic == 0x20B);
    size_t entryOff = opt + 16, imageBaseOff = opt + 24, sizeImageOff = opt + 56,
           sizeHeadersOff = opt + 60, checksumOff = opt + 64, subsysOff = opt + 68,
           dllCharsOff = opt + 70, numDirsOff = opt + 108, dirsOff = opt + 112;
    if (!pe.is64) {  // PE32: base 28, sizes 56/60, dirs 96
        imageBaseOff = opt + 28; dirsOff = opt + 96;
        // diğer ofsetler aynı kalır
    }
    uint32_t entry; rd32(b, entryOff, entry); pe.entryRva = entry;
    uint64_t ib;
    if (pe.is64) rd64(b, imageBaseOff, ib); else { uint32_t lo = 0; rd32(b, imageBaseOff, lo); ib = lo; }
    pe.imageBase = ib;
    uint32_t soi, soh; rd32(b, sizeImageOff, soi); rd32(b, sizeHeadersOff, soh);
    pe.sizeOfImage = soi; pe.sizeOfHeaders = soh;
    { uint32_t ck = 0; rd32(b, checksumOff, ck); pe.checksum = ck; }
    uint16_t subs; rd16(b, subsysOff, subs); pe.subsystem = subs;
    uint16_t dc; rd16(b, dllCharsOff, dc); pe.dllChars = dc;

    // ---- data dizinleri ----
    struct Dir { uint32_t va, sz; } dirs[16]{};
    for (int i = 0; i < 16; i++) {
        rd32(b, dirsOff + i * 8, dirs[i].va);
        rd32(b, dirsOff + i * 8 + 4, dirs[i].sz);
    }

    // ---- section tablosu ----
    size_t secTab = opt + szOpt;
    auto rvaToOff = [&](uint32_t rva) -> size_t {
        for (auto& s : pe.sections) {
            uint32_t sva = (uint32_t)s.va, svs = (uint32_t)std::max<uint64_t>(s.vsize, s.rawSize);
            if (rva >= sva && rva < sva + svs) {
                size_t o = rva - sva + s.rawPtr;
                if (o < b.size()) return o;
            }
        }
        if (rva < pe.sizeOfHeaders) return rva;
        return (size_t)-1;
    };
    for (int i = 0; i < nsec && secTab + i * 40 + 40 <= b.size(); i++) {
        size_t so = secTab + i * 40;
        PESection s;
        char nm[9] = {0}; memcpy(nm, &b[so], 8); s.name = nm;
        uint32_t vs, va, rs, rp, ch;
        rd32(b, so + 8, vs); rd32(b, so + 12, va);
        rd32(b, so + 16, rs); rd32(b, so + 20, rp);
        rd32(b, so + 36, ch);
        s.vsize = vs; s.va = va; s.rawSize = rs; s.rawPtr = rp; s.chars = ch;
        s.perms = std::string((ch & 0x40000000) ? "R" : "-") +
                  ((ch & 0x80000000) ? "W" : "-") + ((ch & 0x20000000) ? "X" : "-");
        pe.sections.push_back(s);
    }

    // ---- IMPORT çözümü ----
    if (dirs[1].va) {
        size_t io = rvaToOff(dirs[1].va);
        for (int d = 0; io != (size_t)-1 && d < 64; d++) {
            size_t doff = io + d * 20;
            uint32_t oft, t, nameRva;
            rd32(b, doff, oft); rd32(b, doff + 16, t); rd32(b, doff + 12, nameRva);
            if (!oft && !t && !nameRva) break;
            size_t no = rvaToOff(nameRva);
            PEImport imp;
            imp.dll = (no != (size_t)-1) ? cstrAt(b, no) : ("?rva" + std::to_string(nameRva));
            size_t to = rvaToOff(oft ? oft : t);
            if (to == (size_t)-1) { pe.imports.push_back(imp); continue; }
            for (int k = 0; k < 512; k++) {
                uint64_t slotRva = t + (uint64_t)k * (pe.is64 ? 8 : 4);  // IAT (FirstThunk) slotu — cagrilar buradan gecer
                uint64_t th = 0;
                if (pe.is64) rd64(b, to + k * 8, th); else { uint32_t lo = 0; rd32(b, to + k * 4, lo); th = lo; }
                if (!th) break;
                if (pe.is64 && (th >> 63)) { imp.funcs.push_back("#" + std::to_string(th & 0xFFFF)); imp.iatSlots.push_back(slotRva); continue; }
                if (!pe.is64 && (th >> 31)) { imp.funcs.push_back("#" + std::to_string(th & 0xFFFF)); imp.iatSlots.push_back(slotRva); continue; }
                size_t fo = rvaToOff((uint32_t)th);
                if (fo != (size_t)-1 && fo + 2 < b.size()) imp.funcs.push_back(cstrAt(b, fo + 2, 128));
                imp.iatSlots.push_back(slotRva);
            }
            pe.imports.push_back(imp);
        }
    }

    // ---- EXPORT ----
    if (dirs[0].va) {
        size_t eo = rvaToOff(dirs[0].va);
        if (eo != (size_t)-1) {
            uint32_t nNames; rd32(b, eo + 24, nNames);
            uint32_t namesRva; rd32(b, eo + 32, namesRva);
            size_t no = rvaToOff(namesRva);
            for (uint32_t i = 0; i < nNames && i < 64 && no != (size_t)-1; i++) {
                uint32_t r; rd32(b, no + i * 4, r);
                size_t o = rvaToOff(r);
                if (o != (size_t)-1) pe.exports.push_back(cstrAt(b, o));
            }
        }
    }

    // ---- TLS callback'ler (ÇALIŞTIRILMAZ — sadece rapor) ----
    if (dirs[9].va) {
        size_t to = rvaToOff(dirs[9].va);
        if (to != (size_t)-1) {
            uint32_t cbRva; rd32(b, to + 24, cbRva);
            size_t cbo = rvaToOff(cbRva);
            for (int i = 0; cbo != (size_t)-1 && i < 32; i++) {
                uint64_t cb = 0;
                if (pe.is64) rd64(b, cbo + i * 8, cb); else { uint32_t lo = 0; rd32(b, cbo + i * 4, lo); cb = lo; }
                if (!cb) break;
                pe.tlsCallbacks.push_back(cb & (pe.is64 ? 0xFFFFFFFFFFFFULL : 0xFFFFFFFFULL));
            }
        }
    }

    // ---- relocations sayısı ----
    if (dirs[5].va) {
        size_t ro = rvaToOff(dirs[5].va);
        if (ro != (size_t)-1) {
            size_t end = ro + dirs[5].sz;
            while (ro + 8 <= end && ro < b.size()) {
                uint32_t pg, blkSz; rd32(b, ro, pg); rd32(b, ro + 4, blkSz);
                if (blkSz < 8) break;
                pe.relocCount += (blkSz - 8) / 2;
                ro += blkSz;
            }
        }
    }

    // ---- string madenciliği (ASCII + UTF-16) ----
    auto interesting = [&](const std::string& s) -> int {  // 0=hayır 1=mutex 2=vm 3=ad
        if (s.find("Global\\") != std::string::npos || s.find("Local\\") != std::string::npos) return 1;
        if (s.size() >= 36) {
            int hex = 0;
            for (char c : s) if (isxdigit((unsigned char)c) || c == '-') hex++;
            if (hex >= 34) return 1;
        }
        if (containsI(s, "mutex") || containsI(s, "single instance") ||
            containsI(s, "already running") || containsI(s, "instance"))
            return 1;
        if (containsI(s, "VMXh") || containsI(s, "VMware") || containsI(s, "VirtualBox") ||
            containsI(s, "Microsoft Hv") || containsI(s, "KVMKVMKVM") || containsI(s, "XenVMM") ||
            containsI(s, "TCGTCGTCGTCG") || containsI(s, "VBoxVBox") ||
            containsI(s, "SystemBiosVersion") || containsI(s, "HARDWARE\\DESCRIPTION") ||
            containsI(s, "VMware Tools") || containsI(s, "vmtoolsd"))
            return 2;
        if (containsI(s, "IsDebuggerPresent") || containsI(s, "BeingDebugged") ||
            containsI(s, "NtQueryInformationProcess") || containsI(s, "HideFromDebugger"))
            return 3;
        return 0;
    };
    for (size_t i = 0; i < b.size(); i++) {
        std::string s;
        size_t j = i;
        while (j < b.size() && (isprint(b[j])) && b[j] != 0) s.push_back((char)b[j]), j++;
        if (s.size() >= 6 && s.size() <= 128) {
            int k = interesting(s);
            if (k == 1) { pe.findings.push_back({"mutex-candidate", s, i, "string offset"}); }
            else if (k == 2) { pe.findings.push_back({"vm", s, i, "VM tespit stringi"}); }
            else if (k == 3) { pe.findings.push_back({"anti-debug", s, i, "anti-debug stringi"}); }
            else if (pe.stringsA.size() < 60) pe.stringsA.push_back(s);
        }
        if (j > i) i = j;
        // UTF-16
        if (i + 1 < b.size() && b[i] != 0 && b[i + 1] == 0 && b[i] > 0x20) {
            std::string w;
            size_t k2 = i;
            while (k2 + 1 < b.size() && b[k2] != 0 && b[k2] > 0x1F && b[k2] < 0x7F && b[k2 + 1] == 0)
                w.push_back((char)b[k2]), k2 += 2;
            if (w.size() >= 6 && w.size() <= 128) {
                int kk = interesting(w);
                if (kk == 1) pe.findings.push_back({"mutex-candidate", w, i, "UTF-16 string"});
                else if (kk == 2) pe.findings.push_back({"vm", w, i, "UTF-16 VM stringi"});
                else if (pe.stringsW.size() < 40) pe.stringsW.push_back(w);
                if (k2 > i) { }  // ilerleme i döngüde
            }
        }
    }

    // ---- çalıştırılabilir sectionlarda byte imzaları ----
    int disOpaque = 0, disJmpNext = 0, disChain = 0, disDynCall = 0, disUd2 = 0;
    auto scanBytes = [&](const PESection& s, const char* name, const std::vector<uint8_t>& pat, size_t lim) {
        size_t base = s.rawPtr, end = s.rawPtr + s.rawSize;
        if (end > b.size()) end = b.size();
        int n = 0;
        for (size_t o = base; o + pat.size() <= end && n < (int)lim; o++) {
            if (memcmp(&b[o], pat.data(), pat.size()) == 0) {
                uint32_t rva = (uint32_t)s.va + (uint32_t)(o - base);
                pe.findings.push_back({name, hexs(&pat[0], pat.size()), rva,
                                        s.name + " +" + std::to_string(o - base)});
                n++;
                o += pat.size();
            }
        }
    };
    for (auto& s : pe.sections) {
        if (!(s.chars & 0x20000000)) continue;  // sadece X
        scanBytes(s, "opcode:cpuid", {0x0F, 0xA2}, 6);
        scanBytes(s, "opcode:rdtsc", {0x0F, 0x31}, 6);
        scanBytes(s, "opcode:rdtscp", {0x0F, 0x01, 0xF9}, 4);
        scanBytes(s, "vmmagic:VMXh(dword)", {0x68, 0x58, 0x4D, 0x56}, 4);
        scanBytes(s, "vmport:0x5658imm", {0xBA, 0x58, 0x56}, 4);          // mov dx/edx, 5658h
        scanBytes(s, "vmport:0x5658imm32", {0xB8, 0x58, 0x56, 0x00, 0x00}, 4);  // mov eax,5658h
        scanBytes(s, "peb:gs60", {0x65, 0x48, 0x8B, 0x04, 0x25, 0x60, 0x00, 0x00, 0x00}, 4);
        // ---- anti_disasm tuzaklari (al-khaser/MNS-System madenciligi) ----
        scanBytes(s, "anti_disasm:opaque-jz/jnz", {0x74, 0x02, 0x75, 0x02}, 6);  // her-zaman-gerçek dal
        scanBytes(s, "anti_disasm:jmp-self", {0xEB, 0xFE}, 4);                    // sonsuz dongu (kilit)
        scanBytes(s, "anti_disasm:jmp-short-chain", {0xEB, 0x02, 0xEB, 0x02}, 4); // parça-parça zıplama
        // SIDT/SGDT/SLDT/STR: 0F 01/0F 00 + modrm(reg alanı 0 veya 1)
        size_t base = s.rawPtr, end = s.rawPtr + s.rawSize;
        if (end > b.size()) end = b.size();
        for (size_t o = base; o + 3 <= end; o++) {
            if (b[o] == 0x0F && (b[o + 1] == 0x01 || b[o + 1] == 0x00)) {
                uint8_t m = b[o + 2];
                if (m < 0xC0) {  // bellek operandı
                    uint8_t reg = (m >> 3) & 7;
                    if (b[o + 1] == 0x01 && (reg == 0 || reg == 1)) {
                        uint32_t rva = (uint32_t)s.va + (uint32_t)(o - base);
                        pe.findings.push_back({"opcode:SGDT/SIDT", "0F 01 m", rva, s.name});
                        o += 3;
                    } else if (b[o + 1] == 0x00 && (reg == 0 || reg == 1)) {
                        uint32_t rva = (uint32_t)s.va + (uint32_t)(o - base);
                        pe.findings.push_back({"opcode:SLDT/STR", "0F 00 m", rva, s.name});
                        o += 3;
                    }
                }
            }
        }
        // INT3 blokları (2+ ardışık 0xCC)
        int run = 0;
        for (size_t o = base; o < end; o++) {
            if (b[o] == 0xCC) run++;
            else {
                if (run >= 3) {
                    uint32_t rva = (uint32_t)s.va + (uint32_t)(o - base - run);
                    pe.findings.push_back({"opcode:int3-sled", std::to_string(run) + "x 0xCC", rva, s.name});
                }
                run = 0;
            }
        }
        // ---- anti-disasm derin tarama (disasm_guard.cpp — oturum-10) ----
        // opak önerme + junk, EB 00/EB FE, E8/E9 zincir, call reg yoğunluğu, UD2
        if (end > base && end - base > 8) {
            AntiDisasmCounts adc = scanAntiDisasmBytes(b.data() + base, end - base);
            disOpaque += adc.opaque; disJmpNext += adc.jumpNext; disChain += adc.jumpChain;
            disDynCall += adc.dynCall; disUd2 += adc.ud2;
            for (size_t k = 0; k < adc.sampleRvas.size() && k < 3; k++) {
                uint32_t rva = (uint32_t)s.va + (uint32_t)adc.sampleRvas[k];
                pe.findings.push_back({"anti_disasm:deep", "opaque/jnext/chain", rva,
                                        s.name + " +" + std::to_string(adc.sampleRvas[k])});
            }
        }
    }

    pe.valid = true;
    pe.disasmOpaque = disOpaque; pe.disasmJmpNext = disJmpNext; pe.disasmChain = disChain;
    pe.disasmDynCall = disDynCall; pe.disasmUd2 = disUd2;
    return pe;
}

// ---------------- rapor: bellek haritası ("açmadan bellek nasıl görünürdü") ------
void printMemoryMap(const PEInfo& pe) {
    printf("\n  --- BELLEK ONIZLEMESI (Windows yukleyici gibi; kod CALISTIRILMAZ) ---\n");
    printf("  Goruntu tabani : 0x%llX  (%s)\n", (unsigned long long)pe.imageBase,
           pe.isDll ? "DLL" : "EXE");
    printf("  Giris noktasi  : 0x%llX  (VA 0x%llX)\n",
           (unsigned long long)pe.entryRva,
           (unsigned long long)(pe.imageBase + pe.entryRva));
    printf("  %-10s %-14s %-12s %-12s %-6s %s\n", "Section", "VA (base+)", "VSize", "Raw", "Perm", "Harita");
    printf("  %-10s 0x%04llX        %-12u %-12s %-6s %s\n", "[headers]",
           (unsigned long long)0, (unsigned)pe.sizeOfHeaders, "-", "R",
           "DOS+NT+section basliklari");
    for (auto& s : pe.sections) {
        printf("  %-10s 0x%04llX        %-12llu %-12llu %-6s raw(0x%llX)->VA(0x%llX)\n",
               s.name.c_str(), (unsigned long long)s.va,
               (unsigned long long)s.vsize, (unsigned long long)s.rawSize,
               s.perms.c_str(), (unsigned long long)s.rawPtr,
               (unsigned long long)(pe.imageBase + s.va));
    }
    if (!pe.tlsCallbacks.empty()) {
        printf("  TLS callback'ler (CALISTIRILMAZ, tespit amacli):\n");
        for (auto c : pe.tlsCallbacks)
            printf("    - VA 0x%llX\n", (unsigned long long)(pe.imageBase + c));
    }
}

// ---------------- metrik dökümü -------------------------------------------------
void reportPE(Registry& reg, const PEInfo& pe) {
    if (!pe.valid) {
        reg.add("PE.VALID", "PE dogrulamasi", "pe", 0, St::Err, "gecersiz PE");
        return;
    }
    reg.add("PE.MACHINE", "Makine tipi", "pe", 0, St::Ok,
            pe.machine == 0x8664 ? "x64" : (pe.machine == 0x14C ? "x86" : hex64(pe.machine)));
    reg.add("PE.TYPE", "Tur", "pe", 0, St::Ok, pe.isDll ? "DLL" : "EXE");
    reg.add("PE.ENTRY", "Giris RVA", "pe", 0, St::Ok, hex64(pe.entryRva));
    reg.add("PE.IMAGEBASE", "ImageBase", "pe", 0, St::Ok, hex64(pe.imageBase));
    reg.add("PE.SUBSYSTEM", "Alt sistem", "pe", 0, St::Ok, std::to_string(pe.subsystem));
    reg.add("PE.DLLCHARS", "DllCharacteristics", "pe", 0, St::Ok, hex64(pe.dllChars),
            "0x40=DYNAMIC_BASE(ASLR) 0x4000=CFG 0x20=NX");
    reg.add("PE.SECTIONS", "Section sayisi", "pe", 0, St::Ok, std::to_string(pe.sections.size()));
    reg.add("PE.RELOC", "Relocation sayisi", "pe", 0, St::Ok, std::to_string(pe.relocCount));
    reg.add("PE.EXPORTS", "Export sayisi", "pe", 0, St::Ok, std::to_string(pe.exports.size()));
    reg.add("PE.TLS.CALLBACKS", "TLS callback sayisi", "pe", 8,
            pe.tlsCallbacks.empty() ? St::Miss : St::Hit,
            std::to_string(pe.tlsCallbacks.size()),
            "TLS callback'ler koruma/anti-debug gizleme noktalaridir");

    int mutexImp = 0, dbgImp = 0;
    std::string mutexDlls;
    for (auto& im : pe.imports) {
        for (auto& fn : im.funcs) {
            if (containsI(fn, "CreateMutex") || containsI(fn, "OpenMutex")) mutexImp++;
            if (containsI(fn, "IsDebuggerPresent") || containsI(fn, "CheckRemoteDebugger")) dbgImp++;
            if (containsI(fn, "FindWindow")) dbgImp++;
        }
    }
    reg.add("PE.IAT.CREATEMUTEX", "IAT: CreateMutex/OpenMutex importu", "pe", 25,
            mutexImp ? St::Hit : St::Miss, std::to_string(mutexImp),
            mutexImp ? "multiclient koruma kaniti (tek-ornek kilidi)" : "-");
    reg.add("PE.IAT.ANTI_DEBUG", "IAT: anti-debug/FindWindow importlari", "pe", 10,
            dbgImp ? St::Hit : St::Miss, std::to_string(dbgImp));

    int vmF = 0, adF = 0, mcF = 0;
    for (auto& f : pe.findings) {
        if (f.kind == "vm" || f.kind.rfind("opcode", 0) == 0 || f.kind.rfind("vm", 0) == 0) vmF++;
        if (f.kind == "anti-debug") adF++;
        if (f.kind == "mutex-candidate") mcF++;
    }
    reg.add("PE.VM_TRACES", "VM tespit izleri (string+opcode)", "pe", 20,
            vmF ? St::Hit : St::Miss, std::to_string(vmF),
            "cpuid/rdtsc/SIDT/VMXh/0x5658 imzalarina dosya ici adresler");
    reg.add("PE.ANTIDEBUG_TRACES", "Anti-debug izleri", "pe", 10, adF ? St::Hit : St::Miss,
            std::to_string(adF));
    reg.add("PE.MUTEX_CANDIDATES", "Mutex adi adaylari", "pe", 22,
            mcF ? St::Hit : St::Miss, std::to_string(mcF));

    // ---- anti-disasm derin tarama metrikleri (disasm_guard — oturum-10) ----
    reg.add("PE.DISASM.OPAQUE", "Opak koşul önermesi (xor+jcc+çöp bayt)", "pe", 8,
            pe.disasmOpaque ? St::Hit : St::Miss, std::to_string(pe.disasmOpaque),
            "doğrusal disassembler desync tuzağı (al-khaser AntiDisassm)");
    reg.add("PE.DISASM.JMPNEXT", "EB 00 / EB FE desync baytları", "pe", 8,
            pe.disasmJmpNext ? St::Hit : St::Miss, std::to_string(pe.disasmJmpNext));
    reg.add("PE.DISASM.CHAIN", "E8/E9 zincir (chunk-chain obfuscation)", "pe", 6,
            pe.disasmChain ? St::Hit : St::Miss, std::to_string(pe.disasmChain));
    reg.add("PE.DISASM.DYNCALL", "call reg dinamik hedef yoğunluğu", "pe", 0, St::Info,
            std::to_string(pe.disasmDynCall), "obfuscasyon göstergesi");
    reg.add("PE.DISASM.UD2", "UD2 tuzak sayısı", "pe", 6,
            pe.disasmUd2 ? St::Hit : St::Miss, std::to_string(pe.disasmUd2));

    for (size_t i = 0; i < std::min<size_t>(pe.findings.size(), 14); i++) {
        auto& f = pe.findings[i];
        reg.add("PE.FIND[" + std::to_string(i) + "]", f.kind, "pe", 2, St::Hit,
                f.value + " @RVA " + hex64(f.rva), f.detail);
    }

    int protection = (mutexImp ? 25 : 0) + (mcF ? 22 : 0) + (pe.tlsCallbacks.size() ? 8 : 0) +
                     (vmF ? 20 : 0) + (dbgImp ? 10 : 0);
    bool guarded = protection >= 20;
    reg.add("PE.VERDICT", "MULTICLIENT KORUMASI TESPITI", "pe", 0, St::Info,
            guarded ? "KORUMALI — kanitlar yukarida" : "belirgin koruma yok",
            "skor=" + std::to_string(protection));
}

// ---------------- bypass planı (somut adresli) ----------------------------------
std::string bypassPlan(const PEInfo& pe) {
    std::ostringstream o;
    o << "\n  === MULTICLIENT KORUMASINI ETKİSİZLEŞTİRME PLANI (dosya acilmadan) ===\n";
    if (!pe.valid) { o << "  gecersiz PE — plan yok\n"; return o.str(); }
    int step = 0;

    // 1) IAT slotları
    for (auto& im : pe.imports) {
        for (auto& fn : im.funcs) {
            if (containsI(fn, "CreateMutex") || containsI(fn, "OpenMutex")) {
                // IAT VA hesabı: descriptor'da tutulmadi — thunk RVA'yi import dizisinden
                // bulamiyoruz (parsePE'de saklanmadi) — bu yuzden dll+fonksiyon duzeyinde
                // adres formulu veriyoruz:
                o << "  [" << ++step << "] " << im.dll << "!" << fn
                  << " — IAT slot VA = ImageBase + " << im.dll << " thunk dizisi + indeks*8\n";
                o << "       Ne yapilmali: IAT girisini, her cagrida YENI handle donen ve\n"
                  << "       GetLastError=0 birakan bir stub'a yonlendir (ERROR_ALREADY_EXISTS olusmaz).\n";
                o << "       Alternatif: mod-3 --emu ile Unicorn uzerinde ayni stub koşturulur.\n";
            }
        }
    }
    // 2) mutex adı adayları
    for (auto& f : pe.findings) {
        if (f.kind == "mutex-candidate") {
            o << "  [" << ++step << "] Mutex adayi bulundu: \"" << f.value << "\" @file-offset "
              << hex64(f.rva) << "\n";
            o << "       Koruma akisi genelde: CreateMutex -> GetLastError==ALREADY_EXISTS -> exit.\n";
            o << "       Karsi önlem: (a) IAT hook (yukaridaki stub) en saglam;\n"
              << "       (b) karsilastirma dallanmasinin kosul baytini ters cevir;\n"
              << "       (c) --emu bypass modunda Unicorn'a ayni akisi koşturup dogrula.\n";
            break;
        }
    }
    // 3) VM tespit kodları
    for (auto& f : pe.findings) {
        if (f.kind.rfind("opcode", 0) == 0 || f.kind.rfind("vm", 0) == 0) {
            o << "  [" << ++step << "] VM tespit komutu " << f.value << " @RVA " << hex64(f.rva)
              << " (" << f.detail << ")\n";
            o << "       Koruma burada sanal makineyi tespit edip cikabilir: kosul dallanmasini\n"
              << "       ters cevir veya komutu 90 90 (NOP) ile sustur — VA 0x"
              << std::hex << (pe.imageBase + f.rva) << std::dec << "\n";
            break;
        }
    }
    // 4) TLS callback
    if (!pe.tlsCallbacks.empty()) {
        o << "  [" << ++step << "] TLS callback RVA " << hex64(pe.tlsCallbacks[0])
          << " — process baslamadan once KOSAR; koruma/anti-debug burada gizlenir.\n"
          << "       Karsi önlem: callback tablosunu sifirla veya 0x90'a cek (plan dosyada).\n";
    }
    // 4b) PEB bayrakları — peb_patch ailesi (P6_bypass madenciliği: 12 repo)
    {
        int dbgImpLocal = 0;
        for (auto& im : pe.imports)
            for (auto& fn : im.funcs)
                if (containsI(fn, "IsDebuggerPresent") || containsI(fn, "CheckRemoteDebugger") ||
                    containsI(fn, "FindWindow")) dbgImpLocal++;
        if (dbgImpLocal) {
            o << "  [" << ++step << "] PEB bayrak paketi: BeingDebugged + NtGlobalFlag + ProcessHeap "
              << "ForceFlags\n"
              << "       Hedef anti-debug kullanıyorsa (importlar: IsDebuggerPresent/CRDP): "
              << "bypass için\n"
              << "       hedefin PEB'ine yaz (WriteProcessMemory): BeingDebugged=0 (0x2 offset),\n"
              << "       NtGlobalFlag=0 (0xBC), heap ForceFlags düzelt — mod-3 --emu zaten "
              << "TEB/PEB'yi\n"
              << "       kurar (unicorn_preview: BeingDebugged=0 raporlar).\n";
        }
    }
    // 5) anti-disasm / obfuscasyon uyarısı (disasm_guard — oturum-10)
    if (pe.disasmOpaque + pe.disasmJmpNext + pe.disasmChain > 0) {
        o << "  [" << ++step << "] OBFUSKASYON TESPITI: anti-disasm izleri "
          << "(opak=" << pe.disasmOpaque << " jnext=" << pe.disasmJmpNext
          << " chain=" << pe.disasmChain << ")\n"
          << "       Dogrusal (linear) disassembler sonuclarina guvenilmez — opcode'lar\n"
          << "       yanlis cozulur. Karsi önlem: (a) recursive-descent/semantic disasm kullan;\n"
          << "       (b) emulasyonla koş (mod-3 --emu) — emu opak önermeleri gercek degerlerle\n"
          << "       çözüp dallanmayi dogru isler; (c) chunk zincirlerini takip edip blok başlarını\n"
          << "       işaretle.\n";
    }
    // 6) Unicorn doğrulama
    o << "  [" << ++step << "] Dogrulama: mcg --mode 3 --file <hedef> --emu --bypass\n"
      << "       (Unicorn: section'lar bellege map edilir, import stub'lari semantik taklit eder,\n"
      << "        CreateMutexW 'zaten var' yerine 'yeni handle' doner — koruma etkisiz gorunumu.)\n";
    if (step == 1) o << "  (belirgin koruma kaniti bulunamadi — plan genel hatlarinda)\n";
    return o.str();
}

}  // namespace mg
