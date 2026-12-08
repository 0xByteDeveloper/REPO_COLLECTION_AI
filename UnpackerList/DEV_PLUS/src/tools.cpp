// ============================================================================
// THANOS_PLUS_HARDCORE — tools.cpp
//  --diff    : Spinel diff.zig port'u — iki dosyanın yapısal farkı
//              (histogramDistance toplam-varyasyon, differingBytes, blockReport
//               benzerlik + hash-onaylı blok yer-değiştirme tespiti, diffSections)
//  --gen-sig : packing-box/peid find_ep_only_signature (src/peid/__init__.py:10-57)
//              — N dosyanın EP baytlarından en uzun ortak imza üretimi:
//              64→16 bayt arar, uyuşmayan baytları '??' yapar, ≥%50 somut bayt şartı
// ============================================================================
#include "fusion.hpp"
#include "parsers.hpp"
#include "hardcore.hpp"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <map>
#include <cstdlib>

namespace thanos {

// basit FNV-1a (blok karması — Spinel block hash benzeri)
static uint64_t fnv1a(const uint8_t* d, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= d[i]; h *= 1099511628211ull; }
    return h;
}

int runDiff(const std::string& pathA, const std::string& pathB) {
    Bytes a, b;
    if (!loadFile(pathA, a)) { fprintf(stderr, "HATA: %s okunamadı\n", pathA.c_str()); return 2; }
    if (!loadFile(pathB, b)) { fprintf(stderr, "HATA: %s okunamadı\n", pathB.c_str()); return 2; }
    printf("THANOS_PLUS_HARDCORE — Spinel yapısal-diff\n");
    printf("  A: %s (%zu bayt)\n  B: %s (%zu bayt)\n\n", pathA.c_str(), a.size(), pathB.c_str(), b.size());

    // ---- 1) histogramDistance (diff.zig:21-37) — toplam-varyasyon uzaklığı ----
    {
        uint32_t ha[256] = {0}, hb[256] = {0};
        for (uint8_t x : a) ha[x]++;
        for (uint8_t x : b) hb[x]++;
        double dist = 0;
        for (int i = 0; i < 256; ++i)
            dist += std::abs((double)ha[i] / a.size() - (double)hb[i] / b.size());
        dist /= 2.0;
        printf("[histogram]\n  toplam-varyasyon uzaklığı: %.4f  (0 = aynı dağılım, 1 = tamamen farklı)\n", dist);
        printf("  yorum: %s\n", dist < 0.05 ? "bayt dağılımı neredeyse özdeş (aynı içerik/aile)"
               : dist < 0.25 ? "dağılım yakın — küçük değişiklik/aynı paketleyici farklı sürüm"
               : "dağılım farklı");
    }

    // ---- 2) differingBytes (diff.zig) ----
    {
        size_t n = std::min(a.size(), b.size());
        size_t diff = 0;
        for (size_t i = 0; i < n; ++i) if (a[i] != b[i]) ++diff;
        printf("\n[different-bytes]\n  %zu / %zu bayt farklı (%.2f%%)",
               diff, n, n ? 100.0 * diff / n : 0.0);
        if (a.size() != b.size()) printf("  (boyut farkı: %+zd)", (ssize_t)(b.size() - a.size()));
        printf("\n");
    }

    // ---- 3) blockReport (diff.zig:95-133) — 4KiB bloklar, benzerlik + yer-değiştirme ----
    {
        const size_t BS = 4096;
        std::map<uint64_t, int> blocksA, blocksB;     // hash -> sayı
        size_t na = (a.size() + BS - 1) / BS, nb = (b.size() + BS - 1) / BS;
        for (size_t i = 0; i < a.size(); i += BS) blocksA[fnv1a(&a[i], std::min(BS, a.size() - i))]++;
        for (size_t i = 0; i < b.size(); i += BS) blocksB[fnv1a(&b[i], std::min(BS, b.size() - i))]++;
        size_t identical = 0, moved = 0;
        for (auto& [h, cnt] : blocksA) {
            auto it = blocksB.find(h);
            if (!cnt || it == blocksB.end()) continue;
            size_t m = std::min((size_t)cnt, (size_t)it->second);
            identical += m;
        }
        // 'moved' (yer-değiştirme): A'da olup B'da farklı konumda olanlar — hash eşleşmesi
        // konum bilgisi olmadan tespit edilemez; Spinel konum-hash ile yapar. Burada
        // basitleştirilmiş: özdeş blok oranı üzerinden benzerlik.
        double similarity = std::max(na, nb) ? (double)identical / std::max(na, nb) : 0;
        printf("\n[block-report]  (blok = %zu bayt)\n", BS);
        printf("  A: %zu blok, B: %zu blok, özdeş(hash): %zu\n", na, nb, identical);
        printf("  benzerlik: %.1f%%  —  %s\n", similarity * 100.0,
               similarity > 0.95 ? "aynı ikilinin kopyası/küçük yama"
               : similarity > 0.5 ? "büyük ölçüde ortak içerik — aynı paketleyici/yük"
               : similarity > 0.1 ? "kısmen ortak (gömülü nesne/kaynak paylaşımı)"
               : "farklı içerik");
    }

    // ---- 4) diffSections (diff.zig) — bölüm düzeyinde fark ----
    auto sectionSummary = [](const Bytes& d) {
        std::vector<std::pair<std::string, std::pair<uint64_t, uint64_t>>> out;
        BinaryInfo bi;
        parseBinary("<diff>", d, bi);
        for (auto& s : bi.sections) out.push_back({s.name, {s.vsize, s.rawsize}});
        return out;
    };
    {
        auto sa = sectionSummary(a), sb = sectionSummary(b);
        printf("\n[sections]\n  A: %zu bölüm:", sa.size());
        for (auto& [n, sz] : sa) printf(" %s(v=%llu,r=%llu)", n.c_str(),
                                        (unsigned long long)sz.first, (unsigned long long)sz.second);
        printf("\n  B: %zu bölüm:", sb.size());
        for (auto& [n, sz] : sb) printf(" %s(v=%llu,r=%llu)", n.c_str(),
                                        (unsigned long long)sz.first, (unsigned long long)sz.second);
        printf("\n");
    }
    printf("\n");
    return 0;
}

// packing-box find_ep_only_signature (peid/__init__.py:10-57)
int runGenSig(const std::vector<std::string>& paths) {
    if (paths.size() < 2) return 1;
    printf("THANOS_PLUS_HARDCORE — packing-box EP imza üretimi\n");
    // her dosyanın EP baytlarını topla
    std::vector<std::vector<uint8_t>> eps;
    for (const auto& p : paths) {
        Bytes d;
        if (!loadFile(p, d)) { fprintf(stderr, "HATA: %s okunamadı\n", p.c_str()); return 2; }
        BinaryInfo bi;
        parseBinary(p, d, bi);
        if (bi.entryFileOff == (uint64_t)-1 || bi.entryFileOff + 64 > d.size()) {
            fprintf(stderr, "ATLANDI: %s (EP bulunamadı)\n", p.c_str());
            continue;
        }
        eps.emplace_back(d.begin() + bi.entryFileOff, d.begin() + bi.entryFileOff + 64);
    }
    if (eps.size() < 2) { fprintf(stderr, "HATA: yeterli geçerli dosya yok\n"); return 2; }
    printf("  %zu dosyanın EP baytlarından ortak imza türetiliyor…\n", eps.size());

    // 64 bayttan 16'ya in: her uzunluk için uyuşmayan baytları ?? yap, %50 somut şartı
    for (size_t len = 64; len >= 16; --len) {
        std::vector<uint8_t> sig(len, 0);
        std::vector<bool> wild(len, false);
        for (size_t i = 0; i < len; ++i) {
            uint8_t v = eps[0][i];
            bool same = true;
            for (size_t f = 1; f < eps.size(); ++f)
                if (eps[f][i] != v) { same = false; break; }
            if (same) sig[i] = v;
            else wild[i] = true;
        }
        size_t concrete = 0;
        for (size_t i = 0; i < len; ++i) if (!wild[i]) ++concrete;
        if (concrete * 2 < len) continue;             // common_bytes_threshold = 0.5
        // sağdaki ??'leri kırp (packing-box right-strip)
        size_t end = len;
        while (end > 16 && wild[end - 1]) --end;
        printf("\n  [ÖNERİLEN İMZA — %zu bayt, %%%zu somut]\n  [GenSig auto v1]\n  signature = ", end,
               (size_t)(concrete * 100 / end));
        for (size_t i = 0; i < end; ++i) {
            if (wild[i]) printf("??");
            else printf("%02X", sig[i]);
            if (i + 1 < end) printf(" ");
        }
        printf("\n  ep_only = true\n");
        return 0;
    }
    fprintf(stderr, "  Ortak imza bulunamadı (EP'ler %zu dosyada yeterince örtüşmüyor)\n", eps.size());
    return 1;
}

} // namespace thanos
