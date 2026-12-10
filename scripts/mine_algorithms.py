#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
mine_algorithms.py (oturum 9) — en zengin repolardan GERÇEK algoritma çıkarımı.

analysis_state.json'daki en zengin N repo'yu yeniden indirir, teknik ailesine
göre algoritma dosyalarını (fonksiyon gövdeleri) çıkarır ve
ANALYSIS/algorithm_library.md + algorithm_library.json üretir.

Amaç: 64 imza ailesinin ÖTESİNDE gerçek kod parçaları (LFH, PageGuard,
ModuleBounds, SharedUserData, TrapFlag, NtYieldExecution, ErasePEHeader...)
söylem haline getirilip DEV C++ modüllerine beslenmesi.
"""
import json, os, sys, glob, re, time, tarfile, urllib.request, urllib.error
from concurrent.futures import ThreadPoolExecutor

ASTATE = "/home/z/my-project/scripts/data/analysis_state.json"
OUTDIR = "/home/z/my-project/download/multiclient_guard/ANALYSIS"
TMPDIR = "/home/z/my-project/repos"
TOP = int(sys.argv[sys.argv.index("--top") + 1]) if "--top" in sys.argv else 25

# Algoritma çıkarım kuralı: (aile_adı, [dosya-adı/yol desenleri], [kanıt regexleri])
MINE_RULES = [
    ("lfh_front_end_heap",    ["LowFragmentationHeap", "ProcessHeap"],   ["FrontEndHeap", "ForceFlags"]),
    ("page_guard_breakpoint", ["MemoryBreakpoints", "PageGuard"],       ["PAGE_GUARD", "PAGE_NOACCESS", "VirtualProtect"]),
    ("module_bounds_hook",    ["ModuleBoundsHookCheck"],                 ["GetModuleHandle", "GetModuleInformation"]),
    ("ntquery_object_dbg",    ["NtQueryObject"],                        ["AllTypesInformation", "DebugObject"]),
    ("kernel_debugger",       ["NtQuerySystemInformation_SystemKernel", "SharedUserData_KernelDebugger", "NtSystemDebugControl"],
                              ["KernelDebuggerEnabled", "KdDebuggerEnabled", "SystemKernelDebugger"]),
    ("nt_yield_execution",    ["NtYieldExecution"],                     ["STATUS_NO_YIELD_PERFORMED", "YieldExecution"]),
    ("process_job_object",    ["ProcessJob"],                           ["IsProcessInJob", "QueryInformationJobObject"]),
    ("se_debug_privilege",    ["SeDebugPrivilege"],                     ["LookupPrivilegeValue", "PRIVILEGE_SET"]),
    ("handle_protection",     ["SetHandleInformation"],                 ["SetHandleInformation", "HANDLE_FLAG_PROTECT"]),
    ("software_bp_scan",      ["SoftwareBreakpoints", "ScanForModules"],["0xCC", "GetModuleInformation"]),
    ("trap_flag_step",        ["TrapFlag"],                             ["EFLAGS", "TrapFlag", "0x100"]),
    ("wudf_debugger",         ["WUDF_IsDebuggerPresent"],               ["WudfIsAnyDebuggerPresent", "WUDF"]),
    ("write_watch",           ["WriteWatch"],                           ["GetProcessWriteWatch", "ResetWriteWatch"]),
    ("anti_dump_erase",       ["ErasePEHeaderFromMemory", "SizeOfImage"],["VirtualProtect", "Header", "NtQueryInformationProcess"]),
    ("anti_disasm",           ["AntiDisassm"],                          ["jmp", "0xE9", "goto", "xor_eax"]),
    ("hyperv_detect",         ["HyperV"],                               ["CPUID", "0x40000005", "ReferenceTime", "enlighten"]),
    ("wine_detect",           ["Wine"],                                 ["wine_get_version", "GetVersion", "ntdll"]),
    ("virtualpc_detect",     ["VirtualPC"],                            ["VirtualPC", "1x2d", "0x4003", "CPUID"]),
    ("kvm_detect",            ["KVM"],                                  ["kvmkvmkvm", "CPUID"]),
    ("qemu_detect",           ["Qemu"],                                 ["QEMU", "CPUID", "harddisk"]),
    ("parallels_detect",      ["Parallels"],                            ["Parallels", "1ab8", "CPUID"]),
    ("xen_detect",            ["Xen"],                                  ["XenPV", "xen", "vmm"]),
    ("vmware_backdoor",       ["VMWare"],                               ["0x5658", "VMBH", "backdoor", "magic"]),
    ("injection_ctr",         ["CreateRemoteThread", "QueueUserAPC", "NtCreateThreadEx", "SetWindowsHooksEx", "GetSetThreadContext"],
                              ["VirtualAllocEx", "WriteProcessMemory", "CreateRemoteThread"]),
    ("timing_attacks",        ["timing"],                               ["rdtsc", "QueryPerformanceCounter", "Sleep", "GetTickCount"]),
]

def fetch_tgz(full):
    url = "https://github.com/%s/archive/HEAD.tar.gz" % full
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "REPO_COLLECTION_AI-mine"})
        with urllib.request.urlopen(req, timeout=90) as r:
            data = r.read(25 * 1024 * 1024 + 1)
            if len(data) > 25 * 1024 * 1024:
                return None
            return data
    except Exception:
        return None

def extract_repo(full, data):
    """tarball içinde MINE_RULES desenlerine uyan dosyaları çıkar."""
    found = {}   # algo -> [(fname, snippet)]
    try:
        with tarfile.open(fileobj=__import__("io").BytesIO(data), mode="r:gz") as tf:
            for m in tf.getmembers()[:3000]:
                if not m.isfile() or m.size > 400 * 1024:
                    continue
                fn = m.name.lower()
                base = os.path.basename(fn)
                if not (fn.endswith((".c", ".cpp", ".cc", ".h", ".hpp", ".asm", ".cs", ".py"))):
                    continue
                for algo, patterns, evidences in MINE_RULES:
                    if algo in found and len(found[algo]) >= 4:
                        continue
                    hit_file = any(p.lower() in fn for p in patterns)
                    if not hit_file:
                        continue
                    try:
                        text = tf.extractfile(m).read().decode("utf-8", "ignore")
                    except Exception:
                        continue
                    if any(e.lower() in text.lower() for e in evidences):
                        # fonksiyon gövdelerini satır aralığı olarak kes
                        snippet = text[:2200]
                        found.setdefault(algo, []).append((base, snippet))
    except Exception:
        pass
    return found

def main():
    st = json.load(open(ASTATE))
    sc = st.get("scanned", {})
    rich = sorted(((e.get("repo", ""), e.get("tech", [])) for e in sc.values()),
                  key=lambda x: -len(x[1]))[:TOP]
    print(f"en zengin {len(rich)} repo madenciligi...", flush=True)

    # paralel indir
    results = {}
    with ThreadPoolExecutor(max_workers=5) as ex:
        futs = {ex.submit(fetch_tgz, r): r for r, _ in rich}
        for i, fut in enumerate(futs, 1):
            repo = futs[fut]
            data = fut.result()
            if data:
                results[repo] = data
            if i % 10 == 0:
                print(f"  {i}/{len(rich)} indirildi", flush=True)

    # algoritma çıkarma
    lib = {}   # algo -> list of {repo, file, size}
    snippets = {}  # algo -> [(repo, file, code)]
    for repo, data in results.items():
        found = extract_repo(repo, data)
        for algo, hits in found.items():
            for base, snippet in hits:
                lib.setdefault(algo, []).append({"repo": repo, "file": base, "chars": len(snippet)})
                snippets.setdefault(algo, []).append((repo, base, snippet))

    json.dump({"generated": time.strftime("%Y-%m-%d %H:%M"),
               "repos_mined": len(results),
               "algorithms": {k: sorted(set(v["repo"] for v in vs)) for k, vs in lib.items()}},
              open(OUTDIR + "/algorithm_library.json", "w"), indent=1, ensure_ascii=False)

    md = ["# Algoritma Kütüphanesi — Gerçek Repo Kodlarından Çıkarım", "",
          f"Üretim: {time.strftime('%Y-%m-%d %H:%M')} | Madenilen repo: {len(results)} "
          f"(toplam taranan içinden en zengin {TOP})", "",
          "al-khaser, MNS-System, keyauth gibi repolardan ÇIKARILAN gerçek algoritma",
          "dosyaları. DEV C++ modüllerine beslenme kaynağıdır.", "",
          "| Algoritma | İzleyen repo | Örnek dosya |", "|---|---|---|"]
    for algo in sorted(lib):
        reps = sorted(set(v["repo"] for v in lib[algo]))
        f = lib[algo][0]["file"]
        md.append(f"| {algo} | {', '.join(reps[:3])}{' ...' if len(reps)>3 else ''} | {f} |")
    md += ["", f"Toplam: {len(lib)} algoritma ailesi çıkarıldı."]
    open(OUTDIR + "/algorithm_library.md", "w", encoding="utf-8").write("\n".join(md) + "\n")

    # ham kod parçaları (C++ beslemesi için)
    snips = ["# Çıkarılan algoritma kod parçaları (ham)\n"]
    for algo in sorted(snippets):
        snips.append(f"\n## {algo}\n")
        repo, base, code = snippets[algo][0]
        snips.append(f"kaynak: {repo} / {base}\n```cpp\n{code[:1500]}\n```\n")
    open(OUTDIR + "/algorithm_snippets.md", "w", encoding="utf-8").write("\n".join(snips) + "\n")
    print(f"madencilik tamam: algoritma={len(lib)} dosya={sum(len(v) for v in lib.values())}", flush=True)

if __name__ == "__main__":
    main()
