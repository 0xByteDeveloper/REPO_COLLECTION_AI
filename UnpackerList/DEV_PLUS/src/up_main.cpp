// ============================================================================
// DEV_PLUS — up_main.cpp — thanos_up CLI'si
// THANOS_PLUS_HARDCORE_FULL_CPP DEV_PLUS v1.0 — "AVENGERS GOD MOD SSS TIER"
//   bulucu (v5.0) + plan + envanter + GERÇEK statik açma
// ============================================================================
#include "fusion.hpp"
#include "analyzer.hpp"
#include "jsonw.hpp"
#include "sss_engine.hpp"
#include "up_engine.hpp"
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

namespace thanos { namespace sssselftest { int run(); } }

using namespace thanos;
using namespace thanos::up;

static void usage() {
    printf("THANOS_PLUS_HARDCORE_FULL_CPP DEV_PLUS v1.0 — AVENGERS GOD MOD SSS TIER\n");
    printf("Bulucu (v5.0) + UNPACK motoru:\n");
    printf("  thanos_up <komut> ...\n");
    printf("Komutlar:\n");
    printf("  sss <dosya>...                  v5.0 bulucu raporu (değişmedi)\n");
    printf("  tarama [seçenekler] <dosya>     v5.0 klasik tarama (olduğu gibi)\n");
    printf("  plan <dosya>                    kademeli plan (satır kanıtlarıyla)\n");
    printf("  envanter [aile|dosya]           araç envanteri (aile/dosya filtreli; boş=tümü)\n");
    printf("  unpack <dosya> [-o DIZIN] [--yontem N]   GERÇEK açma (statik yollar)\n");
    printf("  yontemler <dosya>               bu tespit için seçilebilir yöntemler\n");
    printf("  graf                            bilgi grafi istatistikleri\n");
    printf("  ozdenetim                       öz-denetim paketi\n");
    printf("  --serve [--port N]              WebGUI + REST (v5.0)\n");
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    std::string cmd = argv[1];

    // ---- v5.0 devralınan komutlar
    if (cmd == "sss") {
        if (argc >= 3 && !strcmp(argv[2], "--selftest")) return sssselftest::run();
        if (argc < 3) { fprintf(stderr, "Kullanım: thanos_up sss <dosya>...\n"); return 1; }
        for (int i = 2; i < argc; ++i) {
            Bytes data;
            if (!loadFile(argv[i], data)) { fprintf(stderr, "HATA: okunamadı: %s\n", argv[i]); return 2; }
            SssEngine eng;
            SssResult r = eng.run(data, argv[i]);
            printf("%s", sssReportText(r, argv[i]).c_str());
            fflush(stdout);
        }
        return 0;
    }
    if (cmd == "tarama" || cmd == "scan") {
        // v5.0 main.cpp'in tarama yolu — core'u burada kur (basit tut)
        Thanos::Config cfg;
        bool json = false;
        std::vector<std::string> targets;
        for (int i = 2; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--json") json = true;
            else if (a == "--deep") cfg.deepScan = true;
            else if (a == "--hardcore") cfg.mode = ScanMode::HARDCORE;
            else if (a == "--mode" && i + 1 < argc) {
                std::string m = argv[++i];
                if (m == "deep") cfg.mode = ScanMode::DEEP;
                else if (m == "hardcore") cfg.mode = ScanMode::HARDCORE;
            }
            else targets.push_back(a);
        }
        auto tryOpen = [&](const std::string& p, const std::string& d) { return fopen(p.c_str(), "rb") || fopen(d.c_str(), "rb"); };
        (void)tryOpen;
        {
            std::string exeDir = ".";
            std::string a = argv[0] ? argv[0] : "thanos_up";
            size_t s = std::string(a).find_last_of("/\\");
            if (s != std::string::npos) exeDir = std::string(a).substr(0, s);
            auto fix = [&](std::string& p) {
                FILE* f = fopen(p.c_str(), "rb");
                if (f) { fclose(f); return; }
                std::string alt = exeDir + "/signatures/" + p.substr(p.find_last_of('/') + 1);
                FILE* g = fopen(alt.c_str(), "rb");
                if (g) { fclose(g); p = alt; return; }
                alt = "./signatures/" + p.substr(p.find_last_of('/') + 1);
                g = fopen(alt.c_str(), "rb");
                if (g) { fclose(g); p = alt; }
            };
            fix(cfg.sigdb); fix(cfg.rules); fix(cfg.fmtSigdb); fix(cfg.cryptoSigdb); fix(cfg.harvestSigdb);
        }
        Thanos core;
        std::string err;
        if (!core.init(cfg, &err)) { fprintf(stderr, "HATA: %s\n", err.c_str()); return 2; }
        if (targets.empty()) { usage(); return 1; }
        int rc = 0;
        for (const auto& t : targets) {
            ScanResult r = core.scanFile(t);
            if (!r.error.empty()) { fprintf(stderr, "HATA: %s\n", r.error.c_str()); return 2; }
            if (json) { printf("%s\n", scanResultJson(r).c_str()); continue; }
            printf("%-9s %-28s %s — aile: %s\n", verdictStr(r.verdict), t.c_str(),
                   r.summary.c_str(), r.family.c_str());
            rc = r.verdict == Verdict::PACKED ? 1 : rc;
        }
        return rc;
    }

    // ---- DEV_PLUS komutları
    if (cmd == "plan" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        UnpackPlan p = planForFile(data, argv[2]);
        printf("%s", planReportText(p).c_str());
        if (!p.statikYol.empty())
            printf("  → statik yol VAR: thanos_up unpack %s\n", argv[2]);
        return p.valid ? 0 : 1;
    }
    if (cmd == "envanter") {
        std::string arg = argc >= 3 ? argv[2] : "";
        // dosya mı aile mi? dosya ise tespit üzerinden
        struct stat st;
        if (!arg.empty() && stat(arg.c_str(), &st) == 0) {
            Bytes data;
            if (!loadFile(arg, data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
            UnpackPlan p = planForFile(data, arg);
            auto tools = inventoryFor(p.family);
            printf("%s", inventoryReportText(tools, p.family + " (" + arg + ")").c_str());
            return 0;
        }
        auto tools = inventoryFor(arg);
        printf("%s", inventoryReportText(tools, arg).c_str());
        return 0;
    }
    if (cmd == "unpack" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        std::string outDir;
        int yontem = 0;
        for (int i = 3; i < argc; ++i) {
            if (!strcmp(argv[i], "-o") && i + 1 < argc) outDir = argv[++i];
            else if (!strcmp(argv[i], "--yontem") && i + 1 < argc) yontem = atoi(argv[++i]);
        }
        // tespit + plan (rapor bağlamı)
        UnpackPlan p = planForFile(data, argv[2]);
        if (p.valid) printf("%s", planReportText(p).c_str());
        printf("---- STATIK ACMA ----\n");
        up::StaticResult r = up::tryStaticUnpack(data, argv[2], outDir, yontem);
        if (r.ok) {
            printf("AÇILDI ✓ motor=%s · %s\n", r.engine.c_str(), r.detail.c_str());
            if (r.engine.find("upx") == 0)
                printf("  orijinal dosya: %zu bayt%s\n", r.out.size(),
                       outDir.empty() ? " ( bellekte; -o ile yazdırın)" : " (yazıldı)");
            else
                printf("  %zu girdi çıkarıldı%s\n", r.files,
                       outDir.empty() ? " ( bellekte; -o ile yazdırın)" : (" → " + outDir).c_str());
            return 0;
        }
        printf("statik yol yok — dinamik/devirt planı geçerli (yukarıda)\n");
        if (!r.detail.empty()) printf("  not: %s\n", r.detail.c_str());
        return 1;
    }
    if (cmd == "yontemler" && argc >= 3) {
        Bytes data;
        if (!loadFile(argv[2], data)) { fprintf(stderr, "HATA: okunamadı\n"); return 2; }
        UnpackPlan p = planForFile(data, argv[2]);
        printf("%s", planReportText(p).c_str());
        printf("---- YONTEMLER ----\n");
        printf("  1) statik açma (varsa): %s\n",
               p.statikYol.empty() ? "yok" : p.statikYol.c_str());
        printf("  2) dinamik plan: %s\n", p.plantype.c_str());
        printf("  3) devirt: ");
        if (p.plantype.find("devirt") != std::string::npos) printf("tek fonksiyon mümkün\n");
        else if (!p.statikYol.empty()) printf("gerekmez (statik yol tam)\n");
        else printf("aileye göre envanterde listelenir\n");
        auto tools = up::inventoryFor(p.family);
        printf("  seçilebilir araçlar (%zu): ", tools.size());
        for (size_t i = 0; i < tools.size(); ++i) printf("%s%s", i ? ", " : "", tools[i].name.c_str());
        printf("\n");
        return 0;
    }
    if (cmd == "graf") {
        printf("%s", up::graphStatsText().c_str());
        return 0;
    }
    if (cmd == "ozdenetim") {
        int rc = sssselftest::run();
        printf("DEV_PLUS öz-denetim:\n");
        printf("  up_algo: NRV2B/D/E (UCL birebir) + LZMA1 (SDK semantiği) + DEFLATE + UPX filtreleri\n");
        printf("  up_upx : PE32/PE32+ + ELF32/64 — 'upx -d' bayt-özdeş hedefi (oracle testli)\n");
        printf("  up_formats: PyInstaller (5.x LE + 6.x BE cookie) · asar · wxapkg\n");
        printf("  bilgi grafi: %s", up::graphStatsText().c_str());
        return rc;
    }
    if (cmd == "-h" || cmd == "--help" || cmd == "help") { usage(); return 0; }
    // v5.0 --serve vb. için main.cpp'e düşürme: kısa bilgi
    if (cmd == "--serve") {
        fprintf(stderr, "WebGUI: DEV_PLUS paketindeki 'thanos' (v5.0) ikilisini kullanın "
                        "(-serve aynı kalır); thanos_up CLI odaklıdır.\n");
        return 1;
    }
    usage();
    return 1;
}
