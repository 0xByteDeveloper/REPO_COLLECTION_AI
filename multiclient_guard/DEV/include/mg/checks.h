// ============================================================================
//  checks.h — tüm dedektör modüllerinin API'leri (mod 1/2/3 çekirdeği)
// ============================================================================
#pragma once
#include "mgcommon.h"

namespace mg {

// ============================== VM DETECTION ================================
// En gelişmiş VMware algılayıcı: ~45 vektör (CPUID, backdoor, kayıt defteri,
// BIOS/SMBIOS, sürücü/servis, süreç, dosya, MAC OUI, PCI, WMI, zamanlama,
// SIDT/SGDT, disk, GPU, kurulum izleri...). Kaynak: 187k repo analizi.
struct VmVerdict {
    bool        isVm;
    std::string vendor;     // "VMware" | "VirtualBox" | "Hyper-V" | "KVM/QEMU" | "Xen" | "" 
    int         score;      // ağırlıklı isabet toplamı
    int         hits;
    int         total;
    std::string summary;
};
VmVerdict detectVirtualMachine(Registry& reg);

// ============================== ANTI-DEBUG ==================================
struct AdVerdict { bool debugger; int hits; int total; std::string summary; };
AdVerdict detectDebugger(Registry& reg);

// ============================== DERİN ANTICHEAT (oturum-9) ==================
// Kaynak: al-khaser(55 teknik) MNS-System(54) keyauth(51) CloudCrucible(50)
// madenciliği — ANALYSIS/algorithm_library.json. 19 vektör: LFH, ForceFlags,
// KUSER_SHARED_DATA, TrapFlag(VEH+TF), NtYieldExecution, ProcessJob,
// SeDebugPrivilege, handle koruma, WUDF, WriteWatch, NtQueryObject,
// ModuleBounds hook, PAGE_GUARD, AntiDump, NtSystemDebugControl, UEF, Wine,
// VirtualPC CPUID, HyperV enlightenments.
struct DeepVerdict {
    int  hits, total, score;
    bool job, debugger;
    std::string summary;
};
DeepVerdict detectDeepAnticheat(Registry& reg);

// ============================== ANTI-DISASSEMBLY GUARD (oturum-10) ===========
// Aile: anti_disasm — opak koşul önermeleri, EB 00/EB FE desync, E8/E9
// zincirleri, call reg dinamik hedefleri, UD2. Kaynak: al-khaser
// AntiDisassm.cpp madenciliği (algorithm_snippets.md).
struct AntiDisasmCounts {
    int opaque, jumpNext, jumpChain, dynCall, ud2;
    std::vector<uint64_t> sampleRvas;   // ilk bulguların offset/RVA'ları
};
struct DisasmVerdict {
    int opaque, jumpNext, jumpChain, dynCall, ud2;
    int hits, total;
    bool obfuscated;
    std::string summary;
};
// ham bayt tarayıcı — pe_file.cpp (mod 3) da hedef section'lar için çağırır
AntiDisasmCounts scanAntiDisasmBytes(const uint8_t* p, size_t n);
// mod 1: kendi imajımızın .text'ini tarar (Windows PE / Linux ELF gerçek bayt)
DisasmVerdict scanSelfAntiDisasm(Registry& reg);

// ============================== HOOK TARAMASI (batch-8 beslemesi) ===========
// Aileler: function_hooking(278) iat_patch(1112) unhooking(173)
//          memory_write_patch(56) — inline hook, hotpatch, IAT yonlendirme,
//          disk ntdll .text karsilastirmasi (unhook), .text CRC bütünlüğü.
struct HookVerdict {
    bool   hooked;
    int    hits, total;
    int    iatSuspicious, inlineHits, patchedBytes;
    std::string summary;
    std::vector<Metric> extra;
};
HookVerdict detectHooks(Registry& reg);

// ============================== ORTAM DENETİMİ ==============================
// Aileler: parent_process_check(214) session_terminal(12) process_enumeration(64)
struct EnvVerdict {
    int  sameExe, totalProcs, sessions;
    bool parentSuspicious;
    std::string parentName, summary;
};
EnvVerdict checkEnvironment(Registry& reg, const std::string& ownName);

// ============================== ENJEKSİYON GUARD ===========================
// Aileler: injection(64) findwindow_scan(47)
struct InjVerdict {
    bool  injected;
    int   foreignThreads, unknownMods;
    std::string summary;
};
InjVerdict checkInjection(Registry& reg);

// ============================== HWID ========================================
struct HwidResult { std::string composite; std::vector<Metric> parts; };
HwidResult computeHwid(Registry& reg);

// ============================== MULTICLIENT ENGELLEYİCİ =====================
// Mod 1: kendimiz oyun gibiyiz — ikinci örneği tespit edip ENGELLER.
// Mekanizmalar: isimli mutex, isimli event, paylaşılan bellek örnekleme tablosu,
// dosya kilidi, pencere sınıfı taraması, oturum (session) sayımı, HWID tabanlı sayaç.
enum class McDecision { Allowed, Blocked };
struct McResult {
    McDecision  decision;
    std::string reasons;   // hangi metrik tetikledi
    std::vector<Metric> metrics;
    int instancesSeen;
};
McResult enforceMulticlientBlock(Registry& reg, const std::string& appId,
                                 const std::string& hwid, bool pretendSecondInstance);

// ============================== MOD 2: PROCESS İNCELEMESİ ====================
struct TargetProcess {
    bool        found;
    std::string name;
    uint64_t    pid;
    std::string exePath;
    std::string cmdline;
};
TargetProcess findTargetProcess(uint64_t pid, const std::string& name, bool sim);
// hedefteki multiclient koruması + tüm metrikleri listeler
void inspectRunningProcess(Registry& reg, const TargetProcess& t);

// ============================== MOD 3: PE DOSYA (STATİK) =====================
struct PESection {
    std::string name;
    uint64_t va, vsize, rawSize, rawPtr, chars;
    std::string perms;   // R / RW / RX ...
};
struct PEImport { std::string dll; std::vector<std::string> funcs; std::vector<uint64_t> iatSlots; };  // iatSlots: her thunk'un RVA'si (bypass plani + emu IAT cozumu)
struct PEFinding { std::string kind; std::string value; uint64_t rva; std::string detail; };

struct PEInfo {
    bool valid = false;
    std::string file;
    uint64_t imageBase = 0, entryRva = 0, sizeOfImage = 0, sizeOfHeaders = 0;
    bool isDll = false, is64 = false;
    int machine = 0, subsystem = 0, dllChars = 0;
    uint64_t checksum = 0;
    std::vector<PESection> sections;
    std::vector<PEImport> imports;              // dll başına fonksiyonlar
    std::vector<std::string> exports;
    std::vector<uint64_t> tlsCallbacks;        // RVA'lar (çalıştırılmaz!)
    int relocCount = 0;
    std::vector<std::string> stringsA;          // ASCII ilginç stringler
    std::vector<std::string> stringsW;          // UTF-16 ilginç stringler
    std::vector<PEFinding> findings;            // koruma kanıtları (adresli)
    // anti-disasm derin tarama toplamları (disasm_guard — oturum-10)
    int disasmOpaque = 0, disasmJmpNext = 0, disasmChain = 0, disasmDynCall = 0, disasmUd2 = 0;
};
// Dosyayı AÇMADAN, Windows yükleyicisinin yapacağı bellek haritasını çıkarır.
PEInfo parsePE(const std::string& path);
void   reportPE(Registry& reg, const PEInfo& pe);                 // metrik dökümü
void   printMemoryMap(const PEInfo& pe);                          // "bellek nasıl görünürdü"
std::string bypassPlan(const PEInfo& pe);                        // korumayı etkisizleştirme planı

// ============================== MOD 3: UNİCORN ÖNİZLEME ======================
// .mgemu planı üretir (tools/unicorn_preview.py koşturur; stack'li koşabilir)
bool writeEmuPlan(const PEInfo& pe, const std::string& outPath, int steps, bool bypassMode);
int  runUnicornPreview(const std::string& planPath);              // 0 = temiz

}  // namespace mg
