#include "analyzer.hpp"
#include "sigengine.hpp"
#include <cstdio>
#include <cmath>

namespace thanos {

// ============================================================================
// [A] Entropi motoru
// ============================================================================
EngineResult EntropyEngine::run(BinaryInfo& bin, EntropyDetail& detail) {
    EngineResult r;
    r.stone = 'A';
    r.key = "entropy";
    r.name = "A — Entropi & İstatistik Analizi";
    double t0 = nowMs();
    int score = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    const size_t MAX_SCAN = 64 * 1024 * 1024;   // entropy-map MAX_SCAN
    size_t n = std::min(bin.data.size(), MAX_SCAN);
    if (!n) { r.verdict = Verdict::UNKNOWN; r.ms = nowMs() - t0; return r; }

    // Spinel bütçesi: data.len*32 + 16MiB — hostil dosyalarda kuadratik patlama engeli
    uint64_t budget = (uint64_t)bin.data.size() * 32 + 16ull * 1024 * 1024;

    // ---- dosya-geneli ----
    EntropyStats fs = entropyStats(bin.data.data(), n);
    detail.fileEntropy = fs.entropy;
    detail.chiSquare = fs.chiSquare;
    detail.printable = fs.printable;
    detail.zeroRatio = fs.zeroRatio;
    if (fs.entropy >= 7.2 && n >= 256)   // Spinel: min_packed_size
        add("A.FILE_ENTROPY", "Dosya entropisi yüksek (sıkıştırılmış/şifreli)",
            std::string("H=") + std::to_string(fs.entropy).substr(0, 5) + " — " + entropyClass(fs.entropy),
            fs.entropy >= 7.5 ? Sev::HIGH : Sev::MEDIUM, "", "Spinel/pe-anomaly");
    else if (fs.entropy >= 6.8)
        add("A.FILE_ENTROPY_ELEV", "Dosya entropisi yükselmiş",
            std::string("H=") + std::to_string(fs.entropy).substr(0, 5), Sev::LOW, "", "pe-anomaly");

    // ---- bölüm bazlı ----
    auto isDebugSection = [&](const std::string& nm) {   // packlab debug-muafiyeti
        std::string l = toLower(nm);
        return l.find("debug") != std::string::npos || l.find("symtab") != std::string::npos ||
               l.find("strtab") != std::string::npos || l == ".comment" || l.find("note") == 0;
    };
    double maxCode = -1; std::string maxCodeName;
    for (auto& s : bin.sections) {
        if (!s.rawsize || s.rawoff >= bin.data.size()) continue;
        // ölçülen bayt: min(raw, vsize) (Spinel — hizalama padding'i dışla) — debug muaf (packlab)
        uint64_t meas = std::min<uint64_t>(s.rawsize, s.vsize ? s.vsize : s.rawsize);
        meas = std::min<uint64_t>(meas, 8 * 1024 * 1024);
        if ((uint64_t)s.rawoff + meas > bin.data.size()) meas = bin.data.size() - s.rawoff;
        if (meas < 256 || isDebugSection(s.name)) continue;    // Spinel min_packed_size=256
        if ((uint64_t)meas > budget) { s.entropy = -1; continue; } // bütçe tükendi
        EntropyStats st = entropyStats(&bin.data[s.rawoff], (size_t)meas);
        s.entropy = st.entropy;
        bool rsrcExempt = toLower(s.name).find("rsrc") != std::string::npos;  // PE-Informer .rsrc muafiyeti
        bool exec = s.peExec;
        if (exec && !rsrcExempt) {
            if (st.entropy > maxCode) { maxCode = st.entropy; maxCodeName = s.name; }
            if (st.entropy >= 7.2)
                add("A.SEC_ENTROPY", "Kod bölümü entropisi yüksek",
                    s.name + " H=" + std::to_string(st.entropy).substr(0, 5) + " (" + entropyClass(st.entropy) + ")",
                    st.entropy >= 7.4 ? Sev::HIGH : Sev::MEDIUM, "", "Spinel/PE-Informer");
        } else if (!rsrcExempt && st.entropy >= 7.6) {
            add("A.SEC_ENTROPY_HIGH", "Bölüm entropisi çok yüksek",
                s.name + " H=" + std::to_string(st.entropy).substr(0, 5), Sev::MEDIUM, "", "DIE-Zprotect/VMProtect");
        }
        // DIE sezgisel eşikleri: Themida >= 7.5, VMProtect/Zprotect > 7.6
        if (st.entropy >= 7.5 && exec)
            add("A.PROTECTOR_ENTROPY", "Protector-seviye entropi",
                s.name + " H=" + std::to_string(st.entropy).substr(0, 5) + " (Themida/VMProtect bandı)", Sev::HIGH, "", "DIE protector_*.sg");
    }
    detail.codeEntropy = maxCode;
    detail.codeSection = maxCodeName;

    // ---- overlay entropisi ----
    if (bin.overlay.present && bin.overlay.size >= 256 && bin.overlay.offset < bin.data.size()) {
        size_t ov = std::min<uint64_t>(bin.overlay.size, 4 * 1024 * 1024);
        EntropyStats os = entropyStats(&bin.data[bin.overlay.offset], ov);
        bin.overlay.entropy = os.entropy;
        if (os.entropy >= 7.0)
            add("A.OVERLAY_ENTROPY", "Overlay sıkıştırılmış görünüyor",
                "H=" + std::to_string(os.entropy).substr(0, 5), Sev::MEDIUM, "", "DIE overlay kuralları");
    }

    // ---- kayan pencere + bölgeler (Spinel varsayılanları: window=min(1024,len), step=win/4) ----
    size_t win = std::min<size_t>(1024, n);
    size_t step = std::max<size_t>(win / 4, 1);
    detail.window = win; detail.step = step;
    detail.windowEntropy = slidingWindowEntropy(bin.data.data(), n, win, step);
    detail.hotRegions = findHighEntropyRegions(detail.windowEntropy, win, step, 7.2);
    if (detail.hotRegions.size() == 1 && detail.hotRegions[0].end - detail.hotRegions[0].start >= n / 2)
        add("A.UNIFORM_HIGH", "Dosyanın tamamı yüksek entropili tek bölge",
            "tekdüze sıkıştırma/şifreleme deseni", Sev::MEDIUM, "", "entropy-map regions");

    // ---- entropy-map sinyalleri ----
    if (fs.zeroRatio > 0.9) add("A.SPARSE", "Dosya çoğunlukla null bayt", "zero=" + std::to_string(int(fs.zeroRatio * 100)) + "%", Sev::INFO, "", "entropy-map");
    if (fs.printable > 0.8 && fs.entropy < 4.0) r.findings.push_back({"A.TEXT_LIKE", "Metin ağırlıklı içerik", "printable=" + std::to_string(int(fs.printable * 100)) + "%", Sev::INFO, "", "entropy-map"});

    r.score = std::min(100, score);
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong || r.score >= 45 ? Verdict::PACKED : r.score >= 20 ? Verdict::SUSPICIOUS : Verdict::CLEAN;
    r.ms = nowMs() - t0;
    return r;
}

// ============================================================================
// [N] Metadata motoru
// ============================================================================
std::string MetadataEngine::linkerFromRich(const BinaryInfo& bin) {
    if (!bin.hasRich) return "";
    uint32_t bestBuild = 0; std::string best;
    for (auto& [compid, build, count] : bin.richEntries) {
        if (build > bestBuild) {
            // CompId tablosunda tam 32-bit değeri aranır: (compid<<16)|build (PE-Informer)
            extern const char* richCompidLookup(uint32_t compid, uint16_t build);
            const char* nm = richCompidLookup(compid, build);
            if (nm && *nm) { bestBuild = build; best = nm; }
        }
    }
    return best;
}

std::string MetadataEngine::linkerFromFallback(const BinaryInfo& bin) {
    // PE-Informer GetLinkerStringWithoutRich tablosu
    // (Major.Minor optional headerdan alınır — basitleştirilmiş: timestamp/bölüm yapısına bakılmaz)
    return "";   // fallback yalnızca opsiyonel başlıktan okunabilir; PE parse'ta doldurulduysa kullanılır
}

EngineResult MetadataEngine::run(const BinaryInfo& bin) {
    EngineResult r;
    r.stone = 'N';
    r.key = "metadata";
    r.name = "N — Nitelik & Metadata (Rich/Header)";
    double t0 = nowMs();
    int score = 0, negScore = 0;
    auto add = [&](const char* id, const char* title, std::string d, Sev sev, std::string fam = "", const char* src = "") {
        r.findings.push_back({id, title, d, sev, fam, src});
        if (sev == Sev::INFO) return;
        if (id[0] == 'N' && id[2] == '-') negScore += 6;   // "N.-xxx" negatif sinyal adlandırması
        else score += sev == Sev::CRITICAL ? 30 : sev == Sev::HIGH ? 20 : sev == Sev::MEDIUM ? 10 : 4;
    };

    if (bin.isPE) {
        // ---- Rich header ----
        if (bin.hasRich && bin.richEntries.size() >= 3) {
            std::string linker = linkerFromRich(bin);
            add("N.-RICH_PRESENT", "Rich header mevcut ve geçerli",
                linker.empty() ? std::to_string(bin.richEntries.size()) + " giriş" : linker,
                Sev::INFO, "", "PE-Informer");   // paketlenmemiş MSVC sinyali (füzyonda negatif ağırlık)
        } else if (!bin.isDotNet) {
            // MSVC'de Rich yokluğu: packer header'ı yeniden inşa etmiştir
            // (yanlış pozitifi azaltmak için yalnızca MSVC import'larından biri varsa bildir)
            bool msvcHint = false;
            for (const auto& d : bin.imports) {
                std::string l = toLower(d.name);
                if (l.find("msvcp") != std::string::npos || l.find("msvcrt") != std::string::npos ||
                    l.find("vcruntime") != std::string::npos || l.find("ucrtbase") != std::string::npos) msvcHint = true;
            }
            if (msvcHint)
                add("N.RICH_MISSING", "Rich header yok ama MSVC çalışma zamanı import'u var",
                    "packer'lar Rich başlığını siler", Sev::MEDIUM, "", "PE-Informer/DIE");
        }
        // ---- PDB ----
        if (!bin.pdbPath.empty())
            add("N.-PDB", "Debug PDB yolu mevcut", bin.pdbPath, Sev::INFO, "", "DIE scanForDebugData");
        else if (bin.isPE && !bin.isDotNet)
            add("N.PDB_MISSING", "Debug dizini/PDB yok", "packer'lar debug bilgisini atar (zayıf sinyal)", Sev::LOW, "", "DIE scanForDebugData");
        // ---- .NET ----
        if (bin.isDotNet)
            add("N.DOTNET", ".NET derlemesi", "COM descriptor mevcut — packer taraması .NET akışlarına göre yorumlanır", Sev::INFO, "", "DIE isNet");
        // ---- version info içinde packer imleri ----
        for (auto& [k, v] : bin.versionInfo) {
            std::string lv = toLower(v);
            for (const char* kw : {"upx", "aspack", "themida", "vmprotect", "enigma", "nsis", "installshield", "inno", "mpress", "pecompact", "confuserex"}) {
                if (lv.find(kw) != std::string::npos) {
                    char buf[256];
                    snprintf(buf, sizeof buf, "%s = %s", k.c_str(), v.c_str());
                    std::string fam = normalizeFamily(kw);
                    add("N.VERSION_MARKER", "Version bilgisinde packer imi", buf, Sev::HIGH, fam, "DIE getVersionStringInfo");
                    break;
                }
            }
        }
        // ---- manifest imleri (DIE NSIS kuralı) ----
        if (!bin.manifest.empty()) {
            std::string lm = toLower(bin.manifest);
            if (lm.find("nullsoft") != std::string::npos || lm.find("nsis") != std::string::npos)
                add("N.MANIFEST_MARKER", "Manifest'te NSIS imi", "Nullsoft Install System", Sev::HIGH, "NSIS", "DIE installer_NSS.1.sg");
        }
        // ---- zaman damgası anomalisi ----
        if (bin.timestamp != 0 && bin.timestamp > 1900000000u)   // 2030+
            add("N.TIMESTAMP_FUTURE", "Gelecek tarihli zaman damgası", "packer/derleyici uydurma damgası", Sev::LOW, "", "genel");
        else if (bin.timestamp == 0)
            add("N.TIMESTAMP_ZERO", "Sıfır zaman damgası", "bazı packer'lar damgayı sıfırlar", Sev::LOW, "", "genel");
    } else if (bin.isELF) {
        if (!bin.elfComment.empty())
            add("N.-ELF_COMMENT", "ELF .comment mevcut", bin.elfComment, Sev::INFO, "", "DIE compiler_gcc.4.sg");
        else if (bin.entryInSectionTable)
            add("N.ELF_NO_COMMENT", ".comment bölümü yok", "paketlenmiş ELF'lerde kaldırılır (zayıf sinyal)", Sev::LOW, "", "DIE ELF kuralları");
    }

    r.score = std::max(0, std::min(100, score - negScore));
    bool strong = false;
    for (auto& f : r.findings) if (f.sev == Sev::HIGH || f.sev == Sev::CRITICAL) strong = true;
    r.verdict = strong ? Verdict::PACKED : r.score >= 25 ? Verdict::SUSPICIOUS
               : (bin.isPE || bin.isELF || bin.isMachO) ? Verdict::CLEAN : Verdict::UNKNOWN;
    r.ms = nowMs() - t0;
    return r;
}

} // namespace thanos
