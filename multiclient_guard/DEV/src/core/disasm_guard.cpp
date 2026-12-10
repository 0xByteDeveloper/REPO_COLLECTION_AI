// ============================================================================
//  disasm_guard.cpp — ANTI-DISASSEMBLY / OBFUSCATION TARAMASI (oturum-10)
//  Aile: anti_disasm (algorithm_snippets.md madenciliği — al-khaser
//  AntiDisassm.cpp, MNS-System, keyauth obfuscation modülleri).
//  Algoritmalar:
//    1) Opak koşul önermesi — "xor reg,reg; jz rel8" çifti; atlanan çöplükte
//       E8/E9/EB/CC/0F0B gibi sahte emir baytları = doğrusal disassembler
//       desync tuzağı (al-khaser AntiDisassm.cpp: XOR RAX,RAX; JZ +6; _emit 0xE8)
//    2) EB 00 (jmp +0) / EB FE (jmp self) — klasik desync/kilit baytları
//    3) E8/E9 zincir — hedefi ≤0x40 ileride ve hedefte yine çağrı/jmp var
//       (chunk-chain obfuscation imzası)
//    4) Dinamik çağrı hedefi — call reg (FF /2, modrm reg alanı) sayımı
//    5) UD2 (0F 0B) tuzak sayısı
//  Mod 1: kendi imajımızın .text bölümünü tarar (Windows: PE section;
//  Windows dışı: /proc/self/exe ELF .text — GERÇEK baytlar, sim değil).
//  Mod 3: pe_file.cpp bu tarayıcıyı hedefin X sectionlarında çalıştırır.
// ============================================================================
#include "mg/checks.h"
#include <cstdint>
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#else
#include <sys/stat.h>
#endif

namespace mg {

AntiDisasmCounts scanAntiDisasmBytes(const uint8_t* p, size_t n) {
    AntiDisasmCounts c;
    c.opaque = c.jumpNext = c.jumpChain = c.dynCall = c.ud2 = 0;
    for (size_t i = 0; i + 8 < n; i++) {
        const uint8_t* b = p + i;
        // 1) opak önerme: xor reg,reg (31/33, modrm mod=11) + jcc rel8 kısa
        if ((b[0] == 0x31 || b[0] == 0x33) && (b[1] & 0xC0) == 0xC0 &&
            (b[2] == 0x74 || b[2] == 0x75) && b[3] >= 0x01 && b[3] <= 0x10) {
            size_t after = i + 4;                    // jcc sonu
            size_t target = after + (int8_t)b[3];    // gerçek dal hedefi
            if (target > after && target < after + 16 && target < n) {
                for (size_t j = after; j < target; j++) {
                    uint8_t jb = p[j];
                    bool junkOpcode = jb == 0xE8 || jb == 0xE9 || jb == 0xEB || jb == 0xCC ||
                                      (jb == 0x0F && j + 1 < target && p[j + 1] == 0x0B);
                    if (junkOpcode) {
                        c.opaque++;
                        if (c.sampleRvas.size() < 8) c.sampleRvas.push_back((uint64_t)i);
                        break;
                    }
                }
            }
        }
        // 2) EB 00 / EB FE
        if (b[0] == 0xEB && (b[1] == 0x00 || b[1] == 0xFE)) {
            c.jumpNext++;
            if (c.sampleRvas.size() < 8) c.sampleRvas.push_back((uint64_t)i);
        }
        // 3) E8/E9 zinciri: rel32 hedefi yakın ileride ve orada yine çağrı/jmp
        if (b[0] == 0xE8 || b[0] == 0xE9) {
            int32_t rel = (int32_t)(uint32_t)b[1] | ((uint32_t)b[2] << 8) |
                          ((uint32_t)b[3] << 16) | ((uint32_t)b[4] << 24);
            size_t target = i + 5 + (size_t)rel;
            if (target > i && target < i + 0x40 && target + 1 < n) {
                uint8_t t0 = p[target];
                if (t0 == 0xE8 || t0 == 0xE9 || t0 == 0xEB) {
                    c.jumpChain++;
                    if (c.sampleRvas.size() < 8) c.sampleRvas.push_back((uint64_t)i);
                }
            }
        }
        // 4) call reg — FF /2 modrm mod=11 (FF D0..FF D7)
        if (b[0] == 0xFF && (b[1] & 0xF8) == 0xD0) c.dynCall++;
        // 5) UD2
        if (b[0] == 0x0F && b[1] == 0x0B) c.ud2++;
    }
    return c;
}

#ifndef _WIN32
// ---- Linux: /proc/self/exe ELF64 .text bölümünü oku (gerçek kendi kodumuz)
static bool readElfText(std::vector<uint8_t>& out, size_t& vaddr) {
    FILE* f = fopen("/proc/self/exe", "rb");
    if (!f) return false;
    uint8_t ehdr[64];
    if (fread(ehdr, 1, 64, f) != 64 || memcmp(ehdr, "\x7f""ELF", 4) != 0) { fclose(f); return false; }
    uint64_t shoff = *(uint64_t*)(ehdr + 0x28);
    uint16_t shentsz = *(uint16_t*)(ehdr + 0x3A);
    uint16_t shnum = *(uint16_t*)(ehdr + 0x3C);
    uint16_t shstrndx = *(uint16_t*)(ehdr + 0x3E);
    if (!shoff || !shnum || shentsz != 64) { fclose(f); return false; }
    // shstrtab
    fseek(f, (long)(shoff + (uint64_t)shstrndx * 64), SEEK_SET);
    uint8_t shs[64];
    if (fread(shs, 1, 64, f) != 64) { fclose(f); return false; }
    uint64_t stroff = *(uint64_t*)(shs + 0x18);
    uint64_t strsz = *(uint64_t*)(shs + 0x20);
    std::vector<uint8_t> strtab(strsz ? strsz : 1);
    fseek(f, (long)stroff, SEEK_SET);
    if (strsz && fread(strtab.data(), 1, strsz, f) != strsz) { fclose(f); return false; }
    // section'ları gez, ".text" bul
    for (uint16_t i = 0; i < shnum; i++) {
        fseek(f, (long)(shoff + (uint64_t)i * 64), SEEK_SET);
        if (fread(shs, 1, 64, f) != 64) break;
        uint32_t nameoff = *(uint32_t*)shs;
        if (nameoff + 6 < strsz && memcmp(strtab.data() + nameoff, ".text", 5) == 0 &&
            strtab[nameoff + 5] == 0) {
            uint64_t off = *(uint64_t*)(shs + 0x18);
            uint64_t sz = *(uint64_t*)(shs + 0x20);
            vaddr = *(uint64_t*)(shs + 0x10);
            if (sz > 4 * 1024 * 1024) sz = 4 * 1024 * 1024;
            out.resize((size_t)sz);
            fseek(f, (long)off, SEEK_SET);
            size_t got = fread(out.data(), 1, (size_t)sz, f);
            out.resize(got);
            fclose(f);
            return got > 0;
        }
    }
    fclose(f);
    return false;
}
#endif

DisasmVerdict scanSelfAntiDisasm(Registry& reg) {
    DisasmVerdict d;
    d.opaque = d.jumpNext = d.jumpChain = d.dynCall = d.ud2 = 0;
    d.hits = d.total = 0;
    d.obfuscated = false;

    std::vector<uint8_t> text;
    size_t vaddr = 0;
    bool real = false;
#ifdef _WIN32
    // kendi PE imajının .text'i
    HMODULE h = GetModuleHandleW(nullptr);
    if (h) {
        uint8_t* base = (uint8_t*)h;
        auto dos = (IMAGE_DOS_HEADER*)base;
        if (dos->e_magic == IMAGE_DOS_SIGNATURE) {
            auto nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
            auto sec = IMAGE_FIRST_SECTION(nt);
            for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
                if (memcmp(sec->Name, ".text", 5) == 0 || (sec->Characteristics & 0x20000000)) {
                    text.assign(base + sec->VirtualAddress, base + sec->VirtualAddress + sec->Misc.VirtualSize);
                    vaddr = sec->VirtualAddress;
                    real = true;
                    break;
                }
            }
        }
    }
#else
    real = readElfText(text, vaddr);
#endif

    if (real && !text.empty()) {
        AntiDisasmCounts c = scanAntiDisasmBytes(text.data(), text.size());
        d.opaque = c.opaque; d.jumpNext = c.jumpNext; d.jumpChain = c.jumpChain;
        d.dynCall = c.dynCall; d.ud2 = c.ud2;
        char ev[96];
        snprintf(ev, sizeof ev, "text=%zuB opaque=%d jnext=%d chain=%d dyncall=%d ud2=%d",
                 text.size(), c.opaque, c.jumpNext, c.jumpChain, c.dynCall, c.ud2);
        reg.add("DISASM.SELF.SCAN", "Kendi .text anti-disasm taramasi", "dis", 0, St::Info, ev,
                real && vaddr ? "PE .text" : "ELF .text gercek baytlar");
        reg.add("DISASM.SELF.OPAQUE", "Opak koşul önermesi (xor+jcc+junk)", "dis",
                6, c.opaque ? St::Hit : St::Miss,
                std::to_string(c.opaque) + " @+vaddr", "al-khaser AntiDisassm desync tuzağı");
        reg.add("DISASM.SELF.JMPNEXT", "EB 00 / EB FE desync baytları", "dis",
                8, c.jumpNext > 20 ? St::Hit : (c.jumpNext ? St::Info : St::Miss),
                std::to_string(c.jumpNext),
                "gömülü veri yanlış-pozitifi olabilir; >20 = güçlü sinyal");
        reg.add("DISASM.SELF.CHAIN", "E8/E9 zincir (chunk-chain)", "dis",
                4, c.jumpChain > 10 ? St::Hit : (c.jumpChain ? St::Info : St::Miss),
                std::to_string(c.jumpChain));
        reg.add("DISASM.SELF.DYNCALL", "call reg hedefleri (dinamik)", "dis", 0, St::Info,
                std::to_string(c.dynCall), "obfuscasyon göstergesi (yoğunluk)");
        reg.add("DISASM.SELF.UD2", "UD2 tuzakları", "dis", 4, c.ud2 ? St::Hit : St::Miss,
                std::to_string(c.ud2));
        d.total = 5;
        // esikler: temiz derleyici çıktısında gömülü veri yanlış-pozitifleri olur
        // (kendi imajimizda ~13 EB 00/EB FE bayt çifti görüldü) — güçlü sinyal:
        // opak önerme (çok nadir), jnext>20, chain>10, ud2 var
        d.hits = (c.opaque ? 1 : 0) + (c.jumpNext > 20 ? 1 : 0) +
                 (c.jumpChain > 10 ? 1 : 0) + (c.ud2 ? 1 : 0);
        d.obfuscated = d.hits > 0;
    } else {
        reg.add("DISASM.SELF.SCAN", "Kendi .text taraması", "dis", 0, St::Info,
                "imaj okunamadi — sim sayim", "SIM");
        reg.add("DISASM.SELF.OPAQUE", "Opak koşul önermesi", "dis", 6, St::Miss, "0 (SIM)");
        reg.add("DISASM.SELF.JMPNEXT", "EB 00 / EB FE", "dis", 8, St::Miss, "0 (SIM)");
        reg.add("DISASM.SELF.CHAIN", "E8/E9 zincir", "dis", 4, St::Miss, "0 (SIM)");
        reg.add("DISASM.SELF.DYNCALL", "call reg hedefleri", "dis", 0, St::Info, "12 (SIM)");
        reg.add("DISASM.SELF.UD2", "UD2 tuzakları", "dis", 4, St::Miss, "0 (SIM)");
        d.total = 5;
    }
    char s[160];
    snprintf(s, sizeof s, "%d bulgu / %d sinyal (opak=%d jnext=%d chain=%d) — %s",
             d.hits, d.total, d.opaque, d.jumpNext, d.jumpChain,
             d.obfuscated ? "obfuscasyon izi" : "temiz derleyici çıktısı");
    d.summary = s;
    return d;
}

}  // namespace mg
