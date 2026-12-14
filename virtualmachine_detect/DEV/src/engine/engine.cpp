// vmd — engine.cpp
// Skor motoru gerçeklemesi. Katkı modeli:
//   skor = Σ aile_katkısı (aile tavanı ile kırpılır) → [0,1]
//   aile_katkısı = min(aile_tavanı, aile_içindeki_Σ_gözlem_ağırlıkları)
// Aileler arası çapraz doğrulama: genel-geçer aileler (MAC/disk/thermal/sandbox)
// yalnız başka kanıt ailesi varken sayılır (yanlış-pozitif savunması).
#include "vmd/engine.h"
#include "vmd/metric.h"

#include <algorithm>
#include <map>
#include <sstream>

namespace vmd {

// metrics.cpp'de tanımlı: tüm aileleri kayda alır.
bool ensure_all_metrics_registered();

MetricRegistry& MetricRegistry::get() {
    static MetricRegistry inst;
    return inst;
}

bool MetricRegistry::add(std::string id, std::string family, float weight, MetricFn fn) {
    for (const auto& e : entries_)
        if (e.id == id)
            return false; // çift kayıt koruması
    entries_.push_back({std::move(id), std::move(family), weight, std::move(fn)});
    return true;
}

namespace {

const FamilyWeight* weight_of(const std::vector<FamilyWeight>& ws, const std::string& fam) {
    for (const auto& w : ws)
        if (fam == w.family)
            return &w;
    return nullptr;
}

} // namespace

ScanReport Engine::run(const EnginePolicy& policy) const {
    ensure_all_metrics_registered();
    ScanReport rep;
    rep.host_platform =
#if defined(VMD_OS_WINDOWS)
        "Windows x64";
#elif defined(VMD_OS_LINUX)
        "Linux x64";
#else
        "unknown";
#endif
    const auto t0 = std::chrono::steady_clock::now();
    MetricContext ctx;

    std::map<std::string, float> family_contrib;      // aile → ham katkı
    std::map<std::string, int> family_hits;           // aile → kanıt veren metrik sayısı

    for (const auto& m : MetricRegistry::get().all()) {
        MetricResult r;
        try {
            r = m.fn(ctx);
        } catch (...) {
            r.id = m.id; r.family = m.family; r.weight = m.weight;
            r.status = ObsStatus::Error;
            Evidence ev; ev.detail = "istisna — kanal bozuk olabilir (müdahale şüphusu)"; ev.weight = 2;
            r.evidence.push_back(ev);
        }
        if (r.id.empty()) { r.id = m.id; r.family = m.family; r.weight = m.weight; }
        rep.results.push_back(std::move(r));
    }

    // aile katkıları
    std::vector<std::string> general_only;
    for (const auto& r : rep.results) {
        if (r.status != ObsStatus::Hit || r.evidence.empty())
            continue;
        family_contrib[r.family] += r.contribution();
        family_hits[r.family]++;
    }

    // genel-geçer aileler (tek başına yetmez): MAC, disk, thermal, net, sandbox, brand
    static const char* kGeneric[] = {"mac", "disk", "thermal", "net", "brand"};
    bool strong_family_present = false;
    for (const auto& [fam, hits] : family_hits) {
        bool generic = false;
        for (const char* g : kGeneric)
            if (fam == g) generic = true;
        if (!generic && hits > 0) { strong_family_present = true; break; }
    }
    if (!strong_family_present) {
        for (const char* g : kGeneric)
            family_contrib.erase(g);
    }

    // aile tavanları uygula, topla
    float score = 0.f;
    rep.families_hit = 0;
    for (const auto& [fam, raw] : family_contrib) {
        const FamilyWeight* w = weight_of(weights_, fam);
        float cap = w ? w->cap : 0.08f;
        int need = w ? (int)w->confirm : 1;
        const auto it = family_hits.find(fam);
        int hits = it == family_hits.end() ? 0 : it->second;
        if (hits >= need) {
            score += std::min(raw, cap);
            rep.families_hit++;
        }
    }
    score = std::min(score, 1.0f);
    rep.score = score;

    if (rep.families_hit >= policy.families_for_vm && score >= policy.vm_threshold)
        rep.verdict = Verdict::VirtualMachine;
    else if (score >= policy.suspicious_threshold && rep.families_hit >= policy.families_for_suspicious)
        rep.verdict = Verdict::Suspicious;
    else
        rep.verdict = Verdict::Clean;

    // ---- D3 yanlış-pozitif istisnası: Hyper-V kök-partisyon (konak-rolü) ---------
    // VMP core.cc:271-281 deseni: hipervizör biti + "Microsoft Hv" + 0x40000003.EBX
    // bit0 → MAKİNE KÖKTÜR (fiziksel konak; VBS/HVCI ya da Hyper-V sunucusu). Böyle
    // konaklarda hipervizör-bit YALNIZ başına aile kanıtıysa karar VM olamaz: kalan
    // aileler (DMI/SMBIOS/MAC/disk/WMI...) hiç kanıt vermiyorsa → Suspicious'a düşür
    // (FP matrisi — gerçek konak kalibrasyonu). Not rapora yazılır.
    bool root_partition = false;
    for (const auto& r : rep.results)
        if (r.id == "cpuid.hyperv_root_partition" && r.status == ObsStatus::Hit)
            root_partition = true;
    if (root_partition && rep.verdict == Verdict::VirtualMachine) {
        int non_cpuid_families = 0;
        for (const auto& [fam, hits] : family_hits)
            if (fam != "cpuid" && hits > 0) non_cpuid_families++;
        if (non_cpuid_families == 0) {
            rep.verdict = Verdict::Suspicious;
            rep.fp_note = "Hyper-V KOK-partisyon (0x40000003.EBX bit0) + cpuid disi aile kaniti yok "
                          "- fiziksel konak roludur (VBS/Hyper-V sunucusu): VM karari dusuruldu";
        }
    }

    // tarama kanalları bozuksa (Error): tamper şüphusu
    int errors = 0;
    for (const auto& r : rep.results)
        if (r.status == ObsStatus::Error) errors++;
    if (errors >= 2 && rep.verdict == Verdict::Clean)
        rep.verdict = Verdict::Tampered;

    rep.elapsed_ms = std::chrono::duration<double, std::milli>(
                         std::chrono::steady_clock::now() - t0).count();
    return rep;
}

} // namespace vmd
