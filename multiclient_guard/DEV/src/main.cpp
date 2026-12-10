// ============================================================================
//  main.cpp — multiclient_guard DEV (mcg) 3 modlu komut satırı
//    MODE 1: bizim multiclient engelleyicimiz (oyun gibi davranır; TÜM metrikler
//            + debug log: mcg_debug.log; ikinci örnek simülasyonu: --second)
//    MODE 2: çalışan bir multiclient process'i inceler (pid/isim; hedef yoksa --demo)
//    MODE 3: korumalı exe/dll — dosyayı AÇMADAN bellek görünümü (statik PE) +
//            Unicorn emülasyon önizlemesi (--emu), bypass doğrulaması (--bypass)
//  Örnekler:
//    mcg --mode 1 --app MyGame
//    mcg --mode 1 --app MyGame --second        (engelleme davranışı)
//    mcg --mode 2 --name GameClient --demo
//    mcg --mode 3 --file hedef.exe --emu --steps 4000
//    mcg --mode 3 --file hedef.exe --emu --bypass
// ============================================================================
#include "mg/checks.h"
#include <cstring>

using namespace mg;

static void banner() {
    printf("========================================================================\n");
    printf(" multiclient_guard DEV — 3 modlu multiclient/VM koruma araci\n");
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

int main(int argc, char** argv) {
    int mode = 0;
    std::string appId = "MCG_GAME", targetName, peFile;
    uint64_t pid = 0;
    bool second = false, demo = false, emu = false, bypass = false;
    int steps = 2000;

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
        else if (a == "--help" || a == "-h") { banner(); printf(
            " kullanim:\n"
            "   mcg --mode 1 [--app AD] [--second]\n"
            "   mcg --mode 2 (--pid N | --name AD) [--demo]\n"
            "   mcg --mode 3 --file PE [--emu] [--steps N] [--bypass]\n"); return 0; }
    }
    banner();
#ifndef _WIN32
    g_simulatedEnv = true;  // Windows dışı: VMware-guest simülasyonu
#endif

    Registry reg;

    if (mode == 1) {
        // ---------------- MOD 1 ----------------
        logOpen("mcg_debug.log");
        logLine("MODE 1 basladi — uygulama=" + appId + (second ? " (ikinci ornek sim)" : ""));
        printf("\n[MOD 1] Bizim multiclient engelleyicimiz — oyun gibi davraniyoruz.\n");
        printf("Uygulama kimligi: %s\n\n", appId.c_str());

        // 1) VM algılama
        VmVerdict vm = detectVirtualMachine(reg);
        printf("[A] VM TARAMASI  -> %s%s\n", vm.summary.c_str(),
               vm.isVm ? "" : "");
        // 2) Anti-debug
        AdVerdict ad = detectDebugger(reg);
        printf("[B] ANTI-DEBUG   -> %s\n", ad.summary.c_str());
        // 2b) Hook / IAT / unhook / bütünlük (batch-8 aileleri)
        HookVerdict hk = detectHooks(reg);
        printf("[B2] HOOK TARAMASI -> %s\n", hk.summary.c_str());
        // 2c) Ortam: ebeveyn / oturum / kopya sayısı
        EnvVerdict en = checkEnvironment(reg, "mcg");
        printf("[B3] ORTAM DENETIMI -> %s\n", en.summary.c_str());
        // 2d) Enjeksiyon: yabancı thread / bilinmeyen modül / pencere taraması
        InjVerdict inj = checkInjection(reg);
        printf("[B4] ENJEKSIYON GUARD -> %s\n", inj.summary.c_str());
        // 2e) Derin anticheat — algoritma madenciliği beslemesi (al-khaser + top repolar)
        DeepVerdict dp = detectDeepAnticheat(reg);
        printf("[B5] DERIN ANTICHEAT -> %s\n", dp.summary.c_str());
        // 2f) Anti-disassembly guard — obfuscation taraması (oturum-10)
        DisasmVerdict dg = scanSelfAntiDisasm(reg);
        printf("[B6] DISASM GUARD   -> %s\n", dg.summary.c_str());
        // 3) HWID
        HwidResult hw = computeHwid(reg);
        // 4) Multiclient engelleyici
        McResult mc = enforceMulticlientBlock(reg, appId, hw.composite, second);
        printf("[C] HWID         -> %s...\n", hw.composite.substr(0, 24).c_str());
        printf("[D] ENGELLEYICI  -> karar: %s\n",
               mc.decision == McDecision::Blocked ? "BLOKLANDI" : "IZIN VERILDI");
        if (mc.decision == McDecision::Blocked)
            printf("     nedenler   : %s\n", mc.reasons.c_str());

        // metrik dökümü (konsol + debug log)
        for (auto& m : reg.metrics) logMetric(m);
        printCategory(reg, "vm", "VM / HYPERVISOR METRIKLERI");
        printCategory(reg, "ad", "ANTI-DEBUG METRIKLERI");
        printCategory(reg, "hk", "HOOK / IAT / BÜTÜNLÜK METRIKLERI (batch-8)");
        printCategory(reg, "env", "ORTAM / EBEVEYN / OTURUM METRIKLERI");
        printCategory(reg, "inj", "ENJEKSIYON / PENCERE METRIKLERI");
        printCategory(reg, "dp", "DERIN ANTICHEAT METRIKLERI (al-khaser madenciligi)");
        printCategory(reg, "dis", "ANTI-DISASSEMBLY METRIKLERI (oturum-10)");
        printCategory(reg, "hw", "HWID METRIKLERI");
        printCategory(reg, "mc", "MULTICLIENT ENGELLEYICI METRIKLERI");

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
        printf(" DerinAnti   : %s (%d/%d vektor — LFH/KUSER/TF/NtYield/Job/Wine...)\n",
               dp.debugger ? "DERIN IZ VAR" : "temiz", dp.hits, dp.total);
        printf(" Disasm      : %s (opak=%d jnext=%d chain=%d dyncall=%d)\n",
               dg.obfuscated ? "OBFUSKASYON IZI" : "temiz",
               dg.opaque, dg.jumpNext, dg.jumpChain, dg.dynCall);
        printf(" HWID        : %.32s\n", hw.composite.c_str());
        printf(" Instance    : %s (gorulen=%d)\n",
               mc.decision == McDecision::Blocked ? "ENGELLENDI (multiclient korumasi calisiyor)"
                                                  : "IZIN (ilk ornek)",
               mc.instancesSeen);
        logLine("SONUC: vm=" + std::string(vm.isVm ? "VM" : "host") + " dbg=" +
                 (ad.debugger ? "var" : "yok") + " hook=" +
                 (hk.hooked ? "var" : "yok") + " inj=" +
                 (inj.injected ? "var" : "yok") + " deep=" +
                 (dp.debugger ? "var" : "yok") + " disasm=" +
                 (dg.obfuscated ? "obf" : "temiz") + " mc=" +
                 (mc.decision == McDecision::Blocked ? "BLOCKED" : "ALLOWED"));
        logClose();
        return (mc.decision == McDecision::Blocked) ? 2 : 0;
    }

    if (mode == 2) {
        // ---------------- MOD 2 ----------------
        logOpen("mcg_debug.log");
        logLine("MODE 2 basladi");
        printf("\n[MOD 2] Calisan multiclient process incelemesi.\n");
        TargetProcess t = findTargetProcess(pid, targetName, demo);
        if (!t.found) {
            printf("Hedef bulunamadi. --pid N | --name X | --demo deneyin.\n");
            return 1;
        }
        printf("Hedef: %s (pid %llu)\n", t.name.c_str(), (unsigned long long)t.pid);
        inspectRunningProcess(reg, t);
        for (auto& m : reg.metrics) logMetric(m);
        printCategory(reg, "target", "HEDET METRIKLERI");
        // özet
        int prot = reg.scoreCategory("target");
        printf("\n=== SONUC ===\nKoruma skoru: %d — ", prot);
        for (auto& m : reg.metrics)
            if (m.id == "PROC.VERDICT") printf("%s\n", m.evidence.c_str());
        logClose();
        return 0;
    }

    if (mode == 3) {
        // ---------------- MOD 3 ----------------
        logOpen("mcg_debug.log");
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
            if (rc == 127) { printf("[emu] unicorn araci bulunamadi — statik plan yeterli.\n"); }
        }
        logClose();
        return 0;
    }

    banner();
    printf("\nmod secilmedi. --help\n");
    return 1;
}
