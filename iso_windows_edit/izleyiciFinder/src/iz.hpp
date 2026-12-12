// iz.hpp — izleyiciFinder ortak başlığı
// CANLI Windows'taki (ISO'suz) tüm telemetri/kan emicileri BUL + KAPAT motoru
// GOD SSS TIER · VETERAN — v1.1.0 (3 MODLU UI: tarayıcı · kapatan · canlı izleme)
// Kaynak bilgi bankası: 211.351 repo taraması (x9.1 birleşik) + elle küreleme (izleyici_db.json)
#pragma once

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace fs = std::filesystem;

namespace iz {

inline const char* VERSION = "1.5.1";
inline const char* CODENAME = "GOD SSS TIER · VETERAN · x15 KRİTİK KALKAN (0xEF koruması)";

// ---------------------------------------------------------------------------
// Minik JSON (IWX motoruyla aynı yaklaşım — tek ikili, bağımlılıksız)
// ---------------------------------------------------------------------------
struct Json;
using JsonPtr = std::shared_ptr<Json>;

struct Json {
    enum class Type { Null, Bool, Num, Str, Arr, Obj } type = Type::Null;
    bool b = false;
    double num = 0;
    std::string str;
    std::vector<JsonPtr> arr;
    std::vector<std::pair<std::string, JsonPtr>> obj;

    bool is_null() const { return type == Type::Null; }
    bool is_str() const { return type == Type::Str; }
    bool is_num() const { return type == Type::Num; }
    bool is_arr() const { return type == Type::Arr; }
    bool is_obj() const { return type == Type::Obj; }

    const Json* get(const std::string& key) const {
        for (auto& [k, v] : obj) if (k == key) return v.get();
        return nullptr;
    }
    std::string get_str(const std::string& key, const std::string& def = "") const {
        const Json* j = get(key); return (j && j->is_str()) ? j->str : def;
    }
    double get_num(const std::string& key, double def = 0) const {
        const Json* j = get(key); return (j && j->is_num()) ? j->num : def;
    }
    long get_long(const std::string& key, long def = 0) const {
        return static_cast<long>(get_num(key, static_cast<double>(def)));
    }
    // x4: 'good' alanı DB'de dizge ("0") ya da sayı (0) olabilir — ikisini de
    // çözümleyen tip-polimorf okuyucu (demo tersleme + karşılaştırma bunu kullanır)
    long get_long_any(const std::string& key, long def = 0) const {
        const Json* j = get(key);
        if (!j) return def;
        if (j->is_num()) return static_cast<long>(j->num);
        if (j->is_str()) {
            try { return std::stol(j->str); } catch (...) { return def; }
        }
        return def;
    }
    bool get_bool(const std::string& key, bool def = false) const {
        const Json* j = get(key);
        if (!j) return def;
        if (j->type == Type::Bool) return j->b;        // JSON true/false
        if (j->is_num()) return j->num != 0;           // 1/0
        if (j->is_str()) return j->str == "true" || j->str == "1";
        return def;
    }
    std::vector<std::string> get_str_list(const std::string& key) const {
        std::vector<std::string> out;
        const Json* j = get(key);
        if (j && j->is_arr())
            for (auto& e : j->arr) if (e->is_str()) out.push_back(e->str);
        return out;
    }
    static std::string escape(const std::string& s) {
        std::string o;
        for (char c : s) {
            switch (c) {
                case '"': o += "\\\""; break;
                case '\\': o += "\\\\"; break;
                case '\n': o += "\\n"; break;
                case '\r': o += "\\r"; break;
                case '\t': o += "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        char buf[8]; std::snprintf(buf, sizeof buf, "\\u%04x", c);
                        o += buf;
                    } else o += c;
            }
        }
        return o;
    }
    std::string dump(int indent = 0) const {
        std::string pad(indent * 2, ' '), pad2((indent + 1) * 2, ' ');
        switch (type) {
            case Type::Null: return "null";
            case Type::Bool: return b ? "true" : "false";
            case Type::Num: {
                char buf[32]; std::snprintf(buf, sizeof buf, "%g", num);
                return buf;
            }
            case Type::Str: return "\"" + escape(str) + "\"";
            case Type::Arr: {
                std::string o = "[";
                for (size_t i = 0; i < arr.size(); ++i) {
                    if (i) o += ",";
                    if (indent) o += "\n" + pad2;
                    o += arr[i]->dump(indent + 1);
                }
                if (indent && !arr.empty()) o += "\n" + pad;
                return o + "]";
            }
            case Type::Obj: {
                std::string o = "{";
                for (size_t i = 0; i < obj.size(); ++i) {
                    if (i) o += ",";
                    if (indent) o += "\n" + pad2;
                    o += "\"" + escape(obj[i].first) + "\": " + obj[i].second->dump(indent + 1);
                }
                if (indent && !obj.empty()) o += "\n" + pad;
                return o + "}";
            }
        }
        return "null";
    }
};

JsonPtr json_parse(const std::string& text);
inline JsonPtr json_load(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return nullptr;
    std::stringstream ss; ss << f.rdbuf();
    return json_parse(ss.str());
}

// ---------------------------------------------------------------------------
// Yardımcılar
// ---------------------------------------------------------------------------
namespace util {
inline bool starts_with(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && 0 == s.compare(0, p.size(), p);
}
inline bool ends_with(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && 0 == s.compare(s.size() - p.size(), p.size(), p);
}
inline bool contains(const std::string& s, const std::string& p) {
    return s.find(p) != std::string::npos;
}
inline std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(::tolower(static_cast<unsigned char>(c)));
    return s;
}
inline bool iequals(const std::string& a, const std::string& b) {
    return lower(a) == lower(b);
}
inline std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == d) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
}  // namespace util

// ---------------------------------------------------------------------------
// Veri modeli — bulgular
// ---------------------------------------------------------------------------
enum class Verdict { KAN_EMICI, SUPHELI, BILGI, TEMIZ };

inline const char* verdict_str(Verdict v) {
    switch (v) {
        case Verdict::KAN_EMICI: return "KAN EMİCİ";
        case Verdict::SUPHELI:   return "ŞÜPHELİ";
        case Verdict::BILGI:     return "BİLGİ";
        default:                 return "TEMİZ";
    }
}

struct Finding {
    std::string module;      // servis | görev | reg | etw | driver | ağ | wu | üçüncü parti
    std::string id;          // benzersiz kimlik (örn. svc:DiagTrack)
    std::string title;
    Verdict verdict = Verdict::TEMIZ;
    int severity = 0;        // 0-10
    std::string detail;      // ne görüldü
    std::string why;         // neden riskli (yöntemler.md referansı)
    std::string fix;         // kapatma komutu (GOD SSS TIER motoru bunları toplar)
    std::string source;      // bilgi bankası kaynağı
};

// ---------------------------------------------------------------------------
// Sistem anlık görüntüsü soyutlaması — izleyiciFinder'ın gözleri
// Windows: gerçek API'ler; Linux geliştirme: demo (mock) verisi
// ---------------------------------------------------------------------------
struct ServiceSnapshot {
    std::string name;        // servis adı (DiagTrack)
    std::string display;
    long start = -1;         // 2=auto 3=demand 4=disabled
    bool running = false;
    std::string svchost_group;  // varsa -k grubu
    std::string image;       // çalıştırılabilir
};

struct TaskSnapshot {
    std::string path;        // \Microsoft\Windows\...\Görev
    bool enabled = true;
    std::string last_run, next_run;
    std::string state;
};

struct RegSnapshot {
    std::string hive, path, value;
    long data = 0;
    std::string sdata;
    bool exists = false;
};

struct DriverSnapshot {
    std::string name;        // nvlddmkm.sys
    std::string display;
    std::string type;        // kernel / fs / user
    bool running = false;
};

struct EtwSnapshot {
    std::string name;        // oturum adı
    bool active = false;
    bool autolog_start = false;  // registry Start=1
};

struct ConnSnapshot {
    long pid = 0;
    std::string process;     // svchost.exe ise grup bilgisi eklenir
    std::string svchost_services;  // "DiagTrack,UsoSvc" — tasklist /svc atfı
    std::string remote;      // ip:port
    std::string host_hint;   // reverse-DNS/host eşleşmesi (varsa)
    std::string proto;
    std::string state;
};

struct AppxSnapshot {
    std::string name;        // Microsoft.BingWeather
    std::string full;        // PackageFullName (versiyonlu)
    bool provisioned = false; // kurulum görüntüsünde önceden sağlanmış
};

// x5: başlangıç girişi — Run/RunOnce anahtarı değeri veya başlangıç klasörü dosyası
struct StartupSnapshot {
    std::string hive, path, value, data;   // data = komut satırı / hedef (klasörde: dosya adı)
};

// x5: WMI kalıcı olay aboneliği (root\subscription)
struct WmiSnapshot {
    std::string cls, name;   // cls = sınıf adı, name = abonelik adı
};

// x6: ALTYAPI katmanı — 7 ailenin tek anlık görüntüsü:
//   yakalama (paket yakalama altyapısı — wireshark sınıfı)
//   minifilter (kernel dosya/ağ filtreleri) · mdm (kurumsal kayıt)
//   lsp (DLL enjeksiyon kanalları) · dns (NRPT/DoH/WPAD)
//   olay (WEC/Sysmon) · sertifika (MITM kökleri)
struct InfraSnapshot {
    std::string kind;    // yakalama | minifilter | mdm | lsp | dns | olay | sertifika
    std::string id;      // db girişiyle eşleşir (cap_npcap, mini_wdfilter, mdm_enroll...)
    std::string state;   // kurulu | aktif | açık | kapalı | yok | iyi | fazlası | enjekte
    std::string extra;   // ek bilgi (kural sayısı, CA adı, fazla paket adı...)
};

struct WuState {
    bool wuauserv_disabled = false, wuauserv_running = false;
    bool waasmedic_disabled = false, waasmedic_running = false;
    bool uso_disabled = false, uso_running = false;
    bool dosvc_disabled = false, dosvc_running = false;
    bool bits_disabled = false, bits_running = false;
    long noautoupdate = -1, dodownload_mode = -1, allow_telemetry = -1;
    bool medic_can_heal = true;   // ACL kilidi yoksa true
    int reopen_risk = 0;          // 0-10
};

class SystemSnapshot {
public:
    virtual ~SystemSnapshot() = default;
    virtual std::string label() const = 0;   // "canlı (Windows)" | "demo"
    virtual std::vector<ServiceSnapshot> services() const = 0;
    virtual std::vector<TaskSnapshot> tasks() const = 0;
    virtual std::vector<RegSnapshot> registry_scan(const std::vector<RegSnapshot>& probes) const = 0;
    virtual std::vector<DriverSnapshot> drivers() const = 0;
    virtual std::vector<EtwSnapshot> etw_sessions() const = 0;
    virtual std::vector<ConnSnapshot> connections() const = 0;
    virtual std::vector<AppxSnapshot> appx() const = 0;
    virtual WuState wu_state() const = 0;
    virtual std::vector<StartupSnapshot> startup_entries() const = 0;   // x5: başlangıç katmanı
    virtual std::vector<WmiSnapshot> wmi_subscriptions() const = 0;     // x5: gizli abonelik kanalı
    virtual std::vector<InfraSnapshot> infra_scan() const = 0;          // x6: 7 altyapı ailesi
    virtual std::vector<std::string> processes() const = 0;   // x10.1 VETERAN: çalışan süreç adları
    virtual bool is_admin() const = 0;
};

// ---------------------------------------------------------------------------
// Modül API'leri (iz.cpp'ler)
// ---------------------------------------------------------------------------
namespace data {
// web_data.cpp'de tanımlı (üretilecek — tools/embed_web.py):
extern const char* EMBEDDED_PANEL_HTML();

struct Db {
    JsonPtr root;
    std::vector<JsonPtr> services, tasks, registry, autologgers, drivers, net_class;
    std::vector<JsonPtr> appx_pkgs, processes;   // derin analiz girişleri
    std::vector<JsonPtr> identifiers, ports;     // x4: GDID/kimlik bankası + port bankası
    std::vector<JsonPtr> startup, wmi;           // x5: başlangıç + WMI abonelik katmanı
    std::vector<JsonPtr> infra;                  // x6: altyapı katmanı (7 aile)
    JsonPtr domains, wu_res, thirdparty, svchost_groups;
    std::vector<JsonPtr> firewall;              // x8: giden ikili engelleri (kernel/WFP)
    JsonPtr msip;                              // x11: resmî MS IP aralıkları + hayati servisler
    std::string error;
    bool load(const fs::path& json_path);   // gömülü dizge veya dosya
};
const Db& db();
}  // namespace data

namespace find {
struct Result {
    std::vector<Finding> findings;
    int kan_emici = 0, supheli = 0, bilgi = 0, temiz = 0;
    int score = 0;   // 0-100 (100 = tüm kan emiciler kapalı)
};
Result run(const std::shared_ptr<SystemSnapshot>& snap);
}

namespace closer {
// plan üret (komut listesi) — uygula modunda admin haklarıyla çalıştırır
struct PlanItem {
    std::string kind;     // sc | schtasks | reg | etw | hosts | watchdog | note
    std::string cmd;      // çalıştırılacak/önerilen komut
    std::string explain;
    bool risky = false;   // kullanıcı onayı ister
};
struct Plan {
    std::vector<PlanItem> items;
    int count() const { return static_cast<int>(items.size()); }
};
// x10: with_ports/with_hosts — seçmeli kapatmada DB geneli adımları (ports/hosts)
// dışarıda bırakabilmek için (varsayılan=true eski davranış)
Plan build_god_plan(const find::Result& result, bool permanent,
                    bool with_ports = true, bool with_hosts = true);
int apply(const Plan& plan, bool dry_run,
          std::vector<std::string>* log_out = nullptr);
int install_watchdog();
}

namespace report {
int console(const find::Result& r, const std::string& mode);
bool write_all(const find::Result& r, const closer::Plan& plan,
               const fs::path& outdir);
// x10 LOG: bulgu listesini kullanıcı seçimi dosyaya/karakter akışına yaz
// biçim: txt | csv | json (uzantıdan da çözülür)
long save_log_akis(const find::Result& r, const std::string& bicim,
                   const std::function<void(const std::string&)>& parca_yaz);
std::tuple<bool, long, long, std::string> save_log(const find::Result& r,
                                                    const fs::path& yol,
                                                    const std::string& bicim);
}

namespace netmon {
// canlı ağ izleme döngüsü: bağlantıları sınıflandır + svchost atfı
struct LiveConn {
    std::string time, process, services, remote, cls, verdict;
};
int live_loop(int seconds, const fs::path& out_tsv);
std::string classify_remote(const std::string& host_or_ip);
std::string svchost_attribution(long pid);
}

// ---------------------------------------------------------------------------
// x11 MS-IP AKILLI — Microsoft'in resmî (haftalık değişen) IP aralıkları:
// Azure IP Ranges and Service Tags CIDR motoru + hayati svchost koruması
// (db: ms_ip_ranges · taze dosya: state/ms_ip_ranges.json)
// ---------------------------------------------------------------------------
namespace msip {
// IPv4'u 32bite çevir; geçersizse false
bool ipv4_to_u32(const std::string& ip, uint32_t& out);
// "13.104.128.0/23" CIDR'ini çözümle
bool parse_cidr(const std::string& cidr, uint32_t& net, int& bits);
// IP resmî MS aralığında mı? → etiket döndür (yoksa "")
// (önce taze state/ms_ip_ranges.json, sonra gömülü DB aralıkları)
std::string classify(const std::string& ip);
// aralık sayıları: [gömülü, taze dosya]
std::pair<int,int> aralik_sayilari();
// taze dosyanın tariği (yoksa "")
std::string dosya_tarihi();
// svchost servis dizgesi hayati servis içeriyor mu? (Dnscache/Dhcp/NlaSvc...)
// → içeriyorsa hangisi ("Dnscache"), yoksa ""
std::string hayati_servis(const std::string& svchost_services);
// Windows: resmî haftalık ServiceTags JSON'unu indir → state/ms_ip_ranges.json
// Linux: yönerge döndürür. Dönen: 0=ok, diğer=smır başarısız
int guncelle(std::string& mesaj);
// durum özeti (CLI `msip` + panel): tek satır metin
std::string durum_ozeti();
}

namespace canli {
// 3. MOD — canlı izleme olay motoru (canli.cpp)
struct Event {
    long id = 0;
    std::string saat, tur, surec, hedef, sinif, hukum, neden, aksiyon;
};
// x11: GÜNCELLEME RADARI satırı — "şu an kim güncelliyor?" (browser/uygulama/
// servis/otomatik zamanlayıcı/windows update — canlı anlık görüntüden)
struct GuncellemeDurum {
    std::string kategori;   // WU | Tarayıcı | Uygulama | Zamanlayıcı | Süreç
    std::string oge;         // wuauserv — Windows Update ...
    std::string durum;       // ÇALIŞIYOR / kurulu-durdurulmuş / kapalı-yok ...
    std::string hukum;      // KAN EMİCİ | ŞÜPHELİ | BİLGİ | TEMİZ
    std::string neden;
};
void basla(int sn);            // izleme başlat (sn: tur aralığı saniye)
void durdur();
bool calisiyor();
void otomatik_engelle(bool on);   // kan emici olayı anında kes
bool otomatik_mi();
std::vector<Event> olaylar(long son_id, int azami);
long sayac();
long kan_sayisi();
long engellenen_sayisi();
long bilgi_sayisi();
long guncelleme_sayisi();   // x11: izinsiz güncelleme denemesi sayacı
// x11: güncelleme radarı — canlı anlık görüntüden durum listesi
std::vector<GuncellemeDurum> guncelleme_durumu();
int kaydet(const fs::path& yol, const std::string& bicim);   // TSV/CSV
void kapat();                 // süreç çıkışı: thread temizliği
}

namespace web {
int serve(int port, const std::string& mod);   // mod: canli|demo|temiz
}

// ---------------------------------------------------------------------------
// x12 GENİŞ OPTİMIZER — 4. MOD (optimizer.cpp): winutil Optimizer tarzı
// geniş menü: 70+ ince ayar (kategori · uygula · GERİ AL · önerilen · risk)
// Sürücü & Donanım kategorisi: NVIDIA/Intel/Logitech/Razer/SteelSeries/Corsair
// donanım telemetrisi (klavye/ekran kartı/flash bellek sorusu)
// ---------------------------------------------------------------------------
namespace optimizer {
int cli_calistir(int argc, char* argv[]);   // `izleyiciFinder optimizer ...`
// web API: durum JSON (GET /api/optimizer) + plan (POST /api/optimizer/uygula)
std::string api_json_durum(const std::string& mod);   // mod: canli|demo|temiz
// ids → plan/uygula; geri_al=true → geri al komutları; log_out → sonuç satırları
struct Sonuc {
    int adim = 0, ok = 0, hata = 0;
    bool uygulandi = false;
    std::string json;   // hazır JSON yanıt
};
Sonuc api_uygula(const std::set<std::string>& ids, bool gerceklestir, bool geri_al);
}  // namespace optimizer

// ---------------------------------------------------------------------------
// x14 PERFORMANS ÖLÇER — 5. MOD (perf.cpp): "şimdiki performans" ile "hepsini
// kapattıktan sonraki performans"ı AYNI 12 metrikle ölç, yan yana karşılaştır,
// kan emici maliyetini MB/%/ms olarak çıkar.
//   Akış: performans --once → (2·KAPATAN / 4·OPTIMIZER uygula) → --sonra
//   → --karsilastir. Ölçümler state/perf_once.json + perf_sonra.json'da
//   kalıcıdır (yeniden başlatmaya dek durur) — gerçek PC test planının ölçüm aleti.
//   12 metrik: CPU %, RAM, süreç adedi, kan emici süreç+RAM, çalışan servis,
//   disk yazma/okuma MB/s, işlemci mikro skoru, DNS ms, TCP ms, uptime.
// ---------------------------------------------------------------------------
namespace perf {
int cli_calistir(int argc, char* argv[]);   // `izleyiciFinder performans ...`
bool calisiyor();                           // arka plan ölçüm thread'i aktif mi
void olc_baslat(const std::string& tur, const std::string& mod);  // tur: anlik|once|sonra
std::string durum_json();                   // ilerleme + son ölçüm + kayıt durumu
std::string karsilastirma_json();            // ÖNCE vs SONRA tablosu (web paneli)
bool sifirla();                             // iki kaydı da sil
int rapor_kaydet(const fs::path& yol, std::string& hata);   // TXT rapor (ÖNCE+SONRA gerekli)
}  // namespace perf

// demo (Linux) — IWX tarzı mock: "kan emiciler tam açık" vanilla Vista
std::shared_ptr<SystemSnapshot> make_demo_snapshot(bool dirty);
// Windows gerçek toplama
std::shared_ptr<SystemSnapshot> make_live_snapshot();

}  // namespace iz

// ---------------------------------------------------------------------------
// x15 KRİTİK KALKAN (kalkan.hpp) — 0xEF CRITICAL_PROCESS_DIED koruması
// v1.5.1: taskkill YALNIZ vetted izinli listeden üretilir (pozitif güvenlik);
// svchost/csrss/dwm/MsMpEng/TrustedInstaller... DOKUNMA. Kök neden: iz_deep.py
// madenciliğiyle db.processes'e sızan sistem süreçleri → kapatan --uygula
// svchostları toptan kesti → VM'de mavi ekran (0xEF, Arg2=0: sonlandırılmış).
// ---------------------------------------------------------------------------
#include "kalkan.hpp"
