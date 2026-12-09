// vmd — harden.h
// Sertleştirme katmanı: (i) DERLEME ANI sabit gizleme (constexpr xor+rot — VMP
// cpCryptValues yaklaşımı), (ii) kendini-doğrulama bütünlüğü (ExportedIsValidImageCRC deseni).
#pragma once

#include "platform.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace vmd {

// ---- derleme anı şifreleme ------------------------------------------------
constexpr size_t obf_strlen(const char* s) { return *s ? 1 + obf_strlen(s + 1) : 0; }

constexpr char obf_enc_char(char c, size_t i) {
    const unsigned x = (unsigned char)c ^ (unsigned char)(0x5B + (i & 0x0F));
    return (char)((x >> 3) | (x << 5));
}

template <std::size_t N>
struct ObfBuf {
    char d[N];
    constexpr ObfBuf(const char (&s)[N]) : d{} {
        for (std::size_t i = 0; i < N; ++i) d[i] = obf_enc_char(s[i], i);
    }
};

std::string obf_decode(const char* enc, std::size_t len);

// VMD_OBF("VMwareVMware") → ilk kullanımda çözülen gizli dizge.
#define VMD_OBF(s)                                                              \
    ([]() -> const std::string& {                                               \
        static constexpr ::vmd::ObfBuf<sizeof(s)> vmd_enc_##__LINE__(s);         \
        static const std::string vmd_dec_##__LINE__ =                            \
            ::vmd::obf_decode(vmd_enc_##__LINE__.d, sizeof(s) - 1);              \
        return vmd_dec_##__LINE__;                                              \
    }())

// ---- bütünlük ---------------------------------------------------------------
uint64_t fnv1a64(const void* data, size_t len);

class SelfCheck {
public:
    static SelfCheck& get();
    void establish();   // açılışta referans değerini kur (bir kez)
    bool verify();      // sonra doğrula — false = kodu değiştirilmiş (tamper)
private:
    uint64_t baseline_ = 0;
    bool established_ = false;
};

} // namespace vmd
