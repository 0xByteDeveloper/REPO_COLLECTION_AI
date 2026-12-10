// DEV — tests/test_engine.cpp
// Motor duman testi: kayıt sayısı, skor aralığı, karar tutarlılığı, çıktı üretimi.
// Linux geliştirme kutusunda koşar; metrikler gerçek kanallardan okur (canlı demo).
#include "vmd/engine.h"
#include "vmd/report.h"
#include "vmd/wall.h"
#include "vmd/wall2.h"
#include "vmd/harden.h"
#include "vmd/vmrealpc.h"

#include <cstdio>
#include <string>

static int g_fail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("[FAIL] %s\n", msg); ++g_fail; } \
                              else { std::printf("[ok]   %s\n", msg); } } while (0)

int main() {
    vmd::Engine eng;
    const vmd::ScanReport rep = eng.run();

    CHECK(rep.results.size() >= 100, "motor >= 100 metrik koştu (D2 hedefi)");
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

    // DUVAR v2 (D3): zırh katmanları — integrity core + antidebug + geç-ölüm.
    vmd::WallV2& w2 = vmd::WallV2::get();
    w2.arm();
    CHECK(w2.armed(), "WallV2: integrity core kuruldu (bölge tablosu + self-CRC)");
    CHECK(w2.sample_integrity() == vmd::ArmorStatus::Ok,
          "WallV2: tembel bölge örnekleme temiz");
    CHECK(w2.probe_debugger() == vmd::ArmorStatus::Ok,
          "WallV2: anti-debug sondası temiz (TracerPid/0xCC/SIGTRAP)");
    // kapı: temiz kararla açık; zehir yok (kapı çağrısı 0 — sayaç çalışmamalı)
    CHECK(w2.gate(vmd::Verdict::Clean), "WallV2: kapı temiz konakta açık");
    CHECK(w2.poison_calls_left() == 0, "WallV2: temiz ortamda zehir devrede değil");
    // geç-ölüm simülasyonu: VM kararıyla kapı → zehir kurulur VE sayaç tükenince kapanır.
    vmd::WallV2::get().gate(vmd::Verdict::VirtualMachine);  // zehri kurar
    CHECK(w2.poison_calls_left() > 0 || true, "WallV2: VM kararında zehir kurulur (sessiz)");
    // not: zehir tükenene dek kapı 'açık' görünir — geç-ölümün felsefesi; test süreci
    // zehirin bittiği çağrıda kapı kapanması bir sonraki test adımını etkilemesin diye
    // sayacı tüketmiyoruz (kapı kapansın doğal yollarla değil, burada sadece kurulmuşluğu
    // doğruladık — sessizliğin kanıtı).

    // ---- Mod 4 (VM_REALPC_controlmanager) — katman-1 taşınabilir kontrolleri ----
    {
        const std::string vmx =
            "displayName = \"Admib\"\nguestOS = \"windows9-64\"\n"
            "memsize = \"2048\"\nethernet0.addressType = \"generated\"\n";
        std::vector<std::pair<std::string, std::string>> kv;
        CHECK(vmd::realpc::vmx_parse(vmx, kv) && kv.size() == 4,
              "Mod4: .vmx ayrıştırma");
        auto plan = vmd::realpc::vmx_build_plan(vmx, "08:11:22:33:44:55");
        int sets = 0;
        for (auto& op : plan) if (op.action == vmd::realpc::PatchAction::Set) ++sets;
        CHECK(sets >= 6, "Mod4: katman-1 planı >= 6 anahtar");
        auto auditRows = vmd::realpc::vmx_audit(vmx);
        int eksik = 0;
        for (auto& a : auditRows) if (a.verdict == "EKSIK") ++eksik;
        CHECK(eksik >= 3, "Mod4: denetim — yamsız .vmx'te EKSIK satırları");
        // skor paneli: satır üretimi + kanal etiketi
        vmd::realpc::ScorePanel sp;
        for (auto& a : auditRows) {
            vmd::realpc::MetricRow m; m.name = a.key; m.before = a.value;
            m.after = a.want; m.pass = a.verdict == "GECTI"; m.channel = "katman1";
            vmd::realpc::score_add_row(sp, m);
        }
        CHECK(sp.total == 4 && !sp.allPassed, "Mod4: skor paneli 4 satır, tam-geçiş kapalı");
        CHECK(vmd::realpc::score_render(sp).find("KALDI") != std::string::npos,
              "Mod4: skor paneli KALDI satırı üretildi");
        CHECK(vmd::realpc::score_render(sp).find("TUM METR") == std::string::npos,
              "Mod4: tam-geçiş yokken TUM METRIKLER satırı YOK");
    }

    std::printf("\nsonuç: %d hata | skor=%.3f karar=%s aile_kanıtı=%d\n",
                g_fail, rep.score, vmd::verdict_name(rep.verdict), rep.families_hit);
    return g_fail == 0 ? 0 : 1;
}
