// ============================================================================
//  mgcommon.h — multiclient_guard DEV ortak tipler, metrik kaydı, yardımcılar
//  Proje: 0xByteDeveloper/REPO_COLLECTION_AI -> multiclient_guard/DEV
//  Amaç  : "en gelişmiş VMware algılayıcı" + 3 modlu multiclient guard
// ============================================================================
#pragma once
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <algorithm>

namespace mg {

// ---- durumlar ---------------------------------------------------------------
enum class St { NotRun, Ok, Hit, Miss, Info, Err, Sim };
inline const char* stStr(St s) {
    switch (s) {
        case St::Ok:   return "OK";
        case St::Hit:  return "HIT";
        case St::Miss: return "MISS";
        case St::Info: return "INFO";
        case St::Err:  return "ERR";
        case St::Sim:  return "SIM";
        default:      return "not-run";
    }
}

// ---- tek bir kontrolün sonucu (metrik) ---------------------------------------
struct Metric {
    std::string id;        // örn. "VM.CPUID.HYPERVISOR_BIT"
    std::string name;      // insan-okur açıklama (TR)
    std::string category;  // vm | ad | hw | mc | pe | target
    int         weight;    // isabet ağırlığı (skor)
    St          status;
    std::string evidence;  // ölçülen/görülen değer
    std::string detail;    // ek not (nasıl yapıldığı, adresler...)
};

// ---- metrik kayıt defteri ----------------------------------------------------
class Registry {
public:
    std::vector<Metric> metrics;

    Metric& add(const std::string& id, const std::string& name, const std::string& cat,
                int weight, St st, const std::string& ev, const std::string& det = "") {
        metrics.push_back({id, name, cat, weight, st, ev, det});
        return metrics.back();
    }
    Metric& hit(const std::string& id, const std::string& name, const std::string& cat,
                int w, const std::string& ev, const std::string& det = "") {
        return add(id, name, cat, w, St::Hit, ev, det);
    }
    Metric& miss(const std::string& id, const std::string& name, const std::string& cat, int w) {
        return add(id, name, cat, w, St::Miss, "-", "-");
    }
    Metric& sim(const std::string& id, const std::string& name, const std::string& cat,
                int w, const std::string& ev, const std::string& det = "") {
        return add(id, name, cat, w, St::Sim, ev, det);
    }
    Metric& info(const std::string& id, const std::string& name, const std::string& cat,
                 const std::string& ev, const std::string& det = "") {
        return add(id, name, cat, 0, St::Info, ev, det);
    }

    int countCategory(const std::string& cat) const {
        int n = 0;
        for (auto& m : metrics) if (m.category == cat) n++;
        return n;
    }
    int scoreCategory(const std::string& cat) const {  // ağırlıklı isabet puanı
        int s = 0;
        for (auto& m : metrics)
            if (m.category == cat && (m.status == St::Hit || m.status == St::Sim)) s += m.weight;
        return s;
    }
    int hitsCategory(const std::string& cat) const {
        int n = 0;
        for (auto& m : metrics)
            if (m.category == cat && (m.status == St::Hit || m.status == St::Sim)) n++;
        return n;
    }
};

// ---- yardımcılar --------------------------------------------------------------
std::string toLower(const std::string& s);
std::string toUpper(const std::string& s);
std::string hexs(const void* data, size_t n);
std::string hex64(uint64_t v);
std::string nowStr();
bool        containsI(const std::string& hay, const std::string& needle); // büyük/küçük harf duyarsız

// platform: Windows dışında (Linux/geliştirme) metrikler "SIM" statüsüyle
// gerçekçi VMware-guest değerleriyle üretilir; Windows'ta gerçek ölçüm yapılır.
extern bool g_simulatedEnv;      // !_WIN32 iken true
extern std::string g_simVendor;  // simüle edilen hypervisor: "VMware" | ""

// SHA-256 (bağımlılıksız) — HWID bileşim haritası için
std::string sha256Hex(const std::string& data);

// konsol rapor çizgileri
void printSeparator();
void printHeader(const std::string& title);
void printMetricRow(const Metric& m, bool verbose);

// debug logger (dosyaya; tüm çalışan metrikler yazılır)
void logOpen(const std::string& path);
void logLine(const std::string& line);
void logMetric(const Metric& m);
void logClose();

}  // namespace mg
