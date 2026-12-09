// DEV — tests/host_inject.cpp (2.1 provası: native konak)
// vmd_guard.dll'i gerçek dünya senaryosuyla dener: bir NATİF konak süreç
// LoadLibrary ile DLL'i yükler (= inject) ve exportları çağırır. PowerShell/.NET
// P/Invoke native fail-fast (0xC0000409) verebildiğinden CI kanıtı bu yoldan alınır
// — oyun/uygulama konakları da native'dir. Linux'ta derlenirse "Windows-only" notu.
#include "vmd/platform.h"   // VMD_OS_WINDOWS tanımı (unutulursa Linux dalı derlenir!)

#include <cstdio>

#if defined(VMD_OS_WINDOWS)
  #define WIN32_LEAN_AND_MEAN
  #define NOMINMAX
  #include <windows.h>

typedef int (*p_gate_fn)();
typedef int (*p_check_fn)(int*);
typedef const char* (*p_ver_fn)();

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "vmd_guard.dll";
    HMODULE h = LoadLibraryA(path);
    if (!h) {
        std::printf("[host] vmd_guard.dll yuklenemedi (GetLastError=%lu)\n", GetLastError());
        return 1;
    }
    std::printf("[host] vmd_guard.dll NATIF KONAK SURECE YUKLENDI: %s\n", path);

    p_ver_fn  ver  = (p_ver_fn)GetProcAddress(h, "VMD_Version");
    p_check_fn chk = (p_check_fn)GetProcAddress(h, "VMD_Check");
    p_gate_fn gate = (p_gate_fn)GetProcAddress(h, "VMD_GateIsDown");
    if (!ver || !chk || !gate) {
        std::printf("[host] exportlar bulunamadi (ver=%d chk=%d gate=%d)\n",
                    ver != nullptr, chk != nullptr, gate != nullptr);
        return 1;
    }

    std::printf("[host] surum: %s\n", ver());

    // Karar (ertelenmis DllMain yuku burada cosar — std::call_once):
    int score = -1;
    const int v = chk(&score);
    const int g = gate();
    std::printf("[host] VMD_Check=%d (score=%d)  VMD_GateIsDown=%d\n", v, score, g);

    if (g == 1 && (v == 2 || v == 3)) {
        std::printf("[host] MADDE 2.1 KANIT: DLL VM'de yuklendi, kapi KAPALI, karar "
                    "verildi, surec YASAR (yaptirim dogal-hata yoluyla)\n");
    } else if (v == 0) {
        std::printf("[host] temiz konak: kapi acik, calismaya devam\n");
    }
    FreeLibrary(h);
    return 0;
}

#else // Linux geliştirme kutusu: kanıt Windows'a özgü
int main() {
    std::printf("[host] inject provası Windows-only (Linux'ta duman testi zaten koşar)\n");
    return 0;
}
#endif
