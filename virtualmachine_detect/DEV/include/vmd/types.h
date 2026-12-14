// vmd — types.h
// Metrik sonucu, kararlık (verdict) ve ağırlık modeli.
// Tasarım kaynağı: ProjectGuided.md Madde 1.2 — "her metrik = {id, aile, sinyal tipi,
// uygulanabilirlik, ağırlık, kanıt(repo), kod}" ve guided.md Aşama 3 çoklu sinyal skorlaması.
#pragma once

#include "platform.h"
#include <string>
#include <vector>

namespace vmd {

// ---------------------------------------------------------------- karar kümesi
enum class Verdict : int {
    Clean = 0,        // sanal makine kanıtı yok
    Suspicious = 1,   // zayıf/tek aile kanıt
    VirtualMachine = 2, // çok aile kanıt: yüksek güven
    Tampered = 3      // tespit koduna müdahale şüphusu (CRC/istisna anomali)
};

inline const char* verdict_name(Verdict v) {
    switch (v) {
        case Verdict::Clean: return "CLEAN";
        case Verdict::Suspicious: return "SUSPICIOUS";
        case Verdict::VirtualMachine: return "VIRTUAL_MACHINE";
        case Verdict::Tampered: return "TAMPERED";
    }
    return "?";
}

// Tek bir metrik gözleminin durumu.
enum class ObsStatus : int {
    Hit = 0,          // sinyal görüldü (VM kanıtı)
    Miss = 1,         // sinyal yok (temiz kanalı)
    Unavailable = 2,  // bu platform/ortamda uygulanamaz
    Error = 3         // kanal bozuldu / istisna (tuzak olabilir)
};

// ---------------------------------------------------------------- kanıt kaydı
struct Evidence {
    std::string detail;   // insan-okur kanıt (ör. "CPUID 0x40000000 = \"VMwareVMware\"")
    std::string source;    // kanıt repo (Kaynak md / parti bulgusu), örn. "ayoubfaouzi/al-khaser"
    int weight = 1;       // bu tek gözlemin ağırlığı (0..10)
};

// ---------------------------------------------------------------- metrik sonucu
struct MetricResult {
    std::string id;            // kararlı kimlik: "cpuid.vendor"
    std::string family;        // aile: "cpuid", "io_port", ...
    std::string title;         // insan-okur başlık
    ObsStatus status = ObsStatus::Unavailable;
    float weight = 1.0f;       // metrik ağırlığı (aile içinde önemi)
    std::vector<Evidence> evidence;
    bool applicable = true;    // platform/OS uygulanabilirliği

    float contribution() const {   // skor katkısı: gözlem başına ağırlık toplamı
        float s = 0.f;
        for (const auto& e : evidence) s += (float)e.weight * 0.1f;
        return s * weight;
    }
};

// ---------------------------------------------------------------- tarama raporu
struct ScanReport {
    float score = 0.f;              // 0..1 normalize
    Verdict verdict = Verdict::Clean;
    int families_hit = 0;            // kaç ayrı aile kanıt verdi
    std::vector<MetricResult> results;
    std::string host_platform;        // "Windows x64" / "Linux x64"
    double elapsed_ms = 0.0;
    // yanlış-pozitif istisna notu (D3): kök-partisyon/VBS gibi konak-rolü sinyalleri
    // kararı düşürdüğünde nedeni burada taşınır (rapor "neden:" satırında görünür).
    std::string fp_note;
};

// Ağırlandırma: aile başına üst sınır (tek aile tüm skoru sürüklemesin).
struct FamilyWeight {
    const char* family;
    float cap;      // aile katkısı tavanı (0..1 ölçeğinde skor payı)
    float confirm; // aile onayı için gerekli kanıt sayısı
};

// 17 aile — bölüm 30 kataloğu aileleri (DEĞERLER D2/D3 oturumlarında bulgu verisiyle ayarlanır).
inline const FamilyWeight kDefaultFamilyWeights[] = {
    {"cpuid",       0.16f, 1},
    {"io_port",     0.14f, 1},
    {"firmware",    0.12f, 1},
    {"registry",    0.12f, 1},
    {"mac",         0.08f, 1},
    {"artifacts",   0.10f, 1},
    {"processes",   0.08f, 1},
    {"wmi",         0.10f, 1},
    {"disk",        0.08f, 1},
    {"timing",      0.08f, 2},
    {"descriptor",  0.06f, 1},
    {"kernel",      0.08f, 1},
    {"hypercall",   0.10f, 1},
    {"brand",       0.06f, 1},
    {"sandbox",     0.08f, 2},
    {"thermal",     0.04f, 1},
    {"net",         0.04f, 1},
    // D18: parti beslemesi ailesi — FP direnci için confirm=2 (tek başına tek imza
    // vuruşu aileyi saydırmaz; VM misafirleri onlarca imza vurur, sahte tek vuruşlar ölü).
    {"generated",   0.10f, 2},
};

} // namespace vmd
