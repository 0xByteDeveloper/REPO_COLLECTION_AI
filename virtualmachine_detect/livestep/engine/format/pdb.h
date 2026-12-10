// livestep — engine/format/pdb.h (D11-b: PDBX/PDBless motor taşınması)
// Kaynak: MVP_GOD_SSS_TIER_SIMULATOR_UI/src/vendor/pdbx_core.cpp (PDBX çekirdeği
// — MSF 7.00 + PDB sembol kayıtları; dosya:satır kanıtları koddaki yorumlarda).
// Görev: "PDBX/PDBless motor taşınması (gerçek sembol çözümü)" — pdbless
// call-hedef taramasının (Faz 3) ÜZERİNE gerçek PDB sembol katmanı: bir PDB
// dosyası yüklenince sym/bt/apilog GERÇEK sembol adlarıyla çözülür.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <map>

namespace livestep {

class PdbFile {
public:
    // MSF 7.00 konteyneri + sembol akışlarını ayrıştır. Tipler (TPI) adres
    // çözümü için gerekmediğinden atlanır — odak: S_GPROC32 + S_PUB32.
    bool Load(const char* path, std::string& err);
    bool LoadBuffer(const std::vector<uint8_t>& raw, std::string& err);

    // ---- sonuç: sembol kayıtları
    struct Sym {
        uint32_t seg = 0;         // pdb bölüm no (1 tabanlı)
        uint32_t off = 0;         // bölüm-göreli ofset
        uint32_t size = 0;        // kod boyutu (yalnız GPROC32)
        std::string name;
        bool isFunc = false;      // S_GUBPROC32
        bool isPublic = false;    // S_PUB32
        uint64_t va = 0;          // ResolveSections() sonrası geçerli
    };
    const std::vector<Sym>& Symbols() const { return syms_; }

    // seg/off → VA: PE bölüm listesi (1 tabanlı pdb bölüm no → index-1) ile.
    // secVa[i] = imageBase dahil VA (livestep PE Section.va kuralı).
    bool ResolveSections(const std::vector<uint64_t>& secVa);

    // en yakın sembol: kesin eşleşme ya da gövde içi → "ad+0xN"
    bool Lookup(uint64_t va, std::string& out) const;

    // meta
    const char* Guid() const { return guid_; }
    uint32_t Age() const { return age_; }
    size_t StreamCount() const { return streams_.size(); }
    size_t FuncCount() const { return nFuncs_; }
    size_t PubCount() const { return nPubs_; }
    const char* Error() const { return err_.c_str(); }

private:
    // ---- MSF 7.00 (pdbx_core.cpp:38-107 birebir taşıma)
    struct Stream { uint32_t size = 0; std::vector<uint32_t> blocks; };
    std::vector<uint8_t> data_;
    uint32_t blockSize_ = 0, numBlocks_ = 0;
    std::vector<Stream> streams_;
    bool MsfLoad(const std::vector<uint8_t>& raw, std::string& err);
    bool StreamBytes(size_t idx, std::vector<uint8_t>& out) const;

    std::vector<Sym> syms_;
    std::map<uint64_t, size_t> byVa_;   // va → syms_ index (küçükten büyüğe)
    char guid_[64] = {};
    uint32_t age_ = 0;
    size_t nFuncs_ = 0, nPubs_ = 0;
    std::string err_;

    void ParseInfo(const std::vector<uint8_t>& info);
    void ScanModuleStream(const std::vector<uint8_t>& buf);
    void ScanGlobalRecords(const std::vector<uint8_t>& buf);
};

}  // namespace livestep
