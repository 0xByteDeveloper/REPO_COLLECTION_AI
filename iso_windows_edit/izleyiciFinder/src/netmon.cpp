// netmon.cpp — ağ sınıflandırma + canlı izleme + svchost atfı (x3.3)
#include "iz.hpp"
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#else
#include <ctime>
#endif

namespace iz {
namespace netmon {

// ---------------------------------------------------------------------------
// Uzak uç sınıflandırıcı — Wireshark'ta "kaynağı belirsiz" trafiğin robotu
// ---------------------------------------------------------------------------
std::string classify_remote(const std::string& host_or_ip) {
    std::string h = util::lower(host_or_ip);
    // port ayrımı
    std::string host = h;
    size_t p = h.rfind(':');
    if (p != std::string::npos && h.find(']') == std::string::npos)
        host = h.substr(0, p);

    auto& db = data::db();
    // 1) MS telemetri uçları (etki alanı listesi)
    if (db.domains) {
        if (const Json* t = db.domains->get("ms_telemetry"))
            for (auto& e : t->arr)
                if (e->is_str() && (util::contains(host, util::lower(e->str)) ||
                                    util::contains(util::lower(e->str), host)))
                    return "TELEMETRİ";
        if (const Json* n = db.domains->get("ncsi"))
            for (auto& e : n->arr)
                if (e->is_str() && util::contains(host, util::lower(e->str)))
                    return "NCSI";
        if (const Json* c = db.domains->get("crl_ocsp"))
            for (auto& e : c->arr)
                if (e->is_str() && util::contains(host, util::lower(e->str)))
                    return "CRL/OCSP";
        if (const Json* u = db.domains->get("update"))
            for (auto& e : u->arr)
                if (e->is_str() && util::ends_with(host, util::lower(e->str)))
                    return "WU/DO";
        // hosts depolarından türetilmiş (Faz-3/4 analizi)
        if (const Json* hd = db.domains->get("hosts_derived"))
            for (auto& e : hd->arr)
                if (e->is_str() && util::contains(host, util::lower(e->str)))
                    return "TELEMETRİ";
        if (const Json* tp = db.domains->get("thirdparty"))
            for (auto& fam : tp->obj)
                for (auto& e : fam.second->arr)
                    if (e->is_str() && util::contains(host, util::lower(e->str)))
                        return "ÜÇÜNCÜ PARTİ (" + fam.first + ")";
    }
    // 2) çok noktaya yayın / yerel çözümleme
    if (util::contains(h, "5355") || util::contains(h, "224.0.0.252") ||
        util::contains(h, "ff02::fb"))
        return "LLMNR";
    if (util::contains(h, "5353") || util::contains(h, "224.0.0.251") ||
        util::contains(h, "ff02::fb"))
        return "mDNS";
    if (util::contains(h, "239.255.255.250")) return "SSDP";
    if (util::contains(h, "255.255.255.255")) return "broadcast";
    if (util::starts_with(h, "224.") || util::starts_with(h, "239.")) return "multicast";
    if (util::starts_with(h, "10.") || util::starts_with(h, "192.168.") ||
        util::contains(h, "127.0.0.1") || util::starts_with(h, "169.254."))
        return "temiz";   // yerel ağ — raporlama dışı
    // 2b) x11 MS-IP AKILLI: resmî Microsoft aralıkları (CIDR eşleştirme) —
    //     Wireshark'ta "kaynağı belirsiz" görünen ham IP'lere sahiplik ata.
    //     Kaynak: Azure IP Ranges and Service Tags (haftalık resmî JSON —
    //     2026-12-07 · changeNumber 430 · `izleyiciFinder msip guncelle` ile taze).
    //     KANIT: eski listemizdeki 13.107.x (vortex) / 20.190.x-20.191.x (WNS)
    //     blokları güncel resmî dosyada YOK — Microsoft IP'leri sürekli değişiyor.
    {
        // ham IPv4 mü? (nokta alänadı değil)
        bool ham_ip = !host.empty() && host.find_first_not_of("0123456789.") == std::string::npos
                      && util::contains(host, ".");
        if (ham_ip) {
            std::string etiket = msip::classify(host);
            if (!etiket.empty())
                return "MS-ARALIK — " + etiket;
        }
    }
    // 2c) eski önek sezgisi — DB ms_ip_ranges'i hiç yoksa yedek (bayan tarihli
    //     olabilir; etiketi rotasyon uyarısı taşır)
    static const struct { const char* pfx; const char* label; } IP_FAM[] = {
        {"13.107.", "MS — telemetri/uç nokta (vortex ailesi)"},
        {"13.104.", "MS — Office 365"},
        {"52.114.", "MS — Skype/Teams medya"},
        {"52.113.", "MS — Skype/Teams medya"},
        {"157.55.", "MS — MSOCDN/telemetri"},
        {"157.56.", "MS — MSOCDN"},
        {"65.55.", "MS — MSN/eski telemetri"},
        {"64.4.", "MS — MSN"},
        {"40.90.", "MS — Exchange/O365"},
        {"23.103.", "MS — Exchange/O365"},
        {"20.190.", "MS — WNS anlık bildirim"},
        {"20.191.", "MS — WNS anlık bildirim"},
        {"142.250.", "Google — arama/reklam"},
        {"172.217.", "Google — arama/reklam"},
        {"216.58.", "Google — arama/reklam"},
        {"74.125.", "Google — FCM/anlık"},
        {"173.194.", "Google — FCM/anlık"},
        {"108.177.", "Google — FCM/anlık"},
    };
    if (util::starts_with(host, "13.") || util::starts_with(host, "20.") ||
        util::starts_with(host, "52.") || util::starts_with(host, "157.") ||
        util::starts_with(host, "65.") || util::starts_with(host, "64.") ||
        util::starts_with(host, "40.") || util::starts_with(host, "23.") ||
        util::starts_with(host, "142.") || util::starts_with(host, "172.") ||
        util::starts_with(host, "216.") || util::starts_with(host, "74.") ||
        util::starts_with(host, "173.") || util::starts_with(host, "108."))
        for (auto& ifam : IP_FAM)
            if (util::starts_with(host, ifam.pfx))
                return std::string(ifam.label) + " · SEZGİ (bayat olabilir — MS IP'leri haftalık değişir: msip guncelle)";
    // 3b) PORT sınıflandırması (x4: kan emici izleyici portları — db.ports)
    //     "13.107.4.50:443" biçiminde IP:port'ta port, sınıfı belirler
    //     (host'tan port daha önce koparıldı — ham h'den oku)
    {
        size_t pp = h.rfind(':');
        if (pp != std::string::npos && h.find(']') == std::string::npos) {
            std::string port = h.substr(pp + 1);
            if (port.size() >= 2 && port.find_first_not_of("0123456789") == std::string::npos &&
                port != "443" && port != "80") {   // genel HTTPS/HTTP: sınıfı alan adı belirler
                for (auto& e : db.ports) {
                    if (e->get_str("port") == port) {
                        std::string cls = e->get_str("cls");
                        if (cls != "DURUM" && cls != "DİNAMİK")   // saat senkronu vb. rapor dışı
                            return cls + " · " + e->get_str("service");
                        break;
                    }
                }
            }
        }
    }
    // 3) bilinen dürüst uçlar (gürültüyü azalt)
    if (util::contains(host, "github") || util::contains(host, "gitlab") ||
        util::contains(host, "steam") || util::contains(host, "cloudflare"))
        return "temiz";
    // 3c) x6: DoH sağlayıcıları — tüm DNS üçüncü partiye akıyor
    if (util::contains(host, "dns.google") || util::contains(host, "cloudflare-dns.com") ||
        host == "1.1.1.1" || host == "1.0.0.1" || host == "8.8.8.8" || host == "8.8.4.4" ||
        util::contains(host, "dns.quad9.net") || util::contains(host, "doh."))
        return "DoH — DNS sağlayıcısı tüm gezintini görüyor (netsh dns set global doh=no)";
    // 3d) x6: FCM itme kanalı uçları (5228-5230 ailesi)
    if (util::contains(host, "mtalk.google.com") || util::contains(host, "fcm.googleapis"))
        return "Google FCM — itme kanalı (Phone Link/Android köprüsü)";
    // 4) bilinmeyen
    return "BİLİNMİYEN";
}

// ---------------------------------------------------------------------------
// svchost atfı — PID'nin içindeki servisler (x3.3: "svchostu gördüm, şok oldum")
// ---------------------------------------------------------------------------
std::string svchost_attribution(long pid) {
#ifdef _WIN32
    if (pid <= 0) return "";
    std::string cmd = "tasklist /svc /fi \"PID eq " + std::to_string(pid) + "\" /fo list";
    FILE* f = _popen((cmd + " 2>nul").c_str(), "r");
    if (!f) return "";
    std::string out;
    char buf[2048];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    _pclose(f);
    // "Hizmetler:" satırını bul
    for (auto& line : util::split(out, '\n')) {
        if (util::contains(line, "Hizmetler:") || util::contains(line, "Services:")) {
            size_t c = line.find(':');
            return util::trim(line.substr(c + 1));
        }
    }
    return "";
#else
    (void)pid;
    return "(Windows'ta: tasklist /svc ile çözülür)";
#endif
}

// ---------------------------------------------------------------------------
// Canlı döngü — izle: her anlık görüntüde bağlantıları sınıfla, TSV'ye yaz
// ---------------------------------------------------------------------------
int live_loop(int seconds, const fs::path& out_tsv) {
    std::cout << "izleyici izle — canlı ağ sınıflandırma (x3.3 otomasyonu)\n"
              << "Süre: " << seconds << " sn · Ctrl+C ile durdur\n"
              << "==========================================================\n";
    FILE* tsv = nullptr;
    if (!out_tsv.empty()) {
        tsv = fopen(out_tsv.string().c_str(), "a");
        if (tsv) fprintf(tsv, "time\tprocess\tservices\tremote\tclass\n");
    }
    int rounds = 0;
    time_t t_end = time(nullptr) + seconds;
    do {
        ++rounds;
        auto snap = make_live_snapshot();
        if (!snap) snap = make_demo_snapshot(true);
        std::string stamp;
        {
            char b[32];
            time_t now = time(nullptr);
            struct tm lt{};
#ifdef _WIN32
            localtime_s(&lt, &now);
#else
            localtime_r(&now, &lt);
#endif
            strftime(b, sizeof b, "%H:%M:%S", &lt);
            stamp = b;
        }
        std::cout << "[" << stamp << "] tur " << rounds << "\n";
        for (auto& c : snap->connections()) {
            if (c.state != "ESTABLISHED" && !util::contains(c.state, "MULTICAST")) continue;
            std::string cls = classify_remote(c.remote);
            if (cls == "temiz") continue;
            std::string who = c.process;
            if (!c.svchost_services.empty()) who += " (" + c.svchost_services + ")";
            const char* icon = cls == "TELEMETRİ" ? "!!" : (cls == "BİLİNMİYEN" ? "? " : "  ");
            std::cout << "  " << icon << " " << who << " -> " << c.remote
                      << " [" << c.state << "]  " << cls << "\n";
            if (tsv) fprintf(tsv, "%s\t%s\t%s\t%s\t%s\n",
                             stamp.c_str(), c.process.c_str(),
                             c.svchost_services.c_str(), c.remote.c_str(), cls.c_str());
        }
        std::cout << "\n";
        if (tsv) fflush(tsv);
#ifdef _WIN32
        Sleep(5000);
#else
        struct timespec ts{5, 0};
        nanosleep(&ts, nullptr);
#endif
    } while (time(nullptr) < t_end);
    if (tsv) fclose(tsv);
    std::cout << "Tamamlandı. Sonraki adım: izleyici kapat\n";
    return 0;
}

}  // namespace netmon
}  // namespace iz
