// livestep — engine/format/pdb.cpp (D11-b: PDBX çekirdeği taşıması — gerçek sembol)
// Kaynak (dosya:satır kanıtı): MVP_GOD_SSS_TIER_SIMULATOR_UI/src/vendor/pdbx_core.cpp
//   Msf::load ............ :38-90    (süperblok + akış dizini yürüyüşü)
//   Msf::streamBytes ..... :92-107   (blok zincirini akış baytlarına ser)
//   parseInfoStream ...... :795-805  (akış 1: GUID + age)
//   scanModuleStream ..... :651-680  (S_GPROC32 0x1110: ad/seg/off/boyut —
//                                     locals Faz 3'ün sembol çözümü için gereksiz)
//   scanGlobalRecords .... :756-793  (S_PUB32 0x110E: seg/off → ad)
//   PdbData::parse ....... :807-849  (akış yürüyüşü: info=1, modüller 5..,
//                                     globals akışı = ≥4096 bayt + >100 PUB32)
//   resolveVAs ........... :851-867  (seg → bölüm VA eşleme; livestep'te
//                                     Section.va zaten imageBase'li)
// TPI/DBI tip veritabanı bilinçli olarak EKLENMEDİ — adres→ad çözümü için
// gerekmez (palmiye: en küçük sadık alt küme).
#include "pdb.h"

#include <algorithm>

namespace livestep {

static inline uint16_t rd16(const uint8_t* p) {
    return (uint16_t)(p[0] | (p[1] << 8));
}
static inline uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline int32_t rdi32(const uint8_t* p) {
    return (int32_t)rd32(p);
}

// ---- yazdırılabilir C-dizesi oku (pdbx readCStr/printableName kalıbı, :640-649)
static bool readCStr(const uint8_t* p, size_t max, std::string& out) {
    size_t n = 0;
    while (n < max && p[n]) {
        if (p[n] < 0x20 || p[n] > 0x7E) return false;
        ++n;
    }
    if (n == 0 || n >= max) return false;
    out.assign((const char*)p, n);
    return true;
}

// ================================================================== MSF 7.00
bool PdbFile::MsfLoad(const std::vector<uint8_t>& raw, std::string& err) {
    if (raw.size() < 0x40) { err = "dosya cok kucuk"; return false; }
    if (std::memcmp(raw.data(), "Microsoft C/C++ MSF 7.00", 24) != 0) {
        err = "MSF 7.00 imzasi yok (bu surum desteklenmiyor)";
        return false;
    }
    blockSize_ = rd32(raw.data() + 0x20);
    numBlocks_ = rd32(raw.data() + 0x28);
    const uint32_t dirBytes = rd32(raw.data() + 0x2C);
    const uint32_t dirMapAddr = rd32(raw.data() + 0x34);
    if (blockSize_ < 512 || blockSize_ > (1 << 16) || (blockSize_ & (blockSize_ - 1))) {
        err = "gecersiz blok boyutu";
        return false;
    }
    data_ = raw;
    if ((uint64_t)numBlocks_ * blockSize_ > raw.size())
        numBlocks_ = (uint32_t)(raw.size() / blockSize_);
    const uint32_t nDirBlocks = (dirBytes + blockSize_ - 1) / blockSize_;
    if ((uint64_t)dirMapAddr * blockSize_ + (uint64_t)nDirBlocks * 4 > raw.size()) {
        err = "dizin adresi tasma";
        return false;
    }
    std::vector<uint8_t> dir;
    dir.reserve(dirBytes);
    const uint8_t* mapBase = raw.data() + (size_t)dirMapAddr * blockSize_;
    for (uint32_t i = 0; i < nDirBlocks; ++i) {
        const uint32_t b = rd32(mapBase + i * 4);
        if (b >= numBlocks_) { err = "dizin blogu gecersiz"; return false; }
        const size_t off = (size_t)b * blockSize_;
        size_t take = blockSize_;
        if (dir.size() + take > dirBytes) take = dirBytes - dir.size();
        dir.insert(dir.end(), data_.begin() + off, data_.begin() + off + take);
    }
    if (dir.size() < 4) { err = "dizin bos"; return false; }
    const uint32_t nStreams = rd32(dir.data());
    size_t p = 4;
    std::vector<uint32_t> sizes(nStreams);
    for (uint32_t i = 0; i < nStreams; ++i) {
        if (p + 4 > dir.size()) { err = "dizin bozuk (1)"; return false; }
        sizes[i] = rd32(dir.data() + p);
        p += 4;
    }
    streams_.resize(nStreams);
    for (uint32_t i = 0; i < nStreams; ++i) {
        const uint32_t s = sizes[i];
        streams_[i].size = s;
        if (s == 0xFFFFFFFF || s == 0) continue;
        const uint32_t nb = (s + blockSize_ - 1) / blockSize_;
        for (uint32_t k = 0; k < nb; ++k) {
            if (p + 4 > dir.size()) { err = "dizin bozuk (2)"; return false; }
            const uint32_t b = rd32(dir.data() + p);
            p += 4;
            if (b >= numBlocks_) { err = "stream blogu gecersiz"; return false; }
            streams_[i].blocks.push_back(b);
        }
    }
    return true;
}

bool PdbFile::StreamBytes(size_t idx, std::vector<uint8_t>& out) const {
    out.clear();
    if (idx >= streams_.size()) return false;
    const Stream& s = streams_[idx];
    if (s.size == 0xFFFFFFFF || s.size == 0) return true;
    out.reserve(s.size);
    for (uint32_t b : s.blocks) {
        if (b >= numBlocks_) return false;
        const size_t off = (size_t)b * blockSize_;
        size_t take = blockSize_;
        if (out.size() + take > s.size) take = s.size - out.size();
        out.insert(out.end(), data_.begin() + off, data_.begin() + off + take);
        if (out.size() >= s.size) break;
    }
    return true;
}

// ================================================================== bilgi akışı
// pdbx_core.cpp:795-805: sigTime@+4 age@+8 GUID@+12 (basit 16 bayt — pekiştirilmiş
// GUID serbest biçim basılır; biz yalnız meta için saklarız).
void PdbFile::ParseInfo(const std::vector<uint8_t>& info) {
    if (info.size() < 32) return;
    age_ = rd32(info.data() + 8);
    const uint8_t* g = info.data() + 12;
    std::snprintf(guid_, sizeof guid_,
        "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X%02X%02X",
        g[3], g[2], g[1], g[0], g[5], g[4], g[7], g[6],
        g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
}

// ================================================================== modül akışı
// pdbx_core.cpp:651-680 — S_GPROC32 (0x1110/0x110F): gövde düzeni
//   pParent@+0 pEnd@+4 pNext@+8 len@+12 DbgStart@+16 DbgEnd@+20 type@+24
//   off@+28 seg@+32(u16) flags@+34(u8) ad@+35
void PdbFile::ScanModuleStream(const std::vector<uint8_t>& buf) {
    const size_t n = buf.size();
    if (n < 200) return;                          // pdbx eşiği
    for (size_t R = 0; R + 44 <= n; ++R) {
        const uint16_t ln = rd16(buf.data() + R);
        const uint16_t kind = rd16(buf.data() + R + 2);
        if (kind != 0x1110 && kind != 0x110F) continue;
        if (ln < 39 || ln > 800 || R + 2 + (size_t)ln > n) continue;
        const uint8_t* body = buf.data() + R + 4;
        const uint32_t pEnd = rd32(body + 4);
        const uint32_t codesz = rd32(body + 12);
        const uint32_t off = rd32(body + 28);
        const uint32_t seg = rd16(body + 32);
        const uint32_t pParent = rd32(body);
        if (seg < 1 || seg > 8) continue;
        if (off > 0x4000000 || codesz > 0x200000) continue;
        if (pEnd > n) continue;
        if (pParent != 0 && pParent > n) continue;
        std::string name;
        if (!readCStr(body + 35, ln - 36, name)) continue;
        Sym s;
        s.seg = seg;
        s.off = off;
        s.size = codesz;
        s.name = name;
        s.isFunc = true;
        syms_.push_back(std::move(s));
        ++nFuncs_;
        R += 2 + (size_t)ln - 1;
    }
}

// ================================================================== globals akışı
// pdbx_core.cpp:756-793 — S_PUB32 (0x110E): gövde: (dolgu)@+0 off@+4 seg@+8(u16)
// ad@+10. 0x110D/0x110C (DATA) da adresli semboldür — pdbx gibi kabul.
void PdbFile::ScanGlobalRecords(const std::vector<uint8_t>& buf) {
    const size_t n = buf.size();
    size_t p = 0;
    while (p + 4 <= n) {
        const uint16_t ln = rd16(buf.data() + p);
        const uint16_t kind = rd16(buf.data() + p + 2);
        if (ln < 2 || p + 2 + (size_t)ln > n) break;
        const uint8_t* body = buf.data() + p + 4;
        const uint8_t* bend = buf.data() + p + 2 + ln;
        if (kind == 0x110E && body + 10 <= bend) {          // PUB32
            const uint32_t off = rd32(body + 4);
            const uint16_t seg = rd16(body + 8);
            std::string nm;
            if (seg >= 1 && seg <= 8 && off <= 0x4000000 && readCStr(body + 10, bend - (body + 10), nm) &&
                nm.size() > 2) {
                Sym s;
                s.seg = seg;
                s.off = off;
                s.name = nm;
                s.isPublic = true;
                syms_.push_back(std::move(s));
                ++nPubs_;
            }
        } else if ((kind == 0x110D || kind == 0x110C) && body + 10 <= bend) {  // DATA
            const uint32_t off = rd32(body + 4);
            const uint16_t seg = rd16(body + 8);
            std::string nm;
            if (seg >= 1 && seg <= 8 && off <= 0x4000000 && readCStr(body + 10, bend - (body + 10), nm) &&
                nm.size() > 1) {
                Sym s;
                s.seg = seg;
                s.off = off;
                s.name = nm;
                syms_.push_back(std::move(s));
            }
        }
        p += 2 + (size_t)ln;
    }
}

// ================================================================== yükle
bool PdbFile::LoadBuffer(const std::vector<uint8_t>& raw, std::string& err) {
    syms_.clear();
    byVa_.clear();
    nFuncs_ = nPubs_ = 0;
    if (!MsfLoad(raw, err)) return false;
    {
        std::vector<uint8_t> info;
        if (StreamBytes(1, info)) ParseInfo(info);
    }
    // modül akışları: 5.. (pdbx :818-823 — TPI(2) atlandı, DBI(3) alt akışlarını
    // doğrudan taramıyoruz; modül sembolleri üst düzey akışlarda gezer)
    for (size_t i = 5; i < streams_.size(); ++i) {
        std::vector<uint8_t> buf;
        if (!StreamBytes(i, buf)) continue;
        if (buf.size() < 200) continue;
        ScanModuleStream(buf);
    }
    // globals akışı: en çok PUB32 barındıran ≥4096 baytlık akış (pdbx :824-846)
    {
        size_t bestCount = 0;
        std::vector<uint8_t> bestBuf;
        for (size_t i = 5; i < streams_.size(); ++i) {
            std::vector<uint8_t> buf;
            if (!StreamBytes(i, buf)) continue;
            if (buf.size() < 4096) continue;
            size_t cnt = 0, p = 0;
            while (p + 4 <= buf.size()) {
                const uint16_t ln = rd16(buf.data() + p);
                const uint16_t kind = rd16(buf.data() + p + 2);
                if (ln < 2 || p + 2 + (size_t)ln > buf.size()) break;
                if (kind == 0x110E && ln >= 12) {
                    const uint8_t* body = buf.data() + p + 4;
                    const uint16_t seg = rd16(body + 8);
                    if (seg >= 1 && seg <= 8) ++cnt;
                }
                p += 2 + (size_t)ln;
            }
            if (cnt > bestCount) { bestCount = cnt; bestBuf = std::move(buf); }
        }
        if (bestCount > 100) ScanGlobalRecords(bestBuf);
    }
    return true;
}

bool PdbFile::Load(const char* path, std::string& err) {
    FILE* f = std::fopen(path, "rb");
    if (!f) { err = std::string("dosya acilamadi: ") + path; return false; }
    if (std::fseek(f, 0, SEEK_END) != 0) { std::fclose(f); err = "boyut alinamadi"; return false; }
    const long long sz = (long long)std::ftell(f);
    std::rewind(f);
    if (sz < 0 || sz > (1LL << 32)) { std::fclose(f); err = "dosya boyutu okunamadi"; return false; }
    std::vector<uint8_t> raw((size_t)sz);
    if (sz > 0 && std::fread(raw.data(), 1, (size_t)sz, f) != (size_t)sz) {
        std::fclose(f);
        err = "dosya okunamadi";
        return false;
    }
    std::fclose(f);
    return LoadBuffer(raw, err);
}

// ================================================================== VA çözümü
// pdbx resolveVAs (:851-867): seg → PE bölüm VA'sı (1 tabanlı; Section.va
// livestep'te imageBase DAHİL — pe.cpp:159 kuralı).
bool PdbFile::ResolveSections(const std::vector<uint64_t>& secVa) {
    bool any = false;
    for (auto& s : syms_) {
        if (s.seg >= 1 && (size_t)s.seg <= secVa.size()) {
            s.va = secVa[s.seg - 1] + s.off;
            any = true;
        } else {
            s.va = 0;
        }
    }
    // eş-VA'da fonksiyon öncelikli (küçük boyut önce — gövde sınırı keskin)
    std::stable_sort(syms_.begin(), syms_.end(), [](const Sym& a, const Sym& b) {
        if (a.va != b.va) return a.va < b.va;
        if (a.isFunc != b.isFunc) return a.isFunc;       // fonksiyon önce
        return a.size < b.size;                          // küçük gövde önce
    });
    byVa_.clear();
    for (size_t i = 0; i < syms_.size(); ++i)
        if (syms_[i].va)
            if (!byVa_.count(syms_[i].va)) byVa_[syms_[i].va] = i;
    return any;
}

// ================================================================== arama
// Kesin eşleşme → ad; gövde içi → ad+0xN (GPROC32 boyutu kadar); dışarı → boş.
bool PdbFile::Lookup(uint64_t va, std::string& out) const {
    auto it = byVa_.upper_bound(va);
    if (it == byVa_.begin()) return false;
    --it;
    const Sym& s = syms_[it->second];
    if (s.va == va) { out = s.name; return true; }
    if (s.isFunc && va < s.va + s.size) {
        char off[24];
        std::snprintf(off, sizeof off, "+0x%llx", (unsigned long long)(va - s.va));
        out = s.name + off;
        return true;
    }
    // hedef büyük-sembole denk değilse en yakın GPROC gövdesi dışına düşmüştür;
    // PUB32'lerde boyut yok → yalnız kesin eşleşme (üstte ele alındı).
    return false;
}

}  // namespace livestep
