// vmd — engine.h
// Skor motoru: ağırlıklı + eşikli + aile-farkındalıklı karar (guided.md Aşama 3 şeması).
#pragma once

#include "types.h"
#include <chrono>
#include <iterator>

namespace vmd {

struct EnginePolicy {
    // Aile katkı tavanları (types.h kDefaultFamilyWeights) ölçeğinde çarpanlar.
    float suspicious_threshold = 0.20f;
    float vm_threshold = 0.42f;
    int   families_for_vm = 3;      // >=3 aile kanıtı → VirtualMachine'e otomatik terfi
    int   families_for_suspicious = 1;
    bool  cross_validate = true;    // genel-geçer aileler (MAC/disk/thermal) tek başına yetmez
};

class Engine {
public:
    ScanReport run(const EnginePolicy& policy = EnginePolicy()) const;

    // Ağırlandırma tablosunu dışarıdan değiştirmek için (parti beslemesi).
    void set_family_weights(const std::vector<FamilyWeight>& w) { weights_ = w; }

private:
    std::vector<FamilyWeight> weights_{std::begin(kDefaultFamilyWeights),
                                       std::end(kDefaultFamilyWeights)};
};

} // namespace vmd
