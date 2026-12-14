// vmd — gmeasure.cpp (Mod 4, D11-c — wmic/reg TAM ölçüm satırları)
// Görev: "metrics panelinin wmic/reg tam ölçüm satırları" — D5-2'nin 4 sondalık
// ölçümünü 17+ sondalık tam bataryaya büyütür; her sonda çıktısı ayrıştırılır ve
// skor paneline MetricRow olarak girer (metrik başına: ölçülen değer + VM-deseni
// kaldı/temiz + hangi katman kapatır). Konukta koşum: x1_guest_exec (vmrun Tools
// RPC) — Windows'ta canlı; ayrıştırıcı TAM TAŞINABİLİR (Linux CI fikstürleri).
//
// Batarya kapsamı (Madde 1'in 17 ailesinden konuk-tarafı ölçülebilir kanallar):
//   BIOS (reg+wmic) · SMBIOS SystemInformation · CSManufacturer/Model · Baseboard
//   · CSProduct (Vendor/Name/UUID) · DiskDrive model · MAC (getmac + NetworkAdapter)
//   · MemoryChip · Hizmet kalıntıları (Services\vm*, VMware Tools anahtarı)
//   · Sürücü kalıntıları (driverquery).
// Kaynak desenler: imza motorunun katalog kanıtları (VMware/VBox/QEMU dizeleri) +
// guest_output_has_vm_signature (vmrealpc.cpp D5-2) — taşınabilir kopya burada.
#include "vmd/vmrealpc.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace vmd {
namespace realpc {

// ------------------------------------------------------------------ batarya kataloğu
// Her sonda: ad · konukta koşulacak komut (wmic/reg/getmac/driverquery) · hangi
// katman kapatır (denetim etiketi). Komutlar vmrun runProgramInGuest ile koşar
// (BENIOKU: vmtoolsd vekili RPC'de uyanır — ölçümün kendisi vekil kanıtısıdır).
const std::vector<GProbeSpec>& gmeasure_catalog() {
    static const std::vector<GProbeSpec> kCatalog = {
        // ---- BIOS / SMBIOS (Katman 1+2 kapatır: SMBIOS.reflectHost + Type 1 yaması)
        {"BIOS.Version (reg)",        "reg query HKLM\\HARDWARE\\DESCRIPTION\\System\\BIOS /v BIOSVersion",        "katman1+2"},
        {"BIOS.SystemManufacturer",   "reg query HKLM\\HARDWARE\\DESCRIPTION\\System\\BIOS /v SystemManufacturer",  "katman1+2"},
        {"BIOS.SystemProductName",    "reg query HKLM\\HARDWARE\\DESCRIPTION\\System\\BIOS /v SystemProductName", "katman1+2"},
        {"BIOS.VideoBiosVersion",      "reg query HKLM\\HARDWARE\\DESCRIPTION\\System\\BIOS /v VideoBiosVersion",   "katman1+2"},
        {"BIOS.SerialNumber (wmic)",  "cmd /c wmic bios get SerialNumber",                                        "katman1+2"},
        {"SMBIOS.ReleaseDate",        "cmd /c wmic bios get ReleaseDate",                                         "katman2"},
        // ---- Bilgisayar Sistemi (Katman 1+3: .vmx + vekil kayıt yaması)
        {"CS.Manufacturer (wmic)",    "cmd /c wmic cs get Manufacturer",                                         "katman1+3"},
        {"CS.Model (wmic)",            "cmd /c wmic cs get Model",                                                 "katman1+3"},
        {"CSProduct.Vendor",           "cmd /c wmic csproduct get Vendor",                                         "katman1+3"},
        {"CSProduct.Name",             "cmd /c wmic csproduct get Name",                                           "katman1+3"},
        {"CSProduct.UUID",             "cmd /c wmic csproduct get UUID",                                           "katman1"},
        // ---- Anakart (Katman 2: RAM Type 2 yaması)
        {"Baseboard.Manufacturer",     "cmd /c wmic baseboard get Manufacturer",                                  "katman2"},
        {"Baseboard.Product",          "cmd /c wmic baseboard get Product",                                        "katman2"},
        // ---- Bellek (Katman 2: kovan dize yaması)
        {"MemoryChip.Manufacturer",    "cmd /c wmic memorychip get Manufacturer",                                 "katman2"},
        // ---- Disk (Katman 3: vekil kayıt/dosya düzeltmeleri)
        {"DiskDrive.Model",            "cmd /c wmic diskdrive get Model",                                         "katman3"},
        // ---- Ağ (Katman 1+3: statik MAC .vmx + vekil)
        {"MAC (getmac)",               "cmd /c getmac",                                                            "katman1+3"},
        {"NetAdapter.Name",            "cmd /c wmic path Win32_NetworkAdapter where PhysicalAdapter=true get Name", "katman3"},
        // ---- Hizmet/sürücü kalıntıları (Katman 3: vekil silme)
        {"Services.vm* (reg)",         "reg query HKLM\\SYSTEM\\CurrentControlSet\\Services /f vm /k",            "katman3"},
        {"VMwareTools.Key (reg)",      "reg query \"HKLM\\SOFTWARE\\VMware, Inc.\\VMware Tools\"",                 "katman3"},
        {"Driver.vm* (driverquery)",   "cmd /c driverquery /fo csv & findstr /i \"vm\"",                          "katman3"},
    };
    return kCatalog;
}

// ------------------------------------------------------------------ desen taraması (taşınabilir)
// guest_output_has_vm_signature deseni — taşınabilir kopya (D11-c: Linux CI'de
// fikstür ayrıştırması bu yoldan sınanır).
bool gmeasure_output_has_vm_pattern(const std::string& out) {
    static const char* kSigs[] = {
        "VMware", "vmware", "VMW",                       // SMBIOS/BIOS/CPUID üreticisi
        "VirtualBox", "VBOX", "innotek", "Oracle",      // VBox + üretici
        "Parallels", "QEMU", "GenuineQemu", "KVM", "Bochs",
        "Xen", "Hyper-V", "Virtual Machine", "VMwareVMware",
        "vmtoolsd", "vmtools", "vmx_svga", "vmxnet", "VMMEMCTL",   // hizmet/sürücü kalıntıları
        "vmci", "vsock", "vsep", "vmwgfx", "vboxsf", "vboxguest",
        "VMware-42", "VMware-56",                          // BIOS seri deseni
        "56 4d", "0x56 0x4d",                              // 'VM' bayt deseni
        "S3 Trio", "Boxvga", "SVGA3D",                     // video bağdaştırıcı
        // MAC OUI önekleri (VMware 00:0C:29 + 00:50:56, VBox 08:00:27)
        "00-0C-29", "00:0C:29", "00-50-56", "00:50:56",
        "08-00-27", "08:00:27",
    };
    for (const char* s : kSigs)
        if (out.find(s) != std::string::npos) return true;
    return false;
}

// ------------------------------------------------------------------ değer ayrıştırıcı
// wmic/reg çıktısından "ölçülen değer" satırını çıkar:
//   reg query:  "    BIOSVersion    REG_SZ    6.00"  → son sütun
//   wmic:       başlık satrı + boş satır + değer satrı → değer satırı (son anlamlı)
//   getmac:     "Fiziksel Adres ... 00:0C:29:..." → MAC içeren satır
std::string gmeasure_extract_value(const std::string& raw) {
    std::string best;
    const char* p = raw.c_str();
    while (*p) {
        // satır al
        const char* nl = std::strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : std::strlen(p);
        std::string line(p, len > 400 ? 400 : len);
        // satır temizliği
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        // anlamlı satır: REG_SZ varsa → son sütun; değilse kelime-kelime içerik
        bool hasRegSz = line.find("REG_") != std::string::npos;
        if (hasRegSz) {
            size_t pos = line.rfind("REG_SZ");
            if (pos == std::string::npos) pos = line.rfind("REG_DWORD");
            if (pos != std::string::npos) {
                std::string v = line.substr(pos);
                // "REG_SZ    6.00" → 6.00
                size_t sp = v.find_first_not_of(" \t", 6);
                if (sp != std::string::npos) v = v.substr(sp);
                else v.clear();
                if (!v.empty()) best = v;
            }
        } else {
            // REG_SZ/ başlık satırı değil: boş olmayan ve tamamen başlık olmayan satır
            bool looksHeader = false;
            static const char* kHdr[] = {"HKEY_", "PARAMETERS", " Komut ", "cmd /c", "reg query",
                                         "wmic", "S?ral?ma", "NodeName", "Physical Address"};
            for (const char* h : kHdr)
                if (line.find(h) != std::string::npos) { looksHeader = true; break; }
            // wmic başlık satırları: sütun adları (alfabe + boşluk) — değer satırı değil
            if (!line.empty() && !looksHeader) {
                bool alphaOnly = true;
                for (char ch : line)
                    if ((unsigned char)ch >= 0x80 || std::isdigit((unsigned char)ch) ||
                        ch == ':' || ch == '-' || ch == '_' || ch == '.' || ch == '(' || ch == ')') {
                        alphaOnly = false; break;
                    }
                // wmic değer satırları genelde başlıkten SONRA gelir → son anlamlı satır kazanır
                if (!alphaOnly || !best.empty()) best = line;
                else if (best.empty()) best = line;
            }
        }
        if (!nl) break;
        p = nl + 1;
    }
    if (best.size() > 60) best = best.substr(0, 60) + "...";
    return best;
}

// ------------------------------------------------------------------ satır üretimi
// Bir sondanın sonucunu MetricRow'a çevir: before = ölçülen değer, after =
// gerçek-PC hedefi, pass = çıktı var + VM deseni yok (istisna: varlık-sondaları
// — VMware Tools anahtarı — çıktıda hata = anahtar yok = geçti).
MetricRow gmeasure_parse_row(const GProbeSpec& p, bool cmdOk, const std::string& raw) {
    MetricRow m;
    m.name = p.name;
    m.channel = p.channel;
    const bool existenceProbe = (std::strstr(p.name, "Services.vm*") != nullptr ||
                                 std::strstr(p.name, "VMwareTools.Key") != nullptr ||
                                 std::strstr(p.name, "Driver.vm*") != nullptr);
    m.before = cmdOk ? gmeasure_extract_value(raw) : "(cikti yok)";
    if (m.before.empty()) m.before = "(bos)";
    const bool vmPattern = gmeasure_output_has_vm_pattern(raw);
    if (existenceProbe) {
        // kalıntı sondaları: çıktı yok/hata → kalıntı YOK → GEÇTİ
        m.after = "kalinti yok";
        m.pass = !vmPattern;
        if (vmPattern) m.before = "(kalinti VAR)";
    } else {
        m.after = "gercek-PC degeri";
        m.pass = cmdOk && !vmPattern;
    }
    return m;
}

// Fikstür/toplu yol: (ok, çıktı) listesi → MetricRow listesi (selftest/CI).
std::vector<MetricRow> gmeasure_parse_battery(
        const std::vector<std::pair<bool, std::string>>& outputs) {
    std::vector<MetricRow> rows;
    const auto& cat = gmeasure_catalog();
    for (size_t i = 0; i < outputs.size() && i < cat.size(); ++i)
        rows.push_back(gmeasure_parse_row(cat[i], outputs[i].first, outputs[i].second));
    return rows;
}

}  // namespace realpc
}  // namespace vmd
