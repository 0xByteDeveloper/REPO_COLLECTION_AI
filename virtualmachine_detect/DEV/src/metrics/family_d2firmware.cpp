// vmd — family_d2firmware.cpp  (D2 kanal bloğu 1/3)
// Aile: firmware — D2 emri (guided.md §20) gerçeklemesi.
//   Kanal 3: GetSystemFirmwareTable RSMB → ham SMBIOS tablosu çözümle (Windows)
//             Linux: /sys/firmware/dmi/tables/DMI ham tablo + /sys/class/dmi/id/* yedeği
//   Kanal 4: GetSystemFirmwareTable RSDT/FIRM + EnumSystemFirmwareTables('ACPI') (Windows)
//             Linux: /sys/firmware/acpi/tables/<ID> her tablo başlığı
// SMBIOS çözümleyici platformdan bağımsız: aynı kod iki kaynağı da yer.
// Kanıt kökenleri: al-khaser (SMBIOS/BIOS tarih), pafish (DMI), VMAware (DMI tabloları),
// VMBIOS/vgk bulguları, parti-1 repo kanıtları (parti1_files/...).
#include "vmd/metric.h"

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
#else
  #include <dirent.h>
#endif

namespace vmd {
namespace {

// ------------------------------------------------------------- ortak yardımcılar
std::string read_file_str(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::string out;
    char buf[512];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    std::fclose(f);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r'))
        out.pop_back();
    return out;
}

std::vector<uint8_t> read_file_bin(const char* path) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return {};
    std::vector<uint8_t> out;
    uint8_t buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        out.insert(out.end(), buf, buf + n);
    std::fclose(f);
    return out;
}

bool read_file_into(const char* path, std::vector<uint8_t>& out) {
    out = read_file_bin(path);
    return !out.empty();
}

std::string to_lower(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
    return s;
}

bool has_sub(const std::string& hay, const char* needle) {
    return to_lower(hay).find(needle) != std::string::npos;
}

// VM üretici markaları (DMI/ACPI alanlarında aranır) — bölüm 30 kataloğu.
const char* kDmiMarks[] = {
    "vmware", "vm inc", "innotek", "virtualbox", "vbox", "qemu", "bochs", "xen",
    "parallels", "prl", "bhyve", "hyper-v", "virtual machine", "kvm", "ovirt",
    "vmw", "virtual pc", "oracle", "openstack", "xen-3", "amazon ec2"
};

int mark_hit(const std::string& v) {
    std::string low = to_lower(v);
    for (const char* m : kDmiMarks)
        if (low.find(m) != std::string::npos) return 1;
    return 0;
}

// ------------------------------------------------------------- SMBIOS çözümleyici
struct DmiInfo {
    bool ok = false;
    std::string bios_vendor, bios_version, bios_date;
    std::string sys_vendor, product_name, product_version, product_serial, product_sku;
    std::string board_vendor, board_name, board_serial, board_asset;
    std::string chassis_vendor;
    int chassis_type = -1;
    std::string uuid_hex;      // tip-1 UUID ilk baytları (VMware "56 4d" = "VM")
};

// SMBIOS yapı alanındaki dizinli diziyi döndürür (idx 0 = yok).
std::string dmi_string(const uint8_t* base, size_t struct_len, size_t max_len, int idx) {
    if (idx <= 0) return {};
    size_t pos = struct_len;   // biçimli alanın hemen ardındaki diziler
    int cur = 1;
    while (pos < max_len) {
        if (base[pos] == 0) { ++cur; ++pos; if (cur > idx) return {}; continue; }
        // dizenin başındayız
        size_t end = pos;
        while (end < max_len && base[end] != 0) ++end;
        if (cur == idx)
            return std::string(reinterpret_cast<const char*>(base + pos), end - pos);
        pos = end;               // sonraki dize (0 ayırıcısına döngü ilerleyecek)
        ++pos;                    // dizenin 0'ını atla
        ++cur;
    }
    return {};
}

DmiInfo parse_smbios(const uint8_t* p, size_t n) {
    DmiInfo d;
    size_t off = 0;
    while (off + 4 <= n) {
        uint8_t type = p[off];
        uint8_t len = p[off + 1];
        if (len < 4 || off + len > n) break;
        const uint8_t* base = p + off;
        switch (type) {
            case 0: {  // BIOS
                d.bios_vendor = dmi_string(base, len, n - off, (int)base[4]);
                d.bios_version = dmi_string(base, len, n - off, (int)base[5]);
                if (len >= 9) d.bios_date = dmi_string(base, len, n - off, (int)base[8]);
                break;
            }
            case 1: {  // System
                d.sys_vendor = dmi_string(base, len, n - off, (int)base[4]);
                d.product_name = dmi_string(base, len, n - off, (int)base[5]);
                d.product_version = dmi_string(base, len, n - off, (int)base[6]);
                d.product_serial = dmi_string(base, len, n - off, (int)base[7]);
                if (len >= 0x19) {
                    char u[33];
                    const uint8_t* uu = base + 0x08;   // UUID (16B) + 0x18'de wakeup bayrakları
                    std::snprintf(u, sizeof u,
                        "%02x%02x%02x%02x", uu[0], uu[1], uu[2], uu[3]);
                    d.uuid_hex = u;
                }
                if (len >= 0x1B) d.product_sku = dmi_string(base, len, n - off, (int)base[0x19]);
                break;
            }
            case 2:  // Baseboard
                d.board_vendor = dmi_string(base, len, n - off, (int)base[4]);
                d.board_name = dmi_string(base, len, n - off, (int)base[5]);
                d.board_serial = dmi_string(base, len, n - off, (int)base[7]);
                if (len >= 9) d.board_asset = dmi_string(base, len, n - off, (int)base[8]);
                break;
            case 3:  // Chassis
                d.chassis_vendor = dmi_string(base, len, n - off, (int)base[4]);
                if (len >= 6) d.chassis_type = (int)base[5];
                break;
            default:
                break;
        }
        // sonraki yapı: biçimli alan + diziler + çift 0
        size_t next = off + len;
        int zeros = 0;
        while (next < n && zeros < 2) {
            if (p[next] == 0) ++zeros; else zeros = 0;
            ++next;
        }
        if (next == off) break;
        off = next;
    }
    d.ok = !(d.sys_vendor.empty() && d.product_name.empty() && d.bios_vendor.empty());
    return d;
}

// BIOS yayın tarihi tip-0'ın 8. dizi indeksinden çözülür (yukarıda d.bios_date).

#if defined(VMD_OS_LINUX)
DmiInfo load_dmi_linux() {
    DmiInfo d;
    // 1) ham tablo (gerçek SMBIOS çözümlemesi)
    std::vector<uint8_t> raw;
    if (read_file_into("/sys/firmware/dmi/tables/DMI", raw))
        d = parse_smbios(raw.data(), raw.size());
    // 2) sysfs alan yedeği (ham tablo yoksa / boşsa doldur)
    if (!d.sys_vendor.empty()) return d;
    d.sys_vendor = read_file_str("/sys/class/dmi/id/sys_vendor");
    d.product_name = read_file_str("/sys/class/dmi/id/product_name");
    d.product_version = read_file_str("/sys/class/dmi/id/product_version");
    d.product_serial = read_file_str("/sys/class/dmi/id/product_serial");
    d.bios_vendor = read_file_str("/sys/class/dmi/id/bios_vendor");
    d.bios_version = read_file_str("/sys/class/dmi/id/bios_version");
    d.bios_date = read_file_str("/sys/class/dmi/id/bios_date");
    d.board_vendor = read_file_str("/sys/class/dmi/id/board_vendor");
    d.board_name = read_file_str("/sys/class/dmi/id/board_name");
    d.chassis_vendor = read_file_str("/sys/class/dmi/id/chassis_vendor");
    d.ok = !(d.sys_vendor.empty() && d.product_name.empty() && d.bios_vendor.empty());
    return d;
}
#endif

#if defined(VMD_OS_WINDOWS)
// Windows: GetSystemFirmwareTable('RSMB') → 8B başlık + SMBIOS gövdesi.
// 'RSDT': ACPI kök tablo. 'FIRM': eski BIOS FIRM tablosu (VBox/Bochs kanıtı).
bool firmware_table(DWORD provider, DWORD id, std::vector<uint8_t>& out) {
    UINT need = GetSystemFirmwareTable(provider, id, nullptr, 0);
    if (need == 0) return false;
    out.resize(need);
    UINT got = GetSystemFirmwareTable(provider, id, out.data(), (DWORD)out.size());
    return got != 0;
}

DmiInfo load_dmi_windows() {
    DmiInfo d;
    std::vector<uint8_t> blob;
    if (firmware_table('RSMB', 0, blob) && blob.size() > 8) {
        // başlık: BYTE Used20; BYTE Major; BYTE Minor; WORD Len; sonra tablo
        const uint8_t* body = blob.data() + 8;
        size_t body_len = blob.size() - 8;
        // 8B üst-balıkta Len alanı tablo uzunluğu; güvenli: min(len, kalan)
        unsigned tab_len = blob[4] | (blob[5] << 8) | (blob[6] << 16) | (unsigned)blob[7] << 24;
        if (tab_len > 4 && tab_len <= body_len) body_len = tab_len;
        d = parse_smbios(body, body_len);
    }
    return d;
}
#endif

// ------------------------------------------------------------- ACPI kanalı
struct AcpiScan {
    bool any_table = false;
    std::string rsdt_oem, dsdt_oem, facp_oem, madt_oem, firm_blobs;
    int vm_marks = 0;
    std::string vm_mark_list;
};

#if defined(VMD_OS_LINUX)
void scan_acpi_linux(AcpiScan& s) {
    const char* dir = "/sys/firmware/acpi/tables";
    DIR* d = opendir(dir);
    if (!d) return;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        if (e->d_name[0] == '.') continue;
        std::string p = std::string(dir) + "/" + e->d_name;
        std::vector<uint8_t> t;
        if (!read_file_into(p.c_str(), t) || t.size() < 36) continue;
        s.any_table = true;
        std::string oem(reinterpret_cast<const char*>(t.data() + 10), 6);
        std::string id(e->d_name);
        if (id == "RSDT" || id == "XSDT") s.rsdt_oem = oem;
        else if (id == "DSDT") s.dsdt_oem = oem;
        else if (id == "FACP") s.facp_oem = oem;
        else if (id == "APIC") s.madt_oem = oem;
        // tablo gövdesinde VM markaları (AML'de cihaz adları: VRPT, VBOX, QEMU...)
        std::string blob(reinterpret_cast<const char*>(t.data()), t.size());
        std::string low = to_lower(blob);
        for (const char* m : kDmiMarks) {
            if (low.find(m) != std::string::npos) {
                ++s.vm_marks;
                if (s.vm_mark_list.find(m) == std::string::npos)
                    s.vm_mark_list += std::string(m) + " ";
                break;
            }
        }
    }
    closedir(d);
}
#endif

#if defined(VMD_OS_WINDOWS)
void scan_acpi_windows(AcpiScan& s) {
    // RSDT sağlayıcısı: ACPI kök tablosu (OEM ID ofset 10'da)
    std::vector<uint8_t> rsdt;
    if (firmware_table('RSDT', 0, rsdt) && rsdt.size() > 16)
        s.rsdt_oem = std::string(reinterpret_cast<const char*>(rsdt.data() + 10), 6);
    // FIRM sağlayıcısı: VBox/Bochs imzaları taşır
    std::vector<uint8_t> firm;
    if (firmware_table('FIRM', 0, firm) && firm.size() > 8) {
        std::string blob(reinterpret_cast<const char*>(firm.data()),
                         std::min(firm.size(), (size_t)4096));
        s.firm_blobs = blob;
        std::string low = to_lower(blob);
        for (const char* m : kDmiMarks) {
            if (low.find(m) != std::string::npos) {
                ++s.vm_marks;
                s.vm_mark_list += std::string(m) + " ";
                break;
            }
        }
    }
    s.any_table = !s.rsdt_oem.empty() || !s.firm_blobs.empty();
}
#endif

} // namespace

    static void mb_fw2_rsmb_sys_vendor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.sys_vendor.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI tablosu bu ortamda okunamadı (RSMB kanalı)"; e.weight = 0;
            r.evidence.push_back(e);
        } else if (mark_hit(d.sys_vendor)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-1 üretici = \"" + d.sys_vendor + "\"";
            e.source = "manual:al-khaser+SMBIOS/pafish dmi"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS sistem üreticisi";
    }

    static void mb_fw2_rsmb_product_name(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.product_name.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.product_name)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-1 ürün adı = \"" + d.product_name + "\"";
            e.source = "manual:VMAware/dmi_tables+pafish"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS ürün adı";
    }

    static void mb_fw2_rsmb_product_version(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.product_version.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.product_version)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-1 sürüm = \"" + d.product_version + "\"";
            e.source = "manual:VMAware/dmi_tables"; e.weight = 6;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS ürün sürümü";
    }

    static void mb_fw2_rsmb_product_serial(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.product_serial.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            const std::string& s = d.product_serial;
            const std::string low = to_lower(s);
            bool vmw = low.rfind("vmware-", 0) == 0 || low.rfind("vmware ", 0) == 0;
            bool box = low.rfind("vb", 0) == 0 && s.size() >= 8;   // VBox: "VB" + hash
            bool none = low == "none" || low == "0" || low == "n/a" || low == "default string";
            if (vmw || box || none) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "SMBIOS tip-1 seri no = \"" + s + "\" (VM kalıbı)";
                e.source = "manual:pafish/serial+VMAware"; e.weight = vmw || box ? 8 : 4;
                r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
        r.title = "RSMB/SMBIOS seri numarası kalıbı";
    }

    static void mb_fw2_rsmb_uuid(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.uuid_hex.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (d.uuid_hex == "564d0000" || d.uuid_hex.rfind("564d", 0) == 0) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS UUID öneki " + d.uuid_hex + " (VMware 'VM' başlangıcı)";
            e.source = "manual:VMAware/dmi_uuid"; e.weight = 7;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS UUID öneki";
    }

    static void mb_fw2_rsmb_product_sku(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.product_sku.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.product_sku)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS SKU/aile = \"" + d.product_sku + "\"";
            e.source = "manual:VMAware/dmi_tables"; e.weight = 6;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS ürün SKU'su";
    }

    static void mb_fw2_rsmb_bios_vendor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.bios_vendor.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.bios_vendor)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-0 BIOS üreticisi = \"" + d.bios_vendor + "\"";
            e.source = "manual:al-khaser/SMBIOS"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS BIOS üreticisi";
    }

    static void mb_fw2_rsmb_bios_version(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.bios_version.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.bios_version)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-0 BIOS sürümü = \"" + d.bios_version + "\"";
            e.source = "manual:VMAware/dmi_tables"; e.weight = 7;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS BIOS sürümü";
    }

    static void mb_fw2_rsmb_bios_date(MetricResult& r, const MetricContext& ctx) {
        // Bilinen VM BIOS tarihleri: VBox 12/01/2006, QEMU/SeaBIOS 04/01/2014,
        // Hyper-V 01/01/2007?, VMware sanal BIOS eski sabit tarihler.
#if defined(VMD_OS_LINUX)
        const std::string bd = read_file_str("/sys/class/dmi/id/bios_date");
#elif defined(VMD_OS_WINDOWS)
        DmiInfo dtmp = load_dmi_windows();
        const std::string bd = dtmp.bios_date; // tip-0 tarih DMI kanalından
#else
        std::string bd;
#endif
        if (bd.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "BIOS tarihi kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else {
            const char* known[] = {"12/01/2006", "04/01/2014", "01/01/2007", "06/23/99",
                                   "01/01/2011", "11/11/2008"};
            bool hit = false;
            for (const char* k : known)
                if (bd == k) { hit = true; break; }
            if (hit) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "BIOS tarihi " + bd + " — bilinen sanallaştırıcı sabiti";
                e.source = "manual:pafish/bios_date+al-khaser"; e.weight = 8;
                r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
        }
        r.title = "BIOS yayın tarihi (VM sabitleri)";
    }

    static void mb_fw2_rsmb_board_vendor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.board_vendor.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.board_vendor)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-2 anakart üreticisi = \"" + d.board_vendor + "\"";
            e.source = "manual:pafish/dmi+VMAware"; e.weight = 8;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS anakart üreticisi";
    }

    static void mb_fw2_rsmb_board_name(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.board_name.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.board_name)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-2 anakart adı = \"" + d.board_name + "\"";
            e.source = "manual:VMAware/dmi_tables"; e.weight = 8;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS anakart adı";
    }

    static void mb_fw2_rsmb_board_asset(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.board_asset.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.board_asset)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-2 varlık etiketi = \"" + d.board_asset + "\"";
            e.source = "manual:VMAware/dmi_tables"; e.weight = 7;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS varlık etiketi";
    }

    static void mb_fw2_rsmb_chassis_vendor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.chassis_vendor.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (mark_hit(d.chassis_vendor)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS tip-3 kasa üreticisi = \"" + d.chassis_vendor + "\"";
            e.source = "manual:VMAware/dmi_tables"; e.weight = 8;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS kasa üreticisi";
    }

    static void mb_fw2_rsmb_chassis_type(MetricResult& r, const MetricContext& ctx) {
        // Tip-3 kasa tipi baytı: VBox/QEMU "Other"(1) / "Virtual"(?) — gerçek
        // donanım genelde Desktop(3)/Notebook(9)/Tower(4) der; 1 zayıf sinyal.
#if defined(VMD_OS_WINDOWS)
        DmiInfo d = load_dmi_windows();
#elif defined(VMD_OS_LINUX)
        DmiInfo d = load_dmi_linux();
#else
        DmiInfo d;
#endif
        if (!d.ok || d.chassis_type < 0) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "DMI kanalı yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (d.chassis_type == 1) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "SMBIOS kasa tipi = Other(1) — VM örneği yaygın";
            e.source = "manual:vmbios/chassis_type"; e.weight = 3;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "RSMB/SMBIOS kasa tipi baytı";
    }

    static void mb_fw2_rsdt_oem_id(MetricResult& r, const MetricContext& ctx) {
        AcpiScan s;
#if defined(VMD_OS_LINUX)
        scan_acpi_linux(s);
#elif defined(VMD_OS_WINDOWS)
        scan_acpi_windows(s);
#endif
        if (!s.any_table || s.rsdt_oem.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "ACPI tabloları bu ortamda okunamadı"; e.weight = 0;
            r.evidence.push_back(e);
        } else if (mark_hit(s.rsdt_oem)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "RSDT OEM ID = \"" + s.rsdt_oem + "\"";
            e.source = "manual:al-khaser/rsdt+vgk ACPI vektörü"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "ACPI RSDT OEM kimliği";
    }

    static void mb_fw2_dsdt_oem_markers(MetricResult& r, const MetricContext& ctx) {
        AcpiScan s;
#if defined(VMD_OS_LINUX)
        scan_acpi_linux(s);
#elif defined(VMD_OS_WINDOWS)
        scan_acpi_windows(s);
#endif
        if (!s.any_table) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "ACPI tabloları yok"; e.weight = 0; r.evidence.push_back(e);
        } else if (s.vm_marks > 0 && !s.dsdt_oem.empty() && mark_hit(s.dsdt_oem)) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "DSDT OEM ID = \"" + s.dsdt_oem + "\" + gövde markaları";
            e.source = "manual:VMAware/acpi+parti1 vgk kanıtı"; e.weight = 9;
            r.evidence.push_back(e);
        } else if (s.vm_marks > 0) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "ACPI tablo gövdelerinde VM markaları: " + s.vm_mark_list;
            e.source = "manual:VMAware/acpi_dsdt"; e.weight = 7;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "ACPI DSDT OEM/markaları";
    }

    static void mb_fw2_firm_table(MetricResult& r, const MetricContext& ctx) {
        // FIRM sağlayıcısı: VirtualBox/Bochs eski BIOS bloklarında bulunur ve
        // gövdede "VirtualBox"/"Bochs" dizilerini taşır (Windows专 kanal).
        AcpiScan s;
#if defined(VMD_OS_LINUX)
        scan_acpi_linux(s);
        // Linux'ta FIRM eşleniği: /sys/firmware/dmi/tables/DMI + smbios_entry_point
        std::string ep = read_file_str("/sys/firmware/dmi/tables/smbios_entry_point");
        if (!ep.empty()) s.any_table = true;
        s.firm_blobs = ep;
#elif defined(VMD_OS_WINDOWS)
        scan_acpi_windows(s);
#endif
        if (!s.any_table || s.firm_blobs.empty()) {
            r.status = ObsStatus::Unavailable;
            Evidence e; e.detail = "FIRM/entry-point kanalı bu ortamda yok"; e.weight = 0;
            r.evidence.push_back(e);
        } else if (has_sub(s.firm_blobs, "virtualbox") || has_sub(s.firm_blobs, "bochs")) {
            r.status = ObsStatus::Hit;
            Evidence e; e.detail = "FIRM/DMI girişinde VM imzası";
            e.source = "manual:VMAware/firmware_table"; e.weight = 9;
            r.evidence.push_back(e);
        } else {
            r.status = ObsStatus::Miss;
        }
        r.title = "FIRM tablosu imzaları";
    }

void register_family_d2firmware() {

    // ---- SMBIOS (RSMB) ailesi: DMI alan başına metrik ------------------------
    VMD_METRIC_FN("fw2.rsmb.sys_vendor", "firmware", 1.6f, mb_fw2_rsmb_sys_vendor);

    VMD_METRIC_FN("fw2.rsmb.product_name", "firmware", 1.6f, mb_fw2_rsmb_product_name);

    VMD_METRIC_FN("fw2.rsmb.product_version", "firmware", 0.9f, mb_fw2_rsmb_product_version);

    VMD_METRIC_FN("fw2.rsmb.product_serial", "firmware", 1.2f, mb_fw2_rsmb_product_serial);

    VMD_METRIC_FN("fw2.rsmb.uuid", "firmware", 1.1f, mb_fw2_rsmb_uuid);

    VMD_METRIC_FN("fw2.rsmb.product_sku", "firmware", 0.8f, mb_fw2_rsmb_product_sku);

    VMD_METRIC_FN("fw2.rsmb.bios_vendor", "firmware", 1.5f, mb_fw2_rsmb_bios_vendor);

    VMD_METRIC_FN("fw2.rsmb.bios_version", "firmware", 1.0f, mb_fw2_rsmb_bios_version);

    VMD_METRIC_FN("fw2.rsmb.bios_date", "firmware", 1.2f, mb_fw2_rsmb_bios_date);

    VMD_METRIC_FN("fw2.rsmb.board_vendor", "firmware", 1.3f, mb_fw2_rsmb_board_vendor);

    VMD_METRIC_FN("fw2.rsmb.board_name", "firmware", 1.2f, mb_fw2_rsmb_board_name);

    VMD_METRIC_FN("fw2.rsmb.board_asset", "firmware", 1.0f, mb_fw2_rsmb_board_asset);

    VMD_METRIC_FN("fw2.rsmb.chassis_vendor", "firmware", 1.2f, mb_fw2_rsmb_chassis_vendor);

    VMD_METRIC_FN("fw2.rsmb.chassis_type", "firmware", 0.7f, mb_fw2_rsmb_chassis_type);

    // ---- ACPI kanalları: RSDT/DSDT OEM + FIRM -------------------------------
    VMD_METRIC_FN("fw2.rsdt.oem_id", "firmware", 1.4f, mb_fw2_rsdt_oem_id);

    VMD_METRIC_FN("fw2.dsdt.oem_markers", "firmware", 1.3f, mb_fw2_dsdt_oem_markers);

    VMD_METRIC_FN("fw2.firm_table", "firmware", 1.1f, mb_fw2_firm_table);

} // register_family_d2firmware

} // namespace vmd
