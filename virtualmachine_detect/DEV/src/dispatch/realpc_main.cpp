// vmd — realpc_main.cpp (Mod 4: VM_REALPC_controlmanager konsol front-end, D5-1)
// Desen: ControlManagerCMD.cpp:2999-3190 tek-atış argv dağıtıcısı (REPL değil).
// Komut seti:
//   vmd_realpc inv                       — x1: VM envanteri (vmrun list + vmls + .vmx)
//   vmd_realpc power <verb> <vmx>         — ▶/⏸/⏵/⏻(guest|hard)/⟳/⏲ güç kontrolü
//   vmd_realpc vmxpatch <vmx> [mac] [--dry] — Katman 1 (.vmx yaması; --dry = plan)
//   vmd_realpc rollback <vmx>              — D5-6: yedekten geri al
//   vmd_realpc audit <vmx>                 — D5-6: katman-1 denetim tablosu
//   vmd_realpc rampatch <vmx> [--vmem <f>] — Katman 2 (SMBIOS/KSD/ACPI; motor zinciri)
//   vmd_realpc guestfix [proc]             — Katman 3 (vekil C2; vmtoolsd öntanımlı)
//   vmd_realpc metrics <vmx>               — D5-5 skor paneli + TÜM METRİKLER GEÇTİ
//   vmd_realpc selftest                    — taşınabilir katman-1 metin testleri
#include "vmd/vmrealpc.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace vmd {
namespace realpc {

static int usage() {
    std::puts("VM_REALPC_controlmanager (Mod 4) — VMware'i gercek-PC'ye donusturme");
    std::puts("  inv                        x1: VM envanteri + guc fiilleri");
    std::puts("  power <verb> <vmx>         start|suspend|resume|shutdown|stophard|reset|pause|unpause");
    std::puts("  vmxpatch <vmx> [mac] [--dry] Katman 1: .vmx yamasi");
    std::puts("  rollback <vmx>              Katman 1 geri al (yedekten)");
    std::puts("  audit <vmx>                 katman-1 denetim tablosu");
    std::puts("  rampatch <vmx> [--vmem f]   Katman 2: SMBIOS/KSD/ACPI RAM yamasi");
    std::puts("  guestfix [proc]             Katman 3: vekil C2 (vmtoolsd oncelikli)");
    std::puts("  ssn [proc]                 vekil ntdll export + Nt* SSN cozum tablosu");
    std::puts("  metrics <vmx> [--guest u p]    D5-5 skor paneli (+konuk-içi ölçüm)");
    std::puts("  selftest                    tasinabilir katman-1 testleri");
    return 1;
}

static void w2a(const std::wstring& w, std::string& s) { s.assign(w.begin(), w.end()); }

#if defined(VMD_OS_WINDOWS)

static int cmd_inventory() {
    std::string err;
    auto vms = x1_inventory(&err);
    if (vms.empty()) { std::printf("envanter bos (%s)\n", err.c_str()); return 1; }
    std::printf("X1 — SANAL MAKINE ENVANTERI (Mod 4 / D5-1)\n");
    std::printf("------------------------------------------------\n");
    int i = 0;
    for (auto& v : vms) {
        std::printf("[%d] %s — %s — %u MB — %s\n", i,
                    v.displayName.empty() ? "?" : v.displayName.c_str(),
                    v.guestOs.c_str(), v.memMB,
                    v.running ? "CALISIYOR" : v.suspended ? "ASKIDA" : "KAPALI");
        std::string p; w2a(v.vmxPath, p);
        std::printf("    %s\n", p.c_str());
        std::printf("    ▶ ▶/⏸/⏵/⏻(g|h)/⟳/⏲  — power fiilleri: "
                    "vmd_realpc power <verb> <vmx>\n");
        ++i;
    }
    return 0;
}

static int cmd_power(const char* verb, const std::wstring& vmx) {
    PowerVerb pv;
    if (!std::strcmp(verb, "start"))        pv = PowerVerb::Start;
    else if (!std::strcmp(verb, "resume"))  pv = PowerVerb::Resume;
    else if (!std::strcmp(verb, "suspend"))  pv = PowerVerb::Suspend;
    else if (!std::strcmp(verb, "shutdown")) pv = PowerVerb::ShutdownGuest;
    else if (!std::strcmp(verb, "stophard")) pv = PowerVerb::StopHard;
    else if (!std::strcmp(verb, "reset"))   pv = PowerVerb::Reset;
    else if (!std::strcmp(verb, "pause"))   pv = PowerVerb::Pause;
    else if (!std::strcmp(verb, "unpause")) pv = PowerVerb::Unpause;
    else { std::printf("bilinmeyen fiil: %s\n", verb); return 1; }
    VmrunResult r = x1_power(vmx, pv);
    std::printf("vmrun %s → %s (cikis=%d%s)\n%s\n", verb, r.ok ? "OK" : "HATA",
                r.exitCode, r.timedOut ? " ZAMAN-ASIMI-50s" : "", r.output.c_str());
    return r.ok ? 0 : 2;
}

// motor zincirini ayağa kaldır (privilege → vmx bul → aç → RAM eşle)
static bool engine_init_live(bool relaxed) {
    if (!vg_enable_debug_privilege()) { std::puts("[motor] SeDebugPrivilege yok"); return false; }
    uint32_t pids[16];
    int n = vg_find_vmx_processes(pids, 16, nullptr);
    if (!n) { std::puts("[motor] vmware-vmx.exe calismiyor — VM acik degil"); return false; }
    bool opened = false;
    for (int i = 0; i < n; ++i) if (vg_open_vmx(pids[i], false)) { opened = true; break; }
    if (!opened) { std::puts("[motor] OpenProcess(RW) basarisiz"); return false; }
    if (!vg_locate_guest_ram(relaxed)) { std::puts("[motor] .vmem eslenemedi"); return false; }
    std::printf("[motor] vmx pid=%u ram=%llu MB\n", pids[0],
                (unsigned long long)(vg_ram_size() >> 20));
    return true;
}

static int cmd_rampatch(const std::wstring& vmx, const char* vmemFile) {
    if (vmemFile) {
        std::wstring w(vmemFile, vmemFile + std::strlen(vmemFile));
        // dosya modu: motor globaline vmem yolu ver
        // (vg_locate_guest_ram fileMode dalını kullanmak için basit kurulum)
        std::puts("[motor] dosya modu: askidaki VM .vmem'i");
        // Not: dosya modu vmrealpc.cpp'te VgProbe.fileMode ile kurulur; CLI'dan
        // doğrudan doldurulamaz (kapsülleme) — v1: canlı mod zorunlu, dosya modu API
        // genişletmesi sonraki adım.
        (void)w; (void)vmx;
        std::puts("dosya modu henüz CLI'dan kurulamiyor — canli mod dene");
        return 2;
    }
    if (!engine_init_live(false)) return 2;
    std::puts("[katman2 v2] SMBIOS Type 1 (System Information) GERCEK alan yamasi:");
    auto r1 = rampatch_smbios_type1("Dell Inc.", "OptiPlex 7090", "DESKTOP-7X4K2L");
    for (auto& h : r1.hits) {
        std::string oldS((const char*)h.oldBytes.data(),
                         std::min<size_t>(h.oldBytes.size(), 32));
        std::string newS((const char*)h.newBytes.data(),
                         std::min<size_t>(h.newBytes.size(), 32));
        std::printf("  %-28s gpa=%llX  '%s' -> '%s'  yama=%d dogrulama=%d\n",
                    h.anchor.c_str(), (unsigned long long)h.gpa,
                    oldS.c_str(), newS.c_str(), h.patched ? 1 : 0, h.verified ? 1 : 0);
    }
    std::printf("  SMBIOS T1: yamali=%d dogrulanmis=%d (%s)\n",
                r1.patched, r1.verified, r1.ok ? "OK" : r1.error.c_str());
    std::puts("[katman2] KUSER_SHARED_DATA (PML4[495]):");
    auto r2 = rampatch_ksd();
    std::printf("  KSD: dtb=%llX (%s)\n", (unsigned long long)vg_dtb_system(),
                r2.ok ? "dogrulandi" : r2.error.c_str());
    std::puts("[katman2 v2] Kovan (regf/UTF-16) dize yamasi:");
    auto r4 = rampatch_hive_strings();
    std::printf("  Kovan: eslesen=%d yamali=%d dogrulanmis=%d (%s)\n",
                (int)r4.hits.size(), r4.patched, r4.verified,
                r4.ok ? "OK" : r4.error.c_str());
    std::puts("[katman2] ACPI OEM (APIC tablosu capasi):");
    auto r3 = rampatch_acpi_oem("INTEL ");
    std::printf("  ACPI: eslesen=%d (%s)\n", (int)r3.hits.size(),
                r3.ok ? "OK" : r3.error.c_str());
    vg_shutdown();
    return (r1.ok || r2.ok || r3.ok || r4.ok) ? 0 : 2;
}

static int cmd_guestfix(const char* proc) {
    std::wstring w = proc ? std::wstring(proc, proc + std::strlen(proc))
                          : std::wstring(L"vmtoolsd.exe");
    if (!engine_init_live(true)) return 2;
    ProxyResult r = guestfix_proxy(w);
    std::printf("[katman3] vekil C2 (%ls):\n  thread=%d ripSlot=%llX cave=%llX\n"
                "  hata: %s\n",
                w.c_str(), r.threadFound ? 1 : 0,
                (unsigned long long)r.ripSlotGpa, (unsigned long long)r.caveVa,
                r.error.empty() ? "(yok)" : r.error.c_str());
    vg_shutdown();
    return r.threadFound ? 0 : 2;
}

// guestfix v2: vekilde ntdll export + SSN çözüm tablosu (D5-4 derinleşme)
static int cmd_ssn(const char* proc) {
    std::wstring w = proc ? std::wstring(proc, proc + std::strlen(proc))
                          : std::wstring(L"vmtoolsd.exe");
    if (!engine_init_live(true)) return 2;
    static const char* kWanted[] = {
        "NtSetValueKey", "NtCreateKey", "NtCreateFile", "NtDeleteFile",
        "NtQuerySystemInformation", "NtOpenKey", "NtClose", "NtAllocateVirtualMemory",
    };
    GuestSsn tab[8] = {};
    int n = 0;
    bool ok = guestfix_ssn_report(w, kWanted, 8, tab, &n);
    std::printf("[katman3-SSN] vekil ntdll export cozumu (%ls):\n", w.c_str());
    for (int i = 0; i < 8; ++i)
        std::printf("  %-32s  %s  func=%llX ssn=0x%X\n", tab[i].name,
                    tab[i].ok ? "COZULDU     " : "cozulmedi",
                    (unsigned long long)tab[i].funcVa, tab[i].ssn);
    vg_shutdown();
    return ok ? 0 : 2;
}

static int cmd_metrics(const std::wstring& vmx, const char* guser, const char* gpass) {
    // D5-5: katman-1 denetimi + RAM ölçümleri → skor paneli
    std::string text;
    FILE* f = nullptr; _wfopen_s(&f, vmx.c_str(), L"rb");
    if (f) { char b[65536]; size_t n = fread(b, 1, sizeof(b) - 1, f); b[n] = 0; text = b; fclose(f); }
    ScorePanel p;
    auto rows = vmx_audit(text);
    for (auto& a : rows) {
        MetricRow m; m.name = a.key;
        m.before = a.value; m.after = a.verdict == "GECTI" ? a.want : "(bekliyor)";
        m.pass = a.verdict == "GECTI";
        m.channel = "katman1";
        score_add_row(p, m);
    }
    // RAM ölçüm satırları (motor canlıysa)
    if (engine_init_live(true)) {
        uint64_t dtb = vg_dtb_system();
        MetricRow m; m.name = "KSD (RAM)"; m.channel = "katman2";
        m.before = dtb ? "bulundu" : "yok";
        m.pass = dtb != 0;
        m.after = dtb ? "0xFFFFF78000000000" : "-";
        score_add_row(p, m);
        vg_shutdown();
    } else {
        MetricRow m; m.name = "KSD (RAM)"; m.channel = "katman2";
        m.before = m.after = "motor kapali"; m.pass = false;
        score_add_row(p, m);
    }
    // D5-2: KONUK-İÇİ ÖLÇÜM (vmrun Tools RPC — VMware Tools kuruluysa)
    if (guser && gpass) {
        struct { const char* name; const char* cmd; } probes[] = {
            {"BIOS (reg BIOS)",       "reg query HKLM\\HARDWARE\\DESCRIPTION\\System\\BIOS /v BIOSVersion"},
            {"SMBIOS Serial",        "cmd /c wmic bios get SerialNumber"},
            {"MAC (getmac)",         "cmd /c getmac"},
            {"Üretici (CS)",         "cmd /c wmic cs get Manufacturer"},
        };
        for (auto& pr : probes) {
            VmrunResult r = x1_guest_exec(vmx, guser, gpass, pr.cmd);
            MetricRow m; m.name = pr.name; m.channel = "katman2+3";
            // vmrun çıktısını özetle (ilk anlamlı satır)
            std::string out = r.output;
            // satırları düzleştir: ilk 200 bayt
            if (out.size() > 200) out = out.substr(0, 200) + "...";
            bool vmSig = guest_output_has_vm_signature(r.output);
            m.before = vmSig ? "VM deseni VAR" : "temiz";
            m.after = "gercek-PC deseni";
            m.pass = r.ok && !vmSig;
            score_add_row(p, m);
            std::printf("[konuk] %s → %s\n", pr.name, out.empty() ? "(cikti yok)" : out.substr(0, 120).c_str());
        }
    }
    std::puts(score_render(p).c_str());
    return p.allPassed ? 0 : 2;
}

#endif  // VMD_OS_WINDOWS

// ------------------------------------------------------------------ selftest
// Taşınabilir katman-1 testleri — Linux CI kapsamı (Windows'ta da koşar).
static int selftest() {
    int fail = 0;
    auto chk = [&](bool ok, const char* msg) {
        std::printf("[%s] %s\n", ok ? "ok" : "FAIL", msg);
        if (!ok) ++fail;
    };

    // örnek .vmx metni
    const std::string sample =
        ".encoding = \"UTF-8\"\n"
        "displayName = \"Clone of Admib\"\n"
        "guestOS = \"windows9-64\"\n"
        "memsize = \"2048\"\n"
        "ethernet0.addressType = \"generated\"\n";

    // 1) ayrıştırma
    std::vector<std::pair<std::string, std::string>> kv;
    bool parsed = vmx_parse(sample, kv) && kv.size() == 5;
    chk(parsed, "vmx_parse: 5 anahtar ayrıstırıldı");

    // 2) plan idempotentligi
    auto plan1 = vmx_build_plan(sample, "");
    int sets = 0, keeps = 0;
    for (auto& op : plan1) {
        if (op.action == PatchAction::Set) ++sets;
        else if (op.action == PatchAction::Keep) ++keeps;
    }
    chk(sets == 5 && keeps == 0, "plan: 5 SET / 0 KEEP (hepsi farkli)");

    // 3) uygulama → yeniden plan artık tamamen KEEP olmalı (idempotent)
    //    (geçici dosya üzerinden; taşınabilir yollar)
    const std::string tmpPath = "selftest_tmp.vmx";   // göreli yol: Windows+Linux taşınabilir
    const std::wstring wtmp(tmpPath.begin(), tmpPath.end());
    FILE* f = std::fopen(tmpPath.c_str(), "wb");
    if (f) { std::fwrite(sample.data(), 1, sample.size(), f); std::fclose(f); }
    auto rep = vmx_apply(wtmp, plan1);
    chk(rep.ok && rep.applied == 5, "vmx_apply: 5 anahtar yazildi + yedek alindi");

    std::string after;
    f = std::fopen(tmpPath.c_str(), "rb");
    if (f) { char b[8192]; size_t n = fread(b, 1, sizeof(b) - 1, f); b[n] = 0;
             after = b; std::fclose(f); }
    auto plan2 = vmx_build_plan(after, "");
    int keeps2 = 0;
    for (auto& op : plan2) if (op.action == PatchAction::Keep) ++keeps2;
    chk(keeps2 == (int)plan2.size(), "idempotent: yeniden plan tamamen KEEP");

    // 4) geri alma
    bool rolled = vmx_rollback(wtmp);
    std::string restored;
    f = std::fopen(tmpPath.c_str(), "rb");
    if (f) { char b[8192]; size_t n = fread(b, 1, sizeof(b) - 1, f); b[n] = 0;
             restored = b; std::fclose(f); }
    chk(rolled && restored == sample, "vmx_rollback: yedekten birebir geri alindi");

    // 5) denetim
    auto auditRows = vmx_audit(after);
    int gecti = 0;
    for (auto& a : auditRows) if (a.verdict == "GECTI") ++gecti;
    chk(gecti == 4, "vmx_audit: 4/4 GECTI (yamali metinde)");

    // 6) skor paneli + TÜM METRİKLER GEÇTİ satırı
    ScorePanel p;
    for (auto& a : auditRows) {
        MetricRow m; m.name = a.key; m.before = a.value; m.after = a.want;
        m.pass = a.verdict == "GECTI"; m.channel = "katman1";
        score_add_row(p, m);
    }
    std::string panel = score_render(p);
    chk(p.allPassed && panel.find("TUM METRIKLER GECTI") != std::string::npos,
        "skor paneli: TUM METRIKLER GECTI satiri uretildi");

    std::printf("selftest: %d hata\n", fail);
    return fail ? 1 : 0;
}

int realpc_main(int argc, char** argv) {
    if (argc < 2) return usage();
    const char* cmd = argv[1];

    if (!std::strcmp(cmd, "selftest")) return selftest();

    if (!std::strcmp(cmd, "vmxpatch")) {
        if (argc < 3) return usage();
        std::wstring vmx(argv[2], argv[2] + std::strlen(argv[2]));
        const char* mac = (argc >= 4 && argv[3][0] != '-') ? argv[3] : "";
        bool dry = (argc >= 4 && !std::strcmp(argv[argc - 1], "--dry")) ||
                   (argc >= 5 && !std::strcmp(argv[4], "--dry"));
        std::string text;
        FILE* f = std::fopen(argv[2], "rb");
        if (f) { char b[65536]; size_t n = fread(b, 1, sizeof(b) - 1, f); b[n] = 0;
                 text = b; std::fclose(f); }
        if (text.empty()) { std::printf("vmx okunamadi: %s\n", argv[2]); return 1; }
        auto plan = vmx_build_plan(text, mac ? mac : "");
        std::printf("KATMAN 1 PLANI (%s):\n", dry ? "KURU — yazma yok" : "uygulanacak");
        for (auto& op : plan)
            std::printf("  %-40s %s -> \"%s\"  (%s)\n", op.key.c_str(),
                        op.action == PatchAction::Keep ? "KORU" : "YAZ",
                        op.value.c_str(), op.note.c_str());
        if (dry) return 0;
        auto rep = vmx_apply(vmx, plan);
        std::printf("uygulama: ok=%d yazilan=%d korunan=%d yedek=%s\n",
                    rep.ok ? 1 : 0, rep.applied, rep.kept, rep.backupPath.c_str());
        return rep.ok ? 0 : 2;
    }
    if (!std::strcmp(cmd, "rollback")) {
        if (argc < 3) return usage();
        std::wstring vmx(argv[2], argv[2] + std::strlen(argv[2]));
        bool ok = vmx_rollback(vmx);
        std::printf("geri alma: %s\n", ok ? "OK (yedekten)" : "HATA");
        return ok ? 0 : 2;
    }
    if (!std::strcmp(cmd, "audit")) {
        if (argc < 3) return usage();
        std::string text;
        FILE* f = std::fopen(argv[2], "rb");
        if (f) { char b[65536]; size_t n = fread(b, 1, sizeof(b) - 1, f); b[n] = 0;
                 text = b; std::fclose(f); }
        auto rows = vmx_audit(text);
        std::printf("KATMAN-1 DENETIMI (%s):\n", argv[2]);
        for (auto& a : rows)
            std::printf("  %-40s = %-18s (beklenen: %s)  %s\n", a.key.c_str(),
                         a.value.c_str(), a.want.c_str(), a.verdict.c_str());
        int gecti = 0;
        for (auto& a : rows) if (a.verdict == "GECTI") ++gecti;
        std::printf("  %d/%d GECTI\n", gecti, (int)rows.size());
        return 0;
    }

#if defined(VMD_OS_WINDOWS)
    if (!std::strcmp(cmd, "inv")) return cmd_inventory();
    if (!std::strcmp(cmd, "power") && argc >= 4) {
        std::wstring vmx(argv[3], argv[3] + std::strlen(argv[3]));
        return cmd_power(argv[2], vmx);
    }
    if (!std::strcmp(cmd, "rampatch") && argc >= 3) {
        std::wstring vmx(argv[2], argv[2] + std::strlen(argv[2]));
        const char* vmem = (argc >= 5 && !std::strcmp(argv[3], "--vmem")) ? argv[4] : nullptr;
        return cmd_rampatch(vmx, vmem);
    }
    if (!std::strcmp(cmd, "guestfix")) {
        const char* proc = (argc >= 3) ? argv[2] : nullptr;
        return cmd_guestfix(proc);
    }
    if (!std::strcmp(cmd, "ssn")) {
        const char* proc = (argc >= 3) ? argv[2] : nullptr;
        return cmd_ssn(proc);
    }
    if (!std::strcmp(cmd, "metrics") && argc >= 3) {
        std::wstring vmx(argv[2], argv[2] + std::strlen(argv[2]));
        // --guest <user> <pass>: konuk-içi ölçüm (D5-2)
        const char* gu = nullptr, * gp = nullptr;
        for (int i = 3; i + 2 <= argc; ++i)
            if (!std::strcmp(argv[i], "--guest")) { gu = argv[i + 1]; gp = argv[i + 2]; break; }
        return cmd_metrics(vmx, gu, gp);
    }
#else
    if (!std::strcmp(cmd, "inv") || !std::strcmp(cmd, "power") ||
        !std::strcmp(cmd, "rampatch") || !std::strcmp(cmd, "guestfix") ||
        !std::strcmp(cmd, "ssn") || !std::strcmp(cmd, "metrics")) {
        std::puts("bu komut Windows gerektirir (vmrun/vmx/vmem motoru) — "
                  "Linux kanalinda vmxpatch/rollback/audit/selftest gecerlidir");
        return 2;
    }
#endif
    return usage();
}

}  // namespace realpc
}  // namespace vmd

int main(int argc, char** argv) { return vmd::realpc::realpc_main(argc, argv); }
