// vmd — dll_main.cpp (dispatch, 2.1 kılığı)
// DLL modu: bir işleme (process'e) inject edilir; açıldığında sanal makineyse VM
// olduğunu anlar, çalışmaz (görev: detect → refuse) — exportlar "doğal" hata döner.
//
// DUVAR v2 (D3): WallV2 kapısı — integrity core arm + tembel katman örnekleme +
// geç-ölüm sayacı: karar zamana yayılır, tek yama noktası yoktur.
//
// MİMARİ NOT (D3, CI inject provasında öğrenildi — 0xC0000409 fail-fast): DllMain
// loader-lock altındadır; orada COM/WMI/IOCTL gibi ağır işler YAPILAMAZ (kilitlenme/
// çökme). VMProtect loader deseni (runtime/loader.cc: kararı ileri sarkma) uyarlandı:
// DllMain yalnız bayrak kurar; GERÇEK tarama ilk dış sorguda std::call_once ile
// çalışır. Davranış aynı: exportlar ilk kullanımda kapalı bulur, süreç ölmez.
#include "vmd/engine.h"
#include "vmd/wall.h"
#include "vmd/wall2.h"

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
#endif

#include <atomic>
#include <mutex>

namespace {
std::atomic<bool> g_gate_down{false};   // true = bu ortamda çalışmayız
int  g_last_score = -1;
int  g_cached_verdict = -1;            // ilk taramanın sessiz kararı
bool g_first_scan = true;              // önbellek dışarıya verildi mi

// DllMain DIŞINDA koşan gerçek karar (loader-lock güvenli).
void lazy_decision() {
    vmd::Engine eng;
    const vmd::ScanReport rep = eng.run();
    g_last_score = (int)(rep.score * 1000.0f);
    g_cached_verdict = (int)rep.verdict;
    if (rep.verdict == vmd::Verdict::VirtualMachine ||
        rep.verdict == vmd::Verdict::Tampered) {
        g_gate_down = true;   // exportlar "doğal biçimde" başarısız olacak
    }
    // DUVAR v2: zırhı kur (bölge tablosu + self-CRC). Kapı sorguları tembel
    // örneklemeyle sürekli doğrulama yapar; geç-ölüm zehri kapıdan uygulanır.
    vmd::WallV2::get().arm();
    if (!vmd::WallV2::get().gate(rep.verdict)) g_gate_down = true;
}
} // namespace

#if defined(VMD_OS_WINDOWS)
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        // AĞIR İŞ YOK (loader kuralı): karar ilk dış sorguya ertelendi.
        // Süreç daima yüklenir; yüklenme tespit edilemez (sessizlik).
    }
    return TRUE;
}
#endif

// ------------------------------------------------------------------- dışa açılan API
// Windows'ta semboller varsayılan DIŞA KAPALIDIR (MSVC): __declspec(dllexport)
// şart — Linux'ta -fPIC her şeyi açar. CI inject provasında öğrenildi
// ("Unable to find an entry point named 'VMD_GateIsDown'").
#if defined(VMD_OS_WINDOWS)
  #define VMD_DLL_EXPORT extern "C" __declspec(dllexport)
#else
  #define VMD_DLL_EXPORT extern "C"
#endif

// Kısa özet: 0 = temiz, 1 = şüpheli, 2 = VM, 3 = imaj bozulmuş, -1 = henüz bakılmadı.
// İlk çağrı ertelenmiş taramayı tetikler (DllMain'in yükü) ve kararı döndürür;
// sonraki çağrılar taze tarama + DUVAR v2 kapı örnekleme yapar.
VMD_DLL_EXPORT int VMD_Check(int* out_score) {
    static std::once_flag once;
    std::call_once(once, lazy_decision);
    if (g_first_scan) {
        g_first_scan = false;
        if (out_score) *out_score = g_last_score;
        return g_cached_verdict;          // ilk taramanın kararı
    }
    vmd::Engine eng;
    const vmd::ScanReport rep = eng.run();
    g_last_score = (int)(rep.score * 1000.0f);
    if (out_score) *out_score = g_last_score;
    if (!vmd::WallV2::get().gate(rep.verdict)) {
        g_gate_down = true;               // zırh kapısı düştü — sessiz
        return (int)vmd::Verdict::VirtualMachine;
    }
    return (int)rep.verdict;
}

// Duvar kapısı: DLL işlevleri bunu baştan sorgular → kapıdaysa "desteklenmiyor" döner.
// İlk çağrı ertelenmiş kararı tetikler (DLL yüklendiğinde değil — kullanıldığında).
VMD_DLL_EXPORT int VMD_GateIsDown() {
    static std::once_flag once;
    std::call_once(once, lazy_decision);
    return g_gate_down.load() ? 1 : 0;
}

VMD_DLL_EXPORT const char* VMD_Version() {
    return "vmd D1+D2+D3 (REPO_COLLECTION_AI/virtualmachine_detect/DEV)";
}
