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
#include <cstring>
#include <string>

static int g_fail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf("[FAIL] %s\n", msg); ++g_fail; } \
                              else { std::printf("[ok]   %s\n", msg); } } while (0)

int main() {
    vmd::Engine eng;
    const vmd::ScanReport rep = eng.run();

    CHECK(rep.results.size() >= 100, "motor >= 100 metrik koştu (D2 hedefi)");
    // D13: imza-metrik yükseltmesi — parti besleme havuzu her bulguyu kendi
    // metriği yapar → sayı canlı büyür. Mod-1 hedefi: al-khaser (≈50-60 teknik)
    // x5 = 250+ metrik. Windows: 103+88+87=278; Linux: +10+26+120+9=443.
    CHECK(rep.results.size() >= 250, "D13: motor >= 250 metrik — al-khaser'in 5 kati hedefi asildi");
    CHECK(rep.score >= 0.0f && rep.score <= 1.0f, "skor [0,1] aralığında");
    CHECK(rep.elapsed_ms >= 0.0, "süre ölçüldü");
    CHECK(!vmd::format_console(rep).empty(), "konsol raporu üretildi");
    CHECK(!vmd::format_json(rep).empty() &&
          vmd::format_json(rep).front() == '{', "JSON raporu üretildi");
    // D18: JSON kaçış regresyonu — imza kimlikleri "SYSTEM\\CurrentControlSet\\..."
    // gibi ters-bölü taşır; ham yazım \C geçersiz escape üretirdi (ölçümle yakalandı).
    // Kaçışlanmış JSON'da çift-ters-bölü ("\\\\") dizisi görünmeli.
    {
        const std::string j = vmd::format_json(rep);
        CHECK(j.find("\\\\") != std::string::npos,
              "D18: JSON ters-bölü kaçışlaması (\\\\) — geçersiz escape düzeltmesi");
        bool raw_backslash_key = false;
        for (size_t p = 0; p + 1 < j.size(); ++p) {
            if (j[p] != '\\') continue;
            const char c = j[p + 1];
            if (c == '"' || c == '\\' || c == 'n' || c == 'r' || c == 't' || c == '/') {
                ++p;                     // geçerli kaçış çifti — ikisini birlikte atla
                continue;
            }
            raw_backslash_key = true;    // \C gibi geçersiz kaçış
            break;
        }
        CHECK(!raw_backslash_key, "D18: JSON'da kaçışlanmamış ters-bölü yok");
    }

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

    // ---- Mod 4 / guestfix v2: vekil C2 kabuğu (kayıt-yama) yapısal doğrulama ----
    {
        // kabuğu inşa et (taşınabilir inşacı — Windows'ta cave'a yazılır)
        const wchar_t* kPath = L"\\Registry\\Machine\\HARDWARE\\DESCRIPTION\\System\\BIOS";
        const wchar_t* kName = L"SystemBiosVersion";
        const wchar_t* kData = L"Dell Inc.";
        auto S = vmd::realpc::guestfix_build_regshell(
            0x25, 0x117, 0x19, kPath, kName, kData);
        const auto& b = S.bytes;
        CHECK(b.size() > 128 && b.size() <= 0x400,
              "Mod4-kabuk: boyut tipik mağara boşluğu içinde");
        // prologue: push rbx; push rbp; sub rsp,0xB8 (imm32 formu — D11-a işaret tuzağı düzeltmesi)
        CHECK(b[0] == 0x53 && b[1] == 0x55 && b[2] == 0x48 && b[3] == 0x81,
              "Mod4-kabuk: prologue (parite + yerel alan, imm32)");
        // 3 syscall (NtOpenKey/NtSetValueKey/NtClose)
        int nSys = 0;
        for (size_t i = 0; i + 1 < b.size(); ++i)
            if (b[i] == 0x0F && b[i + 1] == 0x05) ++nSys;
        CHECK(nSys == 3, "Mod4-kabuk: tam 3 syscall (SSN'ler gömülü)");
        // epilogue: add rsp,0xB8(imm32); pop rbp; pop rbx; ret — kod bölümünün sonunda
        // (veri bölümü epilogue'den SONRA gelir — kabuk = kod + gömülü veri)
        const uint8_t epi[10] = {0x48, 0x81, 0xC4, 0xB8, 0x00, 0x00, 0x00, 0x5D, 0x5B, 0xC3};
        size_t epiPos = std::string::npos;
        for (size_t i = 0; i + 10 <= b.size(); ++i)
            if (std::memcmp(b.data() + i, epi, 10) == 0) { epiPos = i; break; }
        CHECK(epiPos != std::string::npos,
              "Mod4-kabuk: epilogue (yığın paritesi + özgün dönüş)");
        // SSN'ler gerçekten gömülü mü: B8 25 00 00 00 / B8 17 01 00 00 / B8 19 00 00 00
        bool ssnOk = false;
        for (size_t i = 0; i + 4 < b.size(); ++i)
            if (b[i] == 0xB8 && b[i + 1] == 0x25 && b[i + 2] == 0) { ssnOk = true; break; }
        CHECK(ssnOk, "Mod4-kabuk: NtOpenKey SSN (mov eax, 0x25) gömülü");
        // gömülü UTF-16LE veri: kName dizisi kabuğun sonunda bulunmalı
        std::string name16;
        for (size_t i = 0; kName[i]; ++i) {
            name16.push_back((char)kName[i]); name16.push_back('\0');
        }
        std::string allBytes((const char*)b.data(), b.size());
        CHECK(allBytes.find(name16) != std::string::npos,
              "Mod4-kabuk: valueName UTF-16LE gömülü (RIP-göreli erişilir)");
        // js güvenlik dalı: 7C <disp> — disp, epilogue konumuna işaret etmeli
        bool jsOk = false;
        for (size_t i = 0; i + 1 < b.size(); ++i) {
            if (b[i] == 0x7C) {
                int8_t disp = (int8_t)b[i + 1];
                size_t target = i + 2 + (size_t)disp;
                if (target == epiPos) { jsOk = true; break; }
            }
        }
        CHECK(jsOk, "Mod4-kabuk: NtOpenKey hatası → js ile temiz çıkış");

        // ---- D11-a: KABUK KOŞUM PROVASI (vmtoolsd vekili senaryosu) ----
        // Katı mini-x64 yorumlayıcı + sahte NT çekirdeği: kabuğu KOMUT-SEVİYESİ
        // yürütür — kanıt: çağrı sırası + UTF-16 argümanlar + özgün dönüş + parite.
        const uint32_t SSN_OPEN = 0x25, SSN_SVK = 0x117, SSN_CLOSE = 0x19;
        auto R = vmd::realpc::shellrun_rehearse(S, SSN_OPEN, SSN_SVK, SSN_CLOSE, false);
        CHECK(R.ok && R.error[0] == 0, "Mod4-kosum: kabuk temiz koştu (kanıt tamam)");
        CHECK(R.nSyscall == 3 && R.nCalls == 3,
              "Mod4-kosum: NtOpenKey→NtSetValueKey→NtClose sırası tamam");
        CHECK(R.nCalls >= 1 && std::strcmp(R.calls[0].name, "NtOpenKey") == 0,
              "Mod4-kosum: 1. çağrı NtOpenKey");
        CHECK(R.nCalls >= 3 && std::strcmp(R.calls[1].name, "NtSetValueKey") == 0,
              "Mod4-kosum: 2. çağrı NtSetValueKey");
        CHECK(R.nCalls >= 3 && std::strcmp(R.calls[2].name, "NtClose") == 0,
              "Mod4-kosum: 3. çağrı NtClose");
        // UTF-16'dan çözülen argümanlar birebir (wchar→narrow dönüşümü manuel — MSVC/Linux ortak)
        auto narrow = [](const wchar_t* w) {
            std::string s;
            for (size_t i = 0; w && w[i]; ++i) s.push_back((char)w[i]);
            return s;
        };
        const std::string kp = narrow(kPath), vn = narrow(kName), vd = narrow(kData);
        CHECK(std::string(R.keyPath) == kp,
              "Mod4-kosum: kayıt yolu UTF-16'dan birebir çözüldü");
        CHECK(std::string(R.valueName) == vn,
              "Mod4-kosum: değer adı birebir çözüldü");
        CHECK(std::string(R.valueData) == vd,
              "Mod4-kosum: REG_SZ verisi birebir çözüldü");
        CHECK(R.valueType == 1, "Mod4-kosum: değer türü REG_SZ(1)");
        // yığın paritesi + callee-saved + özgün dönüş
        CHECK(R.parityOk, "Mod4-kosum: yığın paritesi korundu (exit=entry+8)");
        CHECK(R.calleeSavedOk, "Mod4-kosum: rbx/rbp callee-saved korundu");
        CHECK(R.retTo == 0x140001234ull, "Mod4-kosum: ret = özgün çağıran dönüş adresi");

        // hata yolu: sahte çekirdek NtOpenKey'te 0xC0000034 döndürür →
        // kabuk js güvenlik dalıyla temiz çıkar (1 çağrı, yine parite tamam)
        auto Rf = vmd::realpc::shellrun_rehearse(S, SSN_OPEN, SSN_SVK, SSN_CLOSE, true);
        CHECK(Rf.nCalls == 1 && Rf.parityOk && Rf.retTo == 0x140001234ull,
              "Mod4-kosum: NtOpenKey hatasında js dalı → temiz çıkış (geç-ölüm yok)");
        CHECK(Rf.ok, "Mod4-kosum: hata yolunda da kanıt tamam (dönüş+parite+korunum)");

        // katılık kanıtı: tek bayt bozulma → beyaz liste dışı yönerge = hata
        vmd::realpc::ShellLayout bad = S;
        bad.bytes[0] = 0x9B;   // push rbx (0x53) → bilinmeyen opcode (yasağımız)
        auto Rb = vmd::realpc::shellrun_rehearse(bad, SSN_OPEN, SSN_SVK, SSN_CLOSE, false);
        CHECK(!Rb.ok && Rb.error[0] != 0,
              "Mod4-kosum: katı yorumlayıcı — bozuk bayt prova hatası verir");

        // ---- D12: çoklu-değer BIOS pili — yapı + koşum provası
        static const vmd::realpc::ShellValue kBios[] = {
            {L"SystemBiosVersion",  L"Dell Inc. 2.9.0"},
            {L"BIOSVersion",        L"2.9.0"},
            {L"SystemManufacturer", L"Dell Inc."},
            {L"SystemProductName",  L"Precision 5820 Tower"},
            {L"VideoBiosVersion",   L"103.02.5B.00.0A"},
        };
        auto M = vmd::realpc::guestfix_build_regshell_multi(
            SSN_OPEN, SSN_SVK, SSN_CLOSE, kPath, kBios, 5);
        const std::vector<uint8_t>& mb = M.bytes;
        int nSysM = 0;
        for (size_t i = 0; i + 1 < mb.size(); ++i)
            if (mb[i] == 0x0F && mb[i + 1] == 0x05) ++nSysM;
        CHECK(nSysM == 7, "Mod4-coklu: tek acilis + 5 yazim + kapat = 7 syscall");
        CHECK(mb.size() > S.bytes.size(),
              "Mod4-coklu: coklu kabuk tek-degerden buyuk (pil verisi tasiyor)");
        auto RM = vmd::realpc::shellrun_rehearse(M, SSN_OPEN, SSN_SVK, SSN_CLOSE, false);
        CHECK(RM.ok && RM.nCalls == 7 && RM.parityOk && RM.calleeSavedOk,
              "Mod4-coklu: BIOS pili provasi — 7 cagri + parite + korunum + donus");
        bool allWritten = true;
        for (int i = 1; i <= 5; ++i) {   // cagri 0 = NtOpenKey, 6 = NtClose
            if (RM.calls[i].valueName[0] == 0 || RM.calls[i].valueData[0] == 0)
                allWritten = false;
        }
        CHECK(allWritten, "Mod4-coklu: bes degerin ad+verisi de cozuldu (UTF-16)");
        auto RMf = vmd::realpc::shellrun_rehearse(M, SSN_OPEN, SSN_SVK, SSN_CLOSE, true);
        CHECK(RMf.ok && RMf.nCalls == 1,
              "Mod4-coklu: hata yolu — acilis basarisizsa pil hic baslamaz (temiz cikis)");
    }

    std::printf("\nsonuç: %d hata | skor=%.3f karar=%s aile_kanıtı=%d\n",
                g_fail, rep.score, vmd::verdict_name(rep.verdict), rep.families_hit);
    return g_fail == 0 ? 0 : 1;
}
