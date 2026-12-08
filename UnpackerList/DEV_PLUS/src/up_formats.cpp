// ============================================================================
// DEV_PLUS — up_formats.cpp
// Biçim çıkarıcıları (gömeç/ayıklayıcı): PyInstaller · asar (Electron) · wxapkg
// Kaynaklar: DEEP korpusu (extremecoders-re/pyinstxtractor, Ackites/KillWxapkg,
// electron/asar) semantiği — C++17 sıfır bağımlılık (DEFLATE: ziparc.hpp).
// ============================================================================
#include "up_formats.hpp"
#include "up_algo.hpp"
#include <cstring>
#include <algorithm>
#include <filesystem>

namespace thanos { namespace up {

// ============================================================ PyInstaller
// pyinstxtractor semantiği: yürütülebilir sonuna iliştirilmiş arşiv;
// tanımlama bilgisi (cookie): "MEI\014\013\012\013\016" + 24 bayt
//   [magic(8)][lengthofPackage(4)][toc(4)][tocLen(4)][pyvers(4)]
// TOC girdisi: [entryLen(4)][entryPos(4)][cmprsdDataSize(4)][uncmprsdDataSize(4)]
//              [cmprsFlag(1)][typeCmprsData(1)][ad...]
static const char MEI_MAGIC[9] = "MEI\x0c\x0b\x0a\x0b\x0e";

bool pyinstaller_extract(const uint8_t* d, size_t n, const std::string& outDir,
                         PyiResult* r) {
    PyiResult dummy;
    PyiResult& res = r ? *r : dummy;
    res = PyiResult{};
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    if (n < 24) { res.error = "dosya cok kisa"; return false; }

    // tanımlama bilgisini sondan ara (paket birden çok eklenmiş olabilir — en son geçerli)
    size_t cookiePos = 0;
    {
        // PyInstaller: cookie en sonda; yine de pencere içinde tara
        size_t lo = n >= 4096 ? n - 4096 : 0;
        for (size_t p = n - 24 + 1; p-- > lo; ) {
            if (memcmp(d + p, MEI_MAGIC, 8) == 0) { cookiePos = p; break; }
        }
        // bulunamadiysa tam tarama (buyuk dosyalar)
        if (!cookiePos) {
            for (size_t p = n - 24 + 1; p-- > 0; )
                if (memcmp(d + p, MEI_MAGIC, 8) == 0) { cookiePos = p; break; }
        }
    }
    if (!cookiePos) { res.error = "MEI cookie bulunamadi (PyInstaller degil?)"; return false; }
    if (cookiePos + 24 > n) { res.error = "cookie tasma"; return false; }
    // Iki cookie duzeni: klasik LE 24 bayt (<=5.x) · 6.x BE 88 bayt (!8sIIII64s)
    uint32_t pkgLen = 0, tocPos = 0, tocLen = 0;
    size_t cookieEnd = 0;
    bool v6 = false;
    {
        // 6.x: BE alanlar + pylib_name[64]
        uint32_t p6 = getbe32(d + cookiePos + 8);
        uint32_t t6 = getbe32(d + cookiePos + 12);
        uint32_t l6 = getbe32(d + cookiePos + 16);
        if (p6 && p6 <= n && t6 + l6 <= p6 && cookiePos + 88 <= n && cookiePos + 88 >= p6) {
            pkgLen = p6; tocPos = t6; tocLen = l6;
            res.pyvers = getbe32(d + cookiePos + 20);
            cookieEnd = cookiePos + 88;
            v6 = true;
        } else {
            pkgLen = rd32(d + cookiePos + 8);
            tocPos = rd32(d + cookiePos + 12);
            tocLen = rd32(d + cookiePos + 16);
            res.pyvers = rd32(d + cookiePos + 20);
            cookieEnd = cookiePos + 24;
        }
    }
    if (pkgLen == 0 || pkgLen > n) { res.error = "lengthofPackage gecersiz"; return false; }
    if (cookieEnd < pkgLen) { res.error = "paket boyut uyusmazligi"; return false; }
    size_t archStart = cookieEnd - pkgLen;
    if (tocPos + tocLen > pkgLen) { res.error = "TOC tasma"; return false; }
    const uint8_t* toc = d + archStart + tocPos;
    const uint8_t* tocEnd = toc + tocLen;

    // TOC yürüyüşü
    const uint8_t* q = toc;
    while (q + 18 <= tocEnd) {
        uint32_t entryLen, entryPos, csize, usize;
        uint8_t cflag, etype;
        if (v6) {   // !IIIIBc — BE
            entryLen = getbe32(q);
            entryPos = getbe32(q + 4);
            csize = getbe32(q + 8);
            usize = getbe32(q + 12);
            cflag = q[16];
            etype = q[17];
        } else {
            entryLen = rd32(q);
            entryPos = rd32(q + 4);
            csize = rd32(q + 8);
            usize = rd32(q + 12);
            cflag = q[16];
            etype = q[17];
        }
        if (entryLen < 18 || q + entryLen > tocEnd) break;
        const char* name = (const char*)q + 18;
        size_t nameLen = entryLen - 18;
        if (archStart + entryPos + csize > n) break;

        // veri
        std::vector<uint8_t> data;
        if (cflag) {
            std::vector<uint8_t> out;
            const uint8_t* csrc = d + archStart + entryPos;
            // PyInstaller: zlib tam akisi (RFC1950: 2 bayt baslik + ham veri + adler32)
            bool inflated = false;
            if (csize > 6 && (csrc[0] & 0x0f) == 8 && ((csrc[0] << 8) | csrc[1]) % 31 == 0) {
                std::vector<uint8_t> raw;
                if (deflate_inflate(csrc + 2, csize - 6, raw) && raw.size() == usize) {
                    out = std::move(raw);
                    inflated = true;
                }
            }
            if (!inflated && deflate_inflate(csrc, csize, out) && out.size() == usize) inflated = true;
            if (!inflated) {
                res.entries.push_back({std::string(name, nameLen), etype, 0, nullptr, "cozulemedi"});
                q += entryLen;
                continue;
            }
            data = std::move(out);
        } else {
            data.assign(d + archStart + entryPos, d + archStart + entryPos + csize);
        }
        // ad: 's'/'m' -> .pyc eki
        std::string fname(name, nameLen);
        if (etype == 's' || etype == 'm' || etype == 'M') {
            if (fname.size() < 4 || fname.compare(fname.size() - 4, 4, ".pyc") != 0)
                fname += ".pyc";
        }
        res.entries.push_back({fname, etype, data.size(), nullptr, "ok"});
        if (!outDir.empty()) {
            std::string path = outDir + (outDir.back() == '/' ? "" : "/") + fname;
            FILE* f = fopen(path.c_str(), "wb");
            if (f) { fwrite(data.data(), 1, data.size(), f); fclose(f); res.written++; }
        }
        q += entryLen;
    }
    res.ok = !res.entries.empty();
    res.magicPos = cookiePos;
    char buf[160];
    snprintf(buf, sizeof buf, "arşiv=%u bayt @%zu, TOC=%u girdi, pyvers=%u",
             pkgLen, archStart, (unsigned)res.entries.size(), res.pyvers);
    res.detail = buf;
    return res.ok;
}

// ============================================================ asar (Electron)
// Biçim: [u32 BE: headerSize][u32 BE: jsonSize][JSON (headerSize-8, 4-bayt hizali)]
//        + dosya verileri. JSON: {"files": {ad: {"offset": "N", "size": "M"}}}
// (offset'ler veri bölgesi başına göre)
bool asar_extract(const uint8_t* d, size_t n, const std::string& outDir,
                  AsarResult* r) {
    AsarResult dummy;
    AsarResult& res = r ? *r : dummy;
    res = AsarResult{};
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    if (n < 16) { res.error = "cok kisa"; return false; }
    uint32_t headerSize = getbe32(d);
    uint32_t jsonSize = getbe32(d + 4);
    if (headerSize < 8 || jsonSize == 0 || headerSize > n || jsonSize > headerSize) {
        res.error = "asar basligi gecersiz"; return false;
    }
    if ((size_t)headerSize + 8 > n) { res.error = "baslik tasma"; return false; }
    // JSON: d+8 .. d+8+jsonSize
    std::string json((const char*)d + 8, jsonSize);
    size_t dataStart = headerSize;           // veri bölgesi (header blok tamami)
    // basit JSON taramasi: "ad": {"offset": "N", "size": "M"}
    size_t pos = 0;
    size_t count = 0;
    auto extractNum = [&](const std::string& key, size_t from, uint32_t* out) -> bool {
        std::string pat = "\"" + key + "\":\"";
        size_t p = json.find(pat, from);
        if (p == std::string::npos) return false;
        p += pat.size();
        uint32_t v = 0;
        while (p < json.size() && json[p] >= '0' && json[p] <= '9') { v = v * 10 + (json[p] - '0'); ++p; }
        *out = v;
        return true;
    };
    while (true) {
        size_t offPos = json.find("\"offset\":\"", pos);
        if (offPos == std::string::npos) break;
        uint32_t off = 0, sz = 0;
        bool ok1 = extractNum("offset", pos, &off);
        bool ok2 = extractNum("size", pos, &sz);
        if (!ok1 || !ok2) break;
        // ad: onceki "ad": { kalibindan
        size_t nameQuote = json.rfind("\":{", offPos);
        if (nameQuote != std::string::npos) {
            size_t s = json.rfind('"', nameQuote - 1);   // acilis tirnagi (nameQuote'in kendisi degil)
            if (s != std::string::npos && s + 1 < nameQuote) {
                std::string nm = json.substr(s + 1, nameQuote - s - 1);
                if (!nm.empty()) {
                    res.entries.push_back({nm, off, sz, "ok"});
                    if (!outDir.empty() && off + sz <= n - dataStart) {
                        std::string path = outDir + (outDir.back() == '/' ? "" : "/") + nm;
                        FILE* f = fopen(path.c_str(), "wb");
                        if (f) { fwrite(d + dataStart + off, 1, sz, f); fclose(f); res.written++; }
                    }
                }
            }
        }
        pos = offPos + 9;
        if (++count > 100000) break;
    }
    res.ok = !res.entries.empty();
    char buf[128];
    snprintf(buf, sizeof buf, "baslik=%u JSON=%u veri@%zu, %zu dosya",
             headerSize, jsonSize, dataStart, res.entries.size());
    res.detail = buf;
    return res.ok;
}

// ============================================================ wxapkg (WeChat)
// Biçim (korpus: KillWxapkg / wxappUnpacker):
//   [0xBE][4B BE: ayirma][4B BE: indexLength][4B BE: dataLength]
//   index: [4B BE: dosya sayisi] + dosya basina:
//          [4B BE: adLen][ad][4B BE: ofset][4B BE: boyut]
//   veri: index sonrasi (0xED ile biter)
bool wxapkg_extract(const uint8_t* d, size_t n, const std::string& outDir,
                    WxaResult* r) {
    WxaResult dummy;
    WxaResult& res = r ? *r : dummy;
    res = WxaResult{};
    if (!outDir.empty()) { std::error_code ec; std::filesystem::create_directories(outDir, ec); }
    if (n < 14) { res.error = "cok kisa"; return false; }
    if (d[0] != 0xBE) { res.error = "0xBE magic yok"; return false; }
    uint32_t reserved = getbe32(d + 1);
    uint32_t indexLen = getbe32(d + 5);
    uint32_t dataLen = getbe32(d + 9);
    if (13 + indexLen > n) { res.error = "index tasma"; return false; }
    const uint8_t* idx = d + 13;
    const uint8_t* idxEnd = idx + indexLen;
    if (idx + 4 > idxEnd) { res.error = "index bos"; return false; }
    uint32_t fileCount = getbe32(idx);
    size_t dataStart = 13 + indexLen;
    const uint8_t* q = idx + 4;
    for (uint32_t fi = 0; fi < fileCount && q + 12 <= idxEnd; ++fi) {
        uint32_t nameLen = getbe32(q);
        q += 4;
        if (q + nameLen + 8 > idxEnd) break;
        std::string name((const char*)q, nameLen);
        q += nameLen;
        uint32_t off = getbe32(q);
        uint32_t sz = getbe32(q + 4);
        q += 8;
        if (off + sz > dataLen || dataStart + off + sz > n) {
            res.entries.push_back({name, off, sz, "tasma"});
            continue;
        }
        res.entries.push_back({name, off, sz, "ok"});
        if (!outDir.empty()) {
            std::string path = outDir + (outDir.back() == '/' ? "" : "/") + name;
            FILE* f = fopen(path.c_str(), "wb");
            if (f) { fwrite(d + dataStart + off, 1, sz, f); fclose(f); res.written++; }
        }
    }
    res.ok = !res.entries.empty();
    char buf[128];
    snprintf(buf, sizeof buf, "index=%u veri=%u, %zu dosya (0xED=%s)",
             indexLen, dataLen, res.entries.size(),
             (n >= 13 + indexLen + dataLen && d[13 + indexLen + dataLen] == 0xED) ? "evet" : "hayir");
    res.detail = buf;
    (void)reserved;
    return res.ok;
}

}} // namespace
