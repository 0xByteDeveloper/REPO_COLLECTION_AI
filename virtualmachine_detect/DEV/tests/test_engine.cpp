// DEV — tests/test_engine.cpp
// Motor duman testi: kayıt sayısı, skor aralığı, karar tutarlılığı, çıktı üretimi.
// Linux geliştirme kutusunda koşar; metrikler gerçek kanallardan okur (canlı demo).
#include "vmd/engine.h"
#include "vmd/report.h"
#include "vmd/wall.h"
#include "vmd/harden.h"

#include <cstdio>
#include <string>

static int g_fail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("[FAIL] %s\n", msg); ++g_fail; } \
                              else { std::printf("[ok]   %s\n", msg); } } while (0)

int main() {
    vmd::Engine eng;
    const vmd::ScanReport rep = eng.run();

    CHECK(rep.results.size() >= 40, "motor >= 40 metrik koştu (aileler kayıtlı)");
    CHECK(rep.score >= 0.0f && rep.score <= 1.0f, "skor [0,1] aralığında");
    CHECK(rep.elapsed_ms >= 0.0, "süre ölçüldü");
    CHECK(!vmd::format_console(rep).empty(), "konsol raporu üretildi");
    CHECK(!vmd::format_json(rep).empty() &&
          vmd::format_json(rep).front() == '{', "JSON raporu üretildi");

    // duvar: temiz karar yaptırım uygulamaz; süreç ölmez.
    vmd::Wall w;
    w.enforce(rep.verdict, vmd::WallMode::Refuse);
    CHECK(rep.verdict != vmd::Verdict::VirtualMachine ? !w.should_refuse() : true,
          "temiz ortamda refuse kapalı");

    // obf: gizli sabit çözümü
    const std::string s = VMD_OBF("VMwareVMware");
    CHECK(s == "VMwareVMware", "VMD_OBF: derleme-anı şifreleme + çözme simetrik");

    // kendini doğrulama
    vmd::SelfCheck::get().establish();
    CHECK(vmd::SelfCheck::get().verify(), "SelfCheck: imaj bütünlüğü doğrulandı");

    std::printf("\nsonuç: %d hata | skor=%.3f karar=%s aile_kanıtı=%d\n",
                g_fail, rep.score, vmd::verdict_name(rep.verdict), rep.families_hit);
    return g_fail == 0 ? 0 : 1;
}
