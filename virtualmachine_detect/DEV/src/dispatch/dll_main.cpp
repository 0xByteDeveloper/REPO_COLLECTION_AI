// vmd — dll_main.cpp (dispatch, 2.1 kılığı)
// DLL modu: DllMain(ATTACH) içinde sessiz tarama → VM ise init reddi; süreç ölmez ama
// tüm exportlar hata döner ("çalışmayan" davranışı — InstanceManager Process modu ilhamlı).
// DUVAR v2 (D3): WallV2 kapısı — integrity core arm + tembel katman örnekleme +
// geç-ölüm sayacı: karar zamana yayılır, tek yama noktası yoktur.
// Örnek export: VMD_Check(bool*), VMD_Version().
#include "vmd/engine.h"
#include "vmd/wall.h"
#include "vmd/wall2.h"

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
#endif

#include <atomic>

namespace {
std::atomic<bool> g_gate_down{false};   // true = bu ortamda çalışmayız
bool g_first_scan = true;              // DllMain önbelleği henüz dışarıdan sorulmadı
int  g_last_score = -1;
int  g_cached_verdict = -1;            // DllMain'de verilen sessiz karar
} // namespace

#if defined(VMD_OS_WINDOWS)
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        // 2.1: tarama + sessiz karar. Karar raporlanmaz; yalnız iç kapı kurulur.
        vmd::Engine eng;
        const vmd::ScanReport rep = eng.run();
        g_last_score = (int)(rep.score * 1000.0f);
        g_cached_verdict = (int)rep.verdict;   // önbellek: dış sorgular bunu görür
        if (rep.verdict == vmd::Verdict::VirtualMachine ||
            rep.verdict == vmd::Verdict::Tampered) {
            g_gate_down = true;   // exportlar "doğal biçimde" başarısız olacak
        }
        // DUVAR v2: zırhı kur (bölge tablosu + self-CRC). Kapı sorguları tembel
        // örneklemeyle sürekli doğrulama yapar; geç-ölüm zehri kapıdan uygulanır.
        vmd::WallV2::get().arm();
        if (!vmd::WallV2::get().gate(rep.verdict)) g_gate_down = true;
    }
    return TRUE;  // süreç daima yüklenir; yüklenme tespit edilemez (sessizlik)
}
#endif

// ------------------------------------------------------------------- dışa açılan API
extern "C" {

// Kısa özet: 0 = temiz, 1 = şüpheli, 2 = VM, 3 = imaj bozulmuş, -1 = henüz bakılmadı.
// İlk dış çağrı: DllMain'in önbellek kararı (kutunun 2.1 felsefesi: karar zaten
// verilmiştir, dışarıya "hiç bakılmadı" görünmez). Sonraki çağrılar: taze tarama +
// DUVAR v2 kapı örnekleme (zırh katmanları her çağrıda yeniden oy verir).
int VMD_Check(int* out_score) {
    if (g_first_scan) {
        g_first_scan = false;
        if (out_score) *out_score = g_last_score;
        return g_cached_verdict;          // DllMain kararı (boşsa -1)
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
int VMD_GateIsDown() { return g_gate_down.load() ? 1 : 0; }

const char* VMD_Version() {
    return "vmd D1 (REPO_COLLECTION_AI/virtualmachine_detect/DEV)";
}

} // extern "C"
