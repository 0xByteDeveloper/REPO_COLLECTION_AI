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
#include "format/pdb.h"
#include "mapper/mapper.h"
#include "emulate/emulator.h"
#include "sim/process.h"
#include "sim/ntkern.h"
#include "core/log.h"
#include <capstone/capstone.h>

#include <unicorn/x86.h>

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <iostream>
#include <map>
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

// ---- Faz 3: sembol katmanı (pdbless çağrı-hedef taraması — brif C/D) -------
// Desen: MVP_GOD src/vendor/pdbless (946 satır — .pdata/RTTI/call-hedef + güven
// skoru). Burada taşınabilir çekirdek: .text'te E8/E9 rel32 hedefleri = fonksiyon
// giriş adayları (güven: call-hedef); PE export tablosu = adlı fonksiyonlar.
struct FuncSym {
    u64         va = 0;
    std::string name;      // "sub_140001234" ya da export adı
    char        src = '?'; // E=export C=call-target I=entry-point P=PDB (D11-b)
    int         refs = 0;  // kaç call bu adaya gidiyor (güven skoru)
};
static std::vector<FuncSym> g_funcs;
static bool g_funcsBuilt = false;

// ---- Faz 3 / D11-b: GERÇEK PDB sembol katmanı (PDBX taşıması) ------------
// pdb <file.pdb> yüklenince: sym/bt/apilog GERÇEK adlarla çözülür (pdbless
// taramasının ÜZERİNE — P=kanıt kaynağı en üstte).
static livestep::PdbFile* g_pdb = nullptr;

static void BuildFuncs() {
    g_funcs.clear();
    if (!g_s.pe) return;
    std::map<u64, FuncSym> byVa;
    // 1) export tablosu: adlı, en yüksek güven (ExportFunc.va = dosya tabanlı VA)
    for (auto& e : g_s.pe->Exports()) {
        FuncSym f; f.va = e.va;
        f.name = e.name; f.src = 'E'; f.refs = 1000;
        byVa[f.va] = f;
    }
    // 1b) PDB sembolleri (D11-b): GERÇEK adlar — export adını geçersiz kılar
    //     (refs=5000: pdbless güven hiyerarşisinin en üstü).
    if (g_pdb) {
        for (auto& s : g_pdb->Symbols()) {
            if (!s.va || !s.isFunc) continue;   // fonksiyon sembolleri (GPROC32)
            FuncSym f; f.va = s.va;
            f.name = s.name; f.src = 'P'; f.refs = 5000;
            byVa[f.va] = f;
        }
    }
    // 2) call-hedef taraması: exec bölümlerinde E8 (call rel32) / E9 (jmp rel32)
    // not: Section.va zaten imageBase+vaddr içerir (pe.cpp:159) — taban ekleme!
    for (auto& s : g_s.pe->Sections()) {
        if (!s.executable) continue;
        const u64 secStart = s.va;
        const u64 secEnd   = secStart + s.vsize;
        for (u64 a = secStart; a + 5 <= secEnd; ++a) {
            if (!g_s.img.InRange(a)) break;
            const u8 op = g_s.img.Read8(a);
            if (op != 0xE8 && op != 0xE9) continue;
            i32 rel = 0;
            g_s.img.ReadBytes(a + 1, (u8*)&rel, 4);
            const u64 target = a + 5 + (i64)rel;
            if (!g_s.img.InRange(target)) continue;
            // hedef exec bölgesinde mi? (vftable/veri atlaması)
            bool inExec = false;
            for (auto& s2 : g_s.pe->Sections())
                if (s2.executable) {
                    if (target >= s2.va && target < s2.va + s2.vsize) { inExec = true; break; }
                }
            if (!inExec) continue;
            auto it = byVa.find(target);
            if (it != byVa.end()) { it->second.refs++; continue; }
            char nm[32]; snprintf(nm, sizeof nm, "sub_%llx", (unsigned long long)target);
            FuncSym f; f.va = target; f.name = nm;
            f.src = (op == 0xE8) ? 'C' : 'J'; f.refs = 1;
            byVa[target] = f;
        }
    }
    // 3) giriş noktası
    {
        FuncSym f; f.va = g_s.pe->EntryPoint(); f.name = "entry"; f.src = 'I'; f.refs = 900;
        byVa[f.va] = f;
    }
    g_funcs.reserve(byVa.size());
    for (auto& kv : byVa) g_funcs.push_back(kv.second);
    g_funcsBuilt = true;
}

// en yakın fonksiyon sembolü çözümü: "name+0xoff" (bulunamazsa ham adres)
// D11-b: PDB yüklenmişse GERÇEK semboller önce (gövdeleriyle beraber).
static std::string SymAt(u64 addr) {
    if (g_pdb) {
        std::string out;
        if (g_pdb->Lookup(addr, out)) return out;
    }
    if (!g_funcsBuilt) BuildFuncs();
    if (g_funcs.empty()) return "?";
    // alt sınır: ilk va >= addr → kesin eşleşme ya da bir adım geri
    auto it = std::lower_bound(g_funcs.begin(), g_funcs.end(), addr,
        [](const FuncSym& f, u64 a) { return f.va < a; });
    if (it != g_funcs.end() && it->va == addr) {   // kesin eşleşme
        char buf[160];
        snprintf(buf, sizeof buf, "%s", it->name.c_str());
        return buf;
    }
    if (it != g_funcs.begin()) {
        --it;
        const u64 off = addr - it->va;
        if (off < 0x10000) {   // makul fonksiyon gövde sınırı
            char buf[160];
            snprintf(buf, sizeof buf, "%s%s0x%llx", it->name.c_str(),
                     off ? "+" : "", (unsigned long long)off);
            return buf;
        }
    }
    char buf[32]; snprintf(buf, sizeof buf, "0x%llx", (unsigned long long)addr);
    return buf;
}

// bt: koşu-sonrası yığında dönüş adresi taraması (frame-pointer'siz backtrace:
// yığın qword'ları görüntü aralığındaki adresler = ret-adayları — trace2 kalıbı)
static void CmdBt(size_t maxFrames) {
    if (!g_s.emu) { LogErr("once run (yigin emulatorde)"); return; }
    Emulator::RegDump r = g_s.emu->DumpRegs();
    const u64 rsp = r.rsp;   // x64 yığın işaretçisi
    const u64 imgLo = g_s.img.Base();
    const u64 imgHi = g_s.img.Base() + g_s.img.Data().size();
    Log("  backtrace (RSP=0x%llx) — donus adresi adaylari:\n", (unsigned long long)rsp);
    size_t frames = 0;
    // yığın penceresi: RSP yığın TEPESİNE yakınsa ileri okuma sınırı aşar →
    // kademeli küçült (0x800 → 0x400 → 0x100 → 0x40)
    std::vector<u8> stack;
    for (size_t win : {0x800u, 0x400u, 0x100u, 0x40u}) {
        stack.resize(win);
        if (g_s.emu->ReadMem(rsp, stack.data(), win)) break;
        stack.clear();
    }
    if (stack.empty()) { LogErr("yigin okunamadi"); return; }
    for (size_t off = 0; off + 8 <= stack.size() && frames < maxFrames; off += 8) {
        u64 v = 0; memcpy(&v, stack.data() + off, 8);
        if (v < imgLo || v >= imgHi) continue;
        Log("  #%zu  [rsp+0x%03zx]  %s\n", frames, off, SymAt(v).c_str());
        ++frames;
    }
    if (!frames) Log("  (goruntu araliginda yigin degeri yok — yigin bos/temiz)\n");
}

// apilog: shim'in API çağrı günlüğü (caller sembol çözümüyle)
static void CmdApiLog(size_t n) {
    if (!g_s.emu) { LogErr("once run"); return; }
    const auto& calls = g_s.emu->ApiCalls();
    if (calls.empty()) { Log("  (API cagrisi yakalanmadi)\n"); return; }
    const size_t total = calls.size();
    size_t from = n && n < total ? total - n : 0;
    Log("  API cagri gunlugu (%zu/%zu — son %zu):\n", total, total, total - from);
    for (size_t i = from; i < total; ++i) {
        const auto& c = calls[i];
        Log("  [%04zu] %s!%s(ret=0x%llx)  <- %s\n", i, c.dll.c_str(), c.func.c_str(),
            (unsigned long long)c.ret, SymAt(c.caller).c_str());
    }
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
"  funcs [n]             FONKSIYON TABLOSU: pdbless cagri-hedef taramasi + export\n"
"  sym <addr>             en yakin sembol cozumu (name+off)\n"
"  pdb <file.pdb>         D11-b: GERCEK PDB sembolleri (PDBX tasinmasi)\n"
"  vmtoolsd [fail]        D11-a: kabuk canli-VM kosumu — vmtoolsd vekilinde,\n"
"                         Unicorn TAM-ISA + NT syscall cekirdegi + sanal kovan\n"
"  bt [n=12]              koşu-sonrasi yigin backtrace (donus adresleri)\n"
"  apilog [n]             shim API cagri gunlugu (caller sembolleriyle)\n"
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
            // v10 (D21): emülatör canlıysa ONUN belleğine de yaz — koşu
            // penceresi içinde yama (livestep'in özü: crash→edit→cont)
            if (g_s.emu) {
                std::vector<u8> emuOld(bytes.size());
                if (g_s.emu->ReadMem(va, emuOld.data(), bytes.size()))
                    old = emuOld;                    // emülatördeki GERÇEK eski değer
            }
            g_s.edits.push_back({va, old});
            if (g_s.img.WriteBytes(va, bytes.data(), bytes.size()))
                LogLine(LogColor::Green, "yamalandi: 0x%llx, %zu bayt%s\n",
                        (unsigned long long)va, bytes.size(),
                        g_s.emu ? " (goruntu + canli emulator)" : "");
            else LogErr("yazma aralik disi");
            if (g_s.emu) g_s.emu->WriteMem(va, bytes.data(), bytes.size());
        }

        else if (cmd == "undo") {
            if (g_s.edits.empty()) { LogErr("geri alinacak yama yok"); continue; }
            auto last = g_s.edits.back();
            g_s.edits.pop_back();
            g_s.img.WriteBytes(last.first, last.second.data(), last.second.size());
            if (g_s.emu) g_s.emu->WriteMem(last.first, last.second.data(), last.second.size());
            LogLine(LogColor::Green, "geri alindi: 0x%llx, %zu bayt%s\n",
                    (unsigned long long)last.first, last.second.size(),
                    g_s.emu ? " (goruntu + canli emulator)" : "");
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
                // v10 (D21 — VMP/packer hedefleri): PEB→Ldr→modül zinciri + sahte
                // export tablolarını KUR. VMP unpacker'ı IAT'yı PEB yürüyüşüyle
                // yeniden kurar; Ldr=NULL olursa [PEB+0xC] okuması 0xC adresine
                // düşüp UC_ERR_READ_UNMAPPED ile duruyordu (ImguimDemo.vmp.exe).
                {
                    SimConfig sc;
                    PebTebBuilder pb(*g_s.emu, *g_s.pe, sc);
                    const u64 sTop = g_s.emu->Config().stackTop;
                    if (pb.Build(sTop, sTop - g_s.emu->Config().stackSize)) {
                        pb.SetupTlsForTeb(g_s.emu->TebVa());
                        LogLine(LogColor::Green, "WinInit: PEB/Ldr + sahte export tablolari kurulu (packer gezici uyumlu)\n");
                    } else {
                        LogWarn("WinInit: PEB/Ldr kurulumu basarisiz (davam ediliyor)\n");
                    }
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
            Emulator::PrintRegs(r, g_s.arch == Arch::X86_64);
        }

        else if (cmd == "lastrun") {
            // v10 (D21): son çalıştırılan komutların YOLU (PC halkası) —
            // çökme/karar noktası forensiği: hangi döngüden, nereden geldik?
            if (!g_s.emu) { LogErr("once run"); continue; }
            size_t n = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 40;
            if (n > Emulator::PC_RING_SIZE) n = Emulator::PC_RING_SIZE;
            auto& ring = g_s.emu->PcRing();
            size_t cnt = g_s.emu->PcRingCount();
            if (cnt == 0) { Log("  (PC halkasi bos)\n"); continue; }
            size_t have = cnt < Emulator::PC_RING_SIZE ? cnt : Emulator::PC_RING_SIZE;
            if (n > have) n = have;
            Log("  son %zu komut (toplam %zu, eski→yeni):\n", n, cnt);
            size_t base = cnt - n;   // mutlak sıra
            for (size_t k = n; k-- > 0; ) {
                size_t absIdx = base + k;
                u64 pc = ring[absIdx % Emulator::PC_RING_SIZE];
                // emülatör belleğinden komutu çözümle
                u8 buf[16] = {};
                std::string txt = "(cozumlenemedi)";
                if (g_s.emu->ReadMem(pc, buf, 16)) {
                    csh cs = g_s.emu->CsHandle();
                    if (cs) {
                        cs_insn* ins = nullptr;
                        if (cs_disasm(cs, buf, 16, pc, 1, &ins)) {
                            txt = std::string(ins[0].mnemonic) + " " + ins[0].op_str;
                            cs_free(ins, 1);
                        }
                    }
                }
                Log("    #%zu  0x%08llx  %s\n", absIdx,
                    (unsigned long long)pc, txt.c_str());
            }
        }

        else if (cmd == "modlog") {
            // v10 (D21-b): sahte-modül bölgesi okumaları — GPA/export yürüyüşü.
            // (adresler ham basılır; isim çözümü offline yapılır)
            if (!g_s.emu) { LogErr("once run"); continue; }
            size_t n = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 100;
            auto& mr = g_s.emu->ModuleReads();
            if (mr.empty()) { Log("  (sahte-modul erisimi yok)\n"); continue; }
            size_t start = mr.size() > n ? mr.size() - n : 0;
            Log("  sahte-modul erisimleri (%zu/%zu, eski→yeni):\n", n, mr.size());
            for (size_t i = start; i < mr.size(); i++)
                Log("    OKU 0x%08llx (%llu bayt)\n",
                    (unsigned long long)mr[i].addr, (unsigned long long)mr[i].size);
        }

        else if (cmd == "memhist") {
            // v10 (D21 teşhis): son bellek erişimleri — packer hangi yapıyı
            // okurken NE buldu? (addr verilirse ±0x40 pencere; yoksa son n)
            if (!g_s.emu) { LogErr("once run"); continue; }
            size_t n = t.size() > 2 ? (size_t)strtoul(t[2].c_str(), nullptr, 0) : 20;
            auto& ml = g_s.emu->MemLog();
            if (ml.empty()) { Log("  (bellek erişim günlüğü bos — once run)\n"); continue; }
            u64 around = t.size() > 1 ? ResolveAddr(t[1]) : 0;
            size_t shown = 0;
            for (size_t i = ml.size(); i-- > 0 && shown < n; ) {
                const auto& m = ml[i];
                if (around && (m.addr + m.size < around - 0x40 || m.addr > around + 0x40)) continue;
                Log("  %s 0x%llx (%llu bayt) %s%s\n",
                    m.write ? "YAZ" : "OKU", (unsigned long long)m.addr,
                    (unsigned long long)m.size,
                    m.write ? ToHex(m.value).c_str() : "",
                    m.invalid ? "  [GECERSIZ]" : "");
                shown++;
            }
            if (!shown) Log("  (pencerede erişim yok)\n");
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

        else if (cmd == "funcs") {
            if (!g_s.pe) { LogErr("once load"); continue; }
            if (!g_funcsBuilt) BuildFuncs();
            size_t n = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 40;
            Log("  FONKSIYON TABLOSU — %zu adet (E=export C=call-hedef J=jmp-hedef I=entry):\n",
                g_funcs.size());
            // en çok referanslananlar önce (güven skoru — pdbless kalıbı)
            std::vector<const FuncSym*> ranked;
            for (auto& f : g_funcs) ranked.push_back(&f);
            std::stable_sort(ranked.begin(), ranked.end(),
                [](const FuncSym* a, const FuncSym* b) { return a->refs > b->refs; });
            for (size_t i = 0; i < ranked.size() && i < n; ++i) {
                const FuncSym* f = ranked[i];
                Log("  %012llx  [%c refs=%4d]  %s\n", (unsigned long long)f->va,
                    f->src, f->refs, f->name.c_str());
            }
        }

        else if (cmd == "sym") {
            if (t.size() < 2) { LogErr("kullanim: sym <addr> (orn: sym ep / sym 0x140001234)"); continue; }
            u64 va = ResolveAddr(t[1]);
            if (!g_funcsBuilt) BuildFuncs();
            Log("  0x%llx = %s\n", (unsigned long long)va, SymAt(va).c_str());
        }

        else if (cmd == "pdb") {
            if (t.size() < 2) { LogErr("kullanim: pdb <file.pdb> (load'dan SONRA)"); continue; }
            if (!g_s.pe) { LogErr("once load <exe> — bolum tablosu gerekli (seg->VA)"); continue; }
            if (g_pdb) { delete g_pdb; g_pdb = nullptr; }
            g_pdb = new livestep::PdbFile();
            std::string perr;
            if (!g_pdb->Load(t[1].c_str(), perr)) {
                LogErr(("PDB yuklenemedi: " + perr).c_str());
                delete g_pdb; g_pdb = nullptr;
                continue;
            }
            // seg/off → VA: yüklü görüntünün bölüm tablosu (1 tabanlı pdb bölüm no)
            std::vector<u64> secVa;
            for (auto& s : g_s.pe->Sections()) secVa.push_back(s.va);
            g_pdb->ResolveSections(secVa);
            g_funcsBuilt = false;                       // funcs tablosu PDB ile yeniden
            LogLine(LogColor::Green, "PDB yuklendi: GERCEK semboller devrede (D11-b)\n");
            Log("  GUID=%s  age=%u  akis=%zu\n", g_pdb->Guid(), g_pdb->Age(),
                (unsigned)g_pdb->StreamCount());
            Log("  fonksiyon (S_GPROC32)=%zu  public (S_PUB32)=%zu\n",
                g_pdb->FuncCount(), g_pdb->PubCount());
            Log("  simdi: sym <addr> gercek adlarla cozer; funcs listesi P=kaynak\n");
        }

        else if (cmd == "vmtoolsd") {
            // D11-a: kabuğun CANLI-VM koşumu — vmtoolsd vekilinde, Unicorn TAM-ISA
            // (mini-x64 yorumlayıcı değil: gerçek emülatör + gerçek NT syscall ABI)
            if (!g_s.pe) { LogErr("once load pe/05_vmtoolsd.exe (vekil PE)"); continue; }
            if (g_s.arch != Arch::X86_64) { LogErr("vmtoolsd senaryosu x64 gerektirir"); continue; }
            const bool failPath = (t.size() > 1 && t[1] == "fail");
            const bool multiPath = (t.size() > 1 && t[1] == "multi");
            // ---- 1) NT çekirdeği + kabuk (SSN'ler yaşıt çözümü — provada Win10-1909)
            NtKern nk;
            nk.openFails = failPath;                       // 'fail': NtOpenKey 0xC0000034
            const std::string kPath = "\\Registry\\Machine\\HARDWARE\\DESCRIPTION\\System\\BIOS";
            const std::string kName = "SystemBiosVersion";
            const std::string kData = "Dell Inc.";
            // D12 kovan başlangıcı (VM-bulaşmış ölçüm — gmeasure 'before')
            static const char* kVMInit[5] = {"VMware Virtual BIOS", "VMWARE71.00",
                                           "VMware, Inc.", "VMware Virtual Platform",
                                           "VMware SVGA3D"};
            std::vector<u8> shell;
            if (multiPath) {
                // D12: BIOS pili — 5 değer, tek uyanış, 7 syscall
                static const NtPair kBios[] = {
                    {"SystemBiosVersion",  "Dell Inc. 2.9.0"},
                    {"BIOSVersion",        "2.9.0"},
                    {"SystemManufacturer", "Dell Inc."},
                    {"SystemProductName",  "Precision 5820 Tower"},
                    {"VideoBiosVersion",   "103.02.5B.00.0A"},
                };
                std::vector<NtPair> vals(kBios, kBios + 5);
                shell = ntkern_build_regshell_multi(nk.ssnOpenKey, nk.ssnSetValueKey,
                                                     nk.ssnClose, kPath, vals);
                for (int i = 0; i < 5; ++i)
                    nk.hive.push_back({kPath, kBios[i].name, 1, kVMInit[i]});
                Log("  COKLU KABUK (D12): %zu bayt — 5 BIOS degeri tek uyanista\n",
                    shell.size());
            } else {
                shell = ntkern_build_regshell(nk.ssnOpenKey, nk.ssnSetValueKey,
                                              nk.ssnClose, kPath, kName, kData);
                nk.hive.push_back({kPath, kName, 1 /*REG_SZ*/, "VMware Virtual BIOS"});
                Log("  kabuk: %zu bayt (NtOpenKey→NtSetValueKey→NtClose + ret; RIP-göreli veri)\n",
                    shell.size());
            }
            // ---- 2) mağara: ilk çalıştırılabilir bölümün sonu (vmxgate PTE-Exec bölgesi)
            const SectionInfo* text = nullptr;
            for (auto& s : g_s.pe->Sections()) if (s.executable) { text = &s; break; }
            if (!text) { LogErr("calistirilabilir bolum yok"); continue; }
            const size_t caveSz = multiPath ? 0x400 : 0x200;   // pil kabuğu daha büyük
            const u64 caveVa = text->va + text->vsize - caveSz;
            if (text->vsize < 0x400 || shell.size() > caveSz) {
                LogErr("bolum kucuk — mağara sınaması imkansız"); continue;
            }
            // ---- 3) emülatör + kabuğu mağaraya yaz (PTE Exec: .text zaten çalıştırılabilir)
            if (!g_s.emu) {
                g_s.emu = new Emulator();
                EmuConfig cfg;
                cfg.traceEnabled = false;
                if (!g_s.emu->Setup(*g_s.pe, g_s.img, g_s.mapRep, g_s.arch, cfg) ||
                    !g_s.emu->Ok()) {
                    LogErr("emulator kurulamadi"); delete g_s.emu; g_s.emu = nullptr; continue;
                }
            }
            Emulator& emu = *g_s.emu;
            if (!emu.WriteMem(caveVa, shell.data(), shell.size())) {
                LogErr("magaraya yazilamadi"); continue;
            }
            Log("  magara: 0x%llx (.text sonu; kabuk enjekte edildi — PTE Exec dogrulanmis)\n",
                (unsigned long long)caveVa);
            // ---- 4) KTRAP durumu: RIP=mağara, [rsp]=özgün çağıran, [rsp+8]=bitiş;
            //      rbx/rbp callee-saved mühürleri (parite: (rsp&0xF)==8)
            const u64 origCaller = g_s.pe->EntryPoint() + 0x40;   // vekil hizmet döngüsü
            const u64 rsp0 = emu.Config().stackTop - 0x1008;
            const u64 magic = emu.MagicPage();
            const u64 RBX0 = 0xDEAD0001ull, RBP0 = 0xDEAD0002ull;
            emu.SetReg(UC_X86_REG_RSP, rsp0);
            emu.SetReg(UC_X86_REG_RBX, RBX0);
            emu.SetReg(UC_X86_REG_RBP, RBP0);
            emu.WriteMem(rsp0, (const u8*)&origCaller, 8);
            emu.WriteMem(rsp0 + 8, (const u8*)&magic, 8);
            // ---- 5) syscall tuzağı (0F 05) + koşum
            ntkern_install(emu, nk);
            Log("  KTRAP: RIP=magara RSP=0x%llx [rsp]=cagiran 0x%llx — vmtoolsd thread'i uyandi\n",
                (unsigned long long)rsp0, (unsigned long long)origCaller);
            const bool okRun = emu.RunCont(caveVa, 0, 200000);
            // ---- 6) kanıt çıktısı: çağrı izi + NTSTATUS + kovan + yığın yazmaçları
            for (size_t i = 0; i < nk.calls.size() && i < 8; ++i) {
                const NtKern::Call& c = nk.calls[i];
                Log("  [%zu] %-14s yol=%s deger=%s veri=%s status=%llX\n",
                    i + 1, c.name.c_str(), c.key.c_str(), c.value.c_str(),
                    c.data.c_str(), (unsigned long long)c.status);
            }
            const auto regs = emu.DumpRegs();
            const bool calleeOk = (regs.rbx == RBX0 && regs.rbp == RBP0);
            const bool retOk = (regs.rip == magic);          // özgün çağıran→bitiş
            const bool parityOk = (regs.rsp == rsp0 + 16);   // 2×ret (kabuk+çağıran)
            if (multiPath) {
                // D12 kapanışı: TÜM BIOS değerleri — kovan ölçüm satırları
                static const char* kNames[5] = {"SystemBiosVersion", "BIOSVersion",
                                               "SystemManufacturer", "SystemProductName",
                                               "VideoBiosVersion"};
                int vmKaldi = 0;
                for (int i = 0; i < 5; ++i) {
                    const NtKern::HiveValue* hv = nk.hiveFind(kPath, kNames[i]);
                    const std::string v = hv ? hv->data : "(yok)";
                    const bool vm = ntkern_output_has_vm_pattern(v);
                    if (vm) ++vmKaldi;
                    Log("  kovan: %-20s '%s' (KALDI) → '%s' (VM izi: %s)\n",
                        kNames[i], kVMInit[i], v.c_str(), vm ? "KALDI" : "GECTI");
                }
                Log("  donus: rip=0x%llx (bitis)  parite=%d  rbx/rbp korunum=%d  syscall=%d\n",
                    (unsigned long long)regs.rip, parityOk ? 1 : 0, calleeOk ? 1 : 0,
                    nk.nSyscall);
                Log("  koşum: %s | PC=0x%llx\n", okRun ? "bitti" : "kesildi",
                    (unsigned long long)emu.CurrentPc());
                const bool ok = okRun && emu.Finished() && nk.nSyscall == 7 &&
                    nk.calls.size() == 7 && retOk && parityOk && calleeOk && vmKaldi == 0;
                if (ok) {
                    LogLine(LogColor::Green,
                        "VMTOOLS MULTI KABUK KANITI: BIOS pili (5 deger) tek uyanista "
                        "TAM-ISA emülatörde koştu — tek NtOpenKey + 5 NtSetValueKey + "
                        "NtClose; TUM BIYOS DEGERLERI GECTI (kovan Dell temiz)\n");
                } else {
                    LogErr("coklu koşum kanıtı eksik");
                }
                emu.onInsn = nullptr;
                continue;
            }
            const NtKern::HiveValue* hv = nk.hiveFind(kPath, kName);
            const std::string before = "VMware Virtual BIOS";
            const std::string after = hv ? hv->data : "(yok)";
            const bool vmBefore = ntkern_output_has_vm_pattern(before);
            const bool vmAfter = ntkern_output_has_vm_pattern(after);
            Log("  kovan: %s: '%s' (VM izi: %s) → '%s' (VM izi: %s)\n", kName.c_str(),
                before.c_str(), vmBefore ? "KALDI" : "GECTI",
                after.c_str(), vmAfter ? "KALDI" : "GECTI");
            Log("  donus: rip=0x%llx (bitis)  parite=%d  rbx/rbp korunum=%d  syscall=%d\n",
                (unsigned long long)regs.rip, parityOk ? 1 : 0, calleeOk ? 1 : 0,
                nk.nSyscall);
            Log("  koşum: %s | PC=0x%llx\n", okRun ? "bitti" : "kesildi",
                (unsigned long long)emu.CurrentPc());
            // ---- 7) kanıt satırı (CI greps)
            if (!failPath) {
                const bool ok = okRun && emu.Finished() && nk.nSyscall == 3 &&
                    nk.calls.size() == 3 && retOk && parityOk && calleeOk &&
                    nk.calls[0].key == kPath && nk.calls[1].value == kName &&
                    nk.calls[1].data == kData && after == kData && !vmAfter;
                if (ok) {
                    LogLine(LogColor::Green,
                        "VMTOOLS VEKIL KOSUM KANITI: kabuk TAM-ISA emulatörde (Unicorn) "
                        "vmtoolsd vekili içinde koştu — NtOpenKey→NtSetValueKey→NtClose "
                        "syscall ABI + UTF-16 + ozgun donus + yigin paritesi + kovan Dell Inc.\n");
                } else {
                    LogErr("koşum kanıtı eksik (koşul listesine bak)");
                }
            } else {
                const bool ok = okRun && emu.Finished() && nk.nSyscall == 1 &&
                    nk.calls.size() == 1 && retOk && parityOk && calleeOk;
                if (ok) {
                    LogLine(LogColor::Green,
                        "VMTOOLS VEKIL HATA YOLU KANITI: NtOpenKey 0xC0000034 → js guvenlik "
                        "dali → temiz cikis (ozgun donus + parite + korunum)\n");
                } else {
                    LogErr("hata yolu kanıtı eksik");
                }
            }
            emu.onInsn = nullptr;    // tuzak kapalı — sonraki komutlar temiz
        }

        else if (cmd == "bt") {
            size_t n = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 12;
            CmdBt(n);
        }

        else if (cmd == "apilog") {
            size_t n = t.size() > 1 ? (size_t)strtoul(t[1].c_str(), nullptr, 0) : 0;
            CmdApiLog(n);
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
            if (g_pdb) { delete g_pdb; g_pdb = nullptr; }
            g_s.edits.clear();
            LogLine(LogColor::Green, "oturum bosaltildi\n");
        }

        else LogErr("bilinmeyen komut: %s (help)", cmd.c_str());
    }
    if (g_s.pe) delete g_s.pe;
    if (g_s.emu) delete g_s.emu;
    return 0;
}
