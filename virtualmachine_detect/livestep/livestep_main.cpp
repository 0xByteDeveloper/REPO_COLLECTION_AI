// ============================================================================
//  livestep_main.cpp — MOD 3: LIVESTEP konsol aracı (MVP_GOD motoru UI'sız)
//  "Dosyayı AÇMADAN process belleği gibi gör, editle, KOŞ (stacklı unicornlu)"
//
//  Kaynak: engine/ = MVP_GOD_SSS_TIER_SIMULATOR_UI motoru (UI'sız tek başına);
//  REPL deseni: i4MConsoleLoader (main.cpp menü + ParseAddr + Core::Edit/Undo).
//  Faz 1: load/info/sections/imports/strings/mem/disasm/edit/undo/dump/unmap
//  Faz 2: run/step/regs — Unicorn emülatörü (Emulator::Setup + Run/Step) +
//         koşu SONRASI bellek = çözülmüş/değişmiş görüntü (livestep'in özü)
//  Faz 3: proc — SimProcess tam K0-K10 process modu (TLS/loader/thread'lerle)
// ============================================================================
#include "format/binary.h"
#include "format/pe.h"
#include "format/image.h"
#include "mapper/mapper.h"
#include "emulate/emulator.h"
#include "sim/process.h"
#include "core/log.h"

#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using namespace gt;

namespace {

// ---- oturum durumu (i4M g_core deseni) ------------------------------------
struct Session {
    PE*                 pe = nullptr;      // dosya modu parser
    MappedImage         img;              // map edilmiş görüntü (process belleği gibi)
    MapReport          mapRep;
    Mapper              mapper;
    Emulator*           emu = nullptr;    // Faz 2: kurulunca dolu
    Arch                arch = Arch::X86_64;
    std::string         path;
    // edit günlüğü (undo): [va, eski baytlar]
    std::vector<std::pair<u64, std::vector<u8>>> edits;
} g_s;

// ---- yardımcılar ------------------------------------------------------------
std::vector<std::string> SplitLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : line) {
        if (c == ' ' || c == '\t') { if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
        else cur.push_back(c);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool ParseU64(const std::string& s, u64& out) {
    if (s.empty()) return false;
    return sscanf(s.c_str(), "%llx", &out) == 1 ||
           sscanf(s.c_str(), "%llx", &out) == 1 ||
           sscanf(s.c_str(), "%llx", &out) == 1 ||
           sscanf(s.c_str(), "%llx", &out) == 1 ||
           sscanf(s.c_str(), "%llx", &out) == 1;
}

// adres çözümü: "0x140001234" | "ep" | "rva:1234" | "base"
u64 ResolveAddr(const std::string& tok) {
    if (!g_s.pe) return 0;
    if (tok == "ep" || tok == "EP") return g_s.pe->EntryPoint();
    if (tok == "base" || tok == "BASE") return g_s.img.Base();
    if (tok.rfind("rva:", 0) == 0) {
        u64 rva = 0;
        if (sscanf(tok.c_str() + 4, "%llx", &rva) == 1)
            return g_s.img.Base() + rva;
        return 0;
    }
    u64 v = 0;
    if (sscanf(tok.c_str(), "%llx", &v) == 1) return v;
    return 0;
}

void PrintHex(u64 va, size_t len) {
    if (!g_s.img.InRange(va)) { LogErr("aralik disi: 0x%llx", (unsigned long long)va); return; }
    const u64 base = g_s.img.Base();
    for (size_t off = 0; off < len; off += 16) {
        std::string hexs, asc;
        for (size_t i = 0; i < 16 && off + i < len; ++i) {
            u8 b = g_s.img.Read8(va + off + i);
            char h[4]; snprintf(h, sizeof h, "%02x ", b);
            hexs += h;
            asc += (b >= 0x20 && b < 0x7f) ? (char)b : '.';
        }
        Log("  %012llx  %-48s  %s\n", (unsigned long long)(base + off + va - base),
            hexs.c_str(), asc.c_str());
    }
}

void PrintPEInfo() {
    PE& pe = *g_s.pe;
    Log("  dosya    : %s\n", g_s.path.c_str());
    Log("  mimari   : %s | ImageBase 0x%llx | ImageSize 0x%llx | EP 0x%llx\n",
        ArchName(pe.GetArch()), (unsigned long long)pe.ImageBase(),
        (unsigned long long)pe.ImageSize(), (unsigned long long)pe.EntryPoint());
    Log("  DLL      : %s | reloc: %s | checksum 0x%x\n",
        pe.IsDll() ? "EVET" : "hayir", pe.HasRelocs() ? "var" : "yok", pe.Checksum());
}

void PrintMapReport() {
    MapReport& r = g_s.mapRep;
    Log("  map      : base 0x%llx, boyut 0x%llx, reloc %zu (atlanan %zu)\n",
        (unsigned long long)r.mappedBase, (unsigned long long)r.mappedSize,
        r.relocsApplied, r.relocsSkipped);
    Log("  import   : %zu cozumlu, %zu eksik | TLS callback %zu | shadow API %zu\n",
        r.importsResolved, r.importsMissing, r.tlsCallbacks.size(), r.shadowApis.size());
}

} // namespace

// ---- disasm: capstone -------------------------------------------------------
static void DisasmAt(u64 va, size_t count) {
    if (!g_s.img.InRange(va)) { LogErr("aralik disi"); return; }
    csh cs = 0;
    if (cs_open(g_s.arch == Arch::X86_64 ? CS_ARCH_X86 : CS_ARCH_X86,
                g_s.arch == Arch::X86_64 ? CS_MODE_64 : CS_MODE_32, &cs) != CS_ERR_OK) {
        LogErr("capstone acilamadi"); return;
    }
    cs_option(cs, CS_OPT_SYNTAX, CS_OPT_SYNTAX_INTEL);
    std::vector<u8> code;
    for (size_t i = 0; i < 256 && g_s.img.InRange(va + i); ++i) code.push_back(g_s.img.Read8(va + i));
    cs_insn ins;
    size_t n = 0;
    const u8* p = code.data();
    size_t left = code.size();
    while (n < count && left > 0) {
        if (cs_disasm_iter(cs, &p, &left, &va, &ins)) {
            std::string bys;
            for (size_t k = 0; k < ins.size; ++k) {
                char h[4]; snprintf(h, sizeof h, "%02x ", ins.bytes[k]); bys += h;
            }
            Log("  %012llx  %-20s  %s %s\n", (unsigned long long)ins.address,
                bys.c_str(), ins.mnemonic, ins.op_str);
            ++n;
        } else break;
    }
    if (n == 0) Log("  (komut cozumlenemedi — veri bölgesi olabilir)\n");
    cs_close(&cs);
}

// ---- ana REPL ----------------------------------------------------------------
int main(int argc, char** argv) {
    LogInit();
    LogLine(LogColor::Cyan,
        "livestep — MOD 3: dosyayi ACMADAN process bellegi gibi gor/editle/kos\n"
        "(motor: MVP_GOD engine — Unicorn+capstone; REPL: i4M deseni)\n"
        "komutlar: help\n");

    // başlangıçta dosya verildiyse yükle
    if (argc > 1) {
        std::string loadCmd = "load ";
        loadCmd += argv[1];
        // basit yol: doğrudan yükle
        g_s.path = argv[1];
    }

    std::string line;
    while (true) {
        LogLine(LogColor::White, g_s.pe ? "livestep> " : "livestep(yok)> ");
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        auto t = SplitLine(line);
        const std::string& cmd = t[0];

        if (cmd == "quit" || cmd == "exit" || cmd == "q") break;

        else if (cmd == "help" || cmd == "?") {
            Log(
"  load <exe>            PE parse + Windows-loader map (reloc + shadow IAT)\n"
"  info                  PE + map raporu (EP/TLS/import/reloc)\n"
"  sections              bolum tablosu (VA/boyut/koruma)\n"
"  imports               import tablosu (DLL: fonksiyonlar)\n"
"  strings [min=5]       ascii dizeler\n"
"  mem <addr> [len=64]   hexdump (addr: 0x.. | ep | rva:..)\n"
"  disasm <addr> [n=16]  capstone cozumlemesi\n"
"  edit <addr> <hexbaytlar>   goruntuyu yamala (or: a1 b2 90)\n"
"  undo                  son yamayi geri al\n"
"  dump <cikti.exe>      yamanmis goruntuyu diske yaz\n"
"  run [addr] [maxIns]   Unicorn emulasyonu (EP ya da addr; shim'li)\n"
"  cont [maxIns]          kaldigi yerden devam (registleri BOZMADAN)\n"
"  step [n]              son run noktasindan n adim\n"
"  regs                  GPR gorunumu\n"
"  mem2 <addr> [len]     KOŞU SONRASI bellek (emülatör görüntüsünden)\n"
"  proc                  Faz 3: tam K0-K10 process benzetimi (rapor)\n"
"  clear                 oturumu bosalt\n");
        }

        else if (cmd == "load") {
            if (t.size() < 2) { LogErr("kullanim: load <exe>"); continue; }
            if (g_s.pe) { delete g_s.pe; g_s.pe = nullptr; }
            g_s.path = t[1];
            g_s.pe = new PE();
            if (!g_s.pe->Load(g_s.path)) {
                LogErr("PE yuklenemedi: %s", g_s.path.c_str());
                delete g_s.pe; g_s.pe = nullptr; continue;
            }
            g_s.arch = g_s.pe->GetArch();
            g_s.mapRep = g_s.mapper.MapPE(*g_s.pe, g_s.img);
            if (!g_s.mapRep.success) { LogErr("map basarisiz"); continue; }
            LogLine(LogColor::Green, "yuklendi+map edildi (process bellegi gibi — kod CALISTIRILMADI)\n");
            PrintPEInfo(); PrintMapReport();
        }

        else if (cmd == "info") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            PrintPEInfo(); PrintMapReport();
        }

        else if (cmd == "sections") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            for (auto& s : g_s.pe->Sections())
                Log("  %-10s VA 0x%012llx vsize 0x%-8llx %s%s%s\n",
                    s.name.c_str(), (unsigned long long)s.va, (unsigned long long)s.vsize,
                    s.executable ? "X" : "-", s.writable ? "W" : "-", s.readable ? "R" : "-");
        }

        else if (cmd == "imports") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            for (auto& d : g_s.pe->Imports()) {
                std::string fns;
                size_t shown = 0;
                for (auto& f : d.funcs) {
                    if (shown++ >= 10) { fns += " ..."; break; }
                    fns += f.name.empty() ? ("ord" + std::to_string(f.ordinal)) : f.name;
                    fns += " ";
                }
                Log("  %-18s (%zu): %s\n", d.name.c_str(), d.funcs.size(), fns.c_str());
            }
        }

        else if (cmd == "strings") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            size_t minlen = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 5;
            const auto& d = g_s.img.Data();
            std::string cur;
            for (size_t i = 0; i < d.size(); ++i) {
                u8 b = d[i];
                if (b >= 0x20 && b < 0x7f) cur.push_back((char)b);
                else {
                    if (cur.size() >= minlen)
                        Log("  %012llx  %s\n", (unsigned long long)(g_s.img.Base() + i - cur.size()), cur.c_str());
                    cur.clear();
                }
            }
        }

        else if (cmd == "mem") {
            if (t.size() < 2) { LogErr("kullanim: mem <addr> [len]"); continue; }
            u64 va = ResolveAddr(t[1]);
            size_t len = t.size() > 2 ? (size_t)strtoul(t[2].c_str(), nullptr, 0) : 64;
            PrintHex(va, len);
        }

        else if (cmd == "disasm") {
            if (t.size() < 2) { LogErr("kullanim: disasm <addr> [n]"); continue; }
            u64 va = ResolveAddr(t[1]);
            size_t n = t.size() > 2 ? (size_t)strtoul(t[2].c_str(), nullptr, 0) : 16;
            DisasmAt(va, n);
        }

        else if (cmd == "edit") {
            if (t.size() < 3) { LogErr("kullanim: edit <addr> <hexbaytlar> (orn: 90 90 cc)"); continue; }
            u64 va = ResolveAddr(t[1]);
            std::vector<u8> bytes;
            for (size_t i = 2; i < t.size(); ++i) {
                unsigned b = 0;
                if (sscanf(t[i].c_str(), "%x", &b) != 1) { LogErr("gecersiz bayt: %s", t[i].c_str()); bytes.clear(); break; }
                bytes.push_back((u8)b);
            }
            if (bytes.empty()) continue;
            // eski degerleri kaydet (undo)
            std::vector<u8> old(bytes.size());
            g_s.img.ReadBytes(va, old.data(), old.size());
            g_s.edits.push_back({va, old});
            if (g_s.img.WriteBytes(va, bytes.data(), bytes.size()))
                LogLine(LogColor::Green, "yamalandi: 0x%llx, %zu bayt\n", (unsigned long long)va, bytes.size());
            else LogErr("yazma aralik disi");
        }

        else if (cmd == "undo") {
            if (g_s.edits.empty()) { LogErr("geri alinacak yama yok"); continue; }
            auto last = g_s.edits.back();
            g_s.edits.pop_back();
            g_s.img.WriteBytes(last.first, last.second.data(), last.second.size());
            LogLine(LogColor::Green, "geri alindi: 0x%llx, %zu bayt\n",
                    (unsigned long long)last.first, last.second.size());
        }

        else if (cmd == "dump") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            if (t.size() < 2) { LogErr("kullanim: dump <cikti>"); continue; }
            // VA -> dosya ofseti: MappedImage ham veriyi yazar (bölüm hizalı değil
            // ham görüntü) — PE yükleyicisi için ham dosya formatında dök.
            const auto& d = g_s.img.Data();
            FILE* f = fopen(t[1].c_str(), "wb");
            if (!f) { LogErr("dosya acilamadi: %s", t[1].c_str()); continue; }
            fwrite(d.data(), 1, d.size(), f);
            fclose(f);
            LogLine(LogColor::Green, "yazildi: %s (%zu bayt — sanal goruntu)\n",
                    t[1].c_str(), d.size());
        }

        else if (cmd == "run") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            u64 start = t.size() > 1 ? ResolveAddr(t[1]) : g_s.pe->EntryPoint();
            if (!g_s.emu) {
                g_s.emu = new Emulator();
                EmuConfig cfg;
                cfg.traceEnabled = false;   // REPL sessiz
                if (!g_s.emu->Setup(*g_s.pe, g_s.img, g_s.mapRep, g_s.arch, cfg) || !g_s.emu->Ok()) {
                    LogErr("emulator kurulamadi"); delete g_s.emu; g_s.emu = nullptr; continue;
                }
                LogLine(LogColor::Green, "emulator kuruldu (Unicorn — stack/TEB/PEB/shadow-IAT)\n");
            }
            size_t maxIns = t.size() > 2 ? (size_t)strtoull(t[2].c_str(), nullptr, 0) : 2'000'000;
            Log("  koş: EP=0x%llx maxIns=%zu (API shim'li — IsDebuggerPresent=0, GetTickCount deterministik)\n",
                (unsigned long long)start, maxIns);
            const bool ok = g_s.emu->Run(start, 0, 0, maxIns);
            Log("  sonuc: %s | PC=0x%llx\n", ok ? "bitti" : "kesildi",
                (unsigned long long)g_s.emu->CurrentPc());
            // livestep'in özü: koşu SONRASI belleği gör — emülatör görüntüsü
            Log("  (koşu sonrasi bellek: mem2 <addr>)\n");
        }

        else if (cmd == "cont") {
            if (!g_s.emu) { LogErr("once run"); continue; }
            if (g_s.emu->Finished()) { Log("  emulasyon zaten bitmis — yeni koşu: run [addr]"); continue; }
            size_t maxIns = t.size() > 1 ? (size_t)strtoull(t[1].c_str(), nullptr, 0) : 100'000;
            const bool ok = g_s.emu->RunCont(g_s.emu->CurrentPc(), 0, maxIns);
            Log("  devam: %s | PC=0x%llx (bu pencerede edit yapilabilir: edit <addr> ...)\n",
                ok ? "bitti" : "kesildi", (unsigned long long)g_s.emu->CurrentPc());
        }

        else if (cmd == "step") {
            if (!g_s.emu) { LogErr("once run"); continue; }
            size_t n = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 1;
            g_s.emu->Step(n);
            Log("  PC=0x%llx\n", (unsigned long long)g_s.emu->CurrentPc());
        }

        else if (cmd == "regs") {
            if (!g_s.emu) { LogErr("once run"); continue; }
            Emulator::RegDump r = g_s.emu->DumpRegs();
            Emulator::PrintRegs(r);
        }

        else if (cmd == "mem2") {
            if (!g_s.emu) { LogErr("once run (emulator belleği)"); continue; }
            if (t.size() < 2) { LogErr("kullanim: mem2 <addr> [len]"); continue; }
            u64 va = ResolveAddr(t[1]);
            size_t len = t.size() > 2 ? (size_t)strtoul(t[2].c_str(), nullptr, 0) : 64;
            // emülatör belleğinden okuma
            std::vector<u8> buf(len);
            if (!g_s.emu->ReadMem(va, buf.data(), len)) { LogErr("emulator belleğinde aralik disi"); continue; }
            for (size_t off = 0; off < len; off += 16) {
                std::string hexs, asc;
                for (size_t i = 0; i < 16 && off + i < len; ++i) {
                    u8 b = buf[off + i];
                    char h[4]; snprintf(h, sizeof h, "%02x ", b); hexs += h;
                    asc += (b >= 0x20 && b < 0x7f) ? (char)b : '.';
                }
                Log("  %012llx  %-48s  %s\n", (unsigned long long)(va + off), hexs.c_str(), asc.c_str());
            }
        }

        else if (cmd == "proc") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            LogLine(LogColor::Cyan, "Faz 3: tam K0-K10 process benzetimi (TLS/loader/threads)...\n");
            SimConfig cfg;
            cfg.quiet = false;
            SimProcess proc(g_s.path, cfg);
            SimReport rep = proc.Run();
            LogLine(LogColor::Cyan, "\n%s", rep.Summary().c_str());
            if (!rep.console.empty())
                LogLine(LogColor::Gray, "\n-- program ciktisi --\n%s\n", rep.console.c_str());
        }

        else if (cmd == "clear") {
            if (g_s.pe) { delete g_s.pe; g_s.pe = nullptr; }
            if (g_s.emu) { delete g_s.emu; g_s.emu = nullptr; }
            g_s.edits.clear();
            LogLine(LogColor::Green, "oturum bosaltildi\n");
        }

        else LogErr("bilinmeyen komut: %s (help)", cmd.c_str());
    }
    if (g_s.pe) delete g_s.pe;
    if (g_s.emu) delete g_s.emu;
    return 0;
}
