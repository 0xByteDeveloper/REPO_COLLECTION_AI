// vmd — wall.cpp
// DUVAR yaptırımı (Madde 2): karar dışarı sızmaz, gürültü yaratılmaz.
//  - Refuse (DLL, 2.1): init reddi — süreç ölmez, exportlar hata döner.
//  - SilentExit (EXE, 2.2): kod 0'la sessiz çıkış (başarısız gibi görünür).
//  - Delayed: 1-3 sn anlamsız iş sonra çıkış — otomatik analist geciktirici.
//  - Trap: decoy yol (fail-safe) — kararı kimseye söylemeden döngüden çıkılır.
#include "vmd/wall.h"

#include <chrono>
#include <cstdlib>
#include <thread>

namespace vmd {

namespace {

unsigned wall_rand() {
    return (unsigned)std::chrono::steady_clock::now().time_since_epoch().count() & 0xFFFF;
}

void busy_noise(unsigned ms) {
    // Anlamlı görünen ama anlamsız iş: ağaç kırpma tarzı döngü (CPU ısınır, iz sürülür).
    const auto t0 = std::chrono::steady_clock::now();
    volatile unsigned acc = 0;
    unsigned x = 0x9E3779B9u;
    while (true) {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        acc += x;
        const auto dt = std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - t0).count();
        if (dt >= (double)ms) break;
    }
}

} // namespace

void Wall::enforce(Verdict v, WallMode mode, int random_ms) const {
    if (v != Verdict::VirtualMachine && v != Verdict::Tampered) {
        refused_ = false;
        return;  // temiz ortam: yaptırım yok, iz kalmasın
    }

    // rastgeleleştirme: sabit desen bırakma (parmak izi: her koşu farklı davran)
    const unsigned extra = random_ms > 0 ? (unsigned)random_ms : (wall_rand() % 7);

    switch (mode) {
        case WallMode::Refuse:
            // DLL kılığı: süreç hayatta, işlev "doğal biçimde" başarısız (2.1).
            refused_ = true;
            break;
        case WallMode::SilentExit:
            busy_noise(20 + extra);
            std::exit(0);
            break;
        case WallMode::Delayed:
            busy_noise(1000 + extra * 300);
            std::exit(0);
            break;
        case WallMode::Trap:
            // fail-safe: karar kodunun UZUN olmayan decoy dalı; çıkışta iz bırakmaz.
            busy_noise(5);
            std::exit(0);
            break;
    }
}

} // namespace vmd
