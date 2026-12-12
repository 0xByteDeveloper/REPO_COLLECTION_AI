// kalkan_test.cpp — KRİTİK KALKAN öz-denetimi: `izleyiciFinder kalkan`
// GOD zincirinin yeni halkası (x15): taskkill YALNIZ vetted izinli listeden
// üretilir; yasak süreç 4 katmanda (DB → find → closer planı → apply) bloklanır.
// Bu test 2./3./4. katmanları + gömülü DB'yi + gerçek find akışını (demo) doğrular.
// v1.5.0'da 5. numaralı deney svchost.exe'yi KAN EMİCİ yakalardı (VM kazasının
// laboratuvar kopyası); v1.5.1'de 0 olmalı.
#include "iz.hpp"

namespace iz {
namespace kalkan {

int kalkan_test() {
    std::cout << "=== KRİTİK KALKAN ÖZ-DENETİM · x15 (0xEF koruması) ===\n";
    int hata = 0;

    // --- 1) ZEHİR ENJEKSİYONU — DB yeniden kirlense ve find gerileyse --------
    // her yasak süreç KAN_EMİCİ bulgu + hazır taskkill fix'iyle planda
    // belirse closer katmanı onları DÜŞÜRMELİ (v1.5.0'da svchost.exe tam bu
    // yoldan plana girip mavi ekran vermişti — 0xEF, Arg2=0)
    {
        find::Result r;
        for (int i = 0; i < YASAK_SAYI; ++i) {
            Finding f;
            f.module = "süreç";
            f.id = "proc:zehir_" + std::string(YASAKLAR[i].ad);
            f.title = std::string(YASAKLAR[i].ad) + ".exe";
            f.verdict = Verdict::KAN_EMICI;
            f.fix = "taskkill /f /im \"" + std::string(YASAKLAR[i].ad) + ".exe\"";
            r.findings.push_back(std::move(f));
        }
        auto plan = closer::build_god_plan(r, false, true, true);
        int sizan = 0;
        for (auto& it : plan.items)
            if (it.kind == "taskkill") { ++sizan; std::cout << "  [!!] SIZDI: " << it.cmd << "\n"; }
        std::cout << "1) Zehir geçidi — " << YASAK_SAYI << " yasak süreçten plana sızan: "
                  << sizan << (sizan == 0 ? "  [TEMİZ]\n" : "  [DELİK]\n");
        if (sizan) ++hata;
    }

    // --- 2) İZİNLİ üretimi — vetted süreçler tam birer taskkill üretmeli ----
    {
        find::Result r;
        for (int i = 0; i < IZIN_SAYI; ++i) {
            Finding f;
            f.module = "süreç";
            f.id = "proc:izin_" + std::string(IZINLILER[i]);
            f.title = std::string(IZINLILER[i]) + ".exe";
            f.verdict = Verdict::KAN_EMICI;
            f.fix = "taskkill /f /im \"" + std::string(IZINLILER[i]) + ".exe\"";
            r.findings.push_back(std::move(f));
        }
        auto plan = closer::build_god_plan(r, false, true, true);
        int uretilen = 0, eksik = 0;
        for (auto& it : plan.items)
            if (it.kind == "taskkill") ++uretilen;
        for (int i = 0; i < IZIN_SAYI; ++i) {
            bool var = false;
            std::string hedef = std::string(IZINLILER[i]) + ".exe";
            for (auto& it : plan.items)
                if (it.kind == "taskkill" && util::contains(util::lower(it.cmd), hedef)) {
                    var = true; break;
                }
            if (!var) { std::cout << "  [!!] İzinli ama planda yok: " << IZINLILER[i] << "\n"; ++eksik; }
        }
        std::cout << "2) İzinli üretimi — " << IZIN_SAYI << " vetted, üretilen "
                  << uretilen << ", eksik " << eksik
                  << ((uretilen == IZIN_SAYI && eksik == 0) ? "  [TAM]\n" : "  [EKSİK]\n");
        if (uretilen != IZIN_SAYI || eksik) ++hata;
    }

    // --- 3) apply katmanı — komut düzeyinde son savunma ----------------------
    {
        const char* denemeler[] = {
            "taskkill /f /im \"svchost.exe\" >nul 2>&1",
            "taskkill /f /im \"MsMpEng.exe\"",
            "taskkill /f /im \"csrss.exe\"",
            "taskkill /F /PID 1337",
            "taskkill /f /im \"dwm.exe\"",
            "taskkill /f /im \"explorer.exe\"",
        };
        const int deneme_sayi = static_cast<int>(sizeof(denemeler) / sizeof(denemeler[0]));
        int engelli = 0;
        for (int i = 0; i < deneme_sayi; ++i) {
            std::string hedef;
            if (taskkill_hedefi_serbest_mi(denemeler[i], hedef))
                std::cout << "  [!!] YASAK komut serbest kılındı: " << denemeler[i] << "\n";
            else ++engelli;
        }
        std::string hedef;
        bool serbest = taskkill_hedefi_serbest_mi(
            "taskkill /f /im \"CompatTelRunner.exe\" >nul 2>&1", hedef);
        std::cout << "3) Apply kilidi — yasak komut: " << engelli << "/" << deneme_sayi
                  << " engelli, vetted hedef serbest: " << (serbest ? "EVET" : "HAYIR")
                  << ((engelli == deneme_sayi && serbest) ? "  [KİLİTLİ]\n" : "  [DELİK]\n");
        if (engelli != deneme_sayi || !serbest) ++hata;
    }

    // --- 4) Gömülü DB süreç listesi — yalnız vetted girişler ----------------
    {
        auto& db = data::db();
        int vetted = 0, yabanci = 0;
        for (auto& j : db.processes) {
            std::string nm = j->get_str("name");
            if (izinli(nm)) ++vetted;
            else { ++yabanci; std::cout << "  [!!] DB'de izinsiz süreç: " << nm << "\n"; }
        }
        std::cout << "4) DB süreç listesi — " << db.processes.size() << " giriş, vetted "
                  << vetted << ", izinsiz " << yabanci
                  << (yabanci == 0 ? "  [TEMİZ]\n" : "  [KİRİK — tools/db_kalkan.py çalıştır]\n");
        if (yabanci) ++hata;
    }

    // --- 5) Gerçek find akışı (demo) — yasak süreç KAN_EMİCİ olmamalı -------
    {
        auto snap = make_demo_snapshot(true);
        auto r = find::run(snap);
        int ihlal = 0;
        for (auto& f : r.findings)
            if (f.module == "süreç" && f.verdict == Verdict::KAN_EMICI && yasakli(f.title)) {
                ++ihlal;
                std::cout << "  [!!] Demo akışında yasak süreç kan emici: " << f.title << "\n";
            }
        std::cout << "5) Demo find akışı — yasak süreç KAN_EMİCİ ihlali: " << ihlal
                  << (ihlal == 0
                      ? "  [TEMİZ]  (v1.5.0'da bu satır svchost.exe'yi yakalardı — VM kazası)\n"
                      : "  [DELİK]\n");
        if (ihlal) ++hata;
    }

    std::cout << "\nKRİTİK KALKAN: "
              << (hata == 0 ? "5/5 SAĞLAM — taskkill yalnız vetted izinli listeden üretilir"
                            : std::to_string(hata) + " KATMAN DELİĞİ")
              << "\n";
    return hata == 0 ? 0 : 1;
}

}  // namespace kalkan
}  // namespace iz
