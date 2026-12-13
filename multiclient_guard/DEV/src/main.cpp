// ============================================================================
//  main.cpp — multiclient_guard DEV (mcg) SSS 3 modlu komut satırı (v2.0)
//    MODE 1: bizim multiclient engelleyicimiz (oyun gibi davranır; TÜM metrikler
//            + debug log + SSS karar kartı + rapor)
//    MODE 2: çalışan bir multiclient process'i inceler (pid/isim; hedef yoksa --demo)
//    MODE 3: korumalı exe/dll — dosyayı AÇMADAN bellek görünümü (statik PE) +
//            Unicorn emülasyon önizlemesi (--emu), bypass doğrulaması (--bypass)
//    EK:    --selftest, --sigscan DOSYA, --kernel, --coverage, --report/--html/--md/--csv,
//            --rules PAKET, --config DOSYA, --watch
//  Örnekler:
//    mcg --mode 1 --app MyGame --report out.json --html out.html
//    mcg --mode 1 --app MyGame --second        (engelleme davranışı, exit 2)
//    mcg --mode 2 --name GameClient --demo
//    mcg --mode 3 --file hedef.exe --emu --steps 4000
//    mcg --mode 3 --file hedef.exe --emu --bypass
//    mcg --selftest
// ============================================================================
#include "mg/checks.h"
#include "mg/rule_engine.h"
#include "mg/report.h"
#include "mg/sig_scan.h"
#include "mg/self_guard.h"
#include "mg/config.h"
#include "mg/kernel_bridge.h"
#include "mg/selftest.h"
#include "mg/hardcore_table.h"
#include <cstring>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>

using namespace mg;

static const char* TOOL_VERSION = "2.0.0-sss";

static void banner() {
    printf("========================================================================\n");
    printf(" multiclient_guard DEV v%s — 3 modlu multiclient/VM koruma araci\n", TOOL_VERSION);
    printf(" repo: 0xByteDeveloper/REPO_COLLECTION_AI -> multiclient_guard/DEV\n");
#ifdef _WIN32
    printf(" platform: Windows (GERCEK OLcum modu)\n");
#else
    printf(" platform: Windows disi derleme (SIMULASYON: VMware-guest, MC=SIM)\n");
#endif
    printf("========================================================================\n");
}

static void printCategory(Registry& reg, const char* cat, const char* title) {
    printf("\n--- %s ---\n", title);
    printf("%-38s %-40s %6s\n", "METRIC", "KANIT", "DURUM");
    for (auto& m : reg.metrics) {
        if (m.category == cat)
            printf("%-38s %-40s %6s\n", m.id.c_str(), m.evidence.substr(0, 40).c_str(), stStr(m.status));
    }
}

static std::string readFile(const std::string& path, size_t maxBytes = 2u << 20) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return "";
    std::stringstream ss;
    char buf[65536];
    size_t total = 0;
    while (f && total < maxBytes) {
        f.read(buf, sizeof buf);
        std::streamsize g = f.gcount();
        if (g <= 0) break;
        ss.write(buf, g);
        total += (size_t)g;
    }
    return ss.str();
}

static void usage() {
    banner();
    printf(
        " kullanim:\n"
        "   mcg --mode 1 [--app AD] [--second] [--report J] [--html H] [--md M] [--csv C]\n"
        "   mcg --mode 2 (--pid N | --name AD | --demo | --all) [--report J]\n"
        "   mcg --mode 3 --file PE [--emu] [--steps N] [--bypass] [--report J]\n"
        "   mcg --selftest                 birim/regresyon testleri\n"
        "   mcg --sigscan DOSYA            bayt imza taramasi (YARA-lite)\n"
        "   mcg --kernel                   cekirdek koprusu (\\\\.\\MCGGuard)\n"
        "   mcg --coverage                 aile <-> modul kapsam haritasi\n"
        "   mcg --config DOSYA             anahtar=deger yapilandirma\n"
        "   mcg --rules PAKET.json         harici kural paketi\n"
        "   mcg --watch                    oz-butunluk watchdog (surekli)\n"
        "   mcg --export-yara DOSYA         kural paketini YARA olarak disa aktar\n");
}

static void emitReports(ReportData& rd, const Config& cfg) {
    if (!cfg.reportJson.empty()) {
        if (writeJsonReport(rd, cfg.reportJson)) printf("[rapor] JSON -> %s\n", cfg.reportJson.c_str());
        else printf("[rapor] JSON yazilamadi: %s\n", cfg.reportJson.c_str());
    }
    if (!cfg.reportHtml.empty()) {
        if (writeHtmlReport(rd, cfg.reportHtml)) printf("[rapor] HTML -> %s\n", cfg.reportHtml.c_str());
    }
    if (!cfg.reportMd.empty()) {
        if (writeMarkdownReport(rd, cfg.reportMd)) printf("[rapor] MD   -> %s\n", cfg.reportMd.c_str());
    }
    if (!cfg.reportCsv.empty()) {
        if (writeCsvIoc(rd, cfg.reportCsv)) printf("[rapor] CSV  -> %s\n", cfg.reportCsv.c_str());
    }
    printVerdictCard(rd);
}

int main(int argc, char** argv) {
    int mode = 0;
    std::string appId = "MCG_GAME", targetName, peFile, cfgPath, rulesPath, sigFile, yaraPath;
    uint64_t pid = 0;
    bool second = false, demo = false, emu = false, bypass = false;
    bool selftest = false, kernel = false, coverage = false, watch = false, allProcs = false;
    int steps = 2000;
    Config cfg;

    // ---- komut satırı ----
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--mode" && i + 1 < argc) mode = atoi(argv[++i]);
        else if (a == "--app" && i + 1 < argc) appId = argv[++i];
        else if (a == "--pid" && i + 1 < argc) pid = strtoull(argv[++i], nullptr, 0);
        else if (a == "--name" && i + 1 < argc) targetName = argv[++i];
        else if (a == "--file" && i + 1 < argc) peFile = argv[++i];
        else if (a == "--second") second = true;
        else if (a == "--demo") demo = true;
        else if (a == "--emu") emu = true;
        else if (a == "--bypass") bypass = true;
        else if (a == "--steps" && i + 1 < argc) steps = atoi(argv[++i]);
        else if (a == "--selftest") selftest = true;
        else if (a == "--kernel") kernel = true;
        else if (a == "--coverage") coverage = true;
        else if (a == "--watch") watch = true;
        else if (a == "--all") allProcs = true;
        else if (a == "--hardcore") { printHardcoreUniverse(); return 0; }
        else if (a == "--config" && i + 1 < argc) cfgPath = argv[++i];
        else if (a == "--rules" && i + 1 < argc) rulesPath = argv[++i];
        else if (a == "--export-yara" && i + 1 < argc) yaraPath = argv[++i];
        else if (a == "--sigscan" && i + 1 < argc) sigFile = argv[++i];
        else if (a == "--report" && i + 1 < argc) cfg.reportJson = argv[++i];
        else if (a == "--json" && i + 1 < argc) cfg.reportJson = argv[++i];
        else if (a == "--html" && i + 1 < argc) cfg.reportHtml = argv[++i];
        else if (a == "--md" && i + 1 < argc) cfg.reportMd = argv[++i];
        else if (a == "--csv" && i + 1 < argc) cfg.reportCsv = argv[++i];
        else if (a == "--help" || a == "-h") { usage(); return 0; }
    }

    if (selftest) return runSelfTest();

    // ---- yapılandırma (CLI > ortam > dosya > varsayılan) ----
    ConfigLoader cl;
    if (!cfgPath.empty()) {
        std::string err;
        if (!cl.loadFile(cfgPath, &err)) {
            fprintf(stderr, "[config] %s\n", err.c_str());
            return 1;
        }
        cl.applyEnv();
        Config fc = cl.config();
        if (cfg.reportJson.empty()) cfg.reportJson = fc.reportJson;
        if (cfg.reportHtml.empty()) cfg.reportHtml = fc.reportHtml;
        if (cfg.reportMd.empty())   cfg.reportMd   = fc.reportMd;
        if (cfg.reportCsv.empty())  cfg.reportCsv  = fc.reportCsv;
        if (cfg.app == "MCG_GAME")  cfg.app        = fc.app;
        if (cfg.logPath == "mcg_debug.log") cfg.logPath = fc.logPath;
        cfg.watchMs = fc.watchMs;
        cfg.verbose = fc.verbose;
        cfg.kernel  = cfg.kernel || fc.kernel;
        if (rulesPath.empty() && !fc.rulePack.empty()) rulesPath = fc.rulePack;
        if (appId == "MCG_GAME" && !fc.app.empty() && fc.app != "MCG_GAME") appId = fc.app;
    }

    // ---- kural paketi ----
    RulePack pack;
    pack.loadBuiltins();
    if (!rulesPath.empty()) {
        std::string err;
        if (pack.loadFile(rulesPath, &err))
            printf("[kural] harici paket yuklendi: %s (%zu kural)\n", rulesPath.c_str(), pack.size());
        else
            fprintf(stderr, "[kural] yuklenemedi: %s\n", err.c_str());
    }

    if (!yaraPath.empty()) {
        if (pack.exportYara(yaraPath)) {
            printf("[yara] %s yazildi (%zu kural)\n", yaraPath.c_str(), pack.size());
            return 0;
        }
        fprintf(stderr, "[yara] yazilamadi: %s\n", yaraPath.c_str());
        return 1;
    }

    // ---- kapsam haritası ----
    if (coverage) {
        std::string cov = readFile("COVERAGE.md", 512 * 1024);
        if (cov.empty()) {
            printf("COVERAGE.md bulunamadi (DEV dizininden calistirin).\n");
        } else {
            printf("%s", cov.c_str());
        }
        return 0;
    }

    // ---- tek dosya imza taraması ----
    if (!sigFile.empty()) {
        banner();
        SigScanner sc;
        sc.loadBuiltins();
        Registry r;
        auto hits = sc.scanFile(sigFile, 400);
        printf("[sigscan] %s — %zu isabet\n", sigFile.c_str(), hits.size());
        sc.emitMetrics(hits, r, "sig");
        std::map<std::string, int> byId;
        for (auto& h : hits) byId[h.id]++;
        for (auto& kv : byId)
            printf("  %-22s %3d  %s\n", kv.first.c_str(), kv.second, "aday");
        for (size_t i = 0; i < hits.size() && i < 6; i++)
            printf("    @0x%s  %s\n", hex64(hits[i].offset).c_str(), hits[i].bytesHex.c_str());
        ReportData rd;
        rd.mode = "sigscan"; rd.target = sigFile; rd.reg = &r;
        rd.verdict = computeVerdict(r, {});
        emitReports(rd, cfg);
        return hits.empty() ? 0 : 3;
    }

    banner();
#ifndef _WIN32
    g_simulatedEnv = true;
#endif

    Registry reg;

    // ============================ MOD 1 ============================
    if (mode == 1) {
        logOpen(cfg.logPath);
        logLine(std::string("MODE 1 basladi — uygulama=") + appId + (second ? " (ikinci ornek sim)" : ""));
        printf("\n[MOD 1] Bizim multiclient engelleyicimiz — oyun gibi davraniyoruz.\n");
        printf("Uygulama kimligi: %s\n\n", appId.c_str());

        VmVerdict vm = detectVirtualMachine(reg);
        printf("[A] VM TARAMASI  -> %s\n", vm.summary.c_str());
        AdVerdict ad = detectDebugger(reg);
        printf("[B] ANTI-DEBUG   -> %s\n", ad.summary.c_str());
        HookVerdict hk = detectHooks(reg);
        printf("[B2] HOOK TARAMASI -> %s\n", hk.summary.c_str());
        EnvVerdict en = checkEnvironment(reg, "mcg");
        printf("[B3] ORTAM DENETIMI -> %s\n", en.summary.c_str());
        InjVerdict inj = checkInjection(reg);
        printf("[B4] ENJEKSIYON GUARD -> %s\n", inj.summary.c_str());
        DeepVerdict dp = detectDeepAnticheat(reg);
        printf("[B5] DERIN ANTICHEAT -> %s\n", dp.summary.c_str());
        DisasmVerdict dg = scanSelfAntiDisasm(reg);
        printf("[B6] DISASM GUARD   -> %s\n", dg.summary.c_str());
        // SSS: oz-butunluk + cekirdek telemetrisi
        SelfGuard sguard;
        sguard.init(reg);
        sguard.verify(reg);
        sguard.checkDebugger(reg);
        if (kernel) emitKernelMetrics(reg);
        else reg.sim("KERNEL.BRIDGE", "Cekirdek koprusu", "self", 12,
                     "SIM: --kernel ile acilir", "\\\\.\\MCGGuard IOCTL");

        HwidResult hw = computeHwid(reg);
        McResult mc = enforceMulticlientBlock(reg, appId, hw.composite, second);
        printf("[C] HWID         -> %s...\n", hw.composite.substr(0, 24).c_str());
        printf("[D] ENGELLEYICI  -> karar: %s\n",
               mc.decision == McDecision::Blocked ? "BLOKLANDI" : "IZIN VERILDI");
        if (mc.decision == McDecision::Blocked)
            printf("     nedenler   : %s\n", mc.reasons.c_str());

        // SSS: kural paketi taramasi (kendi imaj + debug log)
        std::string selfBin = readFile("/proc/self/exe", 4u << 20);
        auto ruleHits = pack.scanText(selfBin, 0, 80);
        std::string logTxt = readFile(cfg.logPath, 1u << 20);
        auto logHits = pack.scanText(logTxt, 0, 40);
        ruleHits.insert(ruleHits.end(), logHits.begin(), logHits.end());
        printf("[E] KURAL PAKETI -> %zu kural isabeti (%zu kural)\n", ruleHits.size(), pack.size());

        for (auto& m : reg.metrics) logMetric(m);
        printCategory(reg, "vm", "VM / HYPERVISOR METRIKLERI");
        printCategory(reg, "ad", "ANTI-DEBUG METRIKLERI");
        printCategory(reg, "hk", "HOOK / IAT / BUTUNLUK METRIKLERI");
        printCategory(reg, "env", "ORTAM / EBEVEYN / OTURUM METRIKLERI");
        printCategory(reg, "inj", "ENJEKSIYON / PENCERE METRIKLERI");
        printCategory(reg, "dp", "DERIN ANTICHEAT METRIKLERI");
        printCategory(reg, "dis", "ANTI-DISASSEMBLY METRIKLERI");
        printCategory(reg, "self", "OZ-BUTUNLUK / CEKIRDEK METRIKLERI");
        printCategory(reg, "hw", "HWID METRIKLERI");
        printCategory(reg, "mc", "MULTICLIENT ENGELLEYICI METRIKLERI");

        ReportData rd;
        rd.mode = "1"; rd.target = appId; rd.reg = &reg;
        rd.verdict = computeVerdict(reg, ruleHits);
        rd.hits = ruleHits;
        rd.notes.push_back("mod 1: kendi engelleyici + tum metrikler");
        rd.extra["rule_pack_version"] = pack.version();
        rd.extra["rule_pack_sha256"] = pack.hash();

        printf("\n=== SONUC ===\n");
        printf(" VM          : %s (%s) skor=%d vektor=%d isabet=%d\n",
               vm.isVm ? "SANAL MAKINE" : "host", vm.vendor.c_str(), vm.score, vm.total, vm.hits);
        printf(" Debugger    : %s\n", ad.debugger ? "TESPIT EDILDI" : "yok");
        printf(" Hook        : %s (inline=%d iat=%d ntdll_fark=%d)\n",
               hk.hooked ? "API HOOK TESPIT EDILDI" : "temiz", hk.inlineHits, hk.iatSuspicious, hk.patchedBytes);
        printf(" Ortam       : ebeveyn=%s ayni_exe=%d oturum=%d\n",
               en.parentName.c_str(), en.sameExe, en.sessions);
        printf(" Enjeksiyon  : %s (yabanci_thread=%d bilinmeyen_modul=%d)\n",
               inj.injected ? "TESPIT EDILDI" : "temiz", inj.foreignThreads, inj.unknownMods);
        printf(" DerinAnti   : %s (%d/%d vektor)\n",
               dp.debugger ? "DERIN IZ VAR" : "temiz", dp.hits, dp.total);
        printf(" Disasm      : %s (opak=%d jnext=%d chain=%d dyncall=%d)\n",
               dg.obfuscated ? "OBFUSKASYON IZI" : "temiz",
               dg.opaque, dg.jumpNext, dg.jumpChain, dg.dynCall);
        printf(" HWID        : %.32s\n", hw.composite.c_str());
        printf(" Instance    : %s (gorulen=%d)\n",
               mc.decision == McDecision::Blocked ? "ENGELLENDI (multiclient korumasi calisiyor)"
                                                  : "IZIN (ilk ornek)",
               mc.instancesSeen);
        emitReports(rd, cfg);
        logLine("SONUC: vm=" + std::string(vm.isVm ? "VM" : "host") + " dbg=" +
                (ad.debugger ? "var" : "yok") + " hook=" + (hk.hooked ? "var" : "yok") +
                " inj=" + (inj.injected ? "var" : "yok") + " deep=" +
                (dp.debugger ? "var" : "yok") + " disasm=" +
                (dg.obfuscated ? "obf" : "temiz") + " mc=" +
                (mc.decision == McDecision::Blocked ? "BLOCKED" : "ALLOWED") +
                " skor=" + std::to_string(rd.verdict.score));
        logClose();

        if (watch) {
            sguard.startWatchdog(reg, 2000);
            printf("[watch] oz-butunluk watchdog basladi — Ctrl+C ile durdurun.\n");
            for (int i = 0; i < 3600; i++) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                if (sguard.state().tampered) {
                    printf("[watch] TAMPER tespit edildi — cikis 4.\n");
                    return 4;
                }
            }
        }
        return (mc.decision == McDecision::Blocked) ? 2 : 0;
    }

    // ============================ MOD 2 ============================
    if (mode == 2) {
        logOpen(cfg.logPath);
        logLine("MODE 2 basladi");
        printf("\n[MOD 2] Calisan multiclient process incelemesi.\n");
        if (allProcs) {
            auto scores = scanAllProcesses();
            printf("[MOD 2 --all] koruma izi tasiyan surecler: %zu\n", scores.size());
            printf("%-8s %-28s %6s  %s\n", "PID", "SUREC", "SKOR", "NEDEN");
            for (auto& s2 : scores)
                printf("%-8llu %-28s %6d  %s\n", (unsigned long long)s2.pid,
                       s2.name.c_str(), s2.score, s2.reasons.c_str());
            Registry r2;
            for (size_t i = 0; i < scores.size() && i < 20; i++)
                r2.hit("PROC.ALL." + std::to_string(i), "Surec koruma izi", "target", scores[i].score,
                       scores[i].name + " pid=" + std::to_string(scores[i].pid));
            ReportData rd;
            rd.mode = "2-all"; rd.target = "tum surecler"; rd.reg = &r2;
            rd.verdict = computeVerdict(r2, {});
            rd.notes.push_back("mod 2 --all: " + std::to_string(scores.size()) + " aday surec");
            emitReports(rd, cfg);
            logClose();
            return 0;
        }
        TargetProcess t = findTargetProcess(pid, targetName, demo);
        if (!t.found) {
            printf("Hedef bulunamadi. --pid N | --name X | --demo deneyin.\n");
            return 1;
        }
        printf("Hedef: %s (pid %llu)\n", t.name.c_str(), (unsigned long long)t.pid);
        inspectRunningProcess(reg, t);
        // hedef dosya varsa imza + kural taraması
        std::vector<RuleHit> ruleHits;
        if (!t.exePath.empty()) {
            std::string bin = readFile(t.exePath, 4u << 20);
            ruleHits = pack.scanText(bin, 0, 60);
            SigScanner sc; sc.loadBuiltins();
            auto sh = sc.scanFile(t.exePath, 60);
            sc.emitMetrics(sh, reg, "sig");
            printf("[E] KURAL/IMZA -> kural=%zu imza=%zu\n", ruleHits.size(), sh.size());
        }
        for (auto& m : reg.metrics) logMetric(m);
        printCategory(reg, "target", "HEDEF METRIKLERI");
        printCategory(reg, "sig", "IMZA METRIKLERI");
        int prot = reg.scoreCategory("target");
        printf("\n=== SONUC ===\nKoruma skoru: %d — ", prot);
        for (auto& m : reg.metrics)
            if (m.id == "PROC.VERDICT") printf("%s\n", m.evidence.c_str());
        ReportData rd;
        rd.mode = "2"; rd.target = t.name + " pid=" + std::to_string(t.pid); rd.reg = &reg;
        rd.verdict = computeVerdict(reg, ruleHits);
        rd.hits = ruleHits;
        rd.notes.push_back("mod 2: hedef surec incelemesi");
        rd.extra["rule_pack_version"] = pack.version();
        rd.extra["rule_pack_sha256"] = pack.hash();
        emitReports(rd, cfg);
        logClose();
        return 0;
    }

    // ============================ MOD 3 ============================
    if (mode == 3) {
        logOpen(cfg.logPath);
        logLine("MODE 3 basladi — file=" + peFile);
        if (peFile.empty()) {
            printf("kullanim: mcg --mode 3 --file hedef.exe [--emu] [--steps N] [--bypass]\n");
            return 1;
        }
        printf("\n[MOD 3] Korumali exe/dll dosyayi ACMADAN inceliyoruz.\n");
        PEInfo pe = parsePE(peFile);
        if (!pe.valid) {
            printf("GECERSIZ PE: %s\n", peFile.c_str());
            return 1;
        }
        printMemoryMap(pe);
        reportPE(reg, pe);
        // kural paketi: stringler + importlar
        std::string blob;
        for (auto& s : pe.stringsA) { blob += s; blob += '\n'; }
        for (auto& s : pe.stringsW) { blob += s; blob += '\n'; }
        for (auto& im : pe.imports) { blob += im.dll; blob += ' '; }
        auto ruleHits = pack.scanText(blob, 0, 80);
        printf("[E] KURAL PAKETI -> %zu isabet\n", ruleHits.size());
        for (auto& m : reg.metrics) logMetric(m);
        printCategory(reg, "pe", "PE / KORUMA METRIKLERI");
        printf("%s", bypassPlan(pe).c_str());

        if (emu) {
            std::string plan = peFile + ".mgemu.json";
            if (!writeEmuPlan(pe, plan, steps, bypass)) {
                printf("[emu] plan yazilamadi: %s\n", plan.c_str());
                return 1;
            }
            printf("\n  emulasyon plani yazildi: %s\n", plan.c_str());
            int rc = runUnicornPreview(plan);
            if (rc == 127) printf("[emu] unicorn araci bulunamadi — statik plan yeterli.\n");
        }
        ReportData rd;
        rd.mode = "3"; rd.target = peFile; rd.reg = &reg;
        rd.verdict = computeVerdict(reg, ruleHits);
        rd.hits = ruleHits;
        rd.notes.push_back("mod 3: statik bellek haritasi + bypass plani");
        rd.extra["rule_pack_version"] = pack.version();
        rd.extra["rule_pack_sha256"] = pack.hash();
        for (auto& f : pe.findings) {
            if (rd.findings.size() < 80)
                rd.findings.push_back({f.kind, f.value, f.rva, f.detail});
        }
        rd.extra["entry_rva"] = hex64(pe.entryRva);
        rd.extra["image_base"] = hex64(pe.imageBase);
        emitReports(rd, cfg);
        logClose();
        return 0;
    }

    usage();
    return 1;
}
