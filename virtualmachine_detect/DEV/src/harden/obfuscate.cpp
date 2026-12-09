// vmd — obfuscate.cpp (harden)
// Derleme anı sabit gizleme çözücüsü — sabitler .rodata'da açık durmaz (VMP cpCryptValues).
#include "vmd/harden.h"

namespace vmd {

std::string obf_decode(const char* enc, std::size_t len) {
    std::string out;
    out.reserve(len);
    for (std::size_t i = 0; i < len; ++i) {
        // şifrelemenin tersi: rot'un tersi, sonra xor
        const unsigned x = (unsigned char)enc[i];
        const unsigned r = ((x << 3) | (x >> 5)) & 0xFF;   // enc: (x>>3)|(x<<5)
        out.push_back((char)(r ^ (0x5B + (i & 0x0F))));
    }
    return out;
}

} // namespace vmd
