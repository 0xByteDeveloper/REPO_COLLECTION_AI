// ============================================================================
//  hardcore_table.cpp — otomatik üretim (integrate_hardcore_to_dev.py)
//  Kaynak: HARDCORE/hardcore_report.json — 187.675 repo canlı satır analizi
// ============================================================================
#include "mg/hardcore_table.h"
#include <cstdio>

namespace mg {

const std::vector<HardcoreFamily>& hardcoreUniverse() {
    static const std::vector<HardcoreFamily> T = {
        {"driver_anticheat", "EN.SVC.ANTICHEAT_DRIVERS", 19449, 409183},
        {"mutex_bypass", "PE.MUTEX_CANDIDATES", 19303, 262236},
        {"crc_integrity", "HK.INTEG.TEXT_CRC", 15656, 685567},
        {"vm_timing", "VM.TIME.TSC_DRIFT", 11991, 93093},
        {"injection", "INJ.THREAD.START", 10930, 210644},
        {"ad_closehandle", "AD.TRICK.CLOSEHANDLE", 10071, 80405},
        {"ad_int3", "AD.SCAN.INT3_BYTES", 9474, 1169451},
        {"mem_write", "HK.HOOK.INLINE", 8454, 78116},
        {"hwid_composite", "HW.COMPOSITE.SHA256", 8218, 233291},
        {"mutex_singleton", "MC.MUTEX.GLOBAL", 8100, 45100},
        {"vm_detect_misc", "VM.REG.INSTALLED", 7755, 174427},
        {"emulation", "EMU", 7739, 83426},
        {"obfuscation", "PE.DISASM.OPAQUE", 7735, 123610},
        {"wnd_class", "MC.WND.CLASS_SCAN", 7134, 79591},
        {"ad_proc_enum", "EN.PROC.SAME_EXE", 6421, 48302},
        {"pe_parse", "PE.SECTIONS", 5199, 86234},
        {"vm_cpuid_leaf", "VM.CPUID.HV_VENDOR", 4185, 17795},
        {"ad_parent", "EN.PROC.PARENT", 3971, 38426},
        {"hook_inline", "HK.HOOK.INLINE", 3957, 103687},
        {"ad_dr_regs", "AD.HWBP.DR_REGISTERS", 3148, 21786},
        {"session_terminal", "MC.SESSION.COUNT", 2994, 41039},
        {"named_event", "MC.EVENT.GLOBAL", 2704, 13405},
        {"unhooking", "HK.UNHOOK.NTDL", 2699, 18184},
        {"disk_serial", "HW.DISK.SERIAL", 2421, 16260},
        {"cpu_id", "HW.CPU.BRAND", 2372, 126831},
        {"trap_flag", "DEEP.TF.TRAPFLAG", 2024, 18846},
        {"ad_isdebugger", "AD.API.ISDEBUGGER", 2011, 11103},
        {"se_debug", "DEEP.PRIV.SEDEBUG", 1878, 10103},
        {"mac_address", "HW.NIC.MAC", 1788, 18270},
        {"ad_dbg_names", "AD.PROC.DEBUGGERS", 1596, 33234},
        {"file_lock", "MC.FILE.LOCK", 1541, 6627},
        {"ad_output_debug", "AD.TRICK.OUTPUTDEBUGSTRING", 1459, 33281},
        {"iat_patch", "HK.HOOK.IAT", 1447, 18784},
        {"ad_peb", "AD.PEB.BEINGDEBUGGED", 1406, 7499},
        {"ad_tls_cb", "AD.TLS.CALLBACKS", 1381, 18378},
        {"vm_backdoor", "VM.BACKDOOR.PORT0X5658", 1325, 7220},
        {"ad_ntqip", "AD.NTQIP.DEBUGPORT", 1136, 10841},
        {"kernel_api", "PE.KERNEL_API", 1133, 13176},
        {"ad_veh_seh", "AD.VEH.INT3_TRIP", 1063, 3294},
        {"sharedmem_lock", "MC.SHAREDMEM.TABLE", 1022, 7508},
        {"vm_sidt", "VM.TBL.SIDT", 906, 3868},
        {"smbios_board", "HW.SMBIOS.SERIAL", 664, 3790},
        {"ad_hide_thread", "AD.PROTECT.HIDE_THREAD", 662, 5410},
        {"anti_disasm", "DISASM.SELF.OPAQUE", 589, 1060},
        {"vm_wmi", "VM.WMI.BIOS", 537, 1965},
        {"machine_guid", "HW.REG.MACHINEGUID", 462, 2887},
        {"job_object", "DEEP.JOB.ISPROCESS", 379, 1470},
        {"vm_registry", "VM.REG.VMWARE_TOOLS", 334, 1327},
        {"lfh_kuser", "DEEP.KUSER.KDENABLED", 331, 6161},
        {"handle_protect", "DEEP.HANDLE.PROTECT", 325, 923},
        {"vm_process", "VM.PROC.TOOLSD", 216, 814},
        {"vm_mac_oui", "VM.MAC.OUI", 173, 1021},
        {"anti_dump", "DEEP.ANTIDUMP.ERASED", 156, 1080},
        {"vm_cpuid_vendor", "VM.CPUID.HV_VENDOR", 123, 683},
        {"wine_vpc", "DEEP.WINE.VERSION", 118, 336},
        {"hook_hotpatch", "HK.HOOK.HOTPATCH", 102, 355},
        {"vm_pci", "VM.REG.PCI_ENUM", 31, 65},
    };
    return T;
}

const HardcoreSummary& hardcoreSummary() {
    static const HardcoreSummary S = {
        187675L, 178315L, 2105724301LL, 92896510217LL, 8728817L, 363496.0, 18.3
    };
    return S;
}

void printHardcoreUniverse() {
    const HardcoreSummary& S = hardcoreSummary();
    printf("=== HARDCORE_EAT evreni: %ld repo islendi / %ld canli (%.1f%%) ===\n",
           S.reposProcessed, S.reposLive,
           100.0 * (double)S.reposLive / (double)S.reposProcessed);
    printf("    %lld satir · %.1f GB kod · %ld kod dosyasi · %.0f MB tarball\n",
           S.lines, (double)S.codeBytes / 1e9, S.codeFiles, S.downloadMb);
    printf("    hiz: %.1f repo/sn (canli olcum) · kanit: HARDCORE/hardcore_report.json\n\n",
           S.repoPerSec);
    printf("%-20s %-28s %8s %10s\n", "AILE", "C++ METRIGI", "REPO", "VURUS");
    printf("%-20s %-28s %8s %10s\n", "---", "---", "---", "---");
    for (auto& f : hardcoreUniverse())
        printf("%-20s %-28s %8ld %10ld\n", f.family, f.cppMetric, f.repos, f.hits);
    printf("\n  Kaynak: gh_hardcore.py (AI_TOOLS 7480b94) · COVERAGE.md sayilari bu\n");
    printf("  evrenle guncellenmistir (elle yazilan sayi yoktur).\n");
}

}  // namespace mg
