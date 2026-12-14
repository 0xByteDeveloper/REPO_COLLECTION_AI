// vmd — vmxpatch_text.cpp (Mod 4, Katman 1 — .vmx yaması, taşınabilir metin motoru)
// Kaynak desen: ControlManagerUI.cpp:2192-2258 uiGuestOsName (strstr '=' satır ayrıştırma
// deyimi) — yazıcı tarafı aynı deyimle kurulur (kaynakta yalnız okuyucu vardı; yazar yeni).
// Katman-1 anahtar seti briften (mod4_vmrealpc_brief.md bölüm D):
//   SMBIOS.reflectHost, bios440.filename, statik MAC, uuid.bios, cpuid maskeleri,
//   mainMem.useNamedFile=TRUE (zincirin .vmem bulması için ŞART).
// Kanal haritası: SMBIOS→1+2+3, CPUID→1, MAC→1+2+3, registry→3, dosya→3, ACPI→2.
#include "vmd/vmrealpc.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace vmd {
namespace realpc {

// ------------------------------------------------------------------ katalog
const std::vector<VmxKeySpec>& vmx_key_catalog() {
    static const std::vector<VmxKeySpec> cat = {
        {"SMBIOS.reflectHost",         "TRUE",
         "SMBIOS: konak DMI yansıt (VMware-specifik dize gizlenir) — kanal 1+2+3"},
        {"mainMem.useNamedFile",       "TRUE",
         "zincir şartı: adlandırılmış .vmem (dosya modu + VirtualQueryEx bulma)"},
        {"ethernet0.addressType",      "static",
         "MAC: statik adres (VMware OUI atamasından çıkar) — kanal 1"},
        {"ethernet0.address",          "(kullanıcı MAC'i)",
         "MAC: host-tarzı OUI (örn. Intel/Realtek öneki) — kanal 1"},
        {"uuid.bios",                  "(boş=yeniden)",
         "SMBIOS UUID: VMware üretim UUID'sinden gerçek-PC deseni — kanal 1"},
        {"bios440.filename",           "bios440.fixed",
         "BIOS: yamalı BIOS440 (dizide VMware imzası gizlenir) — kanal 1"},
        {"cpuid.1.ecx",                "---- ----:----:----:----:----:----:----:----",
         "CPUID.1:ECX bit31 (hipervizör varlığı) maskesi — kanal 1"},
        {"monitor.control.disable_advanced_vmtools", "TRUE",
         "VMTools kanıt artefaktlarını zayıflat — kanal 1+3"},
    };
    return cat;
}

// ------------------------------------------------------------------ ayrıştırma
bool vmx_parse(const std::string& text,
                std::vector<std::pair<std::string, std::string>>& out) {
    out.clear();
    size_t pos = 0;
    while (pos < text.size()) {
        size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(pos, nl - pos);
        pos = nl + 1;
        // öndeki boşlukları at; yorum satırlarını yoksay
        size_t k = line.find_first_not_of(" \t\r");
        if (k == std::string::npos || line[k] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(k, eq - k);
        std::string val = line.substr(eq + 1);
        // değerden tırnak/boşluk temizliği (uiGuestOsName:2209-2239 deyimi)
        std::string cv;
        for (char c : val)
            if (c != '"' && c != ' ' && c != '\r' && c != '\t') cv.push_back(c);
        // anahtar trim
        size_t e = key.find_last_not_of(" \t");
        if (e != std::string::npos) key = key.substr(0, e + 1);
        if (key.empty()) continue;
        out.push_back({key, cv});
    }
    return !out.empty();
}

static bool get_key(const std::vector<std::pair<std::string, std::string>>& kv,
                    const std::string& key, std::string* out = nullptr) {
    for (auto& p : kv)
        if (p.first == key) { if (out) *out = p.second; return true; }
    return false;
}

// ------------------------------------------------------------------ plan
std::vector<VmxPatchOp> vmx_build_plan(const std::string& vmxText,
                                       const std::string& staticMac) {
    std::vector<std::pair<std::string, std::string>> kv;
    vmx_parse(vmxText, kv);
    std::vector<VmxPatchOp> plan;

    auto emit = [&](const std::string& key, const std::string& want, const char* note) {
        VmxPatchOp op; op.key = key; op.value = want; op.note = note;
        std::string cur;
        if (get_key(kv, key, &cur) && cur == want) {
            op.action = PatchAction::Keep;   // idempotent: zaten doğru
        } else {
            op.action = PatchAction::Set;
        }
        plan.push_back(op);
    };

    // Katman-1 seti (brif D katmanı) — değerler VMware sözdiziminde.
    emit("SMBIOS.reflectHost", "TRUE",
         "SMBIOS kanalı: konak DMI yansıtma (VMware dize yerine host değerleri)");
    emit("mainMem.useNamedFile", "TRUE",
         "zincir şartı: adlandırılmış .vmem dosyası (rampatch dosya modu da bunu ister)");
    emit("ethernet0.addressType", "static",
         "MAC kanalı: statik adres (dhcp'li VMware OUI öneki yerine)");
    if (!staticMac.empty())
        emit("ethernet0.address", staticMac,
             "MAC kanalı: host-tarzı OUI (örn. 52:54:00 yerine üretici OUI'si)");
    emit("uuid.bios", "00:00:00:00:00:00:00:00-00:00:00:00:00:00:00:00",
         "SMBIOS UUID: nötr değer — VMware üretim UUID kalıbı kırılır");
    emit("monitor.control.disable_advanced_vmtools", "TRUE",
         "VMTools kanalını zayıflat (advance araç kanıtlarını kes)");

    return plan;
}

// ------------------------------------------------------------------ uygulama
// Satır-düzenini koruyarak anahtar satırını değiştirir; yoksa dosya sonuna ekler.
static bool rewrite_vmx(std::string& text, const std::vector<VmxPatchOp>& plan,
                        int& applied, int& kept) {
    applied = kept = 0;
    for (const auto& op : plan) {
        if (op.action == PatchAction::Keep) { ++kept; continue; }
        // anahtar satırını bul (baştan; uiGuestOsName strstr deyimi)
        size_t best = std::string::npos;
        size_t at = text.find(op.key);
        while (at != std::string::npos) {
            // satır başı olmalı ve '=' izlemeli (alt-anahtar eşleşmesinden kaçın)
            size_t ls = text.rfind('\n', at);
            ls = (ls == std::string::npos) ? 0 : ls + 1;
            size_t ee = text.find('=', at);
            if (ee != std::string::npos) {
                size_t le = text.find('\n', at);
                if (le == std::string::npos) le = text.size();
                if (ee < le) {
                    bool onlyKey = true;
                    for (size_t i = ls; i < at; ++i)
                        if (text[i] != ' ' && text[i] != '\t') { onlyKey = false; break; }
                    if (onlyKey) { best = ls; break; }
                }
            }
            at = text.find(op.key, at + 1);
        }
        const std::string newLine = op.key + " = \"" + op.value + "\"\n";
        if (best != std::string::npos) {
            size_t le = text.find('\n', best);
            if (le == std::string::npos) le = text.size();
            text.replace(best, le - best, newLine);
            ++applied;
        } else {
            if (!text.empty() && text.back() != '\n') text.push_back('\n');
            text += newLine;
            ++applied;
        }
    }
    return true;
}

static bool read_all(const std::wstring& path, std::string& out) {
#if defined(VMD_OS_WINDOWS)
    FILE* f = nullptr; _wfopen_s(&f, path.c_str(), L"rb");
#else
    FILE* f = std::fopen(std::string(path.begin(), path.end()).c_str(), "rb");
#endif
    if (!f) return false;
    char buf[4096]; size_t n;
    out.clear();
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    std::fclose(f);
    return true;
}

static bool write_all(const std::wstring& path, const std::string& data) {
#if defined(VMD_OS_WINDOWS)
    FILE* f = nullptr; _wfopen_s(&f, path.c_str(), L"wb");
#else
    FILE* f = std::fopen(std::string(path.begin(), path.end()).c_str(), "wb");
#endif
    if (!f) return false;
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    std::fclose(f);
    return ok;
}

VmxPatchReport vmx_apply(const std::wstring& vmxPath,
                         const std::vector<VmxPatchOp>& plan) {
    VmxPatchReport rep;
    std::string text;
    if (!read_all(vmxPath, text)) { rep.error = "vmx okunamadi"; return rep; }

    // yedek (D5-6: geri alma kanıtı) — .vmdbackup
    rep.backupPath = std::string(vmxPath.begin(), vmxPath.end()) + ".vmdbackup";
    if (!write_all(vmxPath + L".vmdbackup", text)) { rep.error = "yedek yazilamadi"; return rep; }

    int applied = 0, kept = 0;
    if (!rewrite_vmx(text, plan, applied, kept)) { rep.error = "yeniden yazma basarisiz"; return rep; }

    if (!write_all(vmxPath, text)) { rep.error = "vmx yazilamadi"; return rep; }
    rep.ops = plan; rep.applied = applied; rep.kept = kept; rep.ok = true;
    return rep;
}

bool vmx_rollback(const std::wstring& vmxPath) {
    std::string bak;
    if (!read_all(vmxPath + L".vmdbackup", bak)) return false;
    return write_all(vmxPath, bak);
}

// ------------------------------------------------------------------ denetim
std::vector<VmxAuditRow> vmx_audit(const std::string& vmxText) {
    std::vector<VmxAuditRow> rows;
    std::vector<std::pair<std::string, std::string>> kv;
    vmx_parse(vmxText, kv);
    auto audit = [&](const std::string& key, const std::string& want) {
        VmxAuditRow r; r.key = key; r.want = want;
        std::string cur;
        r.value = get_key(kv, key, &cur) ? cur : "(yok)";
        r.verdict = get_key(kv, key) ? (cur == want ? "GECTI" : "FARKLI")
                                    : "EKSIK";
        rows.push_back(r);
    };
    audit("SMBIOS.reflectHost", "TRUE");
    audit("mainMem.useNamedFile", "TRUE");
    audit("ethernet0.addressType", "static");
    audit("monitor.control.disable_advanced_vmtools", "TRUE");
    return rows;
}

}  // namespace realpc
}  // namespace vmd
