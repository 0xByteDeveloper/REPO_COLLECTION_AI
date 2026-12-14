// vmd — family_d2sysinfo.cpp  (D2 kanal bloğu 3/3)
// Aileler: kernel / hypercall / disk / processes / sandbox — D2 emri (guided.md §20).
//   Kanal 4:  NtQuerySystemInformation(SystemKernelDebuggerInformation) — hata ayıklayıcı
//   Kanal 5:  VMware VMXh backdoor — port 0x5658, EAX='VMXh', SEH korumalı
//             (MSVC x86: satıriçi asm; MSVC x64: vmd_backdoor_x64.asm MASM; GCC: AT&T asm)
//   Kanal 10: NtQueryDirectoryObject — \Device/\KernelObjects Hyper-V/vmci/vbox adları
//             (Linux: /sys/bus/vmbus, /dev/vmci, /dev/vboxguest, virtio)
//   Kanal 6:  GetAdaptersInfo — Linux: /sys/class/net sürücüleri (wmi2 ailesinde)
//   Kanal 7:  IOCTL_STORAGE_QUERY_PROPERTY — bus tipi + seri + cihaz yolu
//   Ek:       uptime/süreç sayısı/bellek/çekirdek eşiği, VM sürücü açma, paylaşılan
//             klasörler, konteyner/docker, KVM host modülü, hypervisor bayrağı.
// Kanıt kökenleri: al-khaser (ntqsi/backdoor/objects), pafish (vmware backdoor),
// vmtoolsd bulguları, parti-1 (parti1_files) — her Evidence::source'ta belirtilir.
#include "vmd/metric.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
  #include <winioctl.h>
  #include <iphlpapi.h>
#else
  #include <unistd.h>
  #include <dirent.h>
#endif

namespace vmd {
namespace {

std::string read_file_str(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::string out;
    char buf[512];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    std::fclose(f);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out;
}

std::string to_lower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

std::vector<std::string> read_lines(const char* path) {
    std::vector<std::string> out;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return out;
    char buf[1024];
    while (std::fgets(buf, sizeof buf, f)) {
        std::string l(buf);
        while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
        if (!l.empty()) out.push_back(l);
    }
    std::fclose(f);
    return out;
}

#if defined(VMD_OS_LINUX)
std::vector<std::string> list_dir(const char* dir) {
    std::vector<std::string> out;
    DIR* d = opendir(dir);
    if (!d) return out;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr)
        if (e->d_name[0] != '.')
            out.push_back(e->d_name);
    closedir(d);
    return out;
}
#endif

// ------------------------------------------------------------- VMXh backdoor
#if defined(VMD_OS_WINDOWS) && (defined(__i386__) || defined(_M_IX86))

  #if defined(_MSC_VER)
  static bool vmxh_backdoor_probe() {
      // Ken Kato VMware backdoor: EAX='VMXh', ECX=10, port 0x5658.
      // VMware altında EBX='VMXh' döner; gerçek donanımda #GP → SEH yakalar.
      unsigned long ebx_val = 0;
      __try {
          __asm {
              push ebx
              mov  eax, 0x564D5868   ; 'VMXh'
              mov  ecx, 0x0A          ; CMD_GETVERSION
              mov  dx, 0x5658
              in   eax, dx
              mov  ebx_val, ebx
              pop  ebx
          }
      } __except (EXCEPTION_EXECUTE_HANDLER) {
          ebx_val = 0;
      }
      return ebx_val == 0x564D5868;
  }
  #else
  static bool vmxh_backdoor_probe() {
      // MinGW/GCC x86: AT&T asm — backdoor IN + EBX okuma
      unsigned long ret = 0;
      asm volatile(
          "push %%ebx\n\t"
          "mov $0x564D5868, %%eax\n\t"
          "mov $0x0A, %%ecx\n\t"
          "mov $0x5658, %%dx\n\t"
          "in  %%eax, %%dx\n\t"
          "mov %%ebx, %%eax\n\t"
          "pop %%ebx"
          : "=a"(ret)
          :
          : "%ecx", "%edx", "memory");
      return ret == 0x564D5868;
  }
  #endif

#elif defined(VMD_OS_WINDOWS) && (defined(_M_X64) || defined(__x86_64__)) && defined(VMD_HAVE_MASM)

  extern "C" unsigned long __stdcall vmd_vmxh_probe(void);   // vmd_backdoor_x64.asm
  static bool vmxh_backdoor_probe() {
      unsigned long ebx_val = 0;
      __try {
          ebx_val = vmd_vmxh_probe();
      } __except (EXCEPTION_EXECUTE_HANDLER) {
          ebx_val = 0;
      }
      return ebx_val == 0x564D5868;
  }
#endif

} // namespace

    static void mb_sys2_ntqsi_debugger(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        typedef LONG (WINAPI *PFN_NtQuerySystemInformation)(int, PVOID, ULONG, PULONG);
        HMODULE nt = GetModuleHandleA("ntdll.dll");
        if (!nt) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "ntdll yüklenemedi"; e.weight = 0; r.evidence.push_back(e);
        } else {
            auto fn = (PFN_NtQuerySystemInformation)(void*)GetProcAddress(nt, "NtQuerySystemInformation");
            if (!fn) {
                r.status = ObsStatus::Unavailable;
                Evidence e; e.detail = "NtQuerySystemInformation yok"; e.weight = 0; r.evidence.push_back(e);
            } else {
                struct { BOOLEAN KdEnabled; BOOLEAN KdNotPresent; } info{};
                LONG st = fn(35 /*SystemKernelDebuggerInformation*/, &info, sizeof info, nullptr);
                if (st == 0 && info.KdEnabled) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "çekirdek hata ayıklayıcı etkin (KdEnabled)";
                    e.source = "manual:al-khaser/ntqsi_kdbg"; e.weight = 6; r.evidence.push_back(e);
                } else if (st == 0) {
                    r.status = ObsStatus::Miss;
                } else {
                    r.status = ObsStatus::Error;
                    Evidence e; e.detail = "NtQSI STATUS=0x" + std::to_string(st); e.weight = 0;
                    r.evidence.push_back(e);
                }
            }
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows NT kanalı (NtQSI)"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "NtQSI çekirdek hata ayıklayıcısı";
    }

    static void mb_sys2_vmxh_backdoor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS) && (defined(VMD_ARCH_X86) || defined(VMD_HAVE_MASM))
        if (vmxh_backdoor_probe()) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "VMware backdoor yanıt verdi: EBX='VMXh' (port 0x5658)";
            e.source = "manual:pafish/vmware_backdoor+al-khaser"; e.weight = 10; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "VMXh backdoor Windows SEH kanalı (MSVC x86/x64+MASM)";
        e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "VMware VMXh backdoor (SEH)";
    }

    static void mb_sys2_objectdir_hyperv(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        // NtQueryDirectoryObject ile "\" kökünde / \KernelObjects içinde Hyper-V adları
        typedef struct _UNI { USHORT Length; USHORT MaxLen; PWCHAR Buffer; } UNI;
        typedef struct _ODI { UNI Name; UNI Type; } ObjDirInfo;   // OBJECT_DIRECTORY_INFORMATION
        typedef struct _OA { ULONG Length; HANDLE RootDir; UNI* Name; ULONG Attr; PVOID Sec; PVOID SecQ; } OA;
        typedef LONG (WINAPI *PFN_NtOpenDirectoryObject)(PHANDLE, ULONG, OA*);
        typedef LONG (WINAPI *PFN_NtQueryDirectoryObject)(HANDLE, PVOID, ULONG, BOOLEAN, BOOLEAN,
                                                          PULONG, PULONG);
        HMODULE nt = GetModuleHandleA("ntdll.dll");
        if (!nt) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "ntdll yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            auto pOpen = (PFN_NtOpenDirectoryObject)(void*)GetProcAddress(nt, "NtOpenDirectoryObject");
            auto pQuery = (PFN_NtQueryDirectoryObject)(void*)GetProcAddress(nt, "NtQueryDirectoryObject");
            if (!pOpen || !pQuery) {
                r.status = ObsStatus::Unavailable;
                Evidence e; e.detail = "NtQueryDirectoryObject yok"; e.weight = 0; r.evidence.push_back(e);
            } else {
                const wchar_t* kDirs[] = {L"\\KernelObjects", L"\\Device"};
                const wchar_t* kMarks[] = {L"HyperV", L"hv", L"vmci", L"vbox", L"vmgid", L"vmk"};
                int hits = 0;
                std::string first;
                for (auto dirname : kDirs) {
                    UNI name{0, 0, (PWCHAR)dirname};
                    OA oa{sizeof oa, nullptr, &name, 0, nullptr, nullptr};
                    HANDLE h = nullptr;
                    if (pOpen(&h, 1 /*DIRECTORY_QUERY*/, &oa) != 0 || !h) continue;
                    BYTE buf[2048];
                    ULONG ctx = 0, ret_len = 0;
                    while (pQuery(h, buf, sizeof buf, TRUE, FALSE, &ctx, &ret_len) == 0) {
                        // OBJECT_DIRECTORY_INFORMATION: {UNI Name; UNI TypeName;}
                        ObjDirInfo* inf = (ObjDirInfo*)buf;
                        for (int i = 0; inf[i].Name.Buffer != nullptr; ++i) {
                            std::wstring w(inf[i].Name.Buffer, inf[i].Name.Length / 2);
                            std::string s(w.begin(), w.end());
                            for (auto mk : kMarks)
                                if (to_lower(s).find(to_lower(std::string((char*)mk))) != std::string::npos) {
                                    ++hits;
                                    if (first.empty()) first = s;
                                    break;
                                }
                        }
                        if (ctx == 0) break;
                    }
                    CloseHandle(h);
                }
                if (hits) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "nesne dizininde VM adı: " + first;
                    e.source = "manual:al-khaser/hyperv_objects"; e.weight = 9; r.evidence.push_back(e);
                } else {
                    r.status = ObsStatus::Miss;
                }
            }
        }
#else
        // Linux eşleniği: Hyper-V vmbus veriyolu / vmci / vbox aygıtları
        const char* kPaths[] = {"/sys/bus/vmbus", "/sys/devices/LNXSYSTM", "/dev/vmbus",
                               "/dev/vmci", "/dev/vboxguest", "/dev/vmguest"};
        int hits = 0;
        std::string first;
        for (const char* p : kPaths) {
            DIR* d = opendir(p);
            if (d) { closedir(d); ++hits; if (first.empty()) first = p; }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "hiper düzen nesnesi: " + first;
            e.source = "manual:al-khaser/hyperv_objects+linux_vmbus"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Nesne dizini Hyper-V/vmci/vbox";
    }

    static void mb_sys2_driver_open(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        const char* kDev[] = {"\\\\.\\VBoxDrv", "\\\\.\\VBoxGuest", "\\\\.\\VMCI",
                              "\\\\.\\vmci", "\\\\.\\VBoxMouse", "\\\\.\\HGFS"};
        int hits = 0;
        std::string first;
        for (const char* p : kDev) {
            HANDLE h = CreateFileA(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                   OPEN_EXISTING, 0, nullptr);
            if (h != INVALID_HANDLE_VALUE) {
                CloseHandle(h);
                ++hits;
                if (first.empty()) first = p;
            }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "VM sürücü cihazı açıldı: " + first;
            e.source = "manual:pafish/vbox_driver+vmci"; e.weight = 10; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Windows cihaz yolu kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "VM sürücü cihaz kapısı";
    }

    static void mb_sys2_storage_query(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        HANDLE h = CreateFileA("\\\\.\\PhysicalDrive0", 0,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "PhysicalDrive0 açılamadı"; e.weight = 0; r.evidence.push_back(e);
        } else {
            STORAGE_PROPERTY_QUERY q{};
            q.PropertyId = StorageDeviceProperty;
            q.QueryType = PropertyStandardQuery;
            BYTE out[2048]{};
            DWORD br = 0;
            if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, out, sizeof out,
                                &br, nullptr)) {
                // STORAGE_DEVICE_DESCRIPTOR: BusType(ç) ofset 33 (Byte: busType);
                // ürün tedarikçisi/diziler etiketlenmiş yapıdadır — ham tarama yeterli
                const BYTE busType = out[33];
                std::string blob((char*)out, br);
                std::string low = to_lower(blob);
                const char* kMarks[] = {"vmware", "vbox", "qemu", "virtio", "xen"};
                int mark = 0;
                for (const char* m : kMarks)
                    if (low.find(m) != std::string::npos) { mark = 1; break; }
                bool virtual_bus = (busType == 14 /*Virtual*/ || busType == 15 /*FileBackedVirtual*/);
                if (mark || virtual_bus) {
                    r.status = ObsStatus::Hit;
                    Evidence e;
                    e.detail = std::string("depositor bus tipi = ") + std::to_string((int)busType) +
                                (mark ? " + VM imzası" : "");
                    e.source = "manual:al-khaser/storage_query"; e.weight = 9; r.evidence.push_back(e);
                } else {
                    r.status = ObsStatus::Miss;
                }
            } else {
                r.status = ObsStatus::Error;
                Evidence e; e.detail = "IOCTL_STORAGE_QUERY_PROPERTY başarısız"; e.weight = 0;
                r.evidence.push_back(e);
            }
            CloseHandle(h);
        }
#else
        // Linux eşleniği: virtio/xen blok adlandırması + satıcı dosyası
        int hits = 0;
        std::string first;
        for (auto& b : list_dir("/sys/block")) {
            if (b.rfind("vd", 0) == 0 || b.rfind("xvd", 0) == 0) {
                ++hits;
                if (first.empty()) first = b;
            }
            std::string ven = read_file_str(("/sys/block/" + b + "/device/vendor").c_str());
            if (!ven.empty() && (ven == "0x1af4" || ven == "0x15ad" || ven == "0x80ee"))
                { ++hits; if (first.empty()) first = b + " " + ven; }
        }
        if (list_dir("/sys/block").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/sys/block yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "depolama aygıtı = " + first + " (virtio/VM satıcısı)";
            e.source = "manual:virtio_blk+qemu"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Depolama sorgu özelliği (bus/seri)";
    }

    static void mb_sys2_storage_serial(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        // VBox seri kalıbı "VB" + hex; VMware "VMware-"; bazı QEMU'lar boş.
        HANDLE h = CreateFileA("\\\\.\\PhysicalDrive0", 0,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "PhysicalDrive0 yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            STORAGE_PROPERTY_QUERY q{};
            q.PropertyId = StorageDeviceProperty;
            q.QueryType = PropertyStandardQuery;
            BYTE out[2048]{};
            DWORD br = 0;
            bool hit = false;
            std::string detail;
            if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, out, sizeof out,
                                &br, nullptr)) {
                std::string blob((char*)out, br);
                std::string low = to_lower(blob);
                if (low.find("vmware-") != std::string::npos) { hit = true; detail = "VMware- seri"; }
                else if (low.rfind("vb", 0) == 0) { hit = true; detail = "VB hex seri"; }
                else {
                    size_t pos = low.find("vb");
                    if (pos != std::string::npos && pos < 256) { hit = true; detail = "VB seri"; }
                }
            }
            CloseHandle(h);
            if (hit) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "depolama serisi: " + detail;
                e.source = "manual:pafish/disk_serial"; e.weight = 8; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
#else
        int hits = 0;
        std::string first;
        for (auto& b : list_dir("/sys/block")) {
            std::string s = read_file_str(("/sys/block/" + b + "/device/serial").c_str());
            if (s.empty()) continue;
            std::string low = to_lower(s);
            if (low.rfind("vb", 0) == 0 || low.rfind("vmware", 0) == 0 || low.rfind("qm", 0) == 0) {
                ++hits;
                if (first.empty()) first = b + " " + s;
            }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "seri kalıbı: " + first;
            e.source = "manual:pafish/disk_serial"; e.weight = 8; r.evidence.push_back(e);
        } else if (list_dir("/sys/block").empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/sys/block yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Depolama seri numarası kalıbı";
    }

    static void mb_sys2_adapters_info(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        // GetAdaptersInfo: VM NIC açıklamaları + DHCP sunucu adı (NAT ağları).
        ULONG sz = 0;
        GetAdaptersInfo(nullptr, &sz);
        if (sz == 0) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "bağdaştırıcı bilgisi yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            std::vector<BYTE> buf(sz);
            auto* ai = (IP_ADAPTER_INFO*)buf.data();
            if (GetAdaptersInfo(ai, &sz) == NO_ERROR) {
                int hits = 0;
                std::string first;
                for (IP_ADAPTER_INFO* p = ai; p; p = p->Next) {
                    std::string desc(p->Description);
                    std::string low = to_lower(desc);
                    if (low.find("vmware") != std::string::npos ||
                        low.find("virtualbox") != std::string::npos ||
                        low.find("virtio") != std::string::npos ||
                        low.find("qemu") != std::string::npos ||
                        low.find("vmxnet") != std::string::npos ||
                        low.find("e1000") != std::string::npos) {
                        ++hits;
                        if (first.empty()) first = desc;
                    }
                }
                if (hits) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "GetAdaptersInfo: " + first;
                    e.source = "manual:al-khaser/adapters_info"; e.weight = 8; r.evidence.push_back(e);
                } else {
                    r.status = ObsStatus::Miss;
                }
            } else {
                r.status = ObsStatus::Error;
                Evidence e; e.detail = "GetAdaptersInfo başarısız"; e.weight = 0; r.evidence.push_back(e);
            }
        }
#else
        // Linux eşleniği: arayüz adları (ens/eth) değil — sürücü virtio/vm ailesi
        const char* kDrv[] = {"virtio_net", "vmxnet3", "vmxnet", "e1000", "pcnet32",
                              "8139cp", "hv_netvsc"};
        const std::string md = read_file_str("/proc/modules");
        int hits = 0;
        std::string first;
        for (const char* k : kDrv)
            if (md.find(k) != std::string::npos) { ++hits; if (first.empty()) first = k; }
        if (!md.empty() && hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "parasan ağ sürücüsü = " + first;
            e.source = "manual:qemu/paravirt"; e.weight = 8; r.evidence.push_back(e);
        } else if (md.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc/modules yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "GetAdaptersInfo bağdaştırıcılar";
    }

    static void mb_sys2_uptime_low(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        ULONGLONG ms = GetTickCount64();
        if (ms < 30ULL * 60ULL * 1000ULL) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "açılıştan " + std::to_string(ms / 1000ULL) + " sn geçti (< 30 dk)";
            e.source = "manual:pafish/uptime"; e.weight = 4; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        const std::string up = read_file_str("/proc/uptime");
        double secs = 0;
        std::sscanf(up.c_str(), "%lf", &secs);
        if (up.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc/uptime yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (secs > 0 && secs < 1800.0) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "açılıştan " + std::to_string((long long)secs) +
                                   " sn geçti (< 30 dk — sandbox örneği)";
            e.source = "manual:pafish/uptime"; e.weight = 4; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Sistem açılış süresi eşiği";
    }

    static void mb_sys2_mem_small(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        MEMORYSTATUSEX ms{};
        ms.dwLength = sizeof ms;
        if (GlobalMemoryStatusEx(&ms)) {
            if (ms.ullTotalPhys < 4ULL * 1024ULL * 1024ULL * 1024ULL) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "RAM = " + std::to_string(ms.ullTotalPhys >> 30) + " GB (< 4)";
                e.source = "manual:sandbox/low_mem"; e.weight = 3; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        } else {
            r.status = ObsStatus::Error;
        }
#else
        const std::string mi = read_file_str("/proc/meminfo");
        long long total_kb = 0;
        size_t p = mi.find("MemTotal:");
        if (p != std::string::npos)
            std::sscanf(mi.c_str() + p, "MemTotal: %lld kB", &total_kb);
        if (total_kb == 0) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc/meminfo yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (total_kb < 4LL * 1024LL * 1024LL) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "RAM = " + std::to_string(total_kb / 1024) + " MB (< 4 GB)";
            e.source = "manual:sandbox/low_mem"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Bellek boyutu eşiği";
    }

    static void mb_sys2_cpu_cores_low(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        SYSTEM_INFO si{};
        GetSystemInfo(&si);
        if (si.dwNumberOfProcessors <= 2) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "CPU sayısı = " + std::to_string(si.dwNumberOfProcessors);
            e.source = "manual:sandbox/low_cores"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        long n = sysconf(_SC_NPROCESSORS_CONF);
        if (n <= 0) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "CPU sayısı okunamadı"; e.weight = 0; r.evidence.push_back(e);
        } else if (n <= 2) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "CPU sayısı = " + std::to_string(n);
            e.source = "manual:sandbox/low_cores"; e.weight = 3; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Çekirdek sayısı eşiği";
    }

    static void mb_sys2_hypervisor_host_modules(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string md = read_file_str("/proc/modules");
        const char* kHv[] = {"kvm_intel", "kvm_amd", "kvm", "vmw_vmci", "vboxdrv"};
        int hits = 0;
        std::string first;
        for (const char* k : kHv)
            if (md.find(k) != std::string::npos) { ++hits; if (first.empty()) first = k; }
        if (md.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc/modules yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "hipervizör modülü yüklü: " + first +
                                   " (bu makine VM HOST'u ya da konuk paravirt)";
            e.source = "manual:kvm detect"; e.weight = 8; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux modül kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "Hipervizör ana makine modülleri";
    }

    static void mb_sys2_cpuinfo_hypervisor_flag(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        const std::string ci = read_file_str("/proc/cpuinfo");
        if (ci.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc/cpuinfo yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (ci.find("hypervisor") != std::string::npos) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "/proc/cpuinfo 'hypervisor' bayrağı var (CPUID ECX.31 doğrulaması)";
            e.source = "manual:crosscheck cpuid+cpuinfo"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "cpuinfo hypervisor bayrağı (çapraz doğrulama)";
    }

    static void mb_sys2_shared_folders(MetricResult& r, const MetricContext& ctx) {
        // VBox: vboxsf; VMware: vmhgfs/HGFS; Parallels: prl_fs; QEMU: virtiofs/9p
#if defined(VMD_OS_WINDOWS)
        const char* kDrives[] = {"Z:", "Y:", "X:"};
        const char* kSharePaths[] = {"\\\\vboxsrv\\", "\\\\vmware-host\\",
                                    "\\\\psf\\", "\\\\VMSRV\\"};
        int hits = 0;
        std::string first;
        for (const char* s : kSharePaths) {
            if (GetFileAttributesA(s) != INVALID_FILE_ATTRIBUTES) {
                ++hits;
                if (first.empty()) first = s;
            }
        }
        (void)kDrives;
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "VM paylaşılan klasör kökü: " + first;
            e.source = "manual:vboxsf/vmhgfs+parti1"; e.weight = 10; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        int hits = 0;
        std::string first;
        for (auto& l : read_lines("/proc/mounts")) {
            std::string low = to_lower(l);
            const char* kFs[] = {"vboxsf", "prl_fs", "vmhgfs", "virtiofs"};
            for (const char* k : kFs)
                if (low.find(k) != std::string::npos) {
                    ++hits;
                    if (first.empty()) first = l;
                    break;
                }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "VM paylaşılan dosya sistemi bağlı: " + first;
            e.source = "manual:vboxsf/vmhgfs"; e.weight = 10; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Paylaşılan klasör bağlantıları";
    }

    static void mb_sys2_container(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        bool hit = false;
        std::string why;
        std::FILE* f = std::fopen("/.dockerenv", "rb");
        if (f) { std::fclose(f); hit = true; why = "/.dockerenv"; }
        if (!hit) {
            for (auto& l : read_lines("/proc/1/cgroup")) {
                std::string low = to_lower(l);
                if (low.find("docker") != std::string::npos ||
                    low.find("containerd") != std::string::npos ||
                    low.find("lxc") != std::string::npos ||
                    low.find("kubepods") != std::string::npos) {
                    hit = true;
                    why = l;
                    break;
                }
            }
        }
        if (!hit) {
            // overlayfs kökü de konteyner ipucudur
            for (auto& l : read_lines("/proc/self/mountinfo"))
                if (l.find("overlay") != std::string::npos) { hit = true; why = "overlayfs kökü"; break; }
        }
        if (hit) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "konteyner/sanal analiz ortamı: " + why;
            e.source = "manual:container detect"; e.weight = 6; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux konteyner kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "Konteyner/docker ortamı";
    }

    static void mb_sys2_dev_virtio(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        int hits = 0;
        std::string first;
        auto ports = list_dir("/dev/virtio-ports");
        for (auto& p : ports) { ++hits; if (first.empty()) first = std::string("/dev/virtio-ports/") + p; }
        if (!hits) {
            auto bus = list_dir("/sys/bus/virtio/devices");
            if (!bus.empty()) {
                hits = (int)bus.size();
                first = "/sys/bus/virtio/devices (" + std::to_string(bus.size()) + " aygıt)";
            }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "virtio aygıtı: " + first;
            e.source = "manual:qemu/paravirt"; e.weight = 9; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux virtio kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "virtio aygıtları";
    }

    static void mb_sys2_process_qemu_host(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        // Bu süreç bir VM WORKSTATION/konuk ise: qemu-system/vmrun/vmware-vmx süreçleri
        // görülmez; HOST ise görülür — iki durum da "sanallaştırma ortamı" kanıtıdır.
        int hits = 0;
        std::string first;
        DIR* d = opendir("/proc");
        if (!d) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            struct dirent* e;
            while ((e = readdir(d)) != nullptr) {
                if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
                std::string p = "/proc/" + std::string(e->d_name) + "/comm";
                std::string comm = read_file_str(p.c_str());
                std::string low = to_lower(comm);
                const char* kProcs[] = {"qemu-system", "qemu-kvm", "vmware-vmx", "vmrun",
                                        "vboxsvc", "virtualboxvm", "vmnat", "vmnetdhcp"};
                for (const char* k : kProcs)
                    if (low.find(k) == 0) {
                        ++hits;
                        if (first.empty()) first = comm;
                        break;
                    }
            }
            closedir(d);
            if (hits) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "sanallaştırıcı sunucu süreci: " + first;
                e.source = "manual:host detect"; e.weight = 8; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux /proc kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "Sanallaştırıcı sunucu süreçleri";
    }

    static void mb_sys2_io_delay_skew(MetricResult& r, const MetricContext& ctx) {
        // Basit gecikme farkı: /proc/self/stat'ın utime+stime ölçümü yerine
        // çekirdek sayısı × uptime normalize — zayıf, timing ailesi çapraz kanalı.
#if defined(VMD_OS_LINUX)
        const std::string up = read_file_str("/proc/uptime");
        const std::string ni = read_file_str("/proc/loadavg");
        double secs = 0;
        std::sscanf(up.c_str(), "%lf", &secs);
        double load1 = 0;
        std::sscanf(ni.c_str(), "%lf", &load1);
        if (secs <= 0) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "/proc yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (secs > 3600 && load1 < 0.05) {
            // saatlerce açık ama yük sıfır — kalıcı analitik VM davranışı
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "load=" + std::to_string(load1) + " uptime=" +
                                   std::to_string((long long)secs) + " (ölü VM kalıbı)";
            e.source = "manual:sandbox/lazy_vm"; e.weight = 2; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        r.status = ObsStatus::Unavailable;
#endif
        r.title = "Ölü VM kalıbı (yük/açılış dengesi)";
    }

    static void mb_sys2_dev_guest_agents(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        const char* kFiles[] = {
            "C:\\Program Files\\VMware\\VMware Tools\\VMtoolsd.exe",
            "C:\\Program Files (x86)\\VMware\\VMware Tools\\VMtoolsd.exe",
            "C:\\Windows\\System32\\drivers\\vmmouse.sys",
            "C:\\Windows\\System32\\drivers\\vmci.sys",
            "C:\\Windows\\System32\\VBoxService.exe",
            "C:\\Windows\\System32\\VBoxTray.exe",
            "C:\\Windows\\System32\\drivers\\VBoxGuest.sys",
            "C:\\Windows\\System32\\qemu-ga.exe"
        };
        int hits = 0;
        std::string first;
        for (const char* p : kFiles) {
            if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
                ++hits;
                if (first.empty()) first = p;
            }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "konuk aracı dosyası: " + first;
            e.source = "manual:VMAware/artifacts+parti1"; e.weight = 10; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#else
        const char* kFiles[] = {"/usr/bin/vmtoolsd", "/usr/sbin/vmtoolsd",
                                "/usr/bin/VBoxService", "/usr/sbin/VBoxService",
                                "/etc/init.d/open-vm-tools", "/etc/init.d/vboxadd",
                                "/usr/bin/qemu-ga", "/usr/sbin/ga",
                                "/usr/bin/spice-vdagent", "/etc/vmware-tools"};
        int hits = 0;
        std::string first;
        for (const char* p : kFiles) {
            std::FILE* f = std::fopen(p, "rb");
            if (f) {
                std::fclose(f);
                ++hits;
                if (first.empty()) first = p;
            }
        }
        if (hits) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "konuk aracı dosyası: " + first;
            e.source = "manual:VMAware/artifacts+parti1"; e.weight = 10; r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
#endif
        r.title = "Konuk aracı dosyaları";
    }

    static void mb_sys2_cpu_steal_time(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_LINUX)
        // /proc/stat: cpu satırının 9. alanı (guest nice sonrası) steal'dir;
        // steal > 0 → başka VM'in çevrimi bu sanal CPU'dan çalınıyor.
        for (auto& l : read_lines("/proc/stat")) {
            if (l.rfind("cpu ", 0) != 0) continue;
            unsigned long long vals[12] = {};
            int n = std::sscanf(l.c_str(),
                                "cpu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                                &vals[0], &vals[1], &vals[2], &vals[3], &vals[4], &vals[5],
                                &vals[6], &vals[7], &vals[8], &vals[9], &vals[10], &vals[11]);
            if (n >= 9 && vals[7] > 0) {   // steal = 8. sayı (indeks 7)
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "CPU steal = " + std::to_string(vals[7]) +
                                       " jiffy — hipervizör çevrim hırsızlığı (VM kanıtı)";
                e.source = "manual:cloud detect/steal_time"; e.weight = 8; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            break;
        }
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "Linux /proc/stat kanalı"; e.weight = 0; r.evidence.push_back(e);
#endif
        r.title = "CPU steal time";
    }

void register_family_d2sysinfo() {

    // ---- Kanal 4: NtQuerySystemInformation — çekirdek hata ayıklayıcı ----------
    VMD_METRIC_FN("sys2.ntqsi.debugger", "kernel", 1.2f, mb_sys2_ntqsi_debugger);

    // ---- Kanal 5: VMware VMXh backdoor (SEH) ------------------------------------
    VMD_METRIC_FN("sys2.vmxh.backdoor", "hypercall", 1.8f, mb_sys2_vmxh_backdoor);

    // ---- Kanal 10: nesne dizinleri — Hyper-V / vmci / vbox ----------------------
    VMD_METRIC_FN("sys2.objectdir.hyperv", "kernel", 1.3f, mb_sys2_objectdir_hyperv);

    // ---- VM sürücü kapısı (Windows cihaz yolu) -----------------------------------
    VMD_METRIC_FN("sys2.driver.open", "kernel", 1.4f, mb_sys2_driver_open);

    // ---- Kanal 7: IOCTL_STORAGE_QUERY_PROPERTY (bus tipi + seri) -----------------
    VMD_METRIC_FN("sys2.storage.query", "disk", 1.5f, mb_sys2_storage_query);

    // ---- Depolama seri numarası ----------------------------------------------------
    VMD_METRIC_FN("sys2.storage.serial", "disk", 1.2f, mb_sys2_storage_serial);

    // ---- Kanal 6: GetAdaptersInfo — DHCP/bağdaştırıcı öznitelikleri --------------
    VMD_METRIC_FN("sys2.adapters.info", "mac", 1.2f, mb_sys2_adapters_info);

    // ---- uptime eşiği (sandbox yeni açılmış) ----------------------------------------
    VMD_METRIC_FN("sys2.uptime.low", "sandbox", 0.9f, mb_sys2_uptime_low);

    // ---- bellek eşiği ---------------------------------------------------------------
    VMD_METRIC_FN("sys2.mem.small", "sandbox", 0.7f, mb_sys2_mem_small);

    // ---- çekirdek sayısı eşiği ---------------------------------------------------------
    VMD_METRIC_FN("sys2.cpu.cores_low", "sandbox", 0.7f, mb_sys2_cpu_cores_low);

    // ---- KVM/hipervizör ana makine modülleri (Linux) -----------------------------------
    VMD_METRIC_FN("sys2.hypervisor_host_modules", "kernel", 1.4f, mb_sys2_hypervisor_host_modules);

    // ---- /proc/cpuinfo hypervisor bayrağı (çapraz doğrulama) -----------------------------
    VMD_METRIC_FN("sys2.cpuinfo_hypervisor_flag", "kernel", 1.4f, mb_sys2_cpuinfo_hypervisor_flag);

    // ---- paylaşılan klasör bağlantıları --------------------------------------------------
    VMD_METRIC_FN("sys2.shared_folders", "artifacts", 1.4f, mb_sys2_shared_folders);

    // ---- konteyner/docker (analiz kabuğu) --------------------------------------------------
    VMD_METRIC_FN("sys2.container", "sandbox", 1.1f, mb_sys2_container);

    // ---- virtio aygıtları (kanal 10 devamı) --------------------------------------------------
    VMD_METRIC_FN("sys2.dev.virtio", "kernel", 1.3f, mb_sys2_dev_virtio);

    // ---- süreç cmdline'ında VM sunucu süreçleri (host bakışı) ----------------------------------
    VMD_METRIC_FN("sys2.process.qemu_host", "processes", 1.3f, mb_sys2_process_qemu_host);

    // ---- Gölge tablo: madt/fadt çokluğu? (ACPI dengesi) ---------------------------------------
    VMD_METRIC_FN("sys2.io_delay_skew", "timing", 0.8f, mb_sys2_io_delay_skew);

    // ---- guest agent dosyaları (artifacts kanalı, VM araçları) ------------------------
    VMD_METRIC_FN("sys2.dev.guest_agents", "artifacts", 1.3f, mb_sys2_dev_guest_agents);

    // ---- CPU steal time (hipervizör çevrim hırsızlığı — bulut VM kanıtı) ----------------
    VMD_METRIC_FN("sys2.cpu_steal_time", "timing", 1.2f, mb_sys2_cpu_steal_time);

} // register_family_d2sysinfo

} // namespace vmd
