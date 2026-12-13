// ============================================================================
//  hardcore_table.h — HARDCORE_EAT 187K evreninin ÖLÇÜLMÜŞ teknik tablosu.
//  Kaynak: HARDCORE/hardcore_report.json (technique_repos) — GithubEater
//  MOD-14, gh_hardcore.py multiclient uyarlaması (AI_TOOLS 7480b94).
//  Hiçbir sayı elle yazılmamıştır; rapordan üretilmiştir.
// ============================================================================
#pragma once
#include <string>
#include <vector>

namespace mg {

struct HardcoreFamily {
    const char* family;    // hardcore ailesi (gh_hardcore.py TECH_LITERALS)
    const char* cppMetric; // DEV C++ karşılığı (COVERAGE.md)
    long        repos;     // kaç repoda görüldü (ölçülmüş)
    long        hits;      // toplam literal vuruşu (ölçülmüş)
};

// 187.675 repoluk evrenin canlı satır analizi (2.1G satır / 92,9 GB kod)
extern const std::vector<HardcoreFamily>& hardcoreUniverse();

struct HardcoreSummary {
    long reposProcessed;   // 187.675
    long reposLive;        // 178.315
    long long lines;       // 2.105.724.301
    long long codeBytes;   // 92.896.510.217
    long codeFiles;        // 8.728.817
    double downloadMb;     // 363.496
    double repoPerSec;     // 18,3 (canlı ilerlemeden)
};
const HardcoreSummary& hardcoreSummary();

// Tabloyu konsola döker (mcg --hardcore)
void printHardcoreUniverse();

}  // namespace mg
