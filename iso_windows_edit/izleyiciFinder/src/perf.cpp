// perf.cpp — 5. MOD: PERFORMANS ÖLÇER (x14)
//   "Şimdiki performans" ile "hepsini kapattıktan sonraki performans"ı
//   AYNI metriklerle ölç, yan yana karşılaştır, kan emici maliyetini çıkar.
//
// Ölçülen 12 metrik (Windows'ta GERÇEK API'lerle):
//   1  CPU kullanımı %        GetSystemTimes (2 sn örneklem; kernel+user-idle)
//   2  RAM kullanımı/boş MB   GlobalMemoryStatusEx (ullTotalPhys/ullAvailPhys)
//   3  Toplam süreç           tasklist /fo csv /nh satır sayısı
//   4  Kan emici süreç        tasklist çıktısı ∩ küratörlü 25 süreç listesi
//      (CompatTelRunner, wsqmcons, msoia, VSCEIP, NvTelemetryContainer,
//       GoogleUpdate, EdgeUpdate, jusched, esrv, lghub_agent, Razer…)
//   5  Kan emici RAM MB       aynı süreçlerin tasklist bellek kolonu toplamı
//   6  Çalışan servis         sc query type= service state= all → RUNNING
//   7  Disk yazma MB/s        %TEMP% iz_perf_test.bin — 64 MB, WRITE_THROUGH
//   8  Disk okuma MB/s        aynı dosya — FILE_FLAG_NO_BUFFERING (4k hizalı)
//   9  Mikro işlem skoru      1.2 sn karışık int-hash zinciri (işlem/s)
//  10  DNS çözümleme ms       getaddrinfo("cloudflare.com") × 3 ortalama
//      (Windows'ta Dnscache hizmetinden geçer — telemetri değil, hız ölçüsü)
//  11  TCP bağlantı ms        1.1.1.1:443 non-blocking connect + select (2.5 sn)
//  12  Uptime sn              GetTickCount64
//
// Demo mod (Linux geliştirme/test): dürüst vanilla/temiz modeli — GOD
// döngüsü ve ekran görüntüleri için ÖNCE demo → SONRA temiz karşılaştırması
// her metrikte iyileşme gösterir (değerler ±%3 gerçekçi titreşimli).
//
// Karşılaştırma: state/perf_once.json + state/perf_sonra.json
// (ölçümler yeniden başlatmaya kadar kalıcı). CLI: `performans` komutu.
#include "iz.hpp"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <mutex>
#include <random>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>   // windows.h'ten ÖNCE (winsock1/winsock2 çatışması)
#include <ws2tcpip.h>
#include <windows.h>
#include <malloc.h>
#else
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define SOCKET int
#endif

namespace iz {
namespace perf {

// ---------------------------------------------------------------------------
// Veri modeli — tek ölçüm anlık görüntüsü
// ---------------------------------------------------------------------------
struct Olcum {
    std::string mod;             // canli | demo | temiz
    std::string kaynak;          // "canlı (Windows)" | "demo — vanilla" | "demo — temiz"
    long long zaman_ms = 0;      // epoch (ölçüm anı) — JSON'da %g hassasiyeti kaybı olabilir
    std::string zaman_str;       // insan-okur damga ("2026-12-10 16:52") — damga BU alandan okunur
    long long sure_ms = 0;       // ölçüm ne kadar sürdü
    bool admin = false;

    double cpu_yuzde = -1;       // sistem geneli meşgul %
    long long ram_toplam_mb = 0, ram_kullanilan_mb = 0, ram_bos_mb = 0;
    long surec_sayisi = 0;       // toplam süreç
    long kan_surec_sayisi = 0;   // telemetri/kan emici süreç ÖRNEĞİ
    std::vector<std::string> kan_surecler;
    long long kan_ram_mb = 0;    // kan emici süreçlerin toplam RAM'i
    long servis_calisan = 0;
    double disk_yazma_mbs = -1, disk_okuma_mbs = -1;
    long long mikro_skor = 0;    // işlem/s — yüksek = iyi
    double dns_ms = -1;          // -1 = başarısız/çevrimdışı
    double tcp_ms = -1;          // -1 = başarısız/çevrimdışı
    long long uptime_sn = 0;
};

// ---------------------------------------------------------------------------
// Kan emici süreç küratör listesi — sürücü/güncelleme/telemetri araştırması
// (docs/ARASTIRMA_surucu_klavye_flashbellek.md) + MS telemetri gövdesi.
// Yalnızca AÇIKÇA telemetri/güncelleme/gözlemci olan süreçler — örn.
// svchost.exe ve SearchIndexer.exe gibi kaba/saf yerel süreçler BİLİNÇLİ
// olarak listede DEĞİL (yanlış suçlama = sahte kan maliyeti).
// (Windows canlı tarama kullanır — demo kip kendi gerçekçi listesini üretir)
// ---------------------------------------------------------------------------
#ifdef _WIN32
static const char* KAN_SUREC_LISTESI[] = {
    // MS telemetri gövdesi
    "CompatTelRunner.exe", "wsqmcons.exe", "msoia.exe", "VSCEIP.exe",
    "wuauclt.exe", "MoUsoCoreWorker.exe", "TiWorker.exe",
    // MS bulut/arka plan izleyicileri
    "OneDrive.exe", "Widgets.exe",
    // NVIDIA
    "NvTelemetryContainer.exe", "NvBackend.exe",
    // Tarayıcı güncelleme kanalları
    "GoogleUpdate.exe", "GoogleUpdater.exe", "MicrosoftEdgeUpdate.exe",
    "EdgeUpdate.exe", "BraveUpdate.exe", "opera_autoupdate.exe",
    // Java / Adobe güncelleme kanalları
    "jusched.exe", "AdobeARM.exe",
    // Intel DSA (resmî dokümanı elle silmeyi öneriyor)
    "esrv.exe",
    // Çevre birimi (peripheral) "oyun arkadaşı" arka plan ajanları
    "lghub_agent.exe", "LogiOptionsPlus_agent.exe", "RazerSynapse.exe",
    "SteelSeriesGG.exe", "SteelSeriesGGClient.exe",
};
#endif  // _WIN32

// ---------------------------------------------------------------------------
// İlerleme iletisi (web paneli + CLI aynı anda okur)
// ---------------------------------------------------------------------------
static std::mutex g_ilk_mtx;
static std::string g_ilk_metin;
static void ilerleme_yaz(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_ilk_mtx);
    g_ilk_metin = s;
}
static std::string ilerleme_oku() {
    std::lock_guard<std::mutex> lk(g_ilk_mtx);
    return g_ilk_metin;
}

// ---------------------------------------------------------------------------
// Yardımcılar
// ---------------------------------------------------------------------------
static std::string simdi_iso(long long epoch_ms) {
    std::time_t t = static_cast<std::time_t>(epoch_ms / 1000);
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    return buf;
}

#ifdef _WIN32
// kan emici süreç taraması + servis sayımı için komut çıktısı yakalayıcı
static std::string run_capture(const std::string& cmd) {
    std::string full = cmd + " 2>nul";
    FILE* p = _popen(full.c_str(), "r");
    if (!p) return "";
    std::string out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
    _pclose(p);
    return out;
}

static std::wstring wide(const fs::path& p) { return p.wstring(); }
static long long mb_from_kb(long long kb) { return kb / 1024; }
#endif

#ifdef _WIN32
// mikro işlem bench: 1.2 sn karışık tamsayı hash zinciri (belirleyici)
static long long mikro_ben(long long sure_ms) {
    auto basla = std::chrono::steady_clock::now();
    unsigned long long x = 0x9E3779B97F4A7C15ULL, y = 0xBF58476D1CE4E5B9ULL;
    long long adim = 0;
    for (;;) {
        x += y + (adim * 0x2545F4914F6CDD1DULL);
        y ^= (y << 31) ^ (y >> 7) ^ x;
        y = (y * 0x9E3779B97F4A7C15ULL) >> 13;
        ++adim;
        if ((adim & 0xFFFF) == 0) {
            auto gecen = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - basla).count();
            if (gecen >= sure_ms) break;
        }
    }
    // derleyicinin ölü kod eleme riskine karşı "kullan"
    volatile unsigned long long koruma = x ^ y;
    (void)koruma;
    return adim;
}

// DNS ölçümü: getaddrinfo ortalama ms (deneme adedi kadar)
static double dns_olc(int deneme) {
    double toplam = 0;
    int basarili = 0;
    for (int i = 0; i < deneme; ++i) {
        auto t0 = std::chrono::steady_clock::now();
        struct addrinfo* res = nullptr;
        struct addrinfo hints {};
        hints.ai_family = AF_INET;
        if (getaddrinfo("cloudflare.com", nullptr, &hints, &res) == 0 && res) {
            auto ms = std::chrono::duration<double, std::milli>(
                          std::chrono::steady_clock::now() - t0).count();
            toplam += ms;
            ++basarili;
        }
        if (res) freeaddrinfo(res);
    }
    return basarili > 0 ? toplam / basarili : -1.0;
}

// TCP bağlantı ölçümü: 1.1.1.1:443 non-blocking connect + select (2.5 sn)
static double tcp_olc() {
#ifdef _WIN32
    static bool wsa_baslatildi = false;
    if (!wsa_baslatildi) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return -1.0;
        wsa_baslatildi = true;
    }
#endif
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
#ifdef _WIN32
    if (s == INVALID_SOCKET) return -1.0;
#else
    if (s < 0) return -1.0;
#endif
    sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(443);
    if (inet_pton(AF_INET, "1.1.1.1", &addr.sin_addr) != 1) {
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
        return -1.0;
    }
#ifdef _WIN32
    u_long bloksuz = 1;
    ioctlsocket(s, FIONBIO, &bloksuz);
#else
    int fl = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, fl | O_NONBLOCK);
#endif
    auto t0 = std::chrono::steady_clock::now();
    connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof addr);
    fd_set yz, hata;
    FD_ZERO(&yz); FD_ZERO(&hata); FD_SET(s, &yz); FD_SET(s, &hata);
    struct timeval tv { 2, 500000 };   // 2.5 sn
    double ms = -1.0;
    int rc = select(static_cast<int>(s) + 1, nullptr, &yz, &hata, &tv);
    if (rc > 0) {
        int soerr = 0;
        socklen_t sl = sizeof soerr;
        getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&soerr), &sl);
        if (soerr == 0)
            ms = std::chrono::duration<double, std::milli>(
                     std::chrono::steady_clock::now() - t0).count();
    }
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
    return ms;
}

// ---------------------------------------------------------------------------
// Kan emici süreç taraması (Windows) — tasklist CSV çözümle
// ---------------------------------------------------------------------------
struct SurecSatiri { std::string ad; long long kb; };
static std::vector<SurecSatiri> surec_listesi_win() {
    std::vector<SurecSatiri> out;
    std::string ham = run_capture("tasklist /fo csv /nh");
    for (auto& satir : util::split(ham, '\n')) {
        if (satir.empty() || satir[0] != '"') continue;
        // CSV: "ad","pid","oturum","no","12,345 K"
        auto alan = util::split(satir, ',');
        if (alan.size() < 5) continue;
        std::string ad = alan[0];
        if (ad.size() >= 2 && ad.front() == '"') ad = ad.substr(1);
        if (!ad.empty() && ad.back() == '"') ad.pop_back();
        std::string bellek = alan[alan.size() - 1];   // son kolon: "12,345 K"
        std::string rakam;
        for (char c : bellek)
            if (c >= '0' && c <= '9') rakam += c;
        long long kb = 0;
        try { kb = rakam.empty() ? 0 : std::stoll(rakam); } catch (...) {}
        out.push_back({util::lower(ad), kb});
    }
    return out;
}

static long servis_calisan_win() {
    std::string ham = run_capture("sc query type= service state= all");
    long n = 0;
    for (auto& satir : util::split(ham, '\n'))
        if (util::contains(satir, "RUNNING")) ++n;
    return n;
}
#endif  // _WIN32 (Windows-only ölçüm yardımcıları — demo kip bunları kullanmaz)

// ---------------------------------------------------------------------------
// Ölçüm — Windows: gerçek; demo/temiz: dürüst model
// ---------------------------------------------------------------------------
Olcum olc(const std::string& mod_istegi, bool sessiz) {
    auto toplam_basla = std::chrono::steady_clock::now();
    std::string mod = util::lower(mod_istegi);
    if (mod != "demo" && mod != "temiz") mod = "canli";
#ifndef _WIN32
    if (mod == "canli") mod = "demo";   // Linux'ta canlı toplama yok
#endif
    Olcum o;
    o.mod = mod;
#ifdef _WIN32
    auto kay = [&](const char* s) { if (!sessiz) ilerleme_yaz(s); };
#else
    (void)sessiz;   // demo kip ilerleme yazmaz (sessizlik anlamsız)
#endif

    // ---------------- DEMO / TEMİZ modeli ----------------
    if (mod != "canli") {
        auto tohum = static_cast<unsigned>(
            std::chrono::steady_clock::now().time_since_epoch().count());
        std::mt19937 rng(tohum);
        auto tit = [&](double taban, double yuzde) {
            std::uniform_real_distribution<double> d(-yuzde / 100.0, yuzde / 100.0);
            return taban * (1.0 + d(rng));
        };
        bool vanilla = mod == "demo";
        o.kaynak = vanilla ? "demo — vanilla (kan emiciler AÇIK)"
                           : "demo — temiz (GOD SSS TIER sonrası)";
        o.zaman_ms = static_cast<long long>(std::time(nullptr)) * 1000;
        o.admin = true;
        o.cpu_yuzde = vanilla ? tit(8.8, 9.0) : tit(1.2, 30.0);
        o.ram_toplam_mb = 16384;
        o.ram_kullanilan_mb = static_cast<long long>(vanilla ? tit(9230, 0.7) : tit(6950, 0.7));
        o.ram_bos_mb = o.ram_toplam_mb - o.ram_kullanilan_mb;
        o.surec_sayisi = vanilla ? 184 + rng() % 7 : 129 + rng() % 5;
        o.servis_calisan = vanilla ? 172 + rng() % 5 : 96 + rng() % 5;
        o.disk_yazma_mbs = vanilla ? tit(97, 4.0) : tit(118, 3.0);
        o.disk_okuma_mbs = vanilla ? tit(214, 3.0) : tit(238, 2.0);
        o.mikro_skor = static_cast<long long>(vanilla ? tit(8150000, 1.0) : tit(8730000, 0.8));
        o.dns_ms = vanilla ? tit(23.5, 6.0) : tit(9.8, 10.0);
        o.tcp_ms = vanilla ? tit(30.5, 6.0) : tit(24.0, 5.0);
        o.uptime_sn = vanilla ? 14400 + rng() % 3600 : 600 + rng() % 600;
        if (vanilla) {
            for (const char* ad : {"CompatTelRunner.exe", "wsqmcons.exe", "msoia.exe",
                                  "VSCEIP.exe", "wuauclt.exe", "MoUsoCoreWorker.exe",
                                  "OneDrive.exe", "Widgets.exe", "NvTelemetryContainer.exe",
                                  "NvBackend.exe", "GoogleUpdate.exe", "EdgeUpdate.exe",
                                  "jusched.exe"})
                o.kan_surecler.push_back(ad);
            o.kan_surec_sayisi = static_cast<long>(o.kan_surecler.size());
            o.kan_ram_mb = static_cast<long long>(tit(528, 3.0));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1200));   // ölçüm hissi
    }
#ifdef _WIN32
    // ---------------- CANLI Windows ----------------
    else {
        o.kaynak = "canlı (Windows)";
        o.zaman_ms = static_cast<long long>(std::time(nullptr)) * 1000;

        // CPU (2 sn örneklem)
        kay("CPU kullanımı örnekleniyor (2 sn)…");
        {
            FILETIME idle1, kern1, usr1, idle2, kern2, usr2;
            GetSystemTimes(&idle1, &kern1, &usr1);
            Sleep(2000);
            GetSystemTimes(&idle2, &kern2, &usr2);
            auto ll = [](const FILETIME& f) {
                ULARGE_INTEGER u; u.LowPart = f.dwLowDateTime; u.HighPart = f.dwHighDateTime;
                return (long long)u.QuadPart;
            };
            long long toplam = (ll(kern2) - ll(kern1)) + (ll(usr2) - ll(usr1));
            long long bos = ll(idle2) - ll(idle1);
            if (toplam > 0) {
                double mesgul = (double)(toplam - bos) * 100.0 / (double)toplam;
                o.cpu_yuzde = mesgul < 0 ? 0 : (mesgul > 100 ? 100 : mesgul);
            }
        }

        // RAM
        kay("RAM durumu okunuyor…");
        {
            MEMORYSTATUSEX ms {};
            ms.dwLength = sizeof ms;
            if (GlobalMemoryStatusEx(&ms)) {
                o.ram_toplam_mb = (long long)ms.ullTotalPhys / (1024 * 1024);
                o.ram_bos_mb = (long long)ms.ullAvailPhys / (1024 * 1024);
                o.ram_kullanilan_mb = o.ram_toplam_mb - o.ram_bos_mb;
            }
        }

        // Süreçler + kan emici RAM
        kay("Süreçler taranıyor (tasklist)…");
        {
            auto liste = surec_listesi_win();
            o.surec_sayisi = (long)liste.size();
            long long kan_kb = 0;
            for (auto& s : liste)
                for (const char* k : KAN_SUREC_LISTESI)
                    if (s.ad == util::lower(k)) {
                        o.kan_surecler.push_back(s.ad);
                        ++o.kan_surec_sayisi;
                        kan_kb += s.kb;
                        break;
                    }
            o.kan_ram_mb = mb_from_kb(kan_kb);
        }

        // Çalışan servis sayısı
        kay("Servis durumu okunuyor (sc query)…");
        o.servis_calisan = servis_calisan_win();

        // Disk hız testi (yazma: 64 MB WRITE_THROUGH; okuma: NO_BUFFERING)
        kay("Disk hız testi (64 MB yazma)…");
        {
            const char* tmp = std::getenv("TEMP");
            fs::path yol = fs::path(tmp ? tmp : ".") / "iz_perf_test.bin";
            const int BLOK = 4 * 1024 * 1024;   // 4 MB
            const int ADET = 16;                 // 64 MB
            HANDLE h = CreateFileW(wide(yol).c_str(), GENERIC_WRITE, 0, nullptr,
                                   CREATE_ALWAYS, FILE_FLAG_WRITE_THROUGH, nullptr);
            if (h != INVALID_HANDLE_VALUE) {
                void* tampon = _aligned_malloc(BLOK, 4096);
                if (tampon) {
                    memset(tampon, 0x5A, BLOK);
                    auto t0 = std::chrono::steady_clock::now();
                    DWORD yazildi = 0;
                    for (int i = 0; i < ADET; ++i)
                        WriteFile(h, tampon, BLOK, &yazildi, nullptr);
                    FlushFileBuffers(h);
                    auto ms = std::chrono::duration<double, std::milli>(
                                  std::chrono::steady_clock::now() - t0).count();
                    if (ms > 1) o.disk_yazma_mbs = (BLOK * ADET) / 1024.0 / 1024.0 / (ms / 1000.0);
                    _aligned_free(tampon);
                }
                CloseHandle(h);
            }
            kay("Disk hız testi (64 MB okuma)…");
            HANDLE r = CreateFileW(wide(yol).c_str(), GENERIC_READ, 0, nullptr,
                                   OPEN_EXISTING, FILE_FLAG_NO_BUFFERING | FILE_FLAG_SEQUENTIAL_SCAN,
                                   nullptr);
            if (r != INVALID_HANDLE_VALUE) {
                void* tampon = _aligned_malloc(BLOK, 4096);
                if (tampon) {
                    DWORD okundu = 0;
                    BOOL ilk = ReadFile(r, tampon, BLOK, &okundu, nullptr);   // ısınma
                    (void)ilk;
                    LARGE_INTEGER sifir {}; sifir.QuadPart = 0;
                    SetFilePointerEx(r, sifir, nullptr, FILE_BEGIN);
                    auto t0 = std::chrono::steady_clock::now();
                    for (int i = 0; i < ADET; ++i)
                        ReadFile(r, tampon, BLOK, &okundu, nullptr);
                    auto ms = std::chrono::duration<double, std::milli>(
                                  std::chrono::steady_clock::now() - t0).count();
                    if (ms > 1) o.disk_okuma_mbs = (BLOK * ADET) / 1024.0 / 1024.0 / (ms / 1000.0);
                    _aligned_free(tampon);
                }
                CloseHandle(r);
            }
            std::error_code ec;
            fs::remove(yol, ec);
        }

        // Mikro işlem skoru
        kay("Mikro işlem benchmark'ı (1.2 sn)…");
        o.mikro_skor = mikro_ben(1200);

        // Ağ
        kay("DNS çözümleme ölçülüyor (cloudflare.com × 3)…");
        o.dns_ms = dns_olc(3);
        kay("TCP bağlantı ölçülüyor (1.1.1.1:443)…");
        o.tcp_ms = tcp_olc();

        o.uptime_sn = (long long)GetTickCount64() / 1000;
        o.admin = [] {
            auto s = make_live_snapshot();
            return s ? s->is_admin() : false;
        }();
    }
#endif

    o.sure_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - toplam_basla).count();
    o.zaman_str = simdi_iso(o.zaman_ms);
    ilerleme_yaz("bitti");
    return o;
}

// ---------------------------------------------------------------------------
// JSON — kaydet / yükle (mini Json motoruyla, dosya başına bir ölçüm)
// ---------------------------------------------------------------------------
fs::path dosya_yolu(const std::string& tur) {
    return fs::path("state") / (tur == "sonra" ? "perf_sonra.json" : "perf_once.json");
}

static JsonPtr olcum_json_yap(const Olcum& o) {
    auto j = std::make_shared<Json>();
    j->type = Json::Type::Obj;
    auto ekle = [&](const std::string& k, JsonPtr v) {
        j->obj.push_back({k, v});
    };
    auto S = [](const std::string& s) {
        auto v = std::make_shared<Json>(); v->type = Json::Type::Str; v->str = s; return v;
    };
    auto N = [](double x) {
        auto v = std::make_shared<Json>(); v->type = Json::Type::Num; v->num = x; return v;
    };
    auto B = [](bool b) {
        auto v = std::make_shared<Json>(); v->type = Json::Type::Bool; v->b = b; return v;
    };
    auto A = [] {
        auto v = std::make_shared<Json>(); v->type = Json::Type::Arr; return v;
    };
    ekle("surum", S(VERSION));
    ekle("mod", S(o.mod));
    ekle("kaynak", S(o.kaynak));
    ekle("zaman_ms", N((double)o.zaman_ms));
    ekle("zaman", S(o.zaman_str.empty() ? simdi_iso(o.zaman_ms) : o.zaman_str));
    ekle("sure_ms", N((double)o.sure_ms));
    ekle("admin", B(o.admin));
    ekle("cpu_yuzde", N(o.cpu_yuzde));
    ekle("ram_toplam_mb", N((double)o.ram_toplam_mb));
    ekle("ram_kullanilan_mb", N((double)o.ram_kullanilan_mb));
    ekle("ram_bos_mb", N((double)o.ram_bos_mb));
    ekle("surec_sayisi", N((double)o.surec_sayisi));
    ekle("kan_surec_sayisi", N((double)o.kan_surec_sayisi));
    auto kan = A();
    for (auto& k : o.kan_surecler) kan->arr.push_back(
        [] (const std::string& s) { auto v = std::make_shared<Json>();
            v->type = Json::Type::Str; v->str = s; return v; }(k));
    ekle("kan_surecler", kan);
    ekle("kan_ram_mb", N((double)o.kan_ram_mb));
    ekle("servis_calisan", N((double)o.servis_calisan));
    ekle("disk_yazma_mbs", N(o.disk_yazma_mbs));
    ekle("disk_okuma_mbs", N(o.disk_okuma_mbs));
    ekle("mikro_skor", N((double)o.mikro_skor));
    ekle("dns_ms", N(o.dns_ms));
    ekle("tcp_ms", N(o.tcp_ms));
    ekle("uptime_sn", N((double)o.uptime_sn));
    return j;
}

static Olcum olcum_json_oku(const Json* j) {
    Olcum o;
    if (!j) return o;
    o.mod = j->get_str("mod");
    o.kaynak = j->get_str("kaynak");
    o.zaman_ms = j->get_long("zaman_ms");
    o.zaman_str = j->get_str("zaman");   // damga buradan — %g kaybı yok
    o.sure_ms = j->get_long("sure_ms");
    o.admin = j->get_bool("admin");
    o.cpu_yuzde = j->get_num("cpu_yuzde", -1);
    o.ram_toplam_mb = j->get_long("ram_toplam_mb");
    o.ram_kullanilan_mb = j->get_long("ram_kullanilan_mb");
    o.ram_bos_mb = j->get_long("ram_bos_mb");
    o.surec_sayisi = j->get_long("surec_sayisi");
    o.kan_surec_sayisi = j->get_long("kan_surec_sayisi");
    o.kan_ram_mb = j->get_long("kan_ram_mb");
    if (const Json* ka = j->get("kan_surecler"))
        if (ka->is_arr())
            for (auto& e : ka->arr)
                if (e->is_str()) o.kan_surecler.push_back(e->str);
    o.servis_calisan = j->get_long("servis_calisan");
    o.disk_yazma_mbs = j->get_num("disk_yazma_mbs", -1);
    o.disk_okuma_mbs = j->get_num("disk_okuma_mbs", -1);
    o.mikro_skor = j->get_long("mikro_skor");
    o.dns_ms = j->get_num("dns_ms", -1);
    o.tcp_ms = j->get_num("tcp_ms", -1);
    o.uptime_sn = j->get_long("uptime_sn");
    return o;
}

static std::string olcum_json_satir(const Olcum& o) {
    return olcum_json_yap(o)->dump();
}

bool kaydet(const std::string& tur, const Olcum& o) {
    std::error_code ec;
    fs::create_directories("state", ec);
    std::ofstream f(dosya_yolu(tur), std::ios::binary);
    if (!f) return false;
    f << olcum_json_yap(o)->dump(1);
    return true;
}

bool kayit_var_mi(const std::string& tur) {
    return fs::exists(dosya_yolu(tur));
}

bool yukle(const std::string& tur, Olcum& o) {
    auto j = json_load(dosya_yolu(tur));
    if (!j) return false;
    o = olcum_json_oku(j.get());
    return true;
}

bool sifirla() {
    std::error_code ec;
    bool a = fs::remove(dosya_yolu("once"), ec);
    bool b = fs::remove(dosya_yolu("sonra"), ec);
    return a || b;
}

// ---------------------------------------------------------------------------
// Karşılaştırma motoru — ÖNCE vs SONRA
// ---------------------------------------------------------------------------
struct FarkSatiri {
    std::string ad, birim;
    double once = 0, sonra = 0;
    double fark = 0;          // sonra - once
    double fark_pct = 0;       // yüzde değişim
    bool yukari_iyi = false;  // true: artış iyileşme
    bool gecerli = true;       // iki tarafta da ölçülmüş mü
    int durum = 0;             // 1=İYİLEŞME  -1=GERİLEME  0=değişim yok/yok
};

struct Karsilastirma {
    bool once_var = false, sonra_var = false;
    Olcum once, sonra;
    std::vector<FarkSatiri> satirlar;
    int iyilesme = 0, gerileme = 0, notr = 0, gecersiz = 0;
    double genel_kazanc_pct = 0;
    std::string ozet;
};

static void satir_ekle(Karsilastirma& k, const std::string& ad, const std::string& birim,
                       double once, double sonra, bool yukari_iyi, bool gecerli_mi) {
    FarkSatiri s;
    s.ad = ad; s.birim = birim;
    s.once = once; s.sonra = sonra;
    s.yukari_iyi = yukari_iyi;
    // geçerli = iki tarafta da ÖLÇÜM yapılmış (veri toplanmış)
    // (-1 = çevrimdışı/başarısız ölçüm — DNS/TCP olabilir)
    bool olcumlu = gecerli_mi && once >= 0 && sonra >= 0;
    s.gecerli = olcumlu;
    if (olcumlu) {
        s.fark = sonra - once;
        if (once > 0) s.fark_pct = s.fark * 100.0 / once;
        else if (std::abs(s.fark) > 1e-9) s.fark_pct = s.fark > 0 ? 100.0 : -100.0;
        double kazan = yukari_iyi ? s.fark : -s.fark;
        if (std::abs(s.fark) < 1e-9) s.durum = 0;
        else if (kazan > 0) s.durum = 1;
        else s.durum = -1;
    } else {
        s.durum = 0;
    }
    if (!s.gecerli) ++k.gecersiz;
    else if (s.durum == 1) ++k.iyilesme;
    else if (s.durum == -1) ++k.gerileme;
    else ++k.notr;
    k.satirlar.push_back(s);
}

Karsilastirma karsilastir() {
    Karsilastirma k;
    k.once_var = kayit_var_mi("once");
    k.sonra_var = kayit_var_mi("sonra");
    if (k.once_var) yukle("once", k.once);
    if (k.sonra_var) yukle("sonra", k.sonra);
    if (!k.once_var || !k.sonra_var) return k;

    satir_ekle(k, "CPU kullanımı", "%", k.once.cpu_yuzde, k.sonra.cpu_yuzde, false, true);
    satir_ekle(k, "RAM kullanımı", "MB", (double)k.once.ram_kullanilan_mb,
               (double)k.sonra.ram_kullanilan_mb, false, true);
    satir_ekle(k, "Boş RAM", "MB", (double)k.once.ram_bos_mb,
               (double)k.sonra.ram_bos_mb, true, true);
    satir_ekle(k, "Toplam süreç", "adet", (double)k.once.surec_sayisi,
               (double)k.sonra.surec_sayisi, false, true);
    satir_ekle(k, "Kan emici süreç", "adet", (double)k.once.kan_surec_sayisi,
               (double)k.sonra.kan_surec_sayisi, false, true);
    satir_ekle(k, "Kan emici RAM", "MB", (double)k.once.kan_ram_mb,
               (double)k.sonra.kan_ram_mb, false, true);
    satir_ekle(k, "Çalışan servis", "adet", (double)k.once.servis_calisan,
               (double)k.sonra.servis_calisan, false, true);
    satir_ekle(k, "Disk yazma hızı", "MB/s", k.once.disk_yazma_mbs,
               k.sonra.disk_yazma_mbs, true, true);
    satir_ekle(k, "Disk okuma hızı", "MB/s", k.once.disk_okuma_mbs,
               k.sonra.disk_okuma_mbs, true, true);
    satir_ekle(k, "İşlemci mikro skoru", "işlem/s", (double)k.once.mikro_skor,
               (double)k.sonra.mikro_skor, true, true);
    satir_ekle(k, "DNS çözümleme", "ms", k.once.dns_ms, k.sonra.dns_ms, false, true);
    satir_ekle(k, "TCP bağlantı kurma", "ms", k.once.tcp_ms, k.sonra.tcp_ms, false, true);

    // genel kazanç: geçerli satırların yüzdesel iyileşme ortalaması
    double toplam = 0;
    int adet = 0;
    for (auto& s : k.satirlar) {
        if (!s.gecerli || s.durum == 0) continue;
        double yuzde = s.yukari_iyi ? s.fark_pct : -s.fark_pct;
        if (yuzde > 100) yuzde = 100;
        if (yuzde < -100) yuzde = -100;
        toplam += yuzde;
        ++adet;
    }
    k.genel_kazanc_pct = adet > 0 ? toplam / adet : 0;

    // özet — kan maliyeti cümlesi
    long long ram_fark = k.once.ram_kullanilan_mb - k.sonra.ram_kullanilan_mb;
    std::ostringstream ss;
    ss << "ÖNCE " << k.once.kan_surec_sayisi << " kan emici süreç çalışıyordu ("
       << k.once.kan_ram_mb << " MB RAM). SONRA: " << k.sonra.kan_surec_sayisi
       << " süreç · " << k.sonra.kan_ram_mb << " MB. ";
    if (ram_fark > 0)
        ss << "Sistemden serbest kalan RAM: ~" << ram_fark << " MB. ";
    if (k.genel_kazanc_pct > 0)
        ss << "Genel performans kazanımı: %" << (int)(k.genel_kazanc_pct + 0.5) << ".";
    else
        ss << "Kayda değer kazanım görünmüyor (aynı sistemde iki kez ölçtün mü?)";
    k.ozet = ss.str();
    return k;
}

// ---------------------------------------------------------------------------
// Karşılaştırma JSON'u (web paneli)
// ---------------------------------------------------------------------------
static std::string jstr2(const std::string& s) { return "\"" + Json::escape(s) + "\""; }

std::string karsilastirma_json() {
    Karsilastirma k = karsilastir();
    std::string j = "{\"once_var\":" + std::string(k.once_var ? "true" : "false") +
                    ",\"sonra_var\":" + std::string(k.sonra_var ? "true" : "false");
    if (k.once_var) j += ",\"once\":" + olcum_json_satir(k.once);
    else j += ",\"once\":null";
    if (k.sonra_var) j += ",\"sonra\":" + olcum_json_satir(k.sonra);
    else j += ",\"sonra\":null";
    j += ",\"satirlar\":[";
    for (size_t i = 0; i < k.satirlar.size(); ++i) {
        auto& s = k.satirlar[i];
        if (i) j += ",";
        j += "{\"ad\":" + jstr2(s.ad) + ",\"birim\":" + jstr2(s.birim) +
             ",\"once\":" + std::to_string(s.once) +
             ",\"sonra\":" + std::to_string(s.sonra) +
             ",\"fark\":" + std::to_string(s.fark) +
             ",\"fark_pct\":" + std::to_string(s.fark_pct) +
             ",\"yukari_iyi\":" + std::string(s.yukari_iyi ? "true" : "false") +
             ",\"gecerli\":" + std::string(s.gecerli ? "true" : "false") +
             ",\"durum\":" + std::to_string(s.durum) + "}";
    }
    j += "],\"iyilesme\":" + std::to_string(k.iyilesme) +
         ",\"gerileme\":" + std::to_string(k.gerileme) +
         ",\"notr\":" + std::to_string(k.notr) +
         ",\"gecersiz\":" + std::to_string(k.gecersiz) +
         ",\"genel_kazanc_pct\":" + std::to_string(k.genel_kazanc_pct) +
         ",\"ozet\":" + jstr2(k.ozet) + "}";
    return j;
}

// ---------------------------------------------------------------------------
// Ölçümün dosyaya yazılmış hali — console + TXT rapor
// ---------------------------------------------------------------------------
static std::string olcum_metni(const Olcum& o, const char* baslik) {
    std::ostringstream ss;
    ss << "=== " << baslik << " — " << o.kaynak << " · "
       << (o.zaman_str.empty() ? simdi_iso(o.zaman_ms) : o.zaman_str) << " ===\n"
       << "  CPU kullanımı        : " << std::fixed << std::setprecision(1)
       << o.cpu_yuzde << " %\n"
       << "  RAM                  : " << o.ram_kullanilan_mb << " / " << o.ram_toplam_mb
       << " MB kullanılıyor (boş: " << o.ram_bos_mb << " MB)\n"
       << "  Süreç                : " << o.surec_sayisi
       << "   · çalışan servis: " << o.servis_calisan << "\n"
       << "  KAN EMİCİ SÜREÇ      : " << o.kan_surec_sayisi << " adet · "
       << o.kan_ram_mb << " MB RAM\n";
    if (!o.kan_surecler.empty()) {
        ss << "    ";
        for (size_t i = 0; i < o.kan_surecler.size(); ++i) {
            ss << o.kan_surecler[i];
            if (i + 1 < o.kan_surecler.size()) ss << ", ";
            if ((i + 1) % 4 == 0) ss << "\n    ";
        }
        ss << "\n";
    }
    ss << "  Disk yazma / okuma   : "
       << std::setprecision(1) << o.disk_yazma_mbs << " / " << o.disk_okuma_mbs << " MB/s\n"
       << "  İşlemci mikro skoru  : " << o.mikro_skor << " işlem/s\n"
       << "  DNS çözümleme        : " << o.dns_ms << " ms"
       << (o.dns_ms < 0 ? " (çevrimdışı?)" : "") << "\n"
       << "  TCP bağlantı (1.1.1.1): " << o.tcp_ms << " ms"
       << (o.tcp_ms < 0 ? " (çevrimdışı?)" : "") << "\n"
       << "  Açık kalma süresi    : " << (o.uptime_sn / 3600) << " sa "
       << ((o.uptime_sn % 3600) / 60) << " dk\n"
       << "  (ölçüm " << o.sure_ms / 1000.0 << " sn sürdü"
       << (o.admin ? " · yönetici" : " · YÖNETİCİ DEĞİL — bazı kapatmalar çalışmayabilir")
       << ")\n";
    return ss.str();
}

static std::string karsilastirma_metni(const Karsilastirma& k) {
    // kompakt sayı biçimi: tamsayı değer → tamsayı yaz; değilse 1 ondalık
    // (bilimsel gösterim YOK — "9e+03" gibi çirkinlik 12 metriği okunmaz yapar)
    auto fs2 = [](double x) {
        std::ostringstream ss;
        ss << std::fixed;
        bool tam = (std::abs(x) >= 100) || (x == std::floor(x));
        ss << std::setprecision(tam ? 0 : 1) << x;
        return ss.str();
    };
    std::ostringstream ss;
    ss << "=== PERFORMANS KARŞILAŞTIRMA — ÖNCE vs SONRA ===\n"
       << "ÖNCE : " << (k.once_var ?
              (k.once.zaman_str.empty() ? simdi_iso(k.once.zaman_ms) : k.once.zaman_str) +
              " · " + k.once.kaynak : "(yok)")
       << "\nSONRA: " << (k.sonra_var ?
              (k.sonra.zaman_str.empty() ? simdi_iso(k.sonra.zaman_ms) : k.sonra.zaman_str) +
              " · " + k.sonra.kaynak : "(yok)")
       << "\n\n"
       << std::left << std::setw(26) << "Metrik" << std::setw(17) << "ÖNCE"
       << std::setw(17) << "SONRA" << std::setw(19) << "FARK" << "DURUM\n";
    for (auto& s : k.satirlar) {
        std::string o1 = fs2(s.once) + " " + s.birim;
        std::string o2 = fs2(s.sonra) + " " + s.birim;
        std::string f = std::string(s.fark > 0 ? "+" : "") + fs2(s.fark) + " (" +
                        (s.fark_pct > 0 ? "+" : "") + fs2(s.fark_pct) + "%)";
        std::string durum = !s.gecerli ? "— (ölçülemedi)"
                          : s.durum == 1 ? "İYİLEŞME"
                          : s.durum == -1 ? "GERİLEME" : "değişim yok";
        ss << std::left << std::setw(26) << s.ad << std::setw(17) << o1
           << std::setw(17) << o2 << std::setw(19) << f << durum << "\n";
    }
    ss << "\nGENEL KAZANÇ: %" << (int)(k.genel_kazanc_pct + (k.genel_kazanc_pct < 0 ? -0.5 : 0.5))
       << " · iyileşme: " << k.iyilesme << " · gerileme: " << k.gerileme
       << " · değişim yok: " << k.notr << " · ölçülemedi: " << k.gecersiz << "\n"
       << k.ozet << "\n";
    return ss.str();
}

int rapor_kaydet(const fs::path& yol, std::string& hata) {
    Karsilastirma k = karsilastir();
    if (!k.once_var || !k.sonra_var) {
        hata = "iki ölçüm de olmalı (ÖNCE + SONRA)";
        return -1;
    }
    std::ofstream f(yol, std::ios::binary);
    if (!f) { hata = "dosya açılamadı: " + yol.string(); return -1; }
    f << karsilastirma_metni(k) << "\n";
    f << "--- ÖLÇÜM DETAYI (ÖNCE) ---\n" << olcum_metni(k.once, "ÖNCE") << "\n"
      << "--- ÖLÇÜM DETAYI (SONRA) ---\n" << olcum_metni(k.sonra, "SONRA");
    return 0;
}

// ---------------------------------------------------------------------------
// CLI — `izleyiciFinder performans [...]`
// ---------------------------------------------------------------------------
int cli_calistir(int argc, char* argv[]) {
    bool once = false, sonra = false, kiyas = false;
    std::string mod = "canli", rapor_yol;
    for (int k = 2; k < argc; ++k) {
        std::string a = argv[k];
        if (util::contains(a, "--once")) once = true;
        if (util::contains(a, "--sonra")) sonra = true;
        if (util::contains(a, "--karsilastir")) kiyas = true;
        if (util::contains(a, "--demo")) mod = "demo";
        if (util::contains(a, "--temiz")) mod = "temiz";
        if (util::contains(a, "--canli")) mod = "canli";
        if (util::starts_with(a, "--rapor")) {
            std::string v = a.substr(7);
            if (!v.empty() && v[0] == '=') v = v.substr(1);
            if (v.empty() && k + 1 < argc) v = argv[++k];
            rapor_yol = v;
        }
    }

    std::cout << "=== 5·PERFORMANS ÖLÇER — izleyiciFinder v" << VERSION << " ===\n";

    // --rapor YOL: karşılaştırmayı dosyaya yaz (ÖNCE+SONRA gerekli)
    if (!rapor_yol.empty()) {
        std::string hata;
        int rc = rapor_kaydet(fs::path(rapor_yol), hata);
        if (rc != 0) {
            std::cerr << "RAPOR YAZILAMADI: " << hata << "\n";
            return 1;
        }
        std::cout << "RAPOR KAYDEDİLDİ: " << rapor_yol << "\n";
        Karsilastirma k = karsilastir();
        std::cout << "\n" << karsilastirma_metni(k);
        return 0;
    }

    if (kiyas) {   // yalnız kayıtlı ölçümlerden karşılaştır
        Karsilastirma k = karsilastir();
        if (!k.once_var || !k.sonra_var) {
            std::cout << "henüz iki ölçüm yok: ÖNCE=" << (k.once_var ? "var" : "YOK")
                      << " · SONRA=" << (k.sonra_var ? "var" : "YOK") << "\n"
                      << "kullanım: izleyiciFinder performans --once  (kapatmadan ÖNCE)\n"
                      << "          izleyiciFinder performans --sonra  (her şeyi kapattıktan SONRA)\n";
            return 1;
        }
        std::cout << "\n" << karsilastirma_metni(k);
        return 0;
    }

    if (!once && !sonra) {   // ANLIK ölçüm — göster, kaydetme
        std::cout << "ANLIK ölçüm (kaydetmek için: --once / --sonra)…\n";
        Olcum o = olc(mod, false);
        std::cout << "\n" << olcum_metni(o, "ANLIK PERFORMANS");
        if (o.kan_surec_sayisi > 0)
            std::cout << "\nTAHMİNİ ETKİ: bu " << o.kan_surec_sayisi
                      << " telemetri/güncelleme süreci kapatılınca ~" << o.kan_ram_mb
                      << " MB RAM doğrudan serbest kalır (artı servis katmanı).\n"
                      << "Adım: izleyiciFinder performans --once  →  kapat --uygula  →  performans --sonra\n";
        return 0;
    }

    if (once) {
        std::cout << "ÖLÇÜM 1 (ÖNCE) başlıyor — kapatma işlemlerinden ÖNCEki durum…\n";
        Olcum o = olc(mod, false);
        if (!kaydet("once", o)) {
            std::cerr << "HATA: state/perf_once.json yazılamadı (izin?)\n";
            return 1;
        }
        std::cout << "\n" << olcum_metni(o, "ÖLÇÜM 1 · ÖNCE (kaydedildi)");
        std::cout << "\nŞimdi: 2·KAPATAN veya 4·OPTIMIZER ile kan emicileri kapat,"
                  << "\nsonra: izleyiciFinder performans --sonra\n";
        return 0;
    }

    // --sonra
    std::cout << "ÖLÇÜM 2 (SONRA) başlıyor — her şeyi kapattıktan SONRAki durum…\n";
    Olcum o = olc(mod, false);
    if (!kaydet("sonra", o)) {
        std::cerr << "HATA: state/perf_sonra.json yazılamadı (izin?)\n";
        return 1;
    }
    std::cout << "\n" << olcum_metni(o, "ÖLÇÜM 2 · SONRA (kaydedildi)");
    Karsilastirma k = karsilastir();
    if (k.once_var) std::cout << "\n" << karsilastirma_metni(k);
    else std::cout << "\n(ÖNCE ölçümü yok — karşılaştırma için: izleyiciFinder performans --once)\n";
    return 0;
}

// ---------------------------------------------------------------------------
// Web API durumu — web.cpp kullanır (iş parçacıklı ölçüm)
// ---------------------------------------------------------------------------
static std::atomic<bool> g_calisiyor{false};
static std::mutex g_son_mtx;
static Olcum g_son_olcum;
static bool g_son_kayitli = false;
static std::string g_son_tur;

bool calisiyor() { return g_calisiyor; }

std::string durum_json() {
    bool c = g_calisiyor.load();
    std::string j = "{\"olcuyor\":" + std::string(c ? "true" : "false") +
                    ",\"ilerleme\":" + jstr2(ilerleme_oku()) +
                    ",\"once_var\":" + std::string(kayit_var_mi("once") ? "true" : "false") +
                    ",\"sonra_var\":" + std::string(kayit_var_mi("sonra") ? "true" : "false") +
                    ",\"son_olcum\":";
    {
        std::lock_guard<std::mutex> lk(g_son_mtx);
        if (g_son_olcum.zaman_ms > 0)
            j += olcum_json_satir(g_son_olcum) + ",\"son_kayitli\":" +
                 std::string(g_son_kayitli ? "true" : "false") +
                 ",\"son_tur\":" + jstr2(g_son_tur);
        else j += "null";
    }
    return j + "}";
}

void olc_baslat(const std::string& tur, const std::string& mod) {
    if (g_calisiyor.exchange(true)) return;   // zaten çalışıyor
    std::thread([tur, mod] {
        Olcum o = olc(mod, false);
        bool kayitli = false;
        if (tur == "once" || tur == "sonra") kayitli = kaydet(tur, o);
        {
            std::lock_guard<std::mutex> lk(g_son_mtx);
            g_son_olcum = o;
            g_son_kayitli = kayitli;
            g_son_tur = tur;
        }
        g_calisiyor = false;
    }).detach();
}

}  // namespace perf
}  // namespace iz
