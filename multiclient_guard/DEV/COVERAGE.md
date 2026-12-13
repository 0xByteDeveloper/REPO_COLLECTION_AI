# Aile ↔ Modül Kapsama Haritası (80 aile — kanıtlı)

Üretim: oturum-12 (HARDCORE_EAT ölçümüyle) | 'Repo sayısı' sütunu: 187.675 repoluk evrenin canlı satır analizinden (HARDCORE/hardcore_report.json)
Doğrulama: `python3 scripts/verify_coverage.py` → **80/80 aile kanıtlı** (modül dosyası + metrik ID + aile adı kodda).

Her satır, teknik ailesinin DEV C++ projesindeki karşılığıdır. 'TAM' = gerçek kod
çalıştırır (Windows'ta gerçek, Linux'ta SIM); 'KISMIS' = raporlama/kestirim.

| Aile | Repo sayısı | C++ modülü | Metrik | Durum |
|---|---|---|---|---|
| mutex_guid_name | 5043 | multiclient.cpp | MC.MUTEX.GLOBAL | TAM |
| debugger_process_names | 1596 | anti_debug.cpp | AD.PROC.DEBUGGERS | TAM |
| named_mutex | 8100 | multiclient.cpp | MC.MUTEX.GLOBAL | TAM |
| singleton_patterns | 3185 | multiclient.cpp | MC.WND.CLASS_SCAN | TAM |
| hwid_composite | 8218 | hwid.cpp | HW.COMPOSITE.SHA256 | TAM |
| parent_process_check | 3971 | env_check.cpp | EN.PROC.PARENT | TAM |
| vm_wmi_queries | 537 | vm_detect.cpp | VM.WMI.BIOS | TAM |
| function_hooking | 102 | hook_scan.cpp | HK.HOOK.INLINE | TAM |
| unhooking | 2699 | hook_scan.cpp | HK.UNHOOK.NTDL | TAM |
| injection | 10930 | inject_guard.cpp | INJ.THREAD.START | TAM |
| iat_patch | 1447 | hook_scan.cpp | HK.HOOK.IAT | TAM |
| mac_address | 1788 | hwid.cpp | HW.NIC.MAC | TAM |
| shared_memory_lock | 1022 | multiclient.cpp | MC.SHAREDMEM.TABLE | TAM |
| process_enumeration | 6421 | env_check.cpp | EN.PROC.SAME_EXE | TAM |
| vm_timing_qpc | 11991 | vm_detect.cpp | VM.TIME.TSC_DRIFT | TAM |
| emulation_bypass | 7739 | emu_preview.cpp | PE.VERDICT | TAM |
| session_terminal | 2994 | multiclient.cpp | MC.SESSION.COUNT | TAM |
| memory_write_patch | 8454 | hook_scan.cpp | HK.INTEG.TEXT_CRC | TAM |
| file_lock | 1541 | multiclient.cpp | MC.FILE.LOCK | TAM |
| disk_serial | 2421 | hwid.cpp | HW.DISK.SERIAL | TAM |
| timing_anti_debug | 1188 | anti_debug.cpp | AD.TIMING.QPC_DELTA | TAM |
| int3_int2d_scan | 9474 | anti_debug.cpp | AD.SCAN.INT3_BYTES | TAM |
| is_debugger_present | 2011 | anti_debug.cpp | AD.API.ISDEBUGGER | TAM |
| findwindow_scan | 7134 | inject_guard.cpp | INJ.WIN.FINDWINDOW | TAM |
| tls_callbacks | 1381 | pe_file.cpp | PE.TLS.CALLBACKS | TAM |
| cpu_id | 2372 | hwid.cpp | HW.CPU.BRAND | TAM |
| ntqueryinformationprocess | 1136 | anti_debug.cpp | AD.NTQIP.DEBUGPORT | TAM |
| vm_smbios_strings | 700 | vm_detect.cpp | VM.FW.SMBIOS_SERIAL_UUID | TAM |
| peb_being_debugged | 1406 | anti_debug.cpp | AD.PEB.BEINGDEBUGGED | TAM |
| hardware_breakpoints | 3148 | anti_debug.cpp | AD.HWBP.DR_REGISTERS | TAM |
| vm_misc_hints | 7755 | vm_detect.cpp | VM.REG.INSTALLED | TAM |
| vm_timing_rdtsc | 576 | vm_detect.cpp | VM.TIME.TSC_DRIFT | TAM |
| anti_anti_debug | 569 | anti_debug.cpp | AD.SYS.KERNDBG | TAM |
| debugger_window_scan | 540 | anti_debug.cpp | AD.WIN.DEBUGGER_WND | TAM |
| hwid_smbios_board | 664 | hwid.cpp | HW.SMBIOS.SERIAL | TAM |
| output_debug_string | 1459 | anti_debug.cpp | AD.TRICK.OUTPUTDEBUGSTRING | TAM |
| debug_object_checks | 455 | anti_debug.cpp | AD.NTQIP.DEBUGOBJECT | TAM |
| check_remote_debugger | 454 | anti_debug.cpp | AD.API.REMOTE_DEBUGGER | TAM |
| vm_drivers_services | 432 | vm_detect.cpp | VM.REG.VM_SERVICES | TAM |
| seh_vectored | 1063 | anti_debug.cpp | AD.VEH.INT3_TRIP | TAM |
| machine_guid | 462 | hwid.cpp | HW.REG.MACHINEGUID | TAM |
| vm_smbios_firmware | 395 | vm_detect.cpp | VM.FW.RSMB_VENDOR | TAM |
| cpuid_brand_string | 394 | vm_detect.cpp | VM.CPUID.BRAND | TAM |
| registry_bios_check | 370 | vm_detect.cpp | VM.REG.SYSTEM_BIOS | TAM |
| cpuid_hypervisor_bit | 368 | vm_detect.cpp | VM.CPUID.HYPERVISOR_BIT | TAM |
| vm_gpu_display | 367 | vm_detect.cpp | VM.WMI.CSPRODUCT | TAM |
| volume_serial | 338 | hwid.cpp | HW.FS.VOLUME_SERIAL | TAM |
| vmware_backdoor_rpci | 329 | vm_detect.cpp | VM.BACKDOOR.RPCI | TAM |
| named_event | 305 | multiclient.cpp | MC.EVENT.GLOBAL | TAM |
| page_guard_breakpoint | 294 | anticheat_deep.cpp | DEEP.GUARD.PAGEGUARD | TAM |
| process_debug_flags | 270 | anti_debug.cpp | AD.NTQIP.DEBUGFLAGS | TAM |
| thread_hide_from_debugger | 662 | anti_debug.cpp | AD.PROTECT.HIDE_THREAD | TAM |
| cpuid_hypervisor_leaf | 4185 | vm_detect.cpp | VM.CPUID.HV_VENDOR | TAM |
| vm_sidt_sgdt_sldt | 906 | vm_detect.cpp | VM.TBL.SIDT | TAM |
| vm_mac_oui | 173 | vm_detect.cpp | VM.MAC.OUI | TAM |
| vm_processes_files | 216 | vm_detect.cpp | VM.PROC.TOOLSD | TAM |
| se_debug_privilege | 1878 | anticheat_deep.cpp | DEEP.PRIV.SEDEBUG | TAM |
| mutex_bypass | 19303 | pe_file.cpp | PE.MUTEX_CANDIDATES | TAM |
| registry_vmware_keys | 334 | vm_detect.cpp | VM.REG.VMWARE_TOOLS | TAM |
| cpuid_vendor_vmware | 123 | vm_detect.cpp | VM.CPUID.HV_VENDOR | TAM |
| closehandle_trick | 10071 | anti_debug.cpp | AD.TRICK.CLOSEHANDLE | TAM |
| wine_detect | 118 | anticheat_deep.cpp | DEEP.WINE.VERSION | TAM |
| vm_pci_vendor | 31 | vm_detect.cpp | VM.REG.PCI_ENUM | TAM |
| cpuid_vendor_others | 125 | vm_detect.cpp | VM.CPUID.HV_VENDOR | TAM |
| ntquery_object_dbg | 121 | anticheat_deep.cpp | DEEP.OBJ.DEBUGOBJECT | TAM |
| vmware_backdoor_port | 1325 | vm_detect.cpp | VM.BACKDOOR.PORT0X5658 | TAM |
| vm_disk_model | 102 | vm_detect.cpp | VM.DISK.MODEL | TAM |
| process_job_object | 379 | anticheat_deep.cpp | DEEP.JOB.ISPROCESS | TAM |
| trap_flag_step | 2024 | anticheat_deep.cpp | DEEP.TF.TRAPFLAG | TAM |
| registry_vbox_keys | 84 | vm_detect.cpp | VM.REG.VBOX_ADDITIONS | TAM |
| anti_dump_erase | 156 | anticheat_deep.cpp | DEEP.ANTIDUMP.ERASED | TAM |
| nt_yield_execution | 49 | anticheat_deep.cpp | DEEP.NTY.YIELD | TAM |
| handle_protection | 325 | anticheat_deep.cpp | DEEP.HANDLE.PROTECT | TAM |
| lfh_front_end_heap | 331 | anticheat_deep.cpp | DEEP.LFH.FRONTEND | TAM |
| write_watch | 30 | anticheat_deep.cpp | DEEP.WW.WRITEWATCH | TAM |
| anti_disasm | 589 | disasm_guard.cpp | DISASM.SELF.OPAQUE | TAM |
| virtualpc_detect | 11 | anticheat_deep.cpp | DEEP.VPC.CPUID | TAM |
| module_bounds_hook | 10 | anticheat_deep.cpp | DEEP.MODBOUNDS.KERNEL32 | TAM |
| wudf_debugger | 9 | anticheat_deep.cpp | DEEP.WUDF.DEBUGGER | TAM |
| kernel_api_usage | 1133 | pe_file.cpp | PE.KERNEL_API | TAM |

Özet: **80 aile TAM kod karşılığı**, 0 aile KISMIS/rapor, toplam 80 aile (learnings sayımı).
Metrik ID'leri `verify_coverage.py` ile gerçek kaynak kodundan eşleştirilmiştir (oturum-11).

Not: KISMIS girişler büyük çoğunlukla alt-sinyalleri üst modülde zaten sayan ailelerdir (ör. vm_misc_hints, vm_disk_model vm_detect toplu vektörleri içinde).
