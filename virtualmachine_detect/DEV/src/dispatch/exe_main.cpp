// vmd — exe_main.cpp (dispatch, 2.2 kılığı)
// vmd_scan: Mod-1 algılayıcı CLI'si — motoru koşar, tablo+JSON raporlar; --json ile makine
// çıktısı. DUVAR açıkken VM kararı → sessiz çıkış (2.2). --wall2: DUVAR v2 zırh katmanları
// (integrity+antidebug+geç-ölüm) devrede — VMP runtime deseni. Bu dosya tek-ölçek: küçük tut.
#include "vmd/engine.h"
#include "vmd/report.h"
#include "vmd/wall.h"
#include "vmd/wall2.h"
#include "vmd/harden.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <map>
#include <utility>

int main(int argc, char** argv) {
    vmd::SelfCheck::get().establish();

    bool json = false, wall_on = false, wall2_on = false, audit = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--json")) json = true;
        if (!std::strcmp(argv[i], "--wall")) wall_on = true;
        if (!std::strcmp(argv[i], "--wall2")) wall2_on = true;
        if (!std::strcmp(argv[i], "--audit")) audit = true;
    }

    vmd::Engine eng;
    vmd::EnginePolicy pol;
    const vmd::ScanReport rep = eng.run(pol);

    if (json)
        std::fputs(vmd::format_json(rep).c_str(), stdout);
    else
        std::fputs(vmd::format_console(rep).c_str(), stdout);

    // D3: yanlış-pozitif matrisi — aile bazlı risk denetimi (FP kalibrasyon modu).
    if (audit && !json) {
        std::printf("\n-- FP MATRISI (yanlis-pozitif risk denetimi) --\n");
        std::printf("%-14s %5s %8s  %s\n", "aile", "kanit", "katki", "risk-notu");
        std::map<std::string, std::pair<int, float>> fam;
        for (const auto& m : rep.results)
            if (m.status == vmd::ObsStatus::Hit) {
                fam[m.family].first += 1;
                fam[m.family].second += m.contribution();
            }
        static const char* kGeneric[] = {"mac", "disk", "thermal", "net", "brand"};
        for (const auto& f : fam) {
            bool generic = false;
            for (const char* g : kGeneric) if (f.first == g) generic = true;
            const char* note = generic ? "genel-gecer (tek basina yetmez — motor kurali)"
                          : f.first == "cpuid" ? "güçlü (imza/leaf/reprom)"
                          : "güçlü (VM-özel kanıt)";
            std::printf("%-14s %5d %8.3f  %s\n", f.first.c_str(), f.second.first,
                        f.second.second, note);
        }
        const int fam_count = (int)fam.size();
        const char* overall = fam_count >= 3 ? "çok-aile kanıtı — FP riski DÜŞÜK"
                          : fam_count == 1 ? "TEK aile — FP riski YÜKSEK (karar güvenilmez)"
                          : "az aile — FP riski orta";
        std::printf("karar=%s (%d aile) — %s\n", vmd::verdict_name(rep.verdict),
                    fam_count, overall);
        if (!rep.fp_note.empty())
            std::printf("FP istisnası: %s\n", rep.fp_note.c_str());
    }

    // Kendini-doğrulama: tarama kanalları bozulmadıysa karar güvenilir.
    if (!vmd::SelfCheck::get().verify())
        std::fputs("[harden] bütünlük doğrulaması BAŞARISIZ — imaj değiştirilmiş\n", stderr);

    if (wall2_on) {
        // 2.2 + DUVAR v2: zırh katmanları (integrity core + antidebug + geç-ölüm)
        // açılışta kurulur; yaptırım katmanlı sorguda uygulanır.
        vmd::WallV2::get().arm();
        vmd::WallV2::get().enforce(rep.verdict, vmd::WallMode::SilentExit);
    } else if (wall_on) {
        // 2.2: EXE kılığı — VM'deyse anlar, çalışmaz.
        vmd::Wall().enforce(rep.verdict, vmd::WallMode::SilentExit);
    }
    return rep.verdict == vmd::Verdict::VirtualMachine ? 2
         : rep.verdict == vmd::Verdict::Suspicious    ? 1 : 0;
}
