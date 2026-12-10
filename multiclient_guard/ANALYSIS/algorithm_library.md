# Algoritma Kütüphanesi — Gerçek Repo Kodlarından Çıkarım

Üretim: 2026-12-10 15:57 | Madenilen repo: 30 (toplam taranan içinden en zengin 30)

al-khaser, MNS-System, keyauth gibi repolardan ÇIKARILAN gerçek algoritma
dosyaları. DEV C++ modüllerine beslenme kaynağıdır.

| Algoritma | İzleyen repo | Örnek dosya |
|---|---|---|
| anti_disasm | ayoubfaouzi/al-khaser, sank20144/MNS-System | antidisassm.cpp |
| anti_dump_erase | ayoubfaouzi/al-khaser, lhaasper/EternitySpooferSIGNED, sank20144/MNS-System | erasepeheaderfrommemory.cpp |
| handle_protection | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | sethandleinformation_api.cpp |
| hyperv_detect | Cr4sh/s6_pcie_microblaze, Roadmvn/C-Full-Offensive-Course, xhscfq/UnrealVTDbg | example.c |
| injection_ctr | ayoubfaouzi/al-khaser, sank20144/MNS-System | createremotethread.cpp |
| kernel_debugger | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | ntquerysysteminformation_systemkerneldebuggerinformation.cpp |
| lfh_front_end_heap | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | lowfragmentationheap.cpp |
| module_bounds_hook | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | moduleboundshookcheck.cpp |
| nt_yield_execution | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, hsheric0210/AntiDebug.NET ... | ntyieldexecution.cpp |
| ntquery_object_dbg | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, sank20144/MNS-System | ntqueryobject_alltypesinformation.cpp |
| page_guard_breakpoint | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | memorybreakpoints_pageguard.cpp |
| parallels_detect | ayoubfaouzi/al-khaser, sank20144/MNS-System | parallels.cpp |
| process_job_object | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, sank20144/MNS-System | processjob.cpp |
| qemu_detect | ayoubfaouzi/al-khaser, sank20144/MNS-System | qemu.cpp |
| software_bp_scan | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | scanformodules.cpp |
| timing_attacks | 123456789zws/GenericGameDetourAPIHook, ayoubfaouzi/al-khaser, hsheric0210/AntiDebug.NET ... | timing.cpp |
| trap_flag_step | ayoubfaouzi/al-khaser, lhaasper/EternitySpooferSIGNED, sank20144/MNS-System | trapflag.cpp |
| virtualpc_detect | ayoubfaouzi/al-khaser, sank20144/MNS-System | virtualpc.cpp |
| vmware_backdoor | vmware/open-vm-tools | tclodefs.h |
| wine_detect | IAmForeverAloneToo/malware-analysis | vmp_winenv.py |
| write_watch | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, sank20144/MNS-System | writewatch.cpp |
| wudf_debugger | ayoubfaouzi/al-khaser, fengjixuchui/khaleesi, lhaasper/EternitySpooferSIGNED ... | wudf_isdebuggerpresent.cpp |
| xen_detect | ayoubfaouzi/al-khaser, sank20144/MNS-System | xen.cpp |

Toplam: 23 algoritma ailesi çıkarıldı.

## Oturum-9 ek: kernel anticheat (ScoutAC — 0x6461726B/kernel-anticheat)

| Kernel algoritması | User-mode karşılığımız (DEV C++) |
|---|---|
| VadWalk — VAD ağacı ile süreç bellek bölgeleri | Mode 3 bellek haritası + PAGE_GUARD taraması (DEEP.GUARD.PAGEGUARD) |
| CheckKernelThreads — thread başlangıç adresi PsLoadedModuleList dışında ise uyarma | INJ.THREAD.START (inject_guard.cpp — CreateRemoteThread imzası) |
| ObCallbacks — ObRegisterCallbacks ile süreç handle koruması | DEEP.HANDLE.PROTECT (SetHandleInformation PROTECT_FROM_CLOSE) + handle tablosu davranışı |
| ApcChecker — APC tabanlı süreç denetimi | (kernel-spesifik; user-mode karşılık yok — belgelendi) |
| ImageCallbacks — PsSetLoadImageNotifyRoutine | INJ.MOD.UNKNOWN (bilinmeyen modül taraması) |
| AttachedDetection — KeStackAttachProcess suistimal tespiti | (kernel-spesifik; belgelendi) |
| DetectDrivers — çekirdek thread'i yedeksiz sürücü modülü | EN.SVC.ANTICHEAT_DRIVERS (sürücü servis taraması) |

Not: kernel-spesifik algoritmaların tespit tarafı user-mode'dan kısmen yapılabilir (olay günlüğü, handle davranışı, servis listesi); DEV projesi user-mode dedektördür, kernel modülü yazımı kapsam dışıdır ama tüm algoritmalar belgelendi.
