// web.cpp — x12 UI: 5 MODLU web paneli sunucusu (127.0.0.1:<boş port>)
//   1 · KAN EMİCİLERİ TARAYICI  (tam tarama + katman kırılımı + paged liste)
//   2 · KAN EMİCİLERİ KAPATAN   (Optimizer/winutil tarzı seçmeli kapatma)
//   3 · CANLI İZLEME            (canli.cpp olay motoru + otomatik engelleme)
//   4 · GENİŞ OPTİMIZER          (winutil Optimizer tarzı geniş menü — 70+
//                                 ince ayar tek ekranda: kategori · önerilen ·
//                                 GERİ AL · risk · NVIDIA/Intel donanım telemetrisi)
//   5 · PERFORMANS ÖLÇER        (perf.cpp — 12 metrik ÖNCE/SONRA ölçüm +
//                                 karşılaştırma: kan emiciler ne kadara mal?)
//   + LOG: raporu/olayları kullanıcının istediği dosyaya yaz (TXT/CSV/JSON)
// Panel HTML'i iklinin İÇİNE gömülüdür (src/web_data.cpp — tools/embed_web.py);
// geliştirme kipinde web/panel.html varsa o okunur.
#include "iz.hpp"
#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define SOCKET int
#define INVALID_SOCKET (-1)
#define closesocket(s) close(s)
#endif

namespace iz {
namespace web {
namespace {

// --------------------------------------------------------------------------
// Durum — tarama önbelleği (iş parçacığı güvenli)
// --------------------------------------------------------------------------
struct Taranan {
    std::shared_ptr<find::Result> sonuc;
    std::string kaynak;
    long long sure_ms = 0;
    std::map<std::string, std::array<long, 4>> katmanlar;   // modul → [kan,sup,bil,tem]
    long hosts_boyutu = 0, port_boyutu = 0;
};

std::mutex g_mtx;
std::shared_ptr<Taranan> g_tara;
std::atomic<bool> g_tara_calisiyor{false};
std::string g_mod = "demo";
bool g_admin = false;
std::string g_repo_scanned = "211.351 repo (x9.1: tier-2 153.255 %100 + tier-3 8.253 + taze 943)";
bool g_cikis = false;

// --------------------------------------------------------------------------
// Küçük yardımcılar
// --------------------------------------------------------------------------
std::string jstr(const std::string& s) { return "\"" + Json::escape(s) + "\""; }
std::string jnum(long long n) { return std::to_string(n); }

std::string url_coz(std::string s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            char h[3] = {s[i + 1], s[i + 2], 0};
            o += static_cast<char>(strtol(h, nullptr, 16));
            i += 2;
        } else if (s[i] == '+') o += ' ';
        else o += s[i];
    }
    return o;
}

std::map<std::string, std::string> sorgu_ayristir(const std::string& q) {
    std::map<std::string, std::string> out;
    for (auto& par : util::split(q, '&')) {
        size_t es = par.find('=');
        if (es == std::string::npos) out[url_coz(par)] = "";
        else out[url_coz(par.substr(0, es))] = url_coz(par.substr(es + 1));
    }
    return out;
}

bool hukum_uygun(const Finding& f, const std::string& h) {
    if (h.empty() || h == "hepsi") return true;
    return verdict_str(f.verdict) == h;
}

void send_all(SOCKET s, const std::string& data) {
    size_t off = 0;
    while (off < data.size()) {
        int n = static_cast<int>(send(s, data.data() + off,
                                      static_cast<int>(data.size() - off), 0));
        if (n <= 0) return;
        off += static_cast<size_t>(n);
    }
}

void yanit(SOCKET c, const char* durum, const char* ctype, const std::string& body) {
    char hdr[256];
    std::snprintf(hdr, sizeof hdr,
                  "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
                  "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
                  durum, ctype, body.size());
    send_all(c, std::string(hdr) + body);
}

void yanit_json(SOCKET c, const std::string& j) { yanit(c, "200 OK", "application/json; charset=utf-8", j); }

void yanit_hata(SOCKET c, const char* kod, const std::string& mesaj) {
    yanit(c, kod, "application/json; charset=utf-8",
          "{\"ok\":false,\"hata\":" + jstr(mesaj) + "}");
}

// --------------------------------------------------------------------------
// DB özet — /api/durum için
// --------------------------------------------------------------------------
long db_toplam_giris() {
    auto& db = data::db();
    long t = 0;
    t += (long)db.services.size() + db.tasks.size() + db.registry.size() +
         db.autologgers.size() + db.drivers.size() + db.net_class.size() +
         db.appx_pkgs.size() + db.processes.size() + db.identifiers.size() +
         db.ports.size() + db.startup.size() + db.wmi.size() + db.infra.size() +
         db.firewall.size();
    if (db.domains) {
        auto say = [](const Json* a) { return a ? (long)a->arr.size() : 0L; };
        t += say(db.domains->get("ms_telemetry")) + say(db.domains->get("ncsi")) +
             say(db.domains->get("crl_ocsp")) + say(db.domains->get("update")) +
             say(db.domains->get("hosts_derived"));
        if (const Json* tp = db.domains->get("thirdparty"))
            for (auto& fam : tp->obj) t += say(fam.second.get());
    }
    if (db.svchost_groups) t += (long)db.svchost_groups->arr.size();
    if (db.msip) {   // x11: resmî MS IP aralıkları (316 CIDR) + hayati servisler
        if (const Json* a = db.msip->get("araliklar")) t += (long)a->arr.size();
        if (const Json* h = db.msip->get("hayati_servisler")) t += (long)h->arr.size();
    }
    if (db.wu_res) t += 4;   // vektörler
    return t;
}

std::string oneri_yol(bool canli_mi) {
#ifdef _WIN32
    const char* up = std::getenv("USERPROFILE");
    std::string taban = up ? up : "C:\\Users\\Public";
    return taban + (canli_mi ? "\\Desktop\\izleyici_akis.tsv"
                             : "\\Desktop\\izleyiciFinder_raporu.txt");
#else
    const char* hp = std::getenv("HOME");
    std::string taban = hp ? hp : "/tmp";
    return taban + (canli_mi ? "/izleyici_akis.tsv" : "/izleyiciFinder_raporu.txt");
#endif
}

// --------------------------------------------------------------------------
// Tarama işçisi — find::run + katman kırılımı
// --------------------------------------------------------------------------
std::string tarama_json(const std::shared_ptr<Taranan>& t, const char* durum) {
    std::string j = "{\"durum\":" + jstr(durum);
    if (!t) {
        j += ",\"kan\":0,\"sup\":0,\"bil\":0,\"tem\":0,\"skor\":0,\"toplam_bulgu\":0,"
             "\"sure_ms\":0,\"kaynak\":\"\",\"katmanlar\":{},\"hosts_boyutu\":0,\"port_boyutu\":0}";
        return j;
    }
    j += ",\"kan\":" + jnum(t->sonuc->kan_emici) +
         ",\"sup\":" + jnum(t->sonuc->supheli) +
         ",\"bil\":" + jnum(t->sonuc->bilgi) +
         ",\"tem\":" + jnum(t->sonuc->temiz) +
         ",\"skor\":" + jnum(t->sonuc->score) +
         ",\"toplam_bulgu\":" + jnum((long long)t->sonuc->findings.size()) +
         ",\"sure_ms\":" + jnum(t->sure_ms) +
         ",\"kaynak\":" + jstr(t->kaynak) + ",\"katmanlar\":{";
    bool ilk = true;
    for (auto& [mod, sy] : t->katmanlar) {
        if (!ilk) j += ",";
        ilk = false;
        j += jstr(mod) + ":{\"kan\":" + jnum(sy[0]) + ",\"sup\":" + jnum(sy[1]) +
             ",\"bil\":" + jnum(sy[2]) + ",\"tem\":" + jnum(sy[3]) + "}";
    }
    j += "},\"hosts_boyutu\":" + jnum(t->hosts_boyutu) +
         ",\"port_boyutu\":" + jnum(t->port_boyutu) + "}";
    return j;
}

void tarama_isle() {
    auto basla = std::chrono::steady_clock::now();
    std::string kaynak;
    std::shared_ptr<SystemSnapshot> snap;
    if (g_mod == "canli") {
        snap = make_live_snapshot();
        if (!snap) snap = make_demo_snapshot(true);
    } else {
        snap = make_demo_snapshot(g_mod != "temiz");
    }
    kaynak = snap->label();
    auto r = std::make_shared<find::Result>(find::run(snap));

    auto t = std::make_shared<Taranan>();
    t->sonuc = r;
    t->kaynak = kaynak;
    for (auto& f : r->findings) {
        int ix = (int)f.verdict;   // KAN_EMICI=0 SUPHELI=1 BILGI=2 TEMIZ=3
        if (ix < 0 || ix > 3) ix = 3;
        ++t->katmanlar[f.module][ix];
    }
    auto& db = data::db();
    auto say = [](const Json* a) { return a ? (long)a->arr.size() : 0L; };
    t->hosts_boyutu = say(db.domains ? db.domains->get("ms_telemetry") : nullptr) +
                      say(db.domains ? db.domains->get("hosts_derived") : nullptr);
    if (db.domains)
        if (const Json* tp = db.domains->get("thirdparty"))
            for (auto& fam : tp->obj) t->hosts_boyutu += say(fam.second.get());
    t->port_boyutu = (long)db.ports.size();
    t->sure_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::steady_clock::now() - basla).count();
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        g_tara = t;
    }
    g_tara_calisiyor = false;
}

// --------------------------------------------------------------------------
// 2. MOD — seçmeli kapatma (Optimizer/winutil tarzı)
// --------------------------------------------------------------------------
std::string kapat_isle(const Json* gov) {
    std::shared_ptr<Taranan> t;
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        t = g_tara;
    }
    if (!t) return "{\"ok\":false,\"hata\":\"önce tarama yap (1·TARAYICI)\"}";

    bool uygula = gov && gov->get_bool("uygula", false);
    (void)uygula;   // Windows'ta gerçek uygula; Linux'ta yalnızca plan gösterilir
    bool perm = gov && gov->get_bool("perm", false);
    bool hosts = gov && gov->get_bool("hosts", false);
    bool portlar = gov && gov->get_bool("portlar", false);

    std::set<std::string> moduller, ids;
    if (gov) {
        if (const Json* m = gov->get("moduller"))
            for (auto& e : m->arr)
                if (e->is_str()) {
                    std::string v = e->str;
                    if (v == "uç" || v == "hosts") hosts = true;   // uç katmanı = hosts bloğu
                    else if (v == "port") portlar = true;
                    else if (v != "uç") moduller.insert(v);
                }
        if (const Json* m = gov->get("ids"))
            for (auto& e : m->arr)
                if (e->is_str()) ids.insert(e->str);
    }

    find::Result sec;
    for (auto& f : t->sonuc->findings)
        if (moduller.count(f.module) || ids.count(f.id))
            sec.findings.push_back(f);

    auto plan = closer::build_god_plan(sec, perm, portlar, hosts);

#ifdef _WIN32
    bool gercek_uygula = uygula;
#else
    bool gercek_uygula = false;   // Linux: yalnızca plan göster
#endif
    std::vector<std::string> uygulama_log;
    int uygulanan = 0, hata = 0;
    if (gercek_uygula) {
        closer::apply(plan, false, &uygulama_log);
        for (auto& l : uygulama_log) {
            if (util::starts_with(l, "[OK ]") || util::starts_with(l, "[DRY]")) ++uygulanan;
            else if (util::starts_with(l, "[HATA")) ++hata;
        }
    }

    std::string j = "{\"ok\":true,\"plan_adim\":" + jnum((long long)plan.items.size()) +
                    ",\"uygulandi\":" + (gercek_uygula ? "true" : "false") +
                    ",\"uygulanan\":" + jnum(uygulanan) + ",\"hata\":" + jnum(hata);
#ifndef _WIN32
    j += ",\"not\":\"Linux'ta komutlar çalıştırılmaz (simülasyon önizleme) — Windows'ta yönetici olarak UYGULA gerçekleştirir\"";
#else
    j += ",\"not\":\"Windows'ta komutlar çalıştırıldı\"";
#endif
    j += ",\"plan\":[";
    for (size_t i = 0; i < plan.items.size(); ++i) {
        auto& it = plan.items[i];
        bool tamam;
        bool belli = gercek_uygula && i < uygulama_log.size();
        tamam = belli ? util::starts_with(uygulama_log[i], "[OK ]") : false;
        if (i) j += ",";
        j += "{\"tur\":" + jstr(it.kind) + ",\"komut\":" + jstr(it.cmd) +
             ",\"aciklama\":" + jstr(it.explain);
        if (belli) j += ",\"tamam\":" + std::string(tamam ? "true" : "false");
        j += "}";
    }
    j += "]}";
    return j;
}

// --------------------------------------------------------------------------
// Canlı olay JSON'ı
// --------------------------------------------------------------------------
std::string olay_json(const canli::Event& e) {
    return "{\"id\":" + jnum(e.id) + ",\"saat\":" + jstr(e.saat) +
           ",\"tur\":" + jstr(e.tur) + ",\"surec\":" + jstr(e.surec) +
           ",\"hedef\":" + jstr(e.hedef) + ",\"sinif\":" + jstr(e.sinif) +
           ",\"hukum\":" + jstr(e.hukum) + ",\"neden\":" + jstr(e.neden) +
           ",\"aksiyon\":" + jstr(e.aksiyon) + "}";
}

// --------------------------------------------------------------------------
// İstek yönlendirme
// --------------------------------------------------------------------------
bool istek_isle(SOCKET c, const std::string& metod, const std::string& tam_yol,
                const std::string& govde) {
    std::string yol = tam_yol;
    std::string sorgu;
    size_t es = yol.find('?');
    if (es != std::string::npos) {
        sorgu = yol.substr(es + 1);
        yol = yol.substr(0, es);
    }
    auto P = sorgu_ayristir(sorgu);
    JsonPtr gov = metod == "POST" ? json_parse(govde) : nullptr;

    // ---------- panel ----------
    if (yol == "/" || yol == "/index.html" || yol == "/panel.html") {
        std::string panel;
        {   // geliştirme kipi: dosya varsa dosyayı göster
            std::ifstream f(fs::path("web") / "panel.html", std::ios::binary);
            if (f) { std::stringstream ss; ss << f.rdbuf(); panel = ss.str(); }
        }
        if (panel.empty()) panel = data::EMBEDDED_PANEL_HTML();
        yanit(c, "200 OK", "text/html; charset=utf-8", panel);
        return true;
    }

    if (!util::starts_with(yol, "/api")) return false;

    // ---------- durum ----------
    if (yol == "/api/durum") {
        std::string j = "{\"surum\":" + jstr(VERSION) + ",\"kod_ad\":" + jstr(CODENAME) +
                        ",\"admin\":" + std::string(g_admin ? "true" : "false") +
                        ",\"mod\":" + jstr(g_mod == "canli" ? "canlı (Windows)" :
                                           g_mod == "temiz" ? "demo — temiz (GOD sonrası)"
                                                            : "demo — vanilla (kan emiciler açık)") +
                        ",\"db_toplam\":" + jnum(db_toplam_giris()) +
                        ",\"repo_scanned\":" + jstr(g_repo_scanned) +
                        ",\"varsayilan_mod\":" + jstr(
#ifdef _WIN32
                            "canli"
#else
                            "demo"
#endif
                        ) +
                        ",\"uygun_modlar\":["
#ifdef _WIN32
                        "\"canli\","
#endif
                        "\"demo\",\"temiz\"]" +
                        std::string(",\"oneri_yol\":") + jstr(oneri_yol(false)) +
                        ",\"oneri_yol_canli\":" + jstr(oneri_yol(true)) +
                        ",\"canli\":{\"calisiyor\":" +
                        (canli::calisiyor() ? "true" : "false") +
                        ",\"otomatik\":" + (canli::otomatik_mi() ? "true" : "false") +
                        ",\"toplam\":" + jnum(canli::sayac()) +
                        ",\"kan\":" + jnum(canli::kan_sayisi()) +
                        ",\"engellenen\":" + jnum(canli::engellenen_sayisi()) + "}" +
                        // x11 MS-IP AKILLI durumu — resmî MS aralıkları + hayati koruma
                        std::string(",\"msip\":{") +
                        "\"gomulu\":" + std::to_string(msip::aralik_sayilari().first) +
                        ",\"taze\":" + std::to_string(msip::aralik_sayilari().second) +
                        ",\"taze_tarih\":" + jstr(msip::dosya_tarihi()) +
                        ",\"ozet\":" + jstr(msip::durum_ozeti()) + "}}";
        yanit_json(c, j);
        return true;
    }

    // ---------- 1. MOD: tarama ----------
    if (yol == "/api/tara") {
        if (metod == "POST") {
            if (g_tara_calisiyor) {
                yanit_hata(c, "409 Conflict", "tarama zaten çalışıyor");
                return true;
            }
            if (gov && gov->get_str("mod").size())
                g_mod = gov->get_str("mod");
            g_tara_calisiyor = true;
            std::thread(tarama_isle).detach();
            yanit_json(c, "{\"ok\":true,\"durum\":\"başladı\"}");
            return true;
        }
        if (g_tara_calisiyor) {
            yanit_json(c, tarama_json(nullptr, "calisiyor"));
            return true;
        }
        std::shared_ptr<Taranan> t;
        {
            std::lock_guard<std::mutex> lk(g_mtx);
            t = g_tara;
        }
        yanit_json(c, tarama_json(t, t ? "hazir" : "bos"));
        return true;
    }

    if (yol == "/api/liste") {
        std::shared_ptr<Taranan> t;
        {
            std::lock_guard<std::mutex> lk(g_mtx);
            t = g_tara;
        }
        if (!t) {
            yanit_hata(c, "404 Not Found", "önce tarama yap");
            return true;
        }
        std::string modul = P.count("modul") ? P["modul"] : "";
        std::string hukum = P.count("hukum") ? P["hukum"] : "hepsi";
        std::string ara = P.count("ara") ? util::lower(P["ara"]) : "";
        long sayfa = P.count("sayfa") ? atol(P["sayfa"].c_str()) : 0;
        long adet = P.count("adet") ? atol(P["adet"].c_str()) : 50;
        if (adet < 1) adet = 50;
        if (adet > 200) adet = 200;
        if (sayfa < 0) sayfa = 0;

        std::vector<const Finding*> eslesen;
        for (auto& f : t->sonuc->findings) {
            if (!modul.empty() && f.module != modul) continue;
            if (!hukum_uygun(f, hukum)) continue;
            if (!ara.empty() && !util::contains(util::lower(f.id + " " + f.title), ara)) continue;
            eslesen.push_back(&f);
        }
        long toplam = (long)eslesen.size();
        long ilk = sayfa * adet;
        std::string j = "{\"toplam\":" + jnum(toplam) + ",\"maddeler\":[";
        bool ilkMadde = true;
        for (long i = ilk; i < (long)eslesen.size() && i < ilk + adet; ++i) {
            const Finding& f = *eslesen[i];
            if (!ilkMadde) j += ",";
            ilkMadde = false;
            j += "{\"id\":" + jstr(f.id) + ",\"modul\":" + jstr(f.module) +
                 ",\"baslik\":" + jstr(f.title) + ",\"hukum\":" + jstr(verdict_str(f.verdict)) +
                 ",\"onem\":" + jnum(f.severity) + ",\"detay\":" + jstr(f.detail) +
                 ",\"neden\":" + jstr(f.why) + ",\"kapat\":" + jstr(f.fix) + "}";
        }
        yanit_json(c, j + "]}");
        return true;
    }

    // ---------- 1. MOD: log kaydet ----------
    if (yol == "/api/kaydet" && metod == "POST") {
        if (!gov) { yanit_hata(c, "400 Bad Request", "geçersiz gövde"); return true; }
        std::shared_ptr<Taranan> t;
        {
            std::lock_guard<std::mutex> lk(g_mtx);
            t = g_tara;
        }
        if (!t) { yanit_hata(c, "404 Not Found", "önce tarama yap"); return true; }
        auto [ok, satir, boyut, mesaj] = report::save_log(*t->sonuc, gov->get_str("yol"),
                                                          gov->get_str("bicim", "txt"));
        std::string j = "{\"ok\":" + std::string(ok ? "true" : "false") +
                        ",\"yol\":" + jstr(gov->get_str("yol")) +
                        ",\"satir\":" + jnum(satir) + ",\"boyut\":" + jnum(boyut);
        if (ok) j += "}";
        else j += ",\"hata\":" + jstr(mesaj) + "}";
        yanit_json(c, j);
        return true;
    }

    if (yol == "/api/indir") {
        std::shared_ptr<Taranan> t;
        {
            std::lock_guard<std::mutex> lk(g_mtx);
            t = g_tara;
        }
        if (!t) { yanit_hata(c, "404 Not Found", "önce tarama yap"); return true; }
        std::string bicim = P.count("bicim") ? P["bicim"] : "txt";
        // parça parça akıt (1M+ satır — bellek şişmesin)
        char hdr[256];
        std::snprintf(hdr, sizeof hdr,
                      "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n"
                      "Content-Disposition: attachment; filename=\"izleyiciFinder_raporu.%s\"\r\n"
                      "Transfer-Encoding: chunked\r\nConnection: close\r\n\r\n",
                      bicim.c_str());
        send_all(c, hdr);
        auto yaz = [&](const std::string& parca) {
            char ch[32];
            std::snprintf(ch, sizeof ch, "%zx\r\n", parca.size());
            send_all(c, std::string(ch) + parca + "\r\n");
        };
        long satir = report::save_log_akis(*t->sonuc, bicim, yaz);
        char ch[32];
        std::snprintf(ch, sizeof ch, "0\r\n\r\n");
        send_all(c, ch);
        (void)satir;
        return true;
    }

    // ---------- 2. MOD: seçmeli kapatma ----------
    if (yol == "/api/kapat" && metod == "POST") {
        yanit_json(c, kapat_isle(gov.get()));
        return true;
    }

    // ---------- 4. MOD: GENİŞ OPTİMIZER ----------
    if (yol == "/api/optimizer") {
        // ?mod= ile demo/temiz önizleme (yoksa panel modu)
        std::string mod = P.count("mod") ? P["mod"] : g_mod;
        if (mod != "canli" && mod != "demo" && mod != "temiz") mod = "demo";
#ifndef _WIN32
        if (mod == "canli") mod = "demo";   // Linux'ta canlı toplama yok
#endif
        yanit_json(c, optimizer::api_json_durum(mod));
        return true;
    }
    if (yol == "/api/optimizer/uygula" && metod == "POST") {
        std::set<std::string> ids;
        bool uygula_ = false, geri_al = false;
        if (gov) {
            uygula_ = gov->get_bool("uygula", false);
            geri_al = gov->get_bool("geri_al", false);
            if (const Json* m = gov->get("ids"))
                for (auto& e : m->arr)
                    if (e->is_str()) ids.insert(e->str);
        }
        if (ids.empty()) {
            yanit_hata(c, "400 Bad Request", "seçilen tweak yok");
            return true;
        }
        auto s = optimizer::api_uygula(ids, uygula_, geri_al);
        yanit_json(c, s.json);
        return true;
    }

    // ---------- 3. MOD: canlı izleme ----------
    if (yol == "/api/canli/basla" && metod == "POST") {
        int sn = gov ? (int)gov->get_num("sn", 5) : 5;
        canli::basla(sn);
        yanit_json(c, "{\"ok\":true}");
        return true;
    }
    if (yol == "/api/canli/durdur") {
        canli::durdur();
        yanit_json(c, "{\"ok\":true}");
        return true;
    }
    if (yol == "/api/canli/otomatik" && metod == "POST") {
        canli::otomatik_engelle(gov && gov->get_bool("on", true));
        yanit_json(c, "{\"ok\":true,\"otomatik\":" +
                      std::string(canli::otomatik_mi() ? "true" : "false") + "}");
        return true;
    }
    if (yol == "/api/canli/olaylar") {
        long son = P.count("son") ? atol(P["son"].c_str()) : 0;
        auto olaylar = canli::olaylar(son, 100);
        std::string j = "{\"calisiyor\":" + std::string(canli::calisiyor() ? "true" : "false") +
                        ",\"otomatik\":" + std::string(canli::otomatik_mi() ? "true" : "false") +
                        ",\"toplam\":" + jnum(canli::sayac()) +
                        ",\"kan\":" + jnum(canli::kan_sayisi()) +
                        ",\"engellenen\":" + jnum(canli::engellenen_sayisi()) +
                        ",\"bilgi\":" + jnum(canli::bilgi_sayisi()) +
                        ",\"guncelleme\":" + jnum(canli::guncelleme_sayisi()) +   // x11 radar sayacı
                        ",\"olaylar\":[";
        for (size_t i = 0; i < olaylar.size(); ++i) {
            if (i) j += ",";
            j += olay_json(olaylar[i]);
        }
        yanit_json(c, j + "]}");
        return true;
    }

    // x11: GÜNCELLEME RADARI — "şu an browser/uygulama/servis/zamanlayıcı/
    // windows update güncelleme yapıyor mu?" (canlı anlık görüntüden)
    if (yol == "/api/canli/guncelleme") {
        auto satirlar = canli::guncelleme_durumu();
#ifdef _WIN32
        std::string kaynak = "canlı (Windows)";
#else
        std::string kaynak = "demo";
#endif
        std::string j = "{\"kaynak\":" + jstr(kaynak) + ",\"satirlar\":[";
        for (size_t i = 0; i < satirlar.size(); ++i) {
            auto& g = satirlar[i];
            if (i) j += ",";
            j += "{\"kategori\":" + jstr(g.kategori) + ",\"oge\":" + jstr(g.oge) +
                 ",\"durum\":" + jstr(g.durum) + ",\"hukum\":" + jstr(g.hukum) +
                 ",\"neden\":" + jstr(g.neden) + "}";
        }
        j += "],\"aciklama\":" + jstr(
            "Tarayıcı/uygulama/servis/otomatik zamanlayıcı/Windows Update güncelleme "
            "durumu — canlı sistemden: ÇALIŞIYOR = izinsiz güncelleme kanalı açık "
            "(KAN EMİCİ), KAPATILMIŞ = izleyiciFinder kilidi yerinde") + "}";
        yanit_json(c, j);
        return true;
    }
    if (yol == "/api/canli/kaydet" && metod == "POST") {
        if (!gov) { yanit_hata(c, "400 Bad Request", "geçersiz gövde"); return true; }
        int n = canli::kaydet(gov->get_str("yol"), gov->get_str("bicim", "tsv"));
        std::string j = "{\"ok\":" + std::string(n >= 0 ? "true" : "false") +
                        ",\"yol\":" + jstr(gov->get_str("yol")) + ",\"satir\":" + jnum(n);
        if (n >= 0) j += "}";
        else j += ",\"hata\":\"dosya yazılamadı (yol/izin?)\"}";
        yanit_json(c, j);
        return true;
    }

    // ---------- 5. MOD: PERFORMANS ÖLÇER (x14) ----------
    if (yol == "/api/perf/durum") {
        yanit_json(c, perf::durum_json());
        return true;
    }
    if (yol == "/api/perf/olc") {
        if (metod == "POST") {
            if (perf::calisiyor()) {
                yanit_hata(c, "409 Conflict", "ölçüm zaten çalışıyor — bitmesini bekle");
                return true;
            }
            std::string tur = gov ? gov->get_str("tur", "anlik") : "anlik";
            std::string mod = gov ? gov->get_str("mod", g_mod) : g_mod;
            if (tur != "anlik" && tur != "once" && tur != "sonra") tur = "anlik";
            if (mod != "canli" && mod != "demo" && mod != "temiz") mod = "demo";
#ifndef _WIN32
            if (mod == "canli") mod = "demo";   // Linux'ta canlı toplama yok
#endif
            perf::olc_baslat(tur, mod);
            yanit_json(c, "{\"ok\":true,\"tur\":" + jstr(tur) + ",\"mod\":" + jstr(mod) +
                             ",\"kayit\":" + std::string(tur != "anlik" ? "true" : "false") + "}");
            return true;
        }
        yanit_json(c, perf::durum_json());
        return true;
    }
    if (yol == "/api/perf/karsilastir") {
        yanit_json(c, perf::karsilastirma_json());
        return true;
    }
    if (yol == "/api/perf/sifirla" && metod == "POST") {
        bool ok = perf::sifirla();
        yanit_json(c, "{\"ok\":" + std::string(ok ? "true" : "false") +
                      ",\"mesaj\":" + jstr(ok ? "ÖNCE ve SONRA kayıtları silindi — yeni ölçüme hazır"
                                             : "silinecek kayıt yoktu (zaten temiz)") + "}");
        return true;
    }
    if (yol == "/api/perf/rapor") {
        // TXT rapor indir — ÖNCE + SONRA ikisi de gerekli
        std::string hata;
        fs::path ryol = fs::path("state") / "rapor_performans.txt";
        if (perf::rapor_kaydet(ryol, hata) != 0) {
            yanit_hata(c, "404 Not Found", hata.empty() ? "iki ölçüm de olmalı (ÖNCE + SONRA)" : hata);
            return true;
        }
        std::ifstream f(ryol, std::ios::binary);
        std::stringstream ss; ss << f.rdbuf();
        char hdr[256];
        std::snprintf(hdr, sizeof hdr,
                      "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n"
                      "Content-Disposition: attachment; filename=\"izleyiciFinder_performans.txt\"\r\n"
                      "Connection: close\r\n\r\n");
        send_all(c, hdr);
        send_all(c, ss.str());
        return true;
    }

    yanit_hata(c, "404 Not Found", "bilinmeyen uç nokta: " + yol);
    return true;
}

// --------------------------------------------------------------------------
// Bağlantı okuma — başlık + gövde (Content-Length)
// --------------------------------------------------------------------------
void baglanti_isle(SOCKET c) {
    std::string ham;
    char buf[8192];
    size_t govde_bas = 0;
    long uzunluk = 0;
    // başlıkları topla
    while (true) {
        int n = recv(c, buf, sizeof buf - 1, 0);
        if (n <= 0) return;
        ham.append(buf, static_cast<size_t>(n));
        size_t sb = ham.find("\r\n\r\n");
        if (sb != std::string::npos) {
            govde_bas = sb + 4;
            // Content-Length
            std::string kafa = util::lower(ham.substr(0, sb));
            size_t cl = kafa.find("content-length:");
            if (cl != std::string::npos)
                uzunluk = atol(kafa.c_str() + cl + 15);
            break;
        }
        if (ham.size() > 64 * 1024) return;
    }
    while ((long)ham.size() - (long)govde_bas < uzunluk) {
        int n = recv(c, buf, sizeof buf - 1, 0);
        if (n <= 0) break;
        ham.append(buf, static_cast<size_t>(n));
        if (ham.size() > 8 * 1024 * 1024) break;
    }
    std::string satir1 = ham.substr(0, ham.find("\r\n"));
    std::string metod, tam_yol;
    size_t b1 = satir1.find(' ');
    if (b1 != std::string::npos) {
        metod = satir1.substr(0, b1);
        size_t b2 = satir1.find(' ', b1 + 1);
        tam_yol = satir1.substr(b1 + 1, b2 == std::string::npos ? std::string::npos : b2 - b1 - 1);
    }
    std::string govde = ham.size() > govde_bas ? ham.substr(govde_bas) : "";
    if (metod != "GET" && metod != "POST") {
        yanit_hata(c, "405 Method Not Allowed", "yalnızca GET/POST");
        return;
    }
    if (!istek_isle(c, metod, tam_yol, govde))
        yanit_hata(c, "404 Not Found", "uç nokta yok");
}

}  // namespace

// --------------------------------------------------------------------------
// serve — panel sunucusu (mod: canli|demo|temiz — tarama işçisi bunu kullanır)
// --------------------------------------------------------------------------
int serve(int port, const std::string& mod) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup hatası\n";
        return 1;
    }
#endif
    g_mod = mod == "canli" || mod == "temiz" ? mod : "demo";

    // admin durumu + repo sayısı (bir kez)
    {
        auto snap = g_mod == "canli" ? make_live_snapshot() : make_demo_snapshot(g_mod != "temiz");
        if (!snap) snap = make_demo_snapshot(true);
        g_admin = snap->is_admin();
        // VETERAN: önce gömülü DB _meta (ikili self-contained), sonra state dosyası
        if (auto& root = data::db().root) {
            if (const Json* meta = root->get("_meta")) {
                std::string t = meta->get_str("scanned_text");
                if (!t.empty()) g_repo_scanned = t;
            }
        }
        std::ifstream tf(fs::path("state") / "toplam_repo.txt");
        std::string tSatir;
        if (tf && std::getline(tf, tSatir)) {
            util::trim(tSatir);
            if (!tSatir.empty()) g_repo_scanned = tSatir;
        } else {
            std::ifstream df(fs::path("state") / "done.txt");
            if (df) {
                long n = 0;
                std::string l;
                while (std::getline(df, l)) ++n;
                if (n > 1000) g_repo_scanned = std::to_string(n) + " repo";
            }
        }
    }

    SOCKET srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) { std::cerr << "soket hatası\n"; return 1; }
#ifdef _WIN32
    BOOL reuse = TRUE;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof reuse);
#else
    int reuse = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
#endif
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(static_cast<unsigned short>(port));
    if (bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0) {
        std::cerr << "bind hatası (port " << port << ")\n";
        closesocket(srv);
        return 1;
    }
    if (listen(srv, 8) != 0) { std::cerr << "listen hatası\n"; closesocket(srv); return 1; }
    sockaddr_in got{};
    socklen_t glen = sizeof got;
    getsockname(srv, reinterpret_cast<sockaddr*>(&got), &glen);
    int gercek_port = ntohs(got.sin_port);

    std::cout << "\nizleyiciFinder — 4 MODLU WEB PANELİ (v" << VERSION << " · " << CODENAME << ")\n"
              << "┌────────────────────────────────────────────────────────────────┐\n"
              << "│  http://127.0.0.1:" << gercek_port << "/" << (gercek_port < 10000 ? " " : "") << "                                  │\n"
              << "├────────────────────────────────────────────────────────────────┤\n"
              << "│  1 · KAN EMİCİLERİ TARAYICI   — tam tarama + log kaydetme (TXT/ │\n"
              << "│      CSV/JSON — istediğin yola) + tarayıcıya indir            │\n"
              << "│  2 · KAN EMİCİLERİ KAPATAN    — seçerek kapat (Optimizer/winutil)│\n"
              << "│  3 · CANLI İZLEME             — TCP/görev/güncelleme/süreç     │\n"
              << "│      yakala + otomatik engelle (iznin dışında her şey)         │\n"
              << "│  4 · GENİŞ OPTİMIZER          — 70+ ince ayar tek ekranda      │\n"
              << "│      (kategori · önerilen · geri al · NVIDIA/Intel sürücü)     │\n"
              << "└────────────────────────────────────────────────────────────────┘\n"
              << "mod: " << g_mod << " · " << db_toplam_giris() << " bilgi bankası · "
              << g_repo_scanned << "\n"
              << "(Ctrl+C ile durdur)\n" << std::flush;

#ifdef _WIN32
    // VETERAN: panel açılır açılmaz varsayılan tarayıcıda aç (çift tıklama UX'i)
    std::system(("start \"\" http://127.0.0.1:" + std::to_string(gercek_port) + "/").c_str());
#endif

    while (!g_cikis) {
        SOCKET c = accept(srv, nullptr, nullptr);
        if (c == INVALID_SOCKET) continue;
        baglanti_isle(c);
        closesocket(c);
    }
    canli::kapat();
    closesocket(srv);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

}  // namespace web
}  // namespace iz
