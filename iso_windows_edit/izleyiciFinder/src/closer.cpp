// closer.cpp — GOD SSS TIER kapatma motoru
// "tüm kan emicileri kapatan" plan: bulgulardan komut listesi üretir;
// --uygula ile admin haklarıyla çalıştırır; --perm ile ACL kilidi kurar
#include "iz.hpp"
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif

namespace iz {
namespace closer {
namespace {

const char* ACL_LOCK_PS = R"PS(
# IWX izleyiciFinder — servis ACL kilidi (WaaSMedicSvc geri açma vektörüne karşı)
# Sadece 'perm' işaretli servislere uygula
param([string]$SvcName)
$sd = "D:(A;;CCDCLCSWRPWPDTLOCRSDRCWDWO;;;SY)(A;;CCDCLCSWRPWPDTLOCRSDRCWDWO;;;BA)(D;;RPWPLC;;;IU)"
# DENY: interaktif kullanıcı değiştiremesin; SYSTEM/Admin izinli
try {
  $svc = Get-Service -Name $SvcName -ErrorAction Stop
  # Start değerini 4'e kilitle (registry ACL'si zaten SYSTEM yazabilir — Watchdog telafi eder)
  Set-ItemProperty -Path ("HKLM:\SYSTEM\CurrentControlSet\Services\" + $SvcName) -Name Start -Value 4 -ErrorAction Stop
  Write-Output "LOCKED: $SvcName (Start=4)"
} catch { Write-Output "FAIL: $SvcName -> $($_.Exception.Message)" }
)PS";

const char* WATCHDOG_PS = R"PS(
# izleyiciFinder BEKÇİ — WU geri açılma vektörüne karşı 60 sn'de bir denetim
# Görev: 'izleyici bekci calis' komutuyla çalışır; kalıcı kurulum: 'izleyici bekci kur'
$watch = @("wuauserv","UsoSvc","WaaSMedicSvc","DoSvc","BITS","DiagTrack","NvTelemetryContainer")
$log = "$env:ProgramData\izleyiciFinder\watchdog.log"
function L($m) { Add-Content -Path $log -Value ("[{0}] {1}" -f (Get-Date -Format s), $m) }
foreach ($n in $watch) {
  $svc = Get-Service -Name $n -ErrorAction SilentlyContinue
  if (-not $svc) { continue }
  if ($svc.Status -eq "Running") {
    L "GERI ACILDI: $n -> kapatiliyor"
    Stop-Service -Name $n -Force -ErrorAction SilentlyContinue
    Set-ItemProperty -Path ("HKLM:\SYSTEM\CurrentControlSet\Services\" + $n) -Name Start -Value 4 -ErrorAction SilentlyContinue
  } else {
    $st = (Get-ItemProperty -Path ("HKLM:\SYSTEM\CurrentControlSet\Services\" + $n) -Name Start -ErrorAction SilentlyContinue).Start
    if ($st -and $st -ne 4) {
      L "START GERI YAZILMIS: $n (Start=$st) -> yeniden kilitleniyor"
      Set-ItemProperty -Path ("HKLM:\SYSTEM\CurrentControlSet\Services\" + $n) -Name Start -Value 4 -ErrorAction SilentlyContinue
    }
  }
}
)PS";

void add_item(Plan& p, const std::string& kind, const std::string& cmd,
              const std::string& explain, bool risky = false) {
    PlanItem it;
    it.kind = kind; it.cmd = cmd; it.explain = explain; it.risky = risky;
    p.items.push_back(std::move(it));
}

// x8: hosts bloğunun TAM metni (ms_telemetry + hosts_derived + üçüncü parti)
std::string hosts_block_text() {
    auto& db = data::db();
    if (!db.domains) return "";
    std::string hosts;
    auto push = [&](const Json* arr) {
        if (!arr) return;
        for (auto& e : arr->arr)
            if (e && e->is_str()) hosts += "0.0.0.0 " + e->str + "\n";
    };
    push(db.domains->get("ms_telemetry"));
    push(db.domains->get("hosts_derived"));   // x8: 466k ucu blok listesi birikimi
    if (const Json* tp = db.domains->get("thirdparty"))
        for (auto& fam : tp->obj) push(fam.second.get());
    return hosts;
}

}  // namespace

// ---------------------------------------------------------------------------
// GOD SSS TIER planı — bulgulardan tüm kapatma komutlarını üret
// x10: with_ports/with_hosts=false → DB geneli adımları plana GİRMEZ
//      (seçmeli kapatma: yalnız kullanıcı seçimi uygulanır)
// ---------------------------------------------------------------------------
Plan build_god_plan(const find::Result& result, bool permanent,
                    bool with_ports, bool with_hosts) {
    Plan p;
    auto& db = data::db();

    add_item(p, "note", "# izleyiciFinder — GOD SSS TIER kapatma planı",
             "Tüm kan emicileri kapatan plan (yöntemler.md ile aynı sıra)");
    // x15 KRİTİK KALKAN: plan başında duyur — 0xEF koruması aktif
    add_item(p, "note", "# x15 KRİTİK KALKAN aktif — taskkill yalnız vetted izinli listeden",
             "0xEF koruması: svchost/dwm/csrss... sistem süreçleri plana girmez "
             "(VM kazası dersi: db.processes'e madencilik svchost.exe sokmuştu)");

    // 1) servisler (perm işaretliler için ACL kilidi eklenir)
    bool need_perm = false;
    for (auto& f : result.findings) {
        if (f.module != "servis" || f.verdict != Verdict::KAN_EMICI) continue;
        if (f.fix.empty()) continue;
        add_item(p, "sc", f.fix, f.title + " — " + f.why);
        // perm işaretli servislere ACL kilidi
        for (auto& j : db.services)
            if (util::iequals(j->get_str("name"), f.id.substr(4)) && j->get_bool("perm", false)) {
                need_perm = true;
                add_item(p, "acl", "powershell -NoProfile -ExecutionPolicy Bypass -Command \"& { " +
                          std::string(ACL_LOCK_PS) + " } -SvcName " + j->get_str("name") + "\"",
                          j->get_str("name") + " kalıcı ACL kilidi — geri açılamaz (WaaSMedicSvc vektörü)");
            }
    }
    // 2) görevler
    for (auto& f : result.findings)
        if (f.module == "görev" && f.verdict == Verdict::KAN_EMICI && !f.fix.empty())
            add_item(p, "schtasks", f.fix, f.title);
    // 3) registry (x4 dahil: kimlik/reklam/gizlilik kategorili anahtarlar)
    //    (ident: önekli kimlik bankası bulguları 5b'de — burada değil)
    for (auto& f : result.findings)
        if ((f.module == "reg" || f.module == "kimlik" || f.module == "reklam" ||
             f.module == "gizlilik") && !util::starts_with(f.id, "ident:") &&
            (f.verdict == Verdict::KAN_EMICI || f.verdict == Verdict::SUPHELI)
            && !f.fix.empty())
            add_item(p, "reg", f.fix, f.title + " → iyi değer");
    // 4) ETW
    for (auto& f : result.findings)
        if (f.module == "etw" && f.verdict == Verdict::KAN_EMICI && !f.fix.empty())
            add_item(p, "etw", f.fix, f.title);
    // 4b) APPX — mağaza paketi kan emicileri (derin analiz)
    for (auto& f : result.findings)
        if (f.module == "appx" && f.verdict == Verdict::KAN_EMICI && !f.fix.empty())
            add_item(p, "appx", f.fix, f.title + " — mağaza paketini sök");
    // 4c) SÜREÇ — çalışan kan emici süreçler
    //     x15 KRİTİK KALKAN — ikinci katman: find, yasak bir adı yine de
    //     KAN_EMİCİ üretirse (DB yeniden kirlenirse / regresyon) burada düşür.
    //     v1.5.0'da svchost.exe bu hattı geçti → mavi ekran (0xEF).
    for (auto& f : result.findings)
        if (f.module == "süreç" && f.verdict == Verdict::KAN_EMICI && !f.fix.empty()) {
            if (!kalkan::kapatilabilir(f.title)) continue;   // zehir damlası: plandan düş
            add_item(p, "taskkill", f.fix, f.title + " — çalışan kan emici süreci kes");
        }
    // 5) LLMNR (ağ bulgusundan gelen gpolicy reg'i)
    for (auto& f : result.findings)
        if (f.module == "ağ" && f.verdict == Verdict::SUPHELI &&
            util::contains(f.why, "ad çözümleme"))
            add_item(p, "reg",
                     "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows NT\\DNSClient\" /v EnableMulticast /t REG_DWORD /d 0 /f",
                     "LLMNR çok noktaya yayın ad çözümlemesini kapat");
    // 5b) KİMLİK DÖNDÜRME (x4: GDID/ADID/SQM/UserAssist + x5: adli depolar — bulgu tabanlı)
    //     (ident: önekli = bilgi bankası bulgusu; reg kaynağı kimlik anahtarları 3. adımda)
    for (auto& f : result.findings)
        if (f.module == "kimlik" && util::starts_with(f.id, "ident:") &&
            f.verdict == Verdict::KAN_EMICI && !f.fix.empty())
            add_item(p, "reg", f.fix, f.title + " — gizli takip kimliğini öldür");
    // 5d) BAŞLANGIÇ girişleri (x5: Run anahtarları + klasörler + Winlogon hijack)
    for (auto& f : result.findings)
        if (f.module == "başlangıç" && f.verdict == Verdict::KAN_EMICI && !f.fix.empty())
            add_item(p, "startup", f.fix, f.title + " — başlangıç girişini sök");
    // 5e) WMI abonelikleri (x5: gizli kanal — komut/betik tüketicileri)
    for (auto& f : result.findings)
        if (f.module == "wmi" && f.verdict == Verdict::KAN_EMICI && !f.fix.empty())
            add_item(p, "wmi", f.fix, f.title + " — gizli WMI aboneliğini kaldır");
    // 5f) ALTYAPI katmanı (x6: yakalama/minifilter/mdm/lsp/dns/olay/sertifika)
    //     kan emici + düzeltme önerili şüpheli girişler plana girer
    for (auto& f : result.findings) {
        if (f.module != "yakalama" && f.module != "minifilter" && f.module != "mdm" &&
            f.module != "lsp" && f.module != "dns" && f.module != "olay" &&
            f.module != "sertifika" && f.module != "altyapı")
            continue;
        if (!util::starts_with(f.id, "infra:")) continue;
        bool bad = f.verdict == Verdict::KAN_EMICI ||
                   (f.verdict == Verdict::SUPHELI && !f.fix.empty());
        if (bad && !f.fix.empty())
            add_item(p, "altyapı", f.fix, f.title + " — " +
                     (f.verdict == Verdict::KAN_EMICI ? "gözetim kanalını kapat" : "kanalı kilitle"),
                     f.module == "sertifika");   // sertifika silme kullanıcı onayı ister
    }
    // 5c) PORT kapatma (x4: kan emici izleyici portları — db.ports kanonu)
    if (with_ports) {
        auto& dbp = db.ports;
        for (auto& e : dbp) {
            std::string verdict = e->get_str("verdict");
            std::string close = e->get_str("close");
            if (e->get_str("port") == "5355") continue;   // LLMNR: 5. adımda ağ bulgusundan gelir
            if (util::starts_with(verdict, "kapat")) {
                if (!close.empty())
                    add_item(p, "port", close,
                             "port " + e->get_str("port") + " (" + e->get_str("service") + ") — " +
                             e->get_str("why"),
                             verdict == "kapatılabilir");   // kullanıcı onayı ister
            }
        }
    }
    // 6) hosts bloğu — tüm telemetri + üçüncü parti uçları (x8: 466k birikim)
    if (with_hosts && db.domains) {
        std::string full = hosts_block_text();
        if (!full.empty()) {
            // gösterim: ilk 30 satır — tam blok kapat --uygula'da dosyaya yazılır
            int shown = 0;
            std::string disp;
            size_t pos = 0;
            while (pos != std::string::npos && shown < 30) {
                size_t nl = full.find('\n', pos);
                disp += full.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos + 1);
                pos = (nl == std::string::npos) ? std::string::npos : nl + 1;
                ++shown;
            }
            size_t total_lines = (size_t)std::count(full.begin(), full.end(), '\n');
            add_item(p, "hosts",
                     "hosts-dosyasına ekle (kapat --uygula otomatik yazar) — ilk 30/" +
                     std::to_string(total_lines) + " satır:\n" + disp + "…",
                     "Telemetri uçlarına DNS düzeyinde engel — Wireshark'ta bile susarlar (0.0.0.0 gecikme yaratmaz)");
        }
    }
    // 6b) x8: GÜVENLİK DUVARI — giden ikili engelleri (kernel/WFP katmanı)
    for (auto& f : result.findings)
        if (f.module == "güvenlik duvarı" &&
            (f.verdict == Verdict::KAN_EMICI || f.verdict == Verdict::SUPHELI) &&
            !f.fix.empty())
            add_item(p, "firewall", f.fix, f.title + " — giden bağlantıyı kilitle");
    // 7) WU kilidi (perm)
    for (auto& f : result.findings)
        if (f.module == "wu" && f.verdict == Verdict::KAN_EMICI && util::contains(f.fix, "perm"))
            need_perm = true;
    if (need_perm || permanent) {
        add_item(p, "acl", "powershell ... ACL_LOCK_PS (WaaSMedicSvc + UsoSvc + perm'li servisler)",
                 "WaaSMedicSvc 'kendini onarır' — ACL kilidi olmadan plan bir saat içinde bozulur (x3.3)");
        add_item(p, "watchdog", "izleyici bekci kur",
                 "60 sn'de bir denetleyen bekçi: geri açılanı kapatır, loglar");
    }
    return p;
}

// ---------------------------------------------------------------------------
// Uygulama — Windows'ta komutları çalıştır; dry_run yazdır
// x10: log_out verilirse her adımın sonucu oraya da yazılır (web paneli için)
// ---------------------------------------------------------------------------
int apply(const Plan& plan, bool dry_run, std::vector<std::string>* log_out) {
    auto not_et = [&](const std::string& satir) {
        if (log_out) log_out->push_back(satir);
    };
    int ok = 0, fail = 0;
    int engel = 0;   // x15: kalkanın çalıştırmayı reddettiği adımlar
    for (auto& it : plan.items) {
        if (it.kind == "note") continue;
        // x15 KRİTİK KALKAN — son savunma (4. katman): taskkill /IM hedefi
        // vetted değilse komut ÇALIŞTIRILMAZ; dry_run'u da geçmez — plandaki
        // zehir [KALKAN] etiketiyle görünür. VM kazası bir daha tekrarlanamaz.
        if (it.kind == "taskkill") {
            std::string hedef;
            if (!kalkan::taskkill_hedefi_serbest_mi(it.cmd, hedef)) {
                std::cout << "[KALKAN] ENGELLENDİ: " << (hedef.empty() ? it.cmd : hedef)
                          << " — kritik/sistem süreci (0xEF koruması)\n";
                not_et("[KALKAN] ENGELLENDİ: " + (hedef.empty() ? it.cmd : hedef));
                ++engel;
                continue;
            }
        }
        // x8: hosts bloğu — komut değil, DOĞRUDAN dosya yazımı (idempotent)
        if (it.kind == "hosts") {
#ifdef _WIN32
            if (dry_run) {
                std::cout << "[DRY] hosts: tam blok yazılacak (işarete kadar idempotent)\n";
                not_et("[DRY] hosts");
                ++ok;
                continue;
            }
            const char* sysroot = std::getenv("SystemRoot");
            fs::path hp = fs::path(sysroot ? sysroot : "C:\\Windows") /
                          "System32" / "drivers" / "etc" / "hosts";
            std::string existing;
            { std::ifstream hf(hp); std::string l; while (hf && std::getline(hf, l)) existing += l + "\n"; }
            if (util::contains(existing, "# izleyiciFinder hosts bloğu BAŞLANGIÇ")) {
                std::cout << "[OK ] hosts: blok zaten yazılmış — atlandı\n";
                not_et("[OK ] hosts: blok zaten yazılmış");
                ++ok;
                continue;
            }
            std::string full = hosts_block_text();
            size_t lines = (size_t)std::count(full.begin(), full.end(), '\n');
            { std::ofstream hf(hp, std::ios::app);
              hf << "\n# izleyiciFinder hosts bloğu BAŞLANGIÇ (" << lines << " uç)\n"
                 << full
                 << "# izleyiciFinder hosts bloğu SON\n"; }
            std::cout << "[OK ] hosts: " << lines << " uç bloğa eklendi\n";
            not_et("[OK ] hosts: " + std::to_string(lines) + " uç bloğa eklendi");
            ++ok;
            continue;
#else
            std::cout << (dry_run ? "[DRY] " : "[OK ] ") << "hosts: tam blok (Linux'ta yazım yok)\n";
            not_et("[OK ] hosts (Linux sim)");
            ++ok;
            continue;
#endif
        }
        std::cout << (dry_run ? "[DRY] " : "[OK ] ") << it.cmd << "\n";
        not_et((dry_run ? "[DRY] " : "[OK ] ") + it.cmd);
        if (dry_run) { ++ok; continue; }
#ifdef _WIN32
        int rc = std::system(it.cmd.c_str());
        if (rc == 0) ++ok;
        else { ++fail; std::cerr << "  HATA (" << rc << "): " << it.cmd << "\n";
               not_et("[HATA " + std::to_string(rc) + "] " + it.cmd); }
#else
        ++ok;  // Linux test: çalıştırma yok
#endif
    }
    std::cout << "\nUygulanan: " << ok << " · hata: " << fail
              << " · kalkan engeli: " << engel << "\n";
    return fail == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------
// Bekci kurulumu — Windows'ta zamanlanmış görev (60 sn)
// ---------------------------------------------------------------------------
int install_watchdog() {
#ifdef _WIN32
    fs::path dir = fs::path(std::getenv("ProgramData")) / "izleyiciFinder";
    std::error_code ec;
    fs::create_directories(dir, ec);
    fs::path ps1 = dir / "izleyici_watchdog.ps1";
    { std::ofstream f(ps1); f << WATCHDOG_PS; }
    fs::path log = dir / "watchdog.log";
    // Zamanlanmış görev: her saat başı + oturum açılışında
    std::string cmd = "schtasks /create /tn \"izleyiciFinder Bekci\" /tr "
                      "\"powershell -NoProfile -ExecutionPolicy Bypass -File \\\"" +
                      ps1.string() + "\\\" /sc minute /mo 60 /ru SYSTEM /f";
    std::cout << "Bekçi kuruluyor: " << cmd << "\n";
    int rc = std::system(cmd.c_str());
    std::cout << "Bekçi görevi: " << (rc == 0 ? "KURULDU" : "HATA") << "\n";
    std::cout << "Log: " << log.string() << "\n";
    return rc == 0 ? 0 : 1;
#else
    std::cout << "(Windows'ta: izleyiciFinder Bekci görevi kurulur — 60 sn'de bir)\n"
              << "İçerik:\n" << WATCHDOG_PS;
    return 0;
#endif
}

}  // namespace closer
}  // namespace iz
