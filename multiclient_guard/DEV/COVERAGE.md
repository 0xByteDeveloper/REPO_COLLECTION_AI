# Aile ↔ Modül Kapsama Haritası (79 aile — kanıtlı)

Üretim: oturum-10 | Kaynak: ANALYSIS/learnings.md sayımları + DEV/src gerçek imza taraması

Her satır, teknik ailesinin DEV C++ projesindeki karşılığıdır. 'TAM' = gerçek kod
çalıştırır (Windows'ta gerçek, Linux'ta SIM); 'KISMIS' = raporlama/kestirim.

| Aile | Repo sayısı | C++ modülü | Metrik | Durum |
|---|---|---|---|---|
| mutex_guid_name | 5043 | multiclient.cpp | MC.MUTEX.GLOBAL | TAM |
| debugger_process_names | 3680 | anti_debug.cpp | AD.PROC.SCAN | TAM |
| named_mutex | 3669 | multiclient.cpp | MC.MUTEX.GLOBAL | TAM |
| singleton_patterns | 3185 | multiclient.cpp | MC.WND.CLASS_SCAN | TAM |
| hwid_composite | 2597 | hwid.cpp | HW.COMPOSITE | TAM |
| parent_process_check | 2581 | env_check.cpp | ENV.PARENT | TAM |
| vm_wmi_queries | 2379 | vm_detect.cpp | VM.WMI | TAM |
| function_hooking | 2377 | hook_scan.cpp | HK.INLINE | TAM |
| unhooking | 2280 | hook_scan.cpp | HK.NTLL | TAM |
| injection | 2271 | inject_guard.cpp | INJ | TAM |
| iat_patch | 2269 | hook_scan.cpp | HK.IAT | TAM |
| mac_address | 2242 | hwid.cpp | HW.MAC | TAM |
| shared_memory_lock | 2235 | multiclient.cpp | MC.SHAREDMEM.TABLE | TAM |
| process_enumeration | 2220 | env_check.cpp | ENV.PROC | TAM |
| vm_timing_qpc | 2219 | vm_detect.cpp | VM.TIMING | TAM |
| emulation_bypass | 2212 | emu_preview.cpp | EMU | TAM |
| session_terminal | 2065 | multiclient.cpp | MC.SESSION.COUNT | TAM |
| memory_write_patch | 2002 | hook_scan.cpp | HK.CRC | TAM |
| file_lock | 1989 | multiclient.cpp | MC.FILE.LOCK | TAM |
| disk_serial | 1401 | hwid.cpp | HW.DISK.SERI | TAM |
| timing_anti_debug | 1188 | anti_debug.cpp | AD.QPC | TAM |
| int3_int2d_scan | 952 | anti_debug.cpp | AD.INT3 | TAM |
| is_debugger_present | 871 | anti_debug.cpp | AD.IDP | TAM |
| findwindow_scan | 808 | inject_guard.cpp | INJ.WND | TAM |
| tls_callbacks | 800 | pe_file.cpp | PE.TLS | TAM |
| cpu_id | 795 | hwid.cpp | HW.CPUID | TAM |
| ntqueryinformationprocess | 739 | anti_debug.cpp | AD.NTQIP | TAM |
| vm_smbios_strings | 700 | vm_detect.cpp | VM.SMBIOS | TAM |
| peb_being_debugged | 679 | anti_debug.cpp | AD.PEB | TAM |
| hardware_breakpoints | 666 | anti_debug.cpp | AD.DR | TAM |
| vm_misc_hints | 660 | vm_detect.cpp | VM.MISC | TAM |
| vm_timing_rdtsc | 576 | vm_detect.cpp | VM.TSC | TAM |
| anti_anti_debug | 569 | anti_debug.cpp | AD.KERNELDBG | TAM |
| debugger_window_scan | 540 | anti_debug.cpp | AD.WND | TAM |
| hwid_smbios_board | 495 | hwid.cpp | HW.SMBIOS.BOARD | TAM |
| output_debug_string | 481 | anti_debug.cpp | AD.ODS | TAM |
| debug_object_checks | 455 | anti_debug.cpp | AD.DBGOBJ | TAM |
| check_remote_debugger | 454 | anti_debug.cpp | AD.CRDP | TAM |
| vm_drivers_services | 432 | vm_detect.cpp | VM.DRV | TAM |
| seh_vectored | 429 | anti_debug.cpp | AD.VEH | TAM |
| machine_guid | 421 | hwid.cpp | HW.GUID | TAM |
| vm_smbios_firmware | 395 | vm_detect.cpp | VM.FW | TAM |
| cpuid_brand_string | 394 | vm_detect.cpp | VM.CPUID.BRAND | TAM |
| registry_bios_check | 370 | vm_detect.cpp | VM.REG.BIOS | TAM |
| cpuid_hypervisor_bit | 368 | vm_detect.cpp | VM.CPUID.HYPERVISOR_BIT | TAM |
| vm_gpu_display | 367 | vm_detect.cpp | VM.GPU | TAM |
| volume_serial | 338 | hwid.cpp | HW.VOL.SERI | TAM |
| vmware_backdoor_rpci | 329 | vm_detect.cpp | VM.RPCI | TAM |
| named_event | 305 | multiclient.cpp | MC.EVENT.GLOBAL | TAM |
| page_guard_breakpoint | 294 | anticheat_deep.cpp | DEEP.GUARD | TAM |
| process_debug_flags | 270 | anti_debug.cpp | AD.NTQIP | TAM |
| thread_hide_from_debugger | 262 | anti_debug.cpp | AD.HIDE | TAM |
| cpuid_hypervisor_leaf | 252 | vm_detect.cpp | VM.CPUID.HV | TAM |
| vm_sidt_sgdt_sldt | 244 | vm_detect.cpp | VM.SIDT | TAM |
| vm_mac_oui | 237 | vm_detect.cpp | VM.MAC | TAM |
| vm_processes_files | 219 | vm_detect.cpp | VM.PROC | TAM |
| se_debug_privilege | 202 | anticheat_deep.cpp | DEEP.PRIV | TAM |
| mutex_bypass | 194 | pe_file.cpp | PE.BYPASS | TAM |
| registry_vmware_keys | 183 | vm_detect.cpp | VM.REG.VMWARE | TAM |
| cpuid_vendor_vmware | 160 | vm_detect.cpp | VM.CPUID.VENDOR | TAM |
| closehandle_trick | 154 | anti_debug.cpp | AD.CLOSEHANDLE | TAM |
| wine_detect | 148 | anticheat_deep.cpp | DEEP.WINE | TAM |
| vm_pci_vendor | 146 | vm_detect.cpp | VM.PCI | TAM |
| cpuid_vendor_others | 125 | vm_detect.cpp | VM.CPUID.HV | TAM |
| ntquery_object_dbg | 121 | anticheat_deep.cpp | DEEP.OBJ | TAM |
| vmware_backdoor_port | 115 | vm_detect.cpp | VM.PORT | TAM |
| vm_disk_model | 102 | vm_detect.cpp | VM.DISK | TAM |
| process_job_object | 101 | anticheat_deep.cpp | DEEP.JOB | TAM |
| trap_flag_step | 90 | anticheat_deep.cpp | DEEP.TF | TAM |
| registry_vbox_keys | 84 | vm_detect.cpp | VM.REG.VBOX | TAM |
| anti_dump_erase | 56 | anticheat_deep.cpp | DEEP.ANTIDUMP | TAM |
| nt_yield_execution | 49 | anticheat_deep.cpp | DEEP.NTY | TAM |
| handle_protection | 43 | anticheat_deep.cpp | DEEP.HANDLE | TAM |
| lfh_front_end_heap | 38 | anticheat_deep.cpp | DEEP.LFH | TAM |
| write_watch | 30 | anticheat_deep.cpp | DEEP.WW | TAM |
| anti_disasm | 18 | disasm_guard.cpp | DISASM | TAM |
| virtualpc_detect | 11 | anticheat_deep.cpp | DEEP.VPC | TAM |
| module_bounds_hook | 10 | anticheat_deep.cpp | DEEP.MODBOUNDS | TAM |
| wudf_debugger | 9 | anticheat_deep.cpp | DEEP.WUDF | TAM |

Özet: **79 aile TAM kod karşılığı**, 0 aile KISMIS/rapor, toplam 79 aile (learnings sayımı).

Not: KISMIS girişler büyük çoğunlukla alt-sinyalleri üst modülde zaten sayan ailelerdir (ör. vm_misc_hints, vm_disk_model vm_detect toplu vektörleri içinde).
