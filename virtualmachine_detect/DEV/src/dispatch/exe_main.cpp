// vmd — exe_main.cpp (dispatch, 2.2 kılığı)
// vmd_scan: Mod-1 algılayıcı CLI'si — motoru koşar, tablo+JSON raporlar; --json ile makine
// çıktısı. DUVAR açıkken VM kararı → sessiz çıkış (2.2). Bu dosya tek-ölçek: küçük tut.
#include "vmd/engine.h"
#include "vmd/report.h"
#include "vmd/wall.h"
#include "vmd/harden.h"

#include <cstdio>
#include <cstring>
#include <string>

int main(int argc, char** argv) {
    vmd::SelfCheck::get().establish();

    bool json = false, wall_on = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--json")) json = true;
        if (!std::strcmp(argv[i], "--wall")) wall_on = true;
    }

    vmd::Engine eng;
    vmd::EnginePolicy pol;
    const vmd::ScanReport rep = eng.run(pol);

    if (json)
        std::fputs(vmd::format_json(rep).c_str(), stdout);
    else
        std::fputs(vmd::format_console(rep).c_str(), stdout);

    // Kendini-doğrulama: tarama kanalları bozulmadıysa karar güvenilir.
    if (!vmd::SelfCheck::get().verify())
        std::fputs("[harden] bütünlük doğrulaması BAŞARISIZ — imaj değiştirilmiş\n", stderr);

    if (wall_on) {
        // 2.2: EXE kılığı — VM'deyse anlar, çalışmaz.
        vmd::Wall().enforce(rep.verdict, vmd::WallMode::SilentExit);
    }
    return rep.verdict == vmd::Verdict::VirtualMachine ? 2
         : rep.verdict == vmd::Verdict::Suspicious    ? 1 : 0;
}
