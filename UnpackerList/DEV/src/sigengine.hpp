// ============================================================================
// THANOS — sigengine.hpp / sigengine.cpp   [T — Power Stone]
// PEiD userdb imza motoru: trie eşleştirme + EP/tam-dosya/bölüm-başı modları
//
// Kaynaklar:
//  - packing-box/peid db/__init__.py (GPL-3): trie + 3 mod (ep_only/section_start/full)
//  - neoz/peid-rs (MIT)                     : Normal/Deep/Hardcore mod ayrımı, first-byte bucket
//  - flaxa/peid-c (MIT)                     : C trie referansı, yarım-joker
//  - wolfram77web/app-peid readme           : orijinal PEiD v0.95 mod dokümantasyonu
//  - imza DB: signatures/peid_master.sig (6.074 imza, 10 kaynağin birleşimi)
// ============================================================================
#pragma once
#include "common.hpp"
#include <unordered_map>
#include <memory>

namespace thanos {

struct SigRecord {
    std::string name;
    std::vector<uint16_t> tokens;   // 0-255 bayt, 0x100 = joker
    bool epOnly = true, sectionStart = false;
    std::string source;
};

// Packer ailesi normalizasyonu (FFRI rce_label_convert.json + PyPackerDetect sözlüğü + DIE adları)
std::string normalizeFamily(const std::string& sigName);

class SigEngine {
public:
    // userdb formatlı dosya yükle. Dönen: imza sayısı (-1: dosya yok)
    int load(const std::string& path);

    // EP modu: EP'den itibaren trie yürüt (Normal/Deep kapsamı)
    std::vector<Match> matchEP(const BinaryInfo& bin, size_t extraBytes = 0) const;

    // Hardcore modu: tüm dosyada ara (full-file imzaları)
    std::vector<Match> matchFull(const BinaryInfo& bin, size_t maxScan = 16 * 1024 * 1024) const;

    // bölüm başları (section_start_only imzaları)
    std::vector<Match> matchSectionStarts(const BinaryInfo& bin) const;

    size_t count() const { return records_.size(); }
    size_t epCount() const { return epCount_; }
    size_t fullCount() const { return fullCount_; }
    size_t maxDepth() const { return maxDepth_; }
    const std::vector<SigRecord>& records() const { return records_; }

private:
    struct Node {
        std::unordered_map<uint16_t, std::unique_ptr<Node>> children;
        std::vector<int> matches;   // records_ indeksleri
    };
    std::unique_ptr<Node> root_ = std::make_unique<Node>();
    std::vector<SigRecord> records_;
    size_t epCount_ = 0, fullCount_ = 0, maxDepth_ = 0;

    void insert(const SigRecord& rec, int idx);
    // belirli offsetten trie yürüt; topla
    void walk(const uint8_t* d, size_t n, size_t startOff, std::vector<Match>& out) const;
};

} // namespace thanos
