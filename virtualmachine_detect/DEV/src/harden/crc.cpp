// vmd — crc.cpp (harden)
// Kendini-doğrulama: kendi program imajını FNV-1a ile özetle, sonra yeniden doğrula.
// Linux: /proc/self/exe tüm dosya; Windows: modül .text bölümü (loader.cc deseni).
#include "vmd/harden.h"

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
#endif

#include <cstdio>
#include <vector>

namespace vmd {

uint64_t fnv1a64(const void* data, size_t len) {
    const unsigned char* p = (const unsigned char*)data;
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < len; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}

namespace {

uint64_t hash_current_image() {
#if defined(VMD_OS_LINUX)
    std::FILE* f = std::fopen("/proc/self/exe", "rb");
    if (!f) return 0;
    std::vector<unsigned char> buf(65536);
    uint64_t h = 1469598103934665603ull;
    size_t n;
    while ((n = std::fread(buf.data(), 1, buf.size(), f)) > 0) {
        for (size_t i = 0; i < n; ++i) { h ^= buf[i]; h *= 1099511628211ull; }
    }
    std::fclose(f);
    return h;
#else
    // Windows: kendi modülünün .text bölümünü özetle (D2'de PE başlık yürüyüşü tamamlanır).
    HMODULE mod = GetModuleHandleW(nullptr);
    if (!mod) return 0;
    const unsigned char* base = (const unsigned char*)mod;
    return fnv1a64(base, 0x1000);  // tohum: ilk sayfa — D2'de .text boyutuyla değişir
#endif
}

} // namespace

SelfCheck& SelfCheck::get() {
    static SelfCheck inst;
    return inst;
}

void SelfCheck::establish() {
    baseline_ = hash_current_image();
    established_ = baseline_ != 0;
}

bool SelfCheck::verify() {
    if (!established_) return true;
    return hash_current_image() == baseline_;
}

} // namespace vmd
