// vmd — wall2.cpp
// DUVAR v2 gerçeklemesi. Kaynak teknikler: VMProtect 3.x runtime kazıması
// (xiangu/universalObfusPublicSrc — görev D3-WALL-ANALYZE, dosya:satır kanıtlı):
//   Integrity Core ..... core/intel.cc:21444-21513 (bölge tablosu+self-CRC,
//                         girdiler şifreli, boy/permütasyon rastgele)
//   Tembel örnekleme ... core/intel.cc:9366-9428 (cmRdtsc + rand32 % bölge_sayısı)
//   Açılış 3'lü CRC ... runtime/loader.cc:1910-1935 (disk + bellek + tablo)
//   PEB doğrudan ...... runtime/core.cc:759-765 (GS/FS taban, API yok)
//   NtQIP DebugPort/Obj runtime/core.cc:785-801 (0x1e semantiği dahil)
//   CloseHandle hilesi . runtime/loader.cc:2427-2440
//   0xCC giriş taraması runtime/loader.cc:2113-2127
//   TracerPid harf-harf . runtime/core.cc:407-443 (strcmp'siz, anti-hook)
//   Zehir (geç ölüm) .. core/intel.cc:9455 (dönüş adresi zehirlenmesi deseni;
//                         süreç-içi eşdeğer: doğal başarısızlık sayacı)
#include "vmd/wall2.h"
#include "vmd/wall.h"
#include "vmd/harden.h"
#include "vmd/metric.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(VMD_OS_WINDOWS)
  #include <intrin.h>
#else
  #include <signal.h>
  #include <sys/types.h>
  #include <unistd.h>
#endif

namespace vmd {

namespace {

// VMP random-deseni: her koşu farklı davransın (parmak izi sabit kalmasın).
uint32_t wall_rand() {
    return (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count();
}

#if defined(VMD_OS_WINDOWS)
// CloseHandle hilesi (VMP loader.cc:2427-2440): SEH'li, nesnesiz izole yardımcı.
static bool close_handle_trick() {
    __try { CloseHandle((HANDLE)0xDEADC0DE); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return true; }   // dumper/hook yuttu
    return false;
}
#endif

// ------------------------------------------------------------------ 0xCC taraması
// VMP loader.cc:2113-2127: kullanılacak kritik fonksiyon girişlerinde INT3 olup
// olmadığına bakılır. Yamalanmış fonksiyon = debugger/patch (sessiz kanıt).
bool entry_has_int3(const volatile uint8_t* fn) {
    return fn && (*fn == 0xCC);   // ilk bayt INT3 = kırma noktası konmuş
}

// Korunan fonksiyon gövdeleri (MSVC+GCC taşınabilirliği: ÖZGÜR fonksiyon adresleri —
// üye-fonksiyon işaretçileri ABI'ye göre çift kelimelidir, gövde adresi DEĞİL).
volatile const uint8_t* g_probe_a() { return nullptr; }   // gövde-çapası A
volatile const uint8_t* g_probe_b() { return nullptr; }   // gövde-çapası B

volatile const uint8_t* critical_entries[] = {
    reinterpret_cast<volatile const uint8_t*>(&verdict_name),
    reinterpret_cast<volatile const uint8_t*>(&fnv1a64),
    reinterpret_cast<volatile const uint8_t*>(&obf_decode),
    reinterpret_cast<volatile const uint8_t*>(&g_probe_a),
    reinterpret_cast<volatile const uint8_t*>(&g_probe_b),
};

} // namespace

WallV2& WallV2::get() {
    static WallV2 inst;
    return inst;
}

// ------------------------------------------------------------------ A katmanı
void WallV2::build_region_table() {
    regions_.clear();

    // Bölgeler: duvarın bağımlı olduğu özgür fonksiyon gövdeleri + motor sabit
    // tabloları (MSVC+GCC: üye-fonksiyon işaretçisi gövde adresi DEĞİL — özgür fn).
    // VMP intel.cc:21444-21467: bölge boyu = temel - rastgele(0xFF) → pencere
    // her arm() çağrısında farklı → imza-tabanlı bypass pratik değil.
    struct Anchor { const void* p; const char* name; };
    const Anchor anchors[] = {
        { (const void*)&verdict_name,          "verdict" },
        { (const void*)&fnv1a64,               "crc"     },
        { (const void*)&obf_decode,             "obf"     },
        { (const void*)kDefaultFamilyWeights,  "familyw" },
        { (const void*)&g_probe_a,              "pa"      },
        { (const void*)&g_probe_b,              "pb"      },
    };

    const uint32_t r = wall_rand();
    for (std::size_t i = 0; i < sizeof(anchors) / sizeof(anchors[0]); ++i) {
        CrcRegion reg;
        reg.addr = (const uint8_t*)anchors[i].p;
        // pencere: 64..192 bayt — küçük (yamayı görmeye yeter, tarama ucuz)
        reg.len = 64 + (r + i * 37) % 128;
        reg.stored = ~(fnv1a64(reg.addr, reg.len)) + (0x9E3779B97F4A7C15ULL * (i + 1));
        regions_.push_back(reg);
    }

    // Tablonun self-CRC'si (intel.cc:21508: tablonun kendisi de korunur).
    // girdiler: (addr, len, stored) üçlüsünün ham baytları üzerinden.
    uint64_t h = 0xCBF29CE484222325ULL;
    for (const auto& reg : regions_) {
        h = fnv1a64(&reg.addr, sizeof(reg.addr)) ^ h;
        h = fnv1a64(&reg.len, sizeof(reg.len)) ^ h;
        h = fnv1a64(&reg.stored, sizeof(reg.stored)) ^ h;
    }
    table_self_ = ~h;
}

bool WallV2::full_integrity_ok() {
    if (!armed_.load()) return true;   // arm edilmemişse sessiz geç (kurulum öncesi)
    for (const auto& reg : regions_) {
        const uint64_t now = fnv1a64(reg.addr, reg.len);
        const uint64_t want = ~(reg.stored) + (0x9E3779B97F4A7C15ULL * (std::size_t(&reg - regions_.data()) + 1));
        if (now != want) return false;
    }
    // tablo self-CRC
    uint64_t h = 0xCBF29CE484222325ULL;
    for (const auto& reg : regions_) {
        h = fnv1a64(&reg.addr, sizeof(reg.addr)) ^ h;
        h = fnv1a64(&reg.len, sizeof(reg.len)) ^ h;
        h = fnv1a64(&reg.stored, sizeof(reg.stored)) ^ h;
    }
    return (~h) == table_self_;
}

void WallV2::arm() {
    if (armed_.exchange(true)) return;   // mükerrer kurulum yok
    build_region_table();
    full_integrity_ok();                 // açılış tam taraması (loader.cc:1910)
}

ArmorStatus WallV2::sample_integrity() {
    if (!armed_.load()) return ArmorStatus::Ok;
    if (regions_.empty()) return ArmorStatus::Ok;

    // VMP intel.cc:9366-9428: rastgele TEK bölge seç, doğrula — amortize.
    const std::size_t idx = (wall_rand() + probe_count_.fetch_add(1)) % regions_.size();
    const CrcRegion& reg = regions_[idx];
    const uint64_t now = fnv1a64(reg.addr, reg.len);
    const uint64_t want = ~(reg.stored) + (0x9E3779B97F4A7C15ULL * (std::size_t(&reg - regions_.data()) + 1));
    if (now != want) {
        status_ = ArmorStatus::Tampered;
        poison_now();
        return status_;
    }
    return status_ == ArmorStatus::Tampered ? status_ : ArmorStatus::Ok;
}

// ------------------------------------------------------------------ B katmanı
bool WallV2::debugger_present() const {
#if defined(VMD_OS_WINDOWS)
    // (1) PEB.BeingDebugged — doğrudan GS/FS okuma (core.cc:759-765, API yok).
    //     MSVC x64: GS:[0x60]; 32 bit: FS:[0x30] (intrin.h __readgsqword).
    #if defined(_M_X64)
        const void* peb = (const void*)__readgsqword(0x60);
    #else
        const void* peb = (const void*)__readfsdword(0x30);
    #endif
    if (peb) {
        const uint8_t bdbg = *((const uint8_t*)peb + 2);  // offset 2: BeingDebugged
        if (bdbg) return true;
        // NtGlobalFlag (x64 PEB+0xBC): debugger altında başlayan süreçte heap
        // izleme bayrakları (0x70 = FLG_HEAP_* takımı) otomatik kurulur — VMP
        // runtime/core.cc deseni; parti-3 bulgusu Enfuir/unified-realtime-analytics
        // aurora/core/antidebug.py (check_peb_nt_global_flag) ile çapraz kanıtlı.
        const uint32_t ntgf = *(const uint32_t*)((const uint8_t*)peb + 0xBC);
        if ((ntgf & 0x70) != 0) return true;
    }

    // (2) NtQueryInformationProcess: ProcessDebugPort(0x7) + DebugObjectHandle(0x1e)
    //     (core.cc:785-801; 0x1e'de NT_SUCCESS veya object==0 da debugger'tır).
    typedef long (WINAPI *pNtQIP)(HANDLE, unsigned long, void*, unsigned long, unsigned long*);
    static pNtQIP ntqip = []() -> pNtQIP {
        const HMODULE nt = GetModuleHandleA("ntdll.dll");
        return nt ? (pNtQIP)GetProcAddress(nt, "NtQueryInformationProcess") : nullptr;
    }();
    if (ntqip) {
        unsigned long port = 0, obj = 0;
        if (ntqip(GetCurrentProcess(), 0x07, &port, sizeof(port), nullptr) == 0 && port != 0) return true;
        const long st = ntqip(GetCurrentProcess(), 0x1E, &obj, sizeof(obj), nullptr);
        if (st >= 0 || obj == 0) {
            // 0x1E her koşuda STATUS_INVALID_INFO_CLASS dönebilir (eski NT):
            // yalnız 0 dönen ve obj!=0 olan kesin kanıt say.
            if (st == 0 && obj != 0) return true;
        }
    }

    // (3) CloseHandle(geçersiz) hilesi (loader.cc:2427): bazı dumperlar/hook
    //     araçları CloseHandle'ı yutar. SEH ayrı nesnesiz yardımcıdadır (C2712: __try
    //     unwinding gerektiren fonksiyonda olamaz — VMP deseniyle izole).
    if (close_handle_trick()) return true;

    // (5) D16: donanım kesme noktaları — DR0..Dr3/DR7. x64dbg'ın HWBP'ı ve
    // Frida-tracing debug kayıtlarına yazma yapar; temiz süreçte hepsi sıfırdır
    // (VMP antidebug setinin klasik parçası — parti bulgularıyla çapraz kanıtlı).
    {
        CONTEXT ctx;
        std::memset(&ctx, 0, sizeof(ctx));
        ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (GetThreadContext(GetCurrentThread(), &ctx)) {
            if (ctx.Dr0 || ctx.Dr1 || ctx.Dr2 || ctx.Dr3 || (ctx.Dr7 & 0xFFull) != 0)
                return true;   // kurulu HWBP yok et — hata ayıklanıyor
        }
    }

    // (6) D16: çekirdek hata-ayıklayıcı — NtQSI(SystemKernelDebuggerInformation).
    //     KdDebuggerNotPresent=0 (veya KdDebuggerEnabled=1): /debug önyükleme —
    //     inceleme laboratuvarının klasik işareti; VMP ve pafish'in ortak kanalı.
    {
        typedef long (WINAPI *pNtQSI)(unsigned long, void*, unsigned long, unsigned long*);
        static pNtQSI ntqsi = []() -> pNtQSI {
            const HMODULE nt = GetModuleHandleA("ntdll.dll");
            return nt ? (pNtQSI)GetProcAddress(nt, "NtQuerySystemInformation") : nullptr;
        }();
        if (ntqsi) {
            struct { unsigned char KdDebuggerEnabled, KdDebuggerNotPresent; } kd = {0, 0};
            if (ntqsi(0x23 /*SystemKernelDebuggerInformation*/, &kd, sizeof(kd), nullptr) == 0) {
                if (kd.KdDebuggerNotPresent == 0 || kd.KdDebuggerEnabled != 0)
                    return true;
            }
        }
    }

    // (4) 0xCC giriş taraması (loader.cc:2113-2127).
    for (auto e : critical_entries) if (entry_has_int3(e)) return true;
    return false;

#else // --------------------------------------------------------------- Linux
    // (1) TracerPid — /proc/self/status, strcmp'siz harf-harf (core.cc:407-443).
    {
        FILE* f = std::fopen("/proc/self/status", "re");
        if (f) {
            char line[256];
            bool in_trace = false, traced = false;
            while (std::fgets(line, sizeof(line), f)) {
                if (line[0] == 'T' && line[1] == 'r' && line[2] == 'a' &&
                    line[3] == 'c' && line[4] == 'e' && line[5] == 'r') {
                    in_trace = true;   // "TracerPid:" başladı
                }
                if (in_trace) {
                    for (char* p = line; *p; ++p) {
                        if (*p >= '0' && *p <= '9') {
                            traced = (*p != '0');
                            break;
                        }
                    }
                    break;
                }
            }
            std::fclose(f);
            if (traced) return true;
        }
    }
    // (2) 0xCC giriş taraması (platform-ortak).
    for (auto e : critical_entries) if (entry_has_int3(e)) return true;

    // (3) SIGTRAP yutma testi: handler'lı raise(SIGTRAP). Handler kurulamadıysa
    //     veya sinyal tracer tarafından yutulduysa process buraya DÖNMEZ (kabul
    //     edilebilir risk; üretimde sigaltstack ile korunur — aşağıda kurulur).
    {
        static volatile sig_atomic_t reached = 0;
        struct sigaction sa_old, sa_new;
        std::memset(&sa_new, 0, sizeof(sa_new));
        sa_new.sa_handler = [](int) { reached = 1; };
        sigemptyset(&sa_new.sa_mask);
        if (sigaction(SIGTRAP, &sa_new, &sa_old) == 0) {
            reached = 0;
            raise(SIGTRAP);              // tracer varsa buraya DÖNMEZ (ölür/ele geçer)
            sigaction(SIGTRAP, &sa_old, nullptr);
            if (!reached) return true;   // handler'a ulaşmadı → yutuldu
        }
    }
    return false;
#endif
}

ArmorStatus WallV2::probe_debugger() {
    probe_count_.fetch_add(1);
    if (debugger_present()) {
        status_ = ArmorStatus::Debugged;
        poison_now();
        return status_;
    }
    return status_ == ArmorStatus::Debugged ? status_ : ArmorStatus::Ok;
}

// ------------------------------------------------------------------ C katmanı
void WallV2::poison_now() {
    // Sessiz geç-ölüm: hiçbir mesaj üretme. Kapı çağrıları doğal görünen hatalarla
    // başarısız olacak; sayaç bitince EXE kılığı sessiz çıkar (intel.cc:9366'nın
    // "dönüş adresi zehirlenmesi"nin süreç-içi eşdeğeri: hasar sonra ortaya çıkar).
    if (poison_left_.load() <= 0) poison_left_.store(2 + (wall_rand() % 6));
    status_ = ArmorStatus::Poisoned;
}

// ------------------------------------------------------------------ kapı + yaptırım
bool WallV2::gate(Verdict engine_verdict) {
    // Zehir sayacı: sıfıra inince doğal başarısızlık (kapı = kapalı, süreç sağ).
    if (poison_left_.load() > 0) {
        const int left = poison_left_.fetch_sub(1) - 1;
        if (left <= 0) return false;         // geç ölüm anı: doğal hata
        return true;                          // ölüm öncesi: davranış NORMAL görünür
    }

    // Tembel zırh: her kapıda bir rastgele katman örneği (amortize, çok-noktalı).
    if (sample_integrity() != ArmorStatus::Ok) return false;
    if ((probe_count_.load() % 3) == 0) {     // her 3. kapıda debugger sondaleti
        if (probe_debugger() != ArmorStatus::Ok) return false;
    }

    // D katmanı — kararı zamana yay: sınırda (Suspicious) kararlarda her kapıda
    // RASTGELE BİR güçlü-aile metriği yeniden koşulur; VM kanıtı görürse kapı iner.
    // Güçlü aile = VM'e özgü kanıt (cpuid/io_port/firmware/descriptor/...); genel-geçer
    // aileler (mac/disk/thermal/net/brand) motor kuralı gereği tek başına yetmez —
    // onlar örnekleme dışı: gerçek konakta tek başına yanılma riski sıfıra iner.
    if (engine_verdict == Verdict::Suspicious) {
        auto& all = MetricRegistry::get().all();
        if (!all.empty()) {
            static const char* kWeakFam[] = {"mac", "disk", "thermal", "net", "brand"};
            // kayıt defteri dolana dek birkaç örnekleme dene (kayıt ilk motor koşusunda)
            for (int tries = 0; tries < 4 && all.size() > 1; ++tries) {
                const auto& m = all[(wall_rand() + tries * 7) % all.size()];
                bool weak = false;
                for (const char* wf : kWeakFam)
                    if (m.family == wf) weak = true;
                if (weak) continue;
                MetricContext ctx;
                try {
                    const MetricResult mr = m.fn(ctx);
                    if (mr.status == ObsStatus::Hit) {
                        // bağımsız VM kanıtı: motor sınırdaydı, örnek onayladı → kapı iner
                        return false;
                    }
                } catch (...) {
                    // kanal istisnası: zaten tuzak sinyali — sessiz kapı
                    return false;
                }
                break;   // bir örnek yeter (rastgelelik kapıdan kapıya değişir)
            }
        }
    }

    // Motor kararı son söz değil: zırh katmanları da oy verir (çok-noktalı karar).
    return engine_verdict != Verdict::VirtualMachine &&
           engine_verdict != Verdict::Tampered;
}

void WallV2::enforce(Verdict engine_verdict, WallMode mode) {
    // Zırh katmanlarını koş: tam tarama + debugger sondası.
    const bool intact = full_integrity_ok();
    const bool clean_debug = probe_debugger() == ArmorStatus::Ok;

    const bool hostile = !intact ||
                         status_ == ArmorStatus::Poisoned ||
                         engine_verdict == Verdict::VirtualMachine ||
                         engine_verdict == Verdict::Tampered;
    (void)clean_debug;

    if (!hostile) {                     // temiz konak: iz yok, yaptırım yok
        return;
    }
    // DUVAR: mevcut mod yürütülür (Refuse/SilentExit/Delayed/Trap) — davranış
    // yine rastgeleleştirilir (wall_rand deseni). Zehir zaten kuruldu.
    poison_now();
    Wall legacy;
    legacy.enforce(hostile ? Verdict::VirtualMachine : engine_verdict, mode);
}

} // namespace vmd
