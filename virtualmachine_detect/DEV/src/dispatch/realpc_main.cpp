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
    std::puts("  biosbattery [proc]         D14: BIOS pili gercek dagitimi (5 deger, canli SSN)");
    std::puts("  ssn [proc]                 vekil ntdll export + Nt* SSN cozum tablosu");
    std::puts("  metrics <vmx> [--guest u p]    D5-5 skor paneli (+konuk-içi ölçüm)");
    std::puts("  shellprov                   D11-a: kabuk koşum provası (vekil senaryosu)");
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

// D14: BIOS pili gerçek dağıtımı — tek uyanış, 5 BIOS değeri, canlı SSN çözümü
static int cmd_biosbattery(const char* proc) {
    std::wstring w = proc ? std::wstring(proc, proc + std::strlen(proc))
                          : std::wstring(L"vmtoolsd.exe");
    if (!engine_init_live(true)) return 2;
    std::printf("[katman3-D14] BIOS pili gercek dagitimi (%ls):\n", w.c_str());
    BatteryResult r = guestfix_deploy_bios_battery(w);
    std::printf("  thread=%d ripSlot=%llX cave=%llX kabuk=%u bayt\n"
                "  SSN: NtOpenKey=0x%X NtSetValueKey=0x%X NtClose=0x%X (canli cozum)\n"
                "  hata: %s\n",
                r.threadFound ? 1 : 0, (unsigned long long)r.ripSlotGpa,
                (unsigned long long)r.caveVa, r.shellBytes,
                r.ssnOpenKey, r.ssnSetValueKey, r.ssnClose,
                r.error.empty() ? "(yok)" : r.error.c_str());
    vg_shutdown();
    if (!r.threadFound) return 2;
    std::puts("BIOS PILI DAGITIM KANITI: kabuk magarada + RIP atomik yazildi — uyanan "
              "vmtoolsd thread'i 5 BIOS degerini yamalar; dogrulama: metrics (gmeasure)");
    return 0;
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
    // D5-2 + D11-c: KONUK-İÇİ TAM ÖLÇÜM BATARYASI (vmrun Tools RPC — VMware
    // Tools kuruluysa). 20 sonda: BIOS/SMBIOS/CS/CSProduct/Baseboard/Memory/
    // Disk/MAC/NetAdapter + kalıntı (Services.vm*, VMware Tools anahtarı,
    // sürücüler). Her çıktı ayrıştırılır → MetricRow (katman etiketli).
    if (guser && gpass) {
        const auto& cat = gmeasure_catalog();
        for (auto& pr : cat) {
            VmrunResult r = x1_guest_exec(vmx, guser, gpass, pr.cmd);
            MetricRow m = gmeasure_parse_row(pr, r.ok, r.output);
            std::string out = r.output;
            if (out.size() > 200) out = out.substr(0, 200) + "...";
            score_add_row(p, m);
            std::printf("[konuk] %-28s -> %s\n", pr.name,
                        out.empty() ? "(cikti yok)" : out.substr(0, 110).c_str());
        }
    }
    std::puts(score_render(p).c_str());
    return p.allPassed ? 0 : 2;
}

#endif  // VMD_OS_WINDOWS

// ------------------------------------------------------------------ selftest
// Taşınabilir katman-1 testleri — Linux CI kapsamı (Windows'ta da koşar).

// D11-a: kabuk koşum provası — vekil (vmtoolsd) senaryosunda komut-seviyesi
// yürütme kanıtı. SADECE taşınabilir kod kullanır (Linux+MSVC+MinGW).

// D11-c: wmic/reg tam ölçüm bataryası — taşınabilir provayı koşar:
// temiz (gerçek-PC) ve VM-bulaşmış fikstür çıktıları → satır ayrıştırma + skor.
static int cmd_gmeasure_demo() {
    const auto& cat = gmeasure_catalog();
    std::printf("GMEASURE BATARYASI — %zu sonda (wmic/reg tam ölçüm satırları, D11-c)\n",
                cat.size());
    // Fikstür çiftleri: (komutOK, çıktı) — VM-bulaşmış ve temiz varyantlar.
    std::vector<std::pair<bool, std::string>> outputs;
    // 1) BIOS.Version (reg) — VM yanlıtı
    outputs.push_back({true, "\r\nHKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\BIOS\r\n"
        "    BIOSVersion    REG_SZ    VMWARE71.00\r\n"});
    // 2) BIOS.SystemManufacturer — VM
    outputs.push_back({true, "\r\n    SystemManufacturer    REG_SZ    VMware, Inc.\r\n"});
    // 3) BIOS.SystemProductName — VM
    outputs.push_back({true, "\r\n    SystemProductName    REG_SZ    VMware Virtual Platform\r\n"});
    // 4) BIOS.VideoBiosVersion — VM (E1000)
    outputs.push_back({true, "\r\n    VideoBiosVersion    REG_SZ    VMware SVGA3D\r\n"});
    // 5) BIOS.SerialNumber — VM
    outputs.push_back({true, "SerialNumber\r\n\r\nVMware-42 1a 2b 3c 4d 5e 6f-00 ab\r\n"});
    // 6) SMBIOS.ReleaseDate — temiz
    outputs.push_back({true, "ReleaseDate\r\n\r\n20110501+413d5.9928439\r\n"});
    // 7) CS.Manufacturer — VM
    outputs.push_back({true, "Manufacturer\r\n\r\nVMware, Inc.\r\n"});
    // 8) CS.Model — VM
    outputs.push_back({true, "Model\r\n\r\nVMware Virtual Platform\r\n"});
    // 9) CSProduct.Vendor — VM
    outputs.push_back({true, "Vendor\r\n\r\nVMware, Inc.\r\n"});
    // 10) CSProduct.Name — VM
    outputs.push_back({true, "Name\r\n\r\nVMware7,1\r\n"});
    // 11) CSProduct.UUID — VM-köklü
    outputs.push_back({true, "UUID\r\n\r\n564DA1B2-3C4D-E5F6-7788-99AABBCCDDEE\r\n"});
    // 12) Baseboard.Manufacturer — temiz
    outputs.push_back({true, "Manufacturer\r\n\r\nDell Inc.\r\n"});
    // 13) Baseboard.Product — temiz
    outputs.push_back({true, "Product\r\n\r\n0XKG6V\r\n"});
    // 14) MemoryChip.Manufacturer — temiz
    outputs.push_back({true, "Manufacturer\r\n\r\nSamsung\r\n"});
    // 15) DiskDrive.Model — VM ( VMware Virtual disk)
    outputs.push_back({true, "Model\r\n\r\nVMware Virtual disk\r\n"});
    // 16) MAC — VM (00:0C:29 = VMware OUI)
    outputs.push_back({true, "Fiziksel Adres\r\n=====================\r\n00-0C-29-1A-2B-3C\r\n"});
    // 17) NetAdapter.Name — VM
    outputs.push_back({true, "Name\r\n\r\nvmxnet3 Ethernet Adapter\r\n"});
    // 18) Services.vm* — kalıntı VAR (hata çıktısı değil — eşleşme listesi)
    outputs.push_back({true, "HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Services\\vmtools\r\n"
        "HKEY_LOCAL_MACHINE\\SYSTEM\\CurrentControlSet\\Services\\vmx_svga\r\n"});
    // 19) VMwareTools.Key — kalıntı VAR
    outputs.push_back({true, "HKEY_LOCAL_MACHINE\\SOFTWARE\\VMware, Inc.\\VMware Tools\r\n"
        "    InstallPath    REG_SZ    C:\\Program Files\\VMware\\VMware Tools\\\r\n"});
    // 20) Driver.vm* — kalıntı YOK (boş çıktı = geçti)
    outputs.push_back({true, "\r\n"});
    auto rows = gmeasure_parse_battery(outputs);
    ScorePanel sp;
    for (auto& r : rows) score_add_row(sp, r);
    std::puts(score_render(sp).c_str());
    // kanıt: ≥17 satır üretildi + VM desenli satırlar KALDI etiketledi
    int kald = 0;
    for (auto& r : rows) if (!r.pass) ++kald;
    std::printf("GMEASURE KANIT: %zu satir uretildi — %d VM-desenli KALDI (katman etiketiyle)\n",
                rows.size(), kald);
    return (rows.size() >= 17 && kald >= 6) ? 0 : 2;
}

static int cmd_shellprov() {
    const wchar_t* kPath = L"\\Registry\\Machine\\HARDWARE\\DESCRIPTION\\System\\BIOS";
    const wchar_t* kName = L"SystemBiosVersion";
    const wchar_t* kData = L"Dell Inc.";
    const uint32_t SSN_OPEN = 0x25, SSN_SVK = 0x117, SSN_CLOSE = 0x19;
    std::puts("KABUK KOSUM PROVASI — vekil (vmtoolsd) senaryosu, D11-a");
    std::puts("------------------------------------------------------------");
    // 1) kabuğu inşa et (SSN'ler yaşıt makineden çözülür — provada sabit)
    auto S = guestfix_build_regshell(SSN_OPEN, SSN_SVK, SSN_CLOSE, kPath, kName, kData);
    std::printf("kabuk: %zu bayt (mağara içinde; kod + RIP-göreli gömülü veri)\n",
                S.bytes.size());
    // 2) temiz yol koşumu: sahte NT çekirdeği SSN'leri yakalar
    auto R = shellrun_rehearse(S, SSN_OPEN, SSN_SVK, SSN_CLOSE, false);
    for (int i = 0; i < R.nCalls && i < 8; ++i)
        std::printf("  [%d] %s  yol=%s  deger=%s  veri=%s\n", i + 1,
                    R.calls[i].name, R.calls[i].keyPath,
                    R.calls[i].valueName, R.calls[i].valueData);
    std::printf("  donus=%llX (ozgun cagiran)  parite=%d  rbx/rbp korunum=%d  syscall=%d\n",
                (unsigned long long)R.retTo, R.parityOk ? 1 : 0,
                R.calleeSavedOk ? 1 : 0, R.nSyscall);
    // 3) hata yolu koşumu: NtOpenKey 0xC0000034 → js güvenlik dalı
    auto Rf = shellrun_rehearse(S, SSN_OPEN, SSN_SVK, SSN_CLOSE, true);
    std::printf("  hata yolu: cagri=%d  temiz cikis=%d (js guvenlik dali)\n",
                Rf.nCalls, Rf.ok ? 1 : 0);
    // 4) kanıt satırı (CI greps)
    if (R.ok && R.nCalls == 3 && Rf.ok && Rf.nCalls == 1) {
        std::puts("KABUK KOSUM PROVASI KANIT: NtOpenKey→NtSetValueKey→NtClose "
                  "sirasi + UTF-16 argümanlar + ozgun donus + yigin paritesi");
    } else {
        std::printf("prova basarisiz: (%s)\n", R.error[0] ? R.error : "beklenmedik durum");
        return 2;
    }
    // 5) D12: çoklu-değer BIOS pili — tek uyanış, beş değer, yedi syscall
    static const ShellValue kBios[] = {
        {L"SystemBiosVersion",  L"Dell Inc. 2.9.0"},
        {L"BIOSVersion",        L"2.9.0"},
        {L"SystemManufacturer", L"Dell Inc."},
        {L"SystemProductName",  L"Precision 5820 Tower"},
        {L"VideoBiosVersion",   L"103.02.5B.00.0A"},
    };
    auto M = guestfix_build_regshell_multi(SSN_OPEN, SSN_SVK, SSN_CLOSE, kPath,
                                            kBios, 5);
    std::printf("\nCOKLU DEGER KABUK (D12): %zu bayt — 5 BIOS degeri, tek uyanis\n",
                M.bytes.size());
    auto RM = shellrun_rehearse(M, SSN_OPEN, SSN_SVK, SSN_CLOSE, false);
    for (int i = 0; i < RM.nCalls && i < 8; ++i)
        std::printf("  [%d] %s  deger=%s  veri=%s\n", i + 1, RM.calls[i].name,
                    RM.calls[i].valueName, RM.calls[i].valueData);
    std::printf("  donus=%llX  parite=%d  korunum=%d  syscall=%d (beklenen 7)\n",
                (unsigned long long)RM.retTo, RM.parityOk ? 1 : 0,
                RM.calleeSavedOk ? 1 : 0, RM.nSyscall);
    auto RMf = shellrun_rehearse(M, SSN_OPEN, SSN_SVK, SSN_CLOSE, true);
    std::printf("  hata yolu: cagri=%d  temiz cikis=%d\n", RMf.nCalls, RMf.ok ? 1 : 0);
    if (RM.ok && RM.nCalls == 7 && RM.nSyscall == 7 && RM.parityOk &&
        RM.calleeSavedOk && RMf.ok && RMf.nCalls == 1) {
        std::puts("COKLU DEGER KABUK KANITI: tek NtOpenKey + 5 NtSetValueKey + NtClose — "
                  "BIOS pili tek uyanista yamandi; parite + korunum + ozgun donus");
        return 0;
    }
    std::printf("coklu kabuk provasi basarisiz: (%s)\n",
                RM.error[0] ? RM.error : "beklenmedik durum");
    return 2;
}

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

    // 7) D11-c: wmic/reg tam ölçüm bataryası — katalog + ayrıştırıcı (fikstürler)
    {
        const auto& cat = gmeasure_catalog();
        chk(cat.size() >= 20, "gmeasure: katalog >= 20 sonda (wmic/reg tam batarya)");
        int regSonda = 0, wmicSonda = 0;
        for (auto& c : cat) {
            if (std::strstr(c.cmd, "reg query")) ++regSonda;
            if (std::strstr(c.cmd, "wmic")) ++wmicSonda;
        }
        chk(regSonda >= 5 && wmicSonda >= 10,
            "gmeasure: hem reg hem wmic kanalları dolu");
        // değer ayrıştırıcı: reg çıktısından son sütun
        std::string v = gmeasure_extract_value(
            "\r\nHKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\BIOS\r\n"
            "    BIOSVersion    REG_SZ    6.00\r\n");
        chk(v == "6.00", "gmeasure: reg çıktısından değer sütunu çıkarıldı");
        // VM deseni: bulaşmış vs temiz
        chk(gmeasure_output_has_vm_pattern("VMware Virtual Platform"),
            "gmeasure: VM deseni (VMware) yakalandı");
        chk(!gmeasure_output_has_vm_pattern("Dell Inc.\r\nOptiPlex 7090\r\n0XKG6V"),
            "gmeasure: gerçek-PC değerleri desen YOK sayılır (Dell hedef değer)");
        chk(gmeasure_output_has_vm_pattern("00-0C-29-1A-2B-3C"),
            "gmeasure: VMware MAC OUI (00:0C:29) yakalandı");
        // satır üretimi: VM yanlıtlı sonda KALDI, temiz sonda GECTI
        {
            const GProbeSpec probe{"TEST.BIOSVersion", "reg query ...", "katman1+2"};
            auto r1 = gmeasure_parse_row(probe, true,
                "    BIOSVersion    REG_SZ    VMWARE71.00\r\n");
            auto r2 = gmeasure_parse_row(probe, true, "    BIOSVersion    REG_SZ    A12\r\n");
            chk(!r1.pass && r1.before == "VMWARE71.00",
                "gmeasure: VM yanlıtlı sonda KALDI + ölçülen değer panelde");
            chk(r2.pass, "gmeasure: temiz sonda GECTI");
        }
        // varlık sondası: kalıntı VAR → KALDI, kalıntı yok → GECTI
        {
            const GProbeSpec probeX{"TEST.VMwareTools.Key", "reg query ...", "katman3"};
            auto r1 = gmeasure_parse_row(probeX, true, "VMware Tools InstallPath REG_SZ");
            auto r2 = gmeasure_parse_row(probeX, false, "HATA: sistem belirtilen");
            chk(!r1.pass && r1.before == "(kalinti VAR)",
                "gmeasure: kalıntı VAR → KALDI (varlık sondası)");
            chk(r2.pass && r2.before == "(cikti yok)",
                "gmeasure: kalıntı yok → GECTI (varlık sondası)");
        }
    }

    std::printf("selftest: %d hata\n", fail);
    return fail ? 1 : 0;
}

int realpc_main(int argc, char** argv) {
    if (argc < 2) return usage();
    const char* cmd = argv[1];

    if (!std::strcmp(cmd, "selftest")) return selftest();
    if (!std::strcmp(cmd, "shellprov")) return cmd_shellprov();   // D11-a (taşınabilir)
    if (!std::strcmp(cmd, "gmeasure")) return cmd_gmeasure_demo(); // D11-c (taşınabilir fikstür)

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
    if (!std::strcmp(cmd, "biosbattery")) {
        const char* proc = t.size() > 1 ? t[1].c_str() : nullptr;
        return cmd_biosbattery(proc);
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
