#include "fusion.hpp"
#include "heuristics.hpp"
#include "analyzer.hpp"
#include "parsers.hpp"
#include <cstdio>
#include <map>
#include <algorithm>

namespace thanos {

// ============================================================================
// SHA-256 (kendi kompakt implementasyonu — rapor/doğrulama amaçlı)
// ============================================================================
struct Sha256Ctx {
    uint32_t h[8]; uint64_t len = 0; uint8_t buf[64]; size_t buflen = 0;
    Sha256Ctx() {
        static const uint32_t IV[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
        memcpy(h, IV, sizeof h);
    }
    static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const uint8_t* p) {
        static const uint32_t K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (uint32_t(p[i*4])<<24)|(uint32_t(p[i*4+1])<<16)|(uint32_t(p[i*4+2])<<8)|p[i*4+3];
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3);
            uint32_t s1 = rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);
            w[i] = w[i-16]+s0+w[i-7]+s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e,6)^rotr(e,11)^rotr(e,25);
            uint32_t ch = (e&f)^((~e)&g);
            uint32_t t1 = hh+S1+ch+K[i]+w[i];
            uint32_t S0 = rotr(a,2)^rotr(a,13)^rotr(a,22);
            uint32_t maj = (a&b)^(a&c)^(b&c);
            uint32_t t2 = S0+maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    void update(const uint8_t* p, size_t n) {
        len += n;
        while (n) {
            size_t take = std::min(n, 64 - buflen);
            memcpy(buf + buflen, p, take);
            buflen += take; p += take; n -= take;
            if (buflen == 64) { block(buf); buflen = 0; }
        }
    }
    std::string hex() {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        uint8_t z = 0;
        while (buflen != 56) update(&z, 1);
        uint8_t l[8];
        for (int i = 0; i < 8; ++i) l[i] = (uint8_t)(bits >> (56 - i * 8));
        update(l, 8);
        char out[65];
        for (int i = 0; i < 8; ++i) snprintf(out + i * 8, 9, "%08x", h[i]);
        return std::string(out, 64);
    }
};

std::string sha256Hex(const Bytes& d) {
    Sha256Ctx c;
    c.update(d.data(), d.size());
    return c.hex();
}

// ============================================================================
// [O] Füzyon
// ============================================================================
FusionOut FusionEngine::run(const BinaryInfo& bin, const EntropyDetail& detail,
                            const EngineResult& rSig, const EngineResult& rHeur,
                            const EngineResult& rEnt, const EngineResult& rMeta,
                            const EngineResult& rRules) {
    FusionOut out;
    int score = 0;
    std::map<std::string, double> famVotes;
    std::string detectedType;

    // ---- T: imza sinyalleri ----
    double tEp = 0, tFull = 0;
    for (const auto& m : rSig.matches) {
        bool isEp = m.detail.find("EP") != std::string::npos;
        if (isEp) tEp = std::max(tEp, 0.55 + std::min(0.30, m.length / 200.0));
        else tFull = std::max(tFull, 0.25);
        famVotes[m.family] += isEp ? 3.0 : 0.5;
    }
    if (tEp > 0) detectedType = "packer";
    score += int(tEp * 100);
    score += int(tFull * 100);   // FFRI: tam-dosya imzaları FP'ye açık → düşük ağırlık

    // ---- S: kural sinyalleri ----
    for (const auto& m : rRules.matches) {
        score += int(m.confidence * 0.50);
        famVotes[m.family] += m.confidence / 100.0 * 3.0;
        if (detectedType.empty()) detectedType = "packer";
    }

    // ---- H: yapısal ----
    score += int(rHeur.score * 0.6);
    for (const auto& f : rHeur.findings)
        if (!f.family.empty() && (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL))
            famVotes[f.family] += 2.0;

    // ---- A: entropi ----
    score += int(rEnt.score * 0.5);

    // ---- N: metadata ----
    score += int(rMeta.score * 0.4);
    for (const auto& f : rMeta.findings) {
        if (f.id.rfind("N.-", 0) == 0) score -= 8;   // Rich/PDB mevcut → paketlenmemiş sinyali
        if (!f.family.empty() && f.sev == Sev::HIGH) famVotes[f.family] += 2.0;
    }

    // ---- motor oyları + anlaşma bonusu (FFRI OR-ensemble etkisi) ----
    out.engineVotes = {
        {'T', verdictStr(rSig.verdict)}, {'H', verdictStr(rHeur.verdict)},
        {'A', verdictStr(rEnt.verdict)}, {'N', verdictStr(rMeta.verdict)},
        {'S', verdictStr(rRules.verdict)},
    };
    int agree = 0;
    if (rSig.verdict == Verdict::PACKED) ++agree;
    if (rHeur.verdict == Verdict::PACKED) ++agree;
    if (rEnt.verdict == Verdict::PACKED) ++agree;
    if (rRules.verdict == Verdict::PACKED) ++agree;
    if (agree >= 2) score += (agree - 1) * 8;

    // ---- tek motorun güçlü oyu taban zemini ("biri kaçırdığını öbürü yakalar") ----
    bool anyPackedVote = agree >= 1;
    // bilinmeyen biçim + yüksek entropi → şifreli/sıkıştırılmış içerik şüphesi
    bool unknownHighEnt = (!bin.isPE && !bin.isELF && !bin.isMachO &&
                           detail.fileEntropy >= 7.2 && bin.data.size() >= 4096);
    if (unknownHighEnt) score += 20;

    // ---- aile konsensüsü ----
    std::vector<std::pair<double, std::string>> ranked;
    ranked.reserve(famVotes.size());
    for (const auto& [fam, v] : famVotes) ranked.emplace_back(v, fam);
    std::sort(ranked.begin(), ranked.end(), [](auto& a, auto& b) { return a.first > b.first; });
    if (!ranked.empty()) {
        out.family = ranked[0].second;
        for (size_t i = 1; i < ranked.size() && i <= 3; ++i) {
            if (ranked[i].first >= ranked[0].first * 0.4)
                out.familyCandidates += (out.familyCandidates.empty() ? "" : ", ") + ranked[i].second;
        }
    }

    // ---- karar ----
    score = std::max(0, std::min(100, score));
    out.packedScore = score;
    out.verdict = score >= 65 ? Verdict::PACKED : score >= 35 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    // taban zemini: bir motor kesin PACKED dediyse sonuç en azından ŞÜPHELİ olur
    if (out.verdict == Verdict::CLEAN && anyPackedVote) out.verdict = Verdict::SUSPICIOUS;
    if (unknownHighEnt && out.verdict == Verdict::CLEAN) out.verdict = Verdict::SUSPICIOUS;
    out.confidence = std::min(99, score + agree * 5);
    out.type = detectedType.empty() ? (bin.isDotNet ? "dotnet" : "native") : detectedType;

    // ---- özet ----
    char buf[512];
    if (out.verdict == Verdict::PACKED)
        snprintf(buf, sizeof buf, "PAKETLENMİŞ: %s (güven %%%d, skor %d, %d motor hemfikir)",
                 out.family.empty() ? "aile belirlenemedi" : out.family.c_str(), out.confidence, score, agree);
    else if (out.verdict == Verdict::SUSPICIOUS && unknownHighEnt)
        snprintf(buf, sizeof buf, "ŞÜPHELİ: bilinmeyen biçim + yüksek entropi (H=%.2f) — şifreli/sıkıştırılmış içerik olabilir", detail.fileEntropy);
    else if (out.verdict == Verdict::SUSPICIOUS)
        snprintf(buf, sizeof buf, "ŞÜPHELİ: paketleme belirtileri var (skor %d, %d motor hemfikir)", score, agree);
    else
        snprintf(buf, sizeof buf, "TEMİZ: paketleme belirtisi bulunamadı (dosya entropisi %.2f)", detail.fileEntropy);
    out.summary = buf;
    return out;
}

// ============================================================================
// Thanos orkestratör
// ============================================================================
bool Thanos::init(const Config& cfg, std::string* err) {
    cfg_ = cfg;
    int n = sig_.load(cfg.sigdb);
    if (n < 0) { if (err) *err = "imza DB açılamadı: " + cfg.sigdb; return false; }
    int m = rules_.load(cfg.rules);
    if (m < 0) { if (err) *err = "kural dosyası açılamadı: " + cfg.rules; return false; }
    ok_ = true;
    return true;
}

// Derleyici aileleri: bunların imzası "PACKED" değil BİLGİ amaçlıdır
// (FFRI bulgusu: PEiD DB'leri temiz dosyaların %54.8'inde ateşlenir — büyük kısmı derleyici imzaları)
static bool isCompilerFamily(const std::string& fam) {
    static const char* C[] = {"MSVC", "Delphi", "Borland", "MinGW", "GCC", "Go", "Rust", "Nim",
                              "MASM", "TASM", "NASM", "Watcom", "PureBasic", "FreePascal", "Lazarus",
                              "Visual Basic", "VB", "AutoHotKey", "Intel C++", "CodeWarrior", "PellesC"};
    for (const char* c : C) if (fam == c) return true;
    return false;
}

ScanResult Thanos::scanInternal(const std::string& path, const Bytes& data, EntropyDetail& detail) {
    ScanResult res;
    res.path = path;
    size_t slash = path.find_last_of("/\\");
    res.fileName = slash == std::string::npos ? path : path.substr(slash + 1);
    res.fileSize = data.size();
    res.sha256 = sha256Hex(data);
    double t0 = nowMs();

    parseBinary(path, data, res.bin);
    static const char* FMTN[] = {"bilinmeyen", "PE32", "PE32+", "ELF32", "ELF64",
                                 "Mach-O32", "Mach-O64", "Mach-O Fat", "MS-DOS", "COM", "OLE", "ZIP"};
    res.fmt = FMTN[int(res.bin.fmt) < 12 ? int(res.bin.fmt) : 0];

    HeuristicsEngine heur;
    MetadataEngine meta;
    res.eEnt = EntropyEngine{}.run(res.bin, detail);   // önce entropi: bölüm değerleri doldurulur
    res.entropy.fileEntropy = detail.fileEntropy;
    res.entropy.codeEntropy = detail.codeEntropy;
    res.entropy.chi2 = detail.chiSquare;
    res.entropy.printable = detail.printable;
    res.entropy.zero = detail.zeroRatio;
    res.eHeur = heur.run(res.bin);
    res.eMeta = meta.run(res.bin);
    res.eRules = rules_.run(res.bin);
    res.eSig = EngineResult{};
    res.eSig.stone = 'T';
    res.eSig.key = "signature";
    res.eSig.name = "T — Tespit İmzaları (PEiD Master)";
    if (res.bin.isPE) {
        auto t1 = nowMs();
        auto m1 = sig_.matchEP(res.bin, cfg_.deepScan ? 1 : 0);
        if (cfg_.deepScan) {
            auto m2 = sig_.matchFull(res.bin);
            m1.insert(m1.end(), m2.begin(), m2.end());
        }
        res.eSig.ms = nowMs() - t1;
        // derleyici imzaları → bilgi; packer imzaları → eşleşme (FFRI FP-hijyeni)
        std::string compilerHit;
        for (const auto& m : m1) {
            if (isCompilerFamily(m.family)) {
                if (compilerHit.empty()) compilerHit = m.name;
                continue;
            }
            res.eSig.matches.push_back(m);
        }
        if (!compilerHit.empty())
            res.eSig.findings.push_back({"T.COMPILER", "Derleyici imzası (bilgi)", compilerHit, Sev::INFO, "", "peid_master"});
        int sc = 0;
        for (const auto& m : res.eSig.matches) sc = std::max(sc, (int)m.confidence);
        res.eSig.score = std::min(100, sc);
        res.eSig.verdict = res.eSig.score >= 60 ? Verdict::PACKED
                         : res.eSig.score >= 30 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    } else {
        res.eSig.verdict = Verdict::UNKNOWN;
        res.eSig.findings.push_back({"T.SKIP", "PE değil — EP imza taraması atlandı", "T motoru yalnızca PE'de EP imzası tarar", Sev::INFO, "", ""});
    }

    FusionEngine fusion;
    FusionOut fo = fusion.run(res.bin, detail, res.eSig, res.eHeur, res.eEnt, res.eMeta, res.eRules);
    res.verdict = fo.verdict;
    res.family = fo.family;
    res.familyCandidates = fo.familyCandidates;
    res.confidence = fo.confidence;
    res.packedScore = fo.packedScore;
    res.summary = fo.summary;
    // tüm bulgular + motor oyları
    for (auto* er : {&res.eSig, &res.eHeur, &res.eEnt, &res.eMeta, &res.eRules})
        res.allFindings.insert(res.allFindings.end(), er->findings.begin(), er->findings.end());
    res.ms = nowMs() - t0;
    return res;
}

ScanResult Thanos::scanFile(const std::string& path, EntropyDetail* outDetail) {
    Bytes data;
    ScanResult res;
    if (!loadFile(path, data)) {
        res.error = "Dosya okunamadı: " + path;
        return res;
    }
    EntropyDetail detail;
    res = scanInternal(path, data, detail);
    if (outDetail) *outDetail = std::move(detail);
    return res;
}

ScanResult Thanos::scanBuffer(const std::string& name, const Bytes& data, EntropyDetail* outDetail) {
    EntropyDetail detail;
    ScanResult res = scanInternal(name, data, detail);
    if (outDetail) *outDetail = std::move(detail);
    return res;
}

} // namespace thanos
