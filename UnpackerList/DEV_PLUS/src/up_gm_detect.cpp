// ============================================================================
// up_gm_detect.cpp — GOD MOD SSS TIER tespit katmanı (796-depo denetimi)
// SssEngine'e beslenen yeni bulgular:
//   de4dot ~100-obfuscator tablosu · ConfuserEx kripto sabitleri + AntiTamper
//   çözücü · KoiVM · .NET Reactor · Eazfuscator · VMP EP imzaları + filigran +
//   PACKER_INFO · Themida merdiveni + gavz imzaları + makine-ID · JVM
//   obfuscator şekilleri · UPX ARTeam · CAPE loader YARA · COFF makine tablosu
//   · Electron fuses · Mach-O cryptid · UniExtract dispatch · Android paketler
// Kaynak disiplini: spec_A/B/C/D/E/F/G/H — her sabit repo kanıtlı.
// ============================================================================
#include "up_gm_formats.hpp"
#include "common.hpp"
#include <cstring>
#include <cstdio>
#include <regex>

namespace thanos { namespace up { namespace gmd {

using gmc::le32; using gmc::be32;

// ============================================================ de4dot tablosu
// de4dot/de4dot deobfuscators/* — her satır: (aile, kanıt dizgisi/akışı, kaynak)
struct NetSig { const char* family; const char* needle; const char* source; bool utf16; int conf; };
static const NetSig kNetSigs[] = {
    // de4dot Deobfuscator.cs'ler — öznitelik/akış/dizi parmak izleri
    {"Agile.NET/CliSecure", "SecureTeam.Attributes.ObfuscatedByCliSecureAttribute", "de4dot", false, 96},
    {"Agile.NET/CliSecure", "SecureTeam.Attributes.ObfuscatedByAgileDotNetAttribute", "de4dot", false, 96},
    {"Agile.NET VM", "_CSVM", "AgileDotNetSlayer", false, 90},
    {"Babel .NET", "BabelObfuscatorAttribute", "de4dot", false, 95},
    {"Babel .NET", "BabelAttribute", "de4dot", false, 92},
    {"CodeFort", "CilEmbeddingHelper", "de4dot", false, 88},
    {"CodeVeil", ".bundle.dat", "de4dot", false, 85},
    {"CodeVeil", "____KILL", "de4dot", false, 92},
    {"CodeWall", "decrypt-main", "de4dot", false, 82},
    {"Confuser", "ConfusedByAttribute", "de4dot", false, 96},
    {"CryptoObfuscator", "CryptoObfuscator.ProtectedWithCryptoObfuscatorAttribute", "de4dot", false, 96},
    {"CryptoObfuscator", "Protected with Crypto Obfuscator", "de4dot", false, 95},
    {"Dotfuscator", "DotfuscatorAttribute", "de4dot", false, 96},
    {"Goliath.NET", "ObfuscatedByGoliath", "de4dot", false, 94},
    {"Goliath.NET", "#GOLIATH", "de4dot", false, 92},
    {"Goliath.NET", "Powered by Goliath", "de4dot", false, 95},
    {"ILProtector", "_methodPtrAux", "RexProg", false, 88},
    {"MaxtoCode", "GetModuleBase", "de4dot", false, 70},
    {"SmartAssembly", "SmartAssembly.Attributes.PoweredByAttribute", "de4dot", false, 96},
    {"SmartAssembly", "Powered by {smartassembly}", "de4dot", false, 96},
    {"SmartAssembly", "{SmartExceptions}.1033.dll", "red-gate demos", true, 92},
    {"SmartAssembly", "SmartUsageWithUIConsentFirstRun1033.dll", "red-gate demos", true, 92},
    {"Spices.Net", "NineRays.Obfuscator.SoftwareWatermarkAttribute", "de4dot", false, 96},
    {"Spices.Net", "9RSN", "de4dot", false, 95},
    {"Xenocode", "ProcessedByXenocode", "de4dot", false, 96},
    {".NET Reactor", "#GUlD", "de4dot", false, 95},
    {".NET Reactor", "#Blop", "de4dot", false, 95},
    {".NET Reactor", "nr_nli", "de4dot", false, 95},
    {".NET Reactor", "is tampered", "NETReactorSlayer", false, 96},
    {".NET Reactor", "Debugger Detected", "NETReactorSlayer", false, 96},
    {"DNGuard", "ZYXDNGuarder", "de4dot", false, 96},
    {"BitHelmet", "EMyPID_", "de4dot", false, 90},
    {"Yano", "YanoAttribute", "de4dot", false, 94},
    {"Obfuscar", "ObfuscatorAttribute", "de4dot", false, 90},
    {"Mason Protector", "Freemasonry", "de4dotEx", false, 92},
    {"Phoenix Protector", "?", "de4dotEx", false, 0},   // ad-uzayı ?...? — düşük ağırlık, atlanır
    // ConfuserEx eklemeleri (yck1509/mkaring + GDATA + Dump-GUY)
    {"ConfuserEx", "Confuser.Runtime", "yck1509", false, 96},
    {"ConfuserEx", "integrity.pk", "neo-ConfuserEx", false, 90},
    {"ConfuserEx2", "GetExecutingAssembly", "Dump-GUY", false, 0},  // şekilsel — düşük
    {"KoiVM", "#Koi", "OldRod", false, 95},
    {"Eazfuscator.NET", "ExecuteVMPosition", "EazyDevirt", false, 95},
    {"Eazfuscator.NET", "GetVMResourceStream", "EazFixer", false, 95},
    {"Eazfuscator.NET", "GetVMMethodCryptoKey", "EazyDevirt", false, 95},
    {"Eazfuscator.NET", "#=q", "silentsignal", false, 92},
    {"Eazfuscator.NET", "version of Eazfuscator.NET", "Swipetune", false, 96},
    {"Eazfuscator trial", "The assembly {0} has been built with an evaluation version", "Swipetune", false, 96},
    {"Eazfuscator", "pyarmor-vax", "1shot", false, 0},
    // .NET Reactor VM (gembleman)
    {".NET Reactor VM", "ALLOC_MEMORY", "NetReactorVMDecoder", false, 85},
    {".NET Reactor", "costura.metadata", "NETReactorSlayer", false, 85},
    // Agile.NET string decryptor shape
    {"Agile.NET", "<AgileDotNetRT>", "ribthegreat", false, 92},
    // ILProtector kaynak PKT
    {"ILProtector", "20 12 D3 C0 55 1F E0 3D", "de4dot PKT", false, 0},
    {"ILProtector", "\x20\x12\xD3\xC0\x55\x1F\xE0\x3D", "de4dot PKT", false, 90},
    // VirtualGuard
    {"VirtualGuard", "crocodile", "mrT4ntr4", false, 88},
    {"VirtualGuard", "spider", "mrT4ntr4", false, 88},
    // NashaVM / MemeVM
    {"NashaVM", ".Nasha0", "GabTeix", false, 92},
    // NETReactorSlayer CompileMethod
    {".NET Reactor NecroBit", "MethodBase", "NRS", false, 0},
};

// ============================================================ ConfuserEx kripto
// ConfuserEx AntiTamper/sabit çözücü — yck1509 Confuser.Runtime birebir
struct ConfuserExKeys { uint32_t key[4]; bool valid = false; size_t secOff = 0; size_t secLen = 0; };
static bool confuserex_antitamper_decrypt(Bytes& section, const uint32_t key[4]) {
    // AntiTamper.Normal.cs: hash zinciri z,x,c,v; anahtar türetme rotasyonları
    uint32_t z = key[1], x = key[2], c = key[3], v = key[0];
    uint32_t y[16], dkey[16];
    for (int i = 0; i < 16; ++i) {
        uint32_t zz = (x >> 5) | (x << 27);
        x = (c >> 3) | (c << 29);
        c = (v >> 7) | (v << 25);
        v = (z >> 11) | (z << 21);
        z = zz;
        y[i] = v; dkey[i] = x;
    }
    // bölüm: uint32 dizisi; her dword: *e ^= y[h & 0xf]; y[h&0xf] = (y[h&0xf] ^ *e) + 0x3DBB2819
    uint32_t n = uint32_t(section.size() / 4);
    if (n == 0) return false;
    uint8_t* e = section.data();
    for (uint32_t i = 1; i < n; ++i) {   // ilk dword (sayı) atlanır — kaynaktaki k
        uint32_t val = le32(e + i * 4);
        val ^= y[i & 0xF];
        uint32_t nv = (y[i & 0xF] ^ val) + 0x3DBB2819u;
        y[i & 0xF] = nv;
        e[i*4] = val & 0xFF; e[i*4+1] = (val>>8)&0xFF; e[i*4+2] = (val>>16)&0xFF; e[i*4+3] = (val>>24)&0xFF;
    }
    (void)dkey;
    return true;
}

// ============================================================ ana tarama
std::vector<SssMatch> detectExtras(const BinaryInfo& bin) {
    std::vector<SssMatch> out;
    const Bytes& data = bin.data;
    size_t n = data.size();
    auto add = [&](const char* cat, const char* name, const char* ver,
                   int conf, const std::string& ev, const char* src, uint64_t off = 0) {
        SssMatch m;
        m.category = cat; m.name = name; m.version = ver ? ver : "";
        m.confidence = conf; m.evidence = ev; m.source = src; m.offset = off;
        out.push_back(std::move(m));
    };
    auto findA = [&](const char* s) -> size_t {
        size_t L = strlen(s);
        if (L == 0 || L > n) return SIZE_MAX;
        for (size_t p = 0; p + L <= n; ++p) if (memcmp(data.data() + p, s, L) == 0) return p;
        return SIZE_MAX;
    };
    auto findU = [&](const char* s) -> size_t {   // UTF-16LE
        size_t L = strlen(s);
        if (L == 0 || L * 2 > n) return SIZE_MAX;
        for (size_t p = 0; p + L * 2 <= n; p += 2) {
            bool ok = true;
            for (size_t i = 0; i < L; ++i)
                if (data[p + i*2] != uint8_t(s[i]) || data[p + i*2 + 1] != 0) { ok = false; break; }
            if (ok) return p;
        }
        return SIZE_MAX;
    };

    // ---------------- .NET obfuscator tablosu (de4dot + ekosistem)
    if (bin.isDotNet || findA("[App]")) {
        for (auto& s : kNetSigs) {
            if (s.conf == 0) continue;
            size_t p = s.utf16 ? findU(s.needle) : findA(s.needle);
            if (p != SIZE_MAX)
                add("D4", s.family, "", s.conf,
                    std::string(s.utf16 ? "UTF-16 " : "") + "\"" + s.needle + "\"", s.source, p);
        }
    }
    // ConfuserEx kripto sabitleri (B2 — 7 sabit, >=2 repo teyitli)
    {
        static const uint32_t CF[] = {0x3DBB2819, 0x3DDB2819, 0x143FC089, 0x444D56FB,
                                      0x8A5CB7, 0x2E082D35, 0x21412321};
        const char* names[] = {"AntiTamper anahtarı", "Compressor geri-besleme", "Compressor k[i]",
                               "Compressor w[i]", "Compressor yeniden-tohum", "DeriveKey durumu", "CFGCtx tohum"};
        for (int i = 0; i < 7; ++i) {
            uint8_t b4[4] = {uint8_t(CF[i]), uint8_t(CF[i]>>8), uint8_t(CF[i]>>16), uint8_t(CF[i]>>24)};
            for (size_t p = 0; p + 4 <= n; ++p)
                if (memcmp(data.data() + p, b4, 4) == 0) {
                    add("CFX", "ConfuserEx", i == 0 ? "kripto sabiti 0x3DBB2819" : "", 88,
                        std::string(names[i]) + " @" + std::to_string(p), "yck1509/mkaring", p);
                    break;
                }
        }
    }
    // KoiVM magic 0x68736966 "fish" (#Koi akışı) — metadata akış adları
    if (findA("fish") != SIZE_MAX && findA("#Koi") != SIZE_MAX)
        add("CFX", "KoiVM", "", 97, "#Koi akışı + 0x68736966", "OldRod/KoiVM");
    else if (findA("#Koi") != SIZE_MAX)
        add("CFX", "KoiVM", "", 94, "#Koi metadata akışı", "OldRod");

    // ---------------- VMP EP imza tablosu + filigran
    if (bin.isPE && bin.entryFileOff != (uint64_t)-1 && bin.entrySection >= 0) {
        const uint8_t* ep = data.data() + bin.entryFileOff;
        size_t epn = n - bin.entryFileOff;
        std::string ver = gm::vmp_ep_version(ep, std::min<size_t>(epn, 64));
        if (!ver.empty())
            add("VMP", "VMProtect", ver.c_str(), 93,
                "EP imza tablosu (" + ver + ")", "notsnakesilent/VMPStatic", bin.entryFileOff);
    }
    if (gm::vmp3_watermark(data.data(), n))
        add("VMP", "VMProtect 3", "filigran", 95, "VMP3 çalışma-zamanı filigranı (hex-regex)",
            "DNLINYJ/DetectVMP3");
    if (bin.isPE) {
        bool vmpHint = false;
        for (auto& s : bin.sections)
            if (s.name.rfind(".vmp", 0) == 0 || s.name.find("vmp") != std::string::npos) { vmpHint = true; break; }
        if (vmpHint && gm::vmp_packer_info_unpack(data.data(), n, nullptr))
            add("VMP", "VMProtect", "PACKER_INFO tablosu", 92,
                "PACKER_INFO + LZMA geri-kazanım kalıbı (VMP bölümü mevcut)",
                "notsnakesilent/VMPStatic");
    }

    // ---------------- Themida merdiveni + gavz + makine-ID
    {
        std::string thm = gm::themida_version_ladder(data.data(), n,
                        bin.sections.size(), bin.imports.size(), bin.totalImports);
        if (!thm.empty())
            add("THM", "Themida/WinLicense", thm.c_str(), 90, thm, "magicmida-rs/themida-spotter");
        // gavz anti-debug kara listesi (2.3-2.4.6)
        static const uint8_t GAVZ[7][6] = {
            {0xC7,0x01,0xA5,0x95,0xCA,0x54}, {0x81,0x01,0xCB,0xCF,0x99,0x14},
            {0xC7,0x41,0x04,0x3C,0x75,0x78}, {0xC7,0x41,0x04,0x69,0x59,0x5F},
            {0x81,0x41,0x04,0x10,0xD7,0xD6}, {0xC7,0x41,0x04,0x34,0x6B,0x70},
            {0x81,0x02,0x51,0xFD,0x67,0x0C}};
        for (auto& g : GAVZ)
            for (size_t p = 0; p + 6 <= n; ++p)
                if (memcmp(data.data() + p, g, 6) == 0) {
                    add("THM", "Themida", "2.3-2.4.6 anti-debug", 92,
                        "gavz karaliste imzası @" + std::to_string(p), "gavz/analysis.oreans", p);
                    p = n; break;
                }
        // makine kimlikleri (TIGER/FISH/RISC/CISC) — FileVersionEncoded 0x12872829
        // sabitinin ±64 bayt penceresinde (tek dword 0x100/0x200 her dosyada geçer!)
        for (size_t p = 0; p + 4 <= n; ++p) {
            if (le32(data.data() + p) != 0x12872829u) continue;
            size_t lo = p > 64 ? p - 64 : 0, hi = std::min(n - 4, p + 64);
            for (size_t q = lo; q <= hi; q += 4) {
                std::string mid;
                if (gm::oreans_machine_id(data.data() + q, 4, &mid)) {
                    char b[16]; snprintf(b, sizeof b, "%08x", le32(data.data() + q));
                    add("THM", "Themida VM", mid.c_str(), 92,
                        std::string("makine kimliği 0x") + b + " (FileVersionEncoded komşusu)",
                        "Dy-Baby/AntiOreans", q);
                    break;
                }
            }
            break;
        }
    }

    // ---------------- UPX ARTeam başlıksız sürüm damgaları (fatrolls)
    if (bin.isPE && bin.entryFileOff != (uint64_t)-1) {
        const uint8_t* ep = data.data() + bin.entryFileOff;
        static const struct { const char* hex; size_t len; const char* ver; } ART[] = {
            {"\x60\xe8\x00\x00\x00\x00\x58\x83\xe8\x3d", 10, "0.50-0.70"},
            {"\x60\xe8\x00\x00\x00\x00\x83\xcd\xff\x31\xdb\x5e", 13, "0.72"},
        };
        for (auto& a : ART)
            if (n - bin.entryFileOff >= a.len && memcmp(ep, a.hex, a.len) == 0)
                add("UPX", "UPX", a.ver, 88, "ARTeam EP damgası", "fatrolls/UpxPackerDetector",
                    bin.entryFileOff);
    }

    // ---------------- CAPE loader YARA (Themida stub + seçkin loader'lar)
    {
        static const uint8_t THMSTUB[] = {0xFC,0x31,0xC9,0x49,0x89,0xCA,0x31,0xC0,0x31,0xDB,
                                          0xAC,0x30,0xC8,0x88,0xE9,0x88,0xD5,0x88,0xF2,0xB6,0x08,
                                          0x66,0xD1,0xEB,0x66,0xD1,0xD8,0x73,0x09};
        for (size_t p = 0; p + sizeof(THMSTUB) <= n; ++p)
            if (memcmp(data.data() + p, THMSTUB, sizeof(THMSTUB)) == 0) {
                add("THM", "Themida", "stub (CAPE YARA)", 91,
                    "CAPE Themida.yar bayt dizisi @" + std::to_string(p), "kevoreilly/CAPEv2", p);
                break;
            }
    }

    // ---------------- JVM obfuscator şekilleri (threadtear/JMD/Diobf)
    if (!bin.isPE && !bin.isELF) {
        // JAR: PK + META-INF/MANIFEST.MF
        if (findA("META-INF/MANIFEST.MF") != SIZE_MAX) {
            add("JVM", "Java arşivi (JAR)", "", 90, "META-INF/MANIFEST.MF", "Krakatau");
            static const struct { const char* s; const char* f; const char* v; } J[] = {
                {"Allatori Obfuscator", "Allatori", ""},
                {"ALLATORIxDEMO", "Allatori", "demo"},
                {"THIS_IS_DEMO_VERSION_NOT_FOR_COMMERCIAL_USE", "Allatori", "demo"},
                {"Obfuscation by", "Allatori/Zelix", ""},
                {"Zelix KlassMaster", "Zelix KlassMaster", ""},
                {"DashO", "DashO", ""},
                {"tucks", "Radon", "ginkoid damgası"},
            };
            for (auto& e : J) {
                size_t p = findA(e.s);
                if (p != SIZE_MAX)
                    add("JVM", e.f, e.v, 94, "\"" + std::string(e.s) + "\"", "lqs1848/threadtear", p);
            }
        }
    }

    // ---------------- Electron fuses + Mach-O cryptid + COFF makine tablosu
    {
        static const char* FUSES[] = {
            "?IsCookieEncryptionEnabled@fuses@electron@@YA_NXZ",
            "?IsEmbeddedAsarIntegrityValidationEnabled@fuses@electron@@YA_NXZ",
            "?IsNodeCliInspectEnabled@fuses@electron@@YA_NXZ",
            "?IsNodeOptionsEnabled@fuses@electron@@YA_NXZ",
            "?IsOnlyLoadAppFromAsarEnabled@fuses@electron@@YA_NXZ",
            "?IsRunAsNodeEnabled@fuses@electron@@YA_NXZ"};
        int nfuse = 0;
        for (auto* f : FUSES) if (findA(f) != SIZE_MAX) ++nfuse;
        if (nfuse >= 2)
            add("ASR", "Electron", "fuse tablosu", 93,
                std::to_string(nfuse) + " fuse sembolü", "Maldev-Academy/ElectronVulnScanner");
    }
    if (bin.isMachO) {
        // LC_ENCRYPTION_INFO(0x21)/_64(0x2C) cryptid — Urinx/iOSAppHook
        for (size_t p = 0x10; p + 8 <= n; p += 4) {
            uint32_t cmd = le32(data.data() + p);
            uint32_t sz = le32(data.data() + p + 4);
            if (cmd == 0x21 || cmd == 0x2C) {
                if (p + 16 <= n && le32(data.data() + p + 16) == 1)
                    add("SRB", "iOS FairPlay", "cryptid=1", 92,
                        "LC_ENCRYPTION_INFO cryptid=1 (App Store şifreli)", "Urinx/iOSAppHook", p);
                break;
            }
            if (sz < 4) break;
            p += sz - 4;
        }
    }
    // COFF machine magic'leri (retdec format_detection.cpp)
    if (bin.isPE && bin.machine == 0) {
        // makine tablosu PE'de zaten var — yalnız BigObj COFF'u yakala
        static const uint8_t BIGOBJ[16] = {0xC7,0xA1,0xBA,0xD1,0xEE,0xBA,0xA9,0x4B,
                                           0xAF,0x20,0xFA,0xF6,0x6A,0xA4,0xDC,0xB8};
        if (n > 0x1C && memcmp(data.data() + 0xC, BIGOBJ, 16) == 0)
            add("SRB", "COFF BigObj", "", 90, "BigObjMagic @0xC", "avast/retdec", 0xC);
    }

    // ---------------- Android paketleyici .so tablosu (MobileRE-Skill + strazzere)
    if (bin.isELF) {
        static const struct { const char* so; const char* fam; } AND[] = {
            {"libjiagu", "360 Jiagu"}, {"libjgdtc", "360 Jiagu"},
            {"libshell", "Tencent Legu"}, {"libtup", "Tencent Legu"}, {"libtosprotection", "Tencent Legu"},
            {"libsecexe", "Bangcle"}, {"libsecmain", "Bangcle"}, {"libDexHelper", "Bangcle"},
            {"libexecmain", "Ijiami"}, {"libexec", "Ijiami"},
            {"libnesec", "NetEase Yidun"}, {"libsec2023", "NetEase Yidun"},
            {"libbaiduprotect", "Baidu"}, {"libnaga", "Naga"},
            {"libapp-protect", "Dingxiang"}, {"libsgmain", "Bangcle SecNeo"},
            {"libAPKProtect", "APKProtect"}, {"libprotectClass", "Qihoo"},
            {"libmobisec", "Alibaba"}, {"libkwssgmain", "Tencent"},
        };
        for (auto& e : AND) {
            std::string needle = std::string(e.so) + ".so";
            size_t p = findA(needle.c_str());
            if (p != SIZE_MAX) {
                add("DRX", "Android paketleyici", e.fam, 92,
                    needle + " @" + std::to_string(p), "MobileRE-Skill/dumpDex", p);
                break;
            }
        }
        // DexProtector (romainthomas)
        size_t p = findA("libdexprotector.so");
        if (p == SIZE_MAX) p = findA("aws-gate.licelus.com");
        if (p != SIZE_MAX)
            add("DRX", "DexProtector", "", 93, "DexProtector .so/altyapı dizgisi", "romainthomas/dexprotector", p);
    }

    // ---------------- Kurulum çıkarıcıları (UniExtract dispatch + innoextract)
    {
        gm::InnoResult inno;
        if (gm::inno_detect(data.data(), n, &inno)) {
            add("KUR", "Inno Setup", inno.version.c_str(), 93,
                inno.detail.empty() ? "sürüm dizgisi" : inno.detail, "dscharrer/innoextract");
        }
        gm::NsisResult nsis;
        if (gm::nsis_detect(data.data(), n, &nsis))
            add("KUR", "NSIS", "", 92, nsis.detail + " (firstheader)", "nsis-rs/0v41n");
        gm::IscResult isc;
        if (gm::isc_detect(data.data(), n, &isc))
            add("KUR", "InstallShield CAB", std::to_string(isc.major).c_str(), 92,
                isc.detail, "twogood/unshield");
        gm::MsiResult msi;
        if (gm::msi_cfb_detect(data.data(), n, &msi))
            add("KUR", "MSI (OLE CFB)", "", 92, msi.detail, "activescott/lessmsi");
        std::string det;
        if (gm::inx_detect(data.data(), n, &det))
            add("KUR", "InstallShield InstallScript", "", 90, det, "jte/installscript-decompiler");
        // UniExtract: Thinstall/FEAD/Wise/Spoon/BitRock
        static const struct { const char* s; const char* f; } UE[] = {
            {"Thinstall", "VMware ThinApp"}, {"FEAD", "FEAD optimizer"},
            {"Wise Installation", "Wise"}, {"Spoon", "Spoon Studio"},
            {"BitRock", "InstallBuilder"}, {"TTARCH", "Telltale TTARCH"}};
        for (auto& e : UE) {
            size_t p = findA(e.s);
            if (p != SIZE_MAX)
                add("KUR", e.f, "", 80, "\"" + std::string(e.s) + "\"", "Bioruebe/UniExtract2", p);
        }
    }

    // ---------------- Oyun + Firmware (bağımsız dosyalar; PE/ELF/Mach-O'da atla — FP kapanı)
    if (!bin.isPE && !bin.isELF && !bin.isMachO) {
        gm::GameResult g;
        if (gm::game_detect(data.data(), n, &g))
            add("OYN", g.family.c_str(), "", 92, g.detail.empty() ? "magic" : g.detail,
                "Il2CppDumper/UnityPy/u4pak/unrpyc");
        gm::FwResult f;
        if (gm::fw_detect(data.data(), n, &f))
            add("IOT", f.format.c_str(), "", 90, f.detail.empty() ? "magic" : f.detail,
                "ReFirmLabs/binwalk + moria");
    }
    // ---------------- Hermes/bytenode/CRX3
    {
        gm::HbcResult h;
        if (gm::hbc_detect(data.data(), n, &h))
            add("ASR", "Hermes bytecode", h.detail.c_str(), 93,
                h.sha1FooterValid ? "SHA1 altbilgi DOĞRULANDI" : "magic + sürüm",
                "P1sec/hermes-dec");
        std::string det;
        if (gm::bytenode_detect(data.data(), n, &det))
            add("ASR", "bytenode (V8 cache)", "", 90, det, "bytenode/cache-format");
        if (gm::crx3_detect(data.data(), n, &det))
            add("ASR", "CRX3", "", 90, det, "mmadfox/go-crx3");
    }
    // ---------------- AutoIt / EVB / Steam / repkg
    if (gm::a3x_detect(data.data(), n))
        add("A3X", "AutoIt", "derlenmiş betik", 95, "AU3! imzası", "fossabot/myAut2Exe");
    {
        std::string variant;
        if (gm::evb_detect(data.data(), n, &variant))
            add("ENG", "Enigma Virtual Box", variant.c_str(), 92, "EVB\\0 konteyner magic'i",
                "mos9527/evbunpack");
    }
    if (gm::steam_detect(data.data(), n))
        add("SRB", "Steam DRM", "", 93, ".bind bölümü / SteamXor deseni", "atom0s/Steamless");
    {
        gm::RepkgResult rr;
        if (gm::repkg_detect(data.data(), n, &rr))
            add("OYN", "Wallpaper Engine", "TEX", 88, rr.detail, "notscuffed/repkg");
    }
    // ---------------- PyArmor v8 statik (en güçlü yeni yol)
    if (gm::pyarmor_v8_detect(data.data(), n))
        add("PYC", "PyArmor", "v8 (pyarmor-vax)", 93, "PY0 blob + 6 hane seri",
            "Lil-House/Pyarmor-Static-Unpack-1shot");

    // ---------------- JS obfuscators (gmjs)
    {
        // gmjs motorunu dolaylı çağır — up_gm_js.cpp ayrı; burada yalnız hafif tespit
        // (tam çözüm thanos_up jsdec komutunda)
        size_t p = SIZE_MAX;
        if ((p = findA("jsjiami.com.v")) != SIZE_MAX)
            add("JS", "sojson/jsjiami", "", 96, "sürüm damgası", "echo094/decode-js", p);
        else if ((p = findA("_abck")) != SIZE_MAX && (p = findA("bmak")) != SIZE_MAX)
            add("JS", "Akamai BMP", "", 93, "bmak + _abck", "voidstar0/bpre", p);
        else if ((p = findA("1346325351")) != SIZE_MAX)
            add("JS", "JSConfuser", "", 85, "spread-rest bayrak sabiti", "MichaelXF/js-confuser", p);
    }
    // ---------------- wxapkg V1MMWX
    if (n > 8 && memcmp(data.data(), "V1MMWX", 6) == 0)
        add("WXA", "wxapkg", "PC şifreli (V1MMWX)", 94, "V1MMWX başlığı — PBKDF2(saltiest)+AES-256-CBC",
            "KillWxapkg/BlackTrace");

    return out;
}

}}} // namespace
