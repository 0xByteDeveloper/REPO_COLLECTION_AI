// vmd — metric.h
// Metrik arayüzü + kayıt (registry). Her aile bir kaynak dosyada register_family_*()
// içinde VMD_METRIC çağrılarıyla metriklerini kayda alır; motor sırayla koşar.
// Makro notu: metrik gövdesi __VA_ARGS__'tır — gövdedeki virgüller güvenli.
#pragma once

#include "types.h"
#include <functional>

namespace vmd {

// Metrik çalıştırma bağlamı: bir tarama içinde paylaşılan durum
struct MetricContext {
    bool verbose = false;
    // (D2+) kanal önbellekleri: WMI sonuçları, ağaç listesi vb.
    void* opaque = nullptr;
};

using MetricFn = std::function<MetricResult(const MetricContext&)>;

struct MetricEntry {
    std::string id;
    std::string family;
    float weight;       // aile içi öneme göre elle ayarlı çarpan
    MetricFn fn;
    const char* source = "";  // kanıt/repo kökeni (raporda; ayrıntı Evidence::source'ta)
};

class MetricRegistry {
public:
    static MetricRegistry& get();

    // true döner; çift kayıt koruması içeride.
    bool add(std::string id, std::string family, float weight, MetricFn fn);

    const std::vector<MetricEntry>& all() const { return entries_; }
    size_t size() const { return entries_.size(); }

private:
    MetricRegistry() = default;
    std::vector<MetricEntry> entries_;
};

#define VMD_CAT_(a, b) a##b
#define VMD_CAT(a, b) VMD_CAT_(a, b)

// VMD_METRIC("cpuid.vendor", "cpuid", 1.4f, { ...gövde... });
// Gövdede MetricResult r hazır kurulur; kanıt source'ları Evidence::source'ta verilir.
// DİKKAT (MSVC): önişlemci yönergesi (#if/#endif) makro ARGÜMANI içinde GEÇERSİZDİR —
// GCC bunu uzantı olarak yutar, MSVC reddeder. Platform koşullu gövdeler için
// VMD_METRIC_FN biçimini kullan: gövde adı verilen statik fonksiyona taşınır.
#define VMD_METRIC(id_str, family_str, w, ...)                                           \
    [[maybe_unused]] static const bool VMD_CAT(vmd_reg_, __LINE__) = MetricRegistry::get().add(           \
        id_str, family_str, (w), [](const vmd::MetricContext& ctx) -> MetricResult {     \
            (void)ctx;                                                                  \
            MetricResult r;                                                             \
            r.id = id_str; r.family = family_str; r.weight = (w);                        \
            __VA_ARGS__;                                                                \
            return r;                                                                   \
        })

// MSVC-güvenli biçim: gövde, statik bir yardımcı fonksiyonda yaşar (yönergeler
// normal fonksiyon gövdesinde serbest); kayıt tek satırlık çağrıdır:
//   static void mb_<ad>(MetricResult& r, const MetricContext& ctx) { ...#if... }
//   VMD_METRIC_FN("id", "aile", ağırlıkf, mb_<ad>);
#define VMD_METRIC_FN(id_str, family_str, w, fn)                                         \
    [[maybe_unused]] static const bool VMD_CAT(vmd_reg2_, __LINE__) = MetricRegistry::get().add(           \
        id_str, family_str, (w), [](const vmd::MetricContext& ctx) -> MetricResult {     \
            MetricResult r;                                                             \
            r.id = id_str; r.family = family_str; r.weight = (w);                        \
            fn(r, ctx);                                                                 \
            return r;                                                                   \
        })

} // namespace vmd
