// ============================================================================
//  metrics.cpp — kayıt defteri, logger, yardımcılar, SHA-256
// ============================================================================
#include "mg/mgcommon.h"
#include <ctime>
#include <fstream>
#include <iomanip>
#include <cctype>

namespace mg {

bool g_simulatedEnv = false;
std::string g_simVendor = "VMware";

// ---- string yardımcıları ------------------------------------------------------
std::string toLower(const std::string& s) {
    std::string r(s);
    std::transform(r.begin(), r.end(), r.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    return r;
}
std::string toUpper(const std::string& s) {
    std::string r(s);
    std::transform(r.begin(), r.end(), r.begin(),
                   [](unsigned char c) { return (char)std::toupper(c); });
    return r;
}
bool containsI(const std::string& hay, const std::string& nd) {
    return toLower(hay).find(toLower(nd)) != std::string::npos;
}
std::string nowStr() {
    char b[32];
    time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    strftime(b, sizeof(b), "%Y-%m-%d %H:%M:%S", &tmv);
    return b;
}
std::string hexs(const void* data, size_t n) {
    const uint8_t* p = (const uint8_t*)data;
    std::ostringstream o;
    o << std::hex << std::setfill('0');
    for (size_t i = 0; i < n; i++) o << std::setw(2) << (int)p[i];
    return o.str();
}
std::string hex64(uint64_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << std::setw(12) << std::setfill('0') << v;
    return o.str();
}

// ---- SHA-256 (kendi implementasyonumuz — harici bağımlılık yok) --------------
namespace sha {
struct Ctx { uint32_t h[8]; uint64_t len; uint8_t buf[64]; size_t idx; };

constexpr uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf8,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};

inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
inline void process(Ctx& c, const uint8_t* p) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t(p[i*4])<<24)|(uint32_t(p[i*4+1])<<16)|(uint32_t(p[i*4+2])<<8)|p[i*4+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15]>>3);
        uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19)  ^ (w[i-2]>>10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=c.h[0],b=c.h[1],cc=c.h[2],d=c.h[3],e=c.h[4],f=c.h[5],g=c.h[6],h=c.h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = rotr(e,6)^rotr(e,11)^rotr(e,25);
        uint32_t ch = (e&f)^((~e)&g);
        uint32_t t1 = h + S1 + ch + K[i] + w[i];
        uint32_t S0 = rotr(a,2)^rotr(a,13)^rotr(a,22);
        uint32_t mj = (a&b)^(a&cc)^(b&cc);
        uint32_t t2 = S0 + mj;
        h=g; g=f; f=e; e=d+t1; d=cc; cc=b; b=a; a=t1+t2;
    }
    c.h[0]+=a; c.h[1]+=b; c.h[2]+=cc; c.h[3]+=d; c.h[4]+=e; c.h[5]+=f; c.h[6]+=g; c.h[7]+=h;
}
void init(Ctx& c) {
    static const uint32_t H0[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                                    0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(c.h, H0, sizeof H0); c.len = 0; c.idx = 0;
}
void update(Ctx& c, const uint8_t* p, size_t n) {
    c.len += n;
    while (n) {
        size_t take = std::min(n, (size_t)64 - c.idx);
        memcpy(c.buf + c.idx, p, take);
        c.idx += take; p += take; n -= take;
        if (c.idx == 64) { process(c, c.buf); c.idx = 0; }
    }
}
std::string final(Ctx& c) {
    uint64_t bits = c.len * 8;
    uint8_t pad = 0x80; update(c, &pad, 1);
    uint8_t z = 0; while (c.idx != 56) update(c, &z, 1);
    uint8_t lenb[8];
    for (int i = 0; i < 8; i++) lenb[i] = (uint8_t)(bits >> ((7-i)*8));
    update(c, lenb, 8);
    std::ostringstream o; o << std::hex << std::setfill('0');
    for (int i = 0; i < 8; i++) o << std::setw(8) << c.h[i];
    return o.str();
}
}  // namespace sha

std::string sha256Hex(const std::string& data) {
    sha::Ctx c; sha::init(c);
    sha::update(c, (const uint8_t*)data.data(), data.size());
    return sha::final(c);
}

// ---- debug logger --------------------------------------------------------------
static std::ofstream g_log;
void logOpen(const std::string& path) {
    g_log.open(path, std::ios::app);
    if (g_log) g_log << "\n==== multiclient_guard DEV oturum " << nowStr() << " ====\n";
}
void logLine(const std::string& line) {
    if (g_log) g_log << nowStr() << " | " << line << "\n";
}
void logMetric(const Metric& m) {
    if (g_log)
        g_log << nowStr() << " | METRIC " << m.id << " [" << stStr(m.status) << "] "
              << " w=" << m.weight << " ev=" << m.evidence << (m.detail.empty() ? "" : " det=" + m.detail)
              << "\n";
}
void logClose() { if (g_log) g_log.close(); }

// ---- rapor yazdırma --------------------------------------------------------------
void printSeparator() { printf("+--------------------------------------+----------------------------------------+--------+\n"); }
void printHeader(const std::string& title) {
    printf("\n=== %s ===\n", title.c_str());
}
void printMetricRow(const Metric& m, bool verbose) {
    const char* st = stStr(m.status);
    printf("| %-36s | %-38s | %6s |\n", m.id.c_str(), m.evidence.substr(0, 38).c_str(), st);
    if (verbose && !m.detail.empty())
        printf("| %-36s |   -> %s\n", "", m.detail.substr(0, 120).c_str());
}

}  // namespace mg
