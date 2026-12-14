// vmd — wall.h
// DUVAR (Madde 2): yaptırım katmanı. Karar gizli kalır, gürültü yaratılmaz.
// Kipler: SilentExit (anında sessiz çıkış), Delayed (yan iş yapıp sonra çıkış),
// Trap (aldatmaca yürütme — fail-safe), Refuse (DLL kılığı: init reddi, süreç ölmez).
#pragma once

#include "types.h"

namespace vmd {

enum class WallMode {
    Refuse,       // DLL: DllMain init'i reddeder; exportlar hata döner (2.1)
    SilentExit,   // EXE: sessiz çıkış (2.2)
    Delayed,      // EXE: 1-3 sn anlamsız iş sonrası çıkış (analist gecikme tuzağı)
    Trap          // yürütme tuzak yoluna sapar (yıkımsız decoy, sonra çıkış)
};

class Wall {
public:
    // Karar VM ise yaptırımı uygular. rastgele_ms ile çıkış zamanı gizlenir.
    void enforce(Verdict v, WallMode mode, int random_ms = 0) const;

    // DLL kılığı için sorgu: exportlar başında çağrılır → true = reddet.
    bool should_refuse() const { return refused_; }

private:
    mutable bool refused_ = false;
};

} // namespace vmd
