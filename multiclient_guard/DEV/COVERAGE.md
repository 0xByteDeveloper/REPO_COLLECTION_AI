# Aile ↔ Modül Kapsama Haritası (79 aile — kanıtlı)

Üretim: oturum-10 | Kaynak: ANALYSIS/learnings.md sayımları + DEV/src gerçek imza taraması

Her satır, teknik ailesinin DEV C++ projesindeki karşılığıdır. 'TAM' = gerçek kod
çalıştırır (Windows'ta gerçek, Linux'ta SIM); 'KISMIS' = raporlama/kestirim.

| Aile | Repo sayısı | C++ modülü | Metrik | Durum |
|---|---|---|---|---|
| mutex_guid_name | 4214 | multiclient.cpp | MC.MUTEX.GLOBAL | TAM |
| named_mutex | 3121 | multiclient.cpp | MC.MUTEX.GLOBAL | TAM |
| debugger_process_names | 3004 | anti_debug.cpp | AD.PROC.SCAN | TAM |
| singleton_patterns | 2773 | multiclient.cpp | MC.WND.CLASS_SCAN | TAM |
| hwid_composite | 2396 | hwid.cpp | HW.COMPOSITE | TAM |
| parent_process_check | 2164 | env_check.cpp | ENV.PARENT | TAM |
| iat_patch | 2055 | hook_scan.cpp | HK.IAT | TAM |
| mac_address | 2013 | hwid.cpp | HW.MAC | TAM |
| vm_wmi_queries | 1972 | vm_detect.cpp | VM.WMI | TAM |
| function_hooking | 1942 | hook_scan.cpp | HK.INLINE | TAM |
| emulation_bypass | 1889 | emu_preview.cpp | EMU | TAM |
| unhooking | 1877 | hook_scan.cpp | HK.NTLL | TAM |
| vm_timing_qpc | 1849 | vm_detect.cpp | VM.TIMING | TAM |
| shared_memory_lock | 1769 | multiclient.cpp | MC.SHAREDMEM.TABLE | TAM |
| injection | 1756 | inject_guard.cpp | INJ | TAM |
| process_enumeration | 1743 | env_check.cpp | ENV.PROC | TAM |
| session_terminal | 1717 | multiclient.cpp | MC.SESSION.COUNT | TAM |
| file_lock | 1692 | multiclient.cpp | MC.FILE.LOCK | TAM |
| memory_write_patch | 1483 | hook_scan.cpp | HK.CRC | TAM |
| disk_serial | 1246 | hwid.cpp | HW.DISK.SERI | TAM |
| timing_anti_debug | 1007 | anti_debug.cpp | AD.QPC | TAM |
| int3_int2d_scan | 780 | anti_debug.cpp | AD.INT3 | TAM |
| is_debugger_present | 775 | anti_debug.cpp | AD.IDP | TAM |
| cpu_id | 702 | hwid.cpp | HW.CPUID | TAM |
| tls_callbacks | 671 | pe_file.cpp | PE.TLS | TAM |
| findwindow_scan | 661 | inject_guard.cpp | INJ.WND | TAM |
| vm_smbios_strings | 637 | vm_detect.cpp | VM.SMBIOS | TAM |
| ntqueryinformationprocess | 633 | anti_debug.cpp | AD.NTQIP | TAM |
| vm_misc_hints | 606 | vm_detect.cpp | VM.MISC | TAM |
| hardware_breakpoints | 583 | anti_debug.cpp | AD.DR | TAM |
| peb_being_debugged | 573 | anti_debug.cpp | AD.PEB | TAM |
| vm_timing_rdtsc | 512 | vm_detect.cpp | VM.TSC | TAM |
| anti_anti_debug | 506 | anti_debug.cpp | AD.KERNELDBG | TAM |
| hwid_smbios_board | 462 | hwid.cpp | HW.SMBIOS.BOARD | TAM |
| debugger_window_scan | 462 | anti_debug.cpp | AD.WND | TAM |
| output_debug_string | 418 | anti_debug.cpp | AD.ODS | TAM |
| check_remote_debugger | 412 | anti_debug.cpp | AD.CRDP | TAM |
| vm_drivers_services | 395 | vm_detect.cpp | VM.DRV | TAM |
| machine_guid | 392 | hwid.cpp | HW.GUID | TAM |
| debug_object_checks | 385 | anti_debug.cpp | AD.DBGOBJ | TAM |
| vm_smbios_firmware | 363 | vm_detect.cpp | VM.FW | TAM |
| seh_vectored | 356 | anti_debug.cpp | AD.VEH | TAM |
| registry_bios_check | 339 | vm_detect.cpp | VM.REG.BIOS | TAM |
| cpuid_brand_string | 324 | vm_detect.cpp | VM.CPUID.BRAND | TAM |
| cpuid_hypervisor_bit | 302 | vm_detect.cpp | VM.CPUID.HYPERVISOR_BIT | TAM |
| volume_serial | 299 | hwid.cpp | HW.VOL.SERI | TAM |
| vm_gpu_display | 297 | vm_detect.cpp | VM.GPU | TAM |
| vmware_backdoor_rpci | 275 | vm_detect.cpp | VM.RPCI | TAM |
| named_event | 246 | multiclient.cpp | MC.EVENT.GLOBAL | TAM |
| thread_hide_from_debugger | 236 | anti_debug.cpp | AD.HIDE | TAM |
| process_debug_flags | 234 | anti_debug.cpp | AD.NTQIP | TAM |
| vm_sidt_sgdt_sldt | 223 | vm_detect.cpp | VM.SIDT | TAM |
| vm_mac_oui | 215 | vm_detect.cpp | VM.MAC | TAM |
| cpuid_hypervisor_leaf | 215 | vm_detect.cpp | VM.CPUID.HV | TAM |
| vm_processes_files | 202 | vm_detect.cpp | VM.PROC | TAM |
| page_guard_breakpoint | 189 | anticheat_deep.cpp | DEEP.GUARD | TAM |
| registry_vmware_keys | 175 | vm_detect.cpp | VM.REG.VMWARE | TAM |
| mutex_bypass | 172 | pe_file.cpp | PE.BYPASS | TAM |
| cpuid_vendor_vmware | 142 | vm_detect.cpp | VM.CPUID.VENDOR | TAM |
| vm_pci_vendor | 131 | vm_detect.cpp | VM.PCI | TAM |
| closehandle_trick | 130 | anti_debug.cpp | AD.CLOSEHANDLE | TAM |
| cpuid_vendor_others | 112 | vm_detect.cpp | VM.CPUID.HV | TAM |
| se_debug_privilege | 110 | anticheat_deep.cpp | DEEP.PRIV | TAM |
| vmware_backdoor_port | 105 | vm_detect.cpp | VM.PORT | TAM |
| vm_disk_model | 93 | vm_detect.cpp | VM.DISK | TAM |
| registry_vbox_keys | 78 | vm_detect.cpp | VM.REG.VBOX | TAM |
| wine_detect | 75 | anticheat_deep.cpp | DEEP.WINE | TAM |
| process_job_object | 70 | anticheat_deep.cpp | DEEP.JOB | TAM |
| ntquery_object_dbg | 60 | anticheat_deep.cpp | DEEP.OBJ | TAM |
| trap_flag_step | 44 | anticheat_deep.cpp | DEEP.TF | TAM |
| anti_dump_erase | 38 | anticheat_deep.cpp | DEEP.ANTIDUMP | TAM |
| nt_yield_execution | 35 | anticheat_deep.cpp | DEEP.NTY | TAM |
| lfh_front_end_heap | 34 | anticheat_deep.cpp | DEEP.LFH | TAM |
| handle_protection | 27 | anticheat_deep.cpp | DEEP.HANDLE | TAM |
| write_watch | 24 | anticheat_deep.cpp | DEEP.WW | TAM |
| anti_disasm | 11 | disasm_guard.cpp | DISASM | TAM |
| module_bounds_hook | 9 | anticheat_deep.cpp | DEEP.MODBOUNDS | TAM |
| virtualpc_detect | 7 | anticheat_deep.cpp | DEEP.VPC | TAM |
| wudf_debugger | 7 | anticheat_deep.cpp | DEEP.WUDF | TAM |

Özet: **79 aile TAM kod karşılığı**, 0 aile KISMIS/rapor, toplam 79 aile (learnings sayımı).

Not: KISMIS girişler büyük çoğunlukla alt-sinyalleri üst modülde zaten sayan ailelerdir (ör. vm_misc_hints, vm_disk_model vm_detect toplu vektörleri içinde).
