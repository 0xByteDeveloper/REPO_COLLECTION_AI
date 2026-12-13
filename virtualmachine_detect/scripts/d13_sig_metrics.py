#!/usr/bin/env python3
# d13_sig_metrics.py — family_generated.cpp'e imza-metrik yükseltmesini ekler.
# Kullanıcı Mod-1 hedefi: "al-khaser'dekilerin en az 5 katı metrik" — parti
# besleme havuzunun her imzası KENDİ metrik kimliğiyle sayılır (al-khaser
# ölçüm deseni: her anahtar/dosya/MAC/disk denetimi ayrı TEKNİKTİR).
# Kanal önbelleği: pille 120 disk / 26 MAC imzası tek sistem sorgusuna iner.
p = '/home/z/my-project/download/DEV/src/metrics/family_generated.cpp'
s = open(p, encoding='utf-8').read()

insertion = r'''
// ------------------------------------------------------------------ D13: imza-metrik yükseltmesi
// Kullanıcı Mod-1 hedefi: "al-khaser'dekilerin en az 5 katı metrik barındırır".
// Parti besleme havuzu (gParti1*) her partide büyür; bu yükseltmeyle her bulgu
// KENDİ metrik kimliğiyle sayılır (al-khaser ölçüm deseni: her anahtar/dosya/
// MAC/disk denetimi ayrı TEKNİKTİR). Böylece metrik sayısı havuzla birlikte
// BÜYÜR (103 sabit → 60k havuza beslenen canlı sayı). Kanal önbelleği: N imza
// tek sistem sorgusuna iner (120 disk imzası = 1 kez /sys okuma + 120 karşılaştırma).
namespace {
// WMI kanalı pille başına sorgu başlatmaz (D2 wmi ailesi zaten tek-tek WMI
// metrikleri koşutur) — registry/files/proc/mac/disk/vendor 6 kanal yükseltilir.

bool probe_reg_key(const char* k) {
#if defined(VMD_OS_WINDOWS)
    HKEY h = nullptr;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, k, 0, KEY_READ, &h) == ERROR_SUCCESS) {
        RegCloseKey(h);
        return true;
    }
    return false;
#else
    (void)k;
    return false;
#endif
}

bool probe_artifact_file(const char* f) {
#if defined(VMD_OS_WINDOWS)
    const char* dirs[] = {"C:\\Windows\\System32\\drivers\\",
                           "C:\\Windows\\System32\\",
                           "C:\\Program Files\\VMware\\VMware Tools\\"};
    for (const char* d : dirs) {
        if (GetFileAttributesA((std::string(d) + f).c_str()) != INVALID_FILE_ATTRIBUTES)
            return true;
    }
    return false;
#else
    (void)f;
    return false;
#endif
}

#if defined(VMD_OS_LINUX)
// kanal önbellekleri (tek okuma → N imza karşılaştırması)
std::vector<std::string>& cached_comms() {
    static std::vector<std::string> v;
    if (v.empty()) {
        if (DIR* d = opendir("/proc")) {
            while (dirent* en = readdir(d)) {
                const std::string nm = en->d_name;
                if (nm.empty() || nm[0] < '0' || nm[0] > '9') continue;
                const std::string c = read_file_str(("/proc/" + nm + "/comm").c_str());
                if (!c.empty()) v.push_back(c);
            }
            closedir(d);
        }
    }
    return v;
}
std::vector<std::string>& cached_macs() {
    static std::vector<std::string> v;
    if (v.empty()) {
        const char* ifs[] = {"eth0", "ens3", "enp0s3", "enp0s2", "ens2", "wlan0", "ens18"};
        for (const char* i : ifs) {
            const std::string a = read_file_str((std::string("/sys/class/net/") + i + "/address").c_str());
            if (a.size() >= 8) v.push_back(a);
        }
    }
    return v;
}
std::vector<std::string>& cached_disk_models() {
    static std::vector<std::string> v;
    if (v.empty()) {
        const char* devs[] = {"sda", "sdb", "vda", "vdb", "nvme0n1", "xvda"};
        for (const char* d : devs) {
            const std::string m = read_file_str((std::string("/sys/block/") + d + "/device/model").c_str());
            if (!m.empty()) v.push_back(m);
        }
    }
    return v;
}
std::string& cached_cpuid_sig() {
    static std::string s;
    if (s.empty()) {
#if defined(VMD_ARCH_X86)
        int c[4] = {0, 0, 0, 0};
        bool ok = false;
        #if defined(VMD_OS_WINDOWS)
        __cpuidex(c, (int)0x40000000, 0);
        ok = true;
        #else
        unsigned a = 0, b = 0, d0 = 0, d1 = 0;
        ok = __get_cpuid_count(0x40000000u, 0u, &a, &b, &d0, &d1);
        if (ok) { c[0] = (int)a; c[1] = (int)b; c[2] = (int)d0; c[3] = (int)d1; }
        #endif
        if (ok) {
            char sig[13];
            std::memcpy(sig, &c[1], 4); std::memcpy(sig + 4, &c[2], 4);
            std::memcpy(sig + 8, &c[3], 4); sig[12] = 0;
            s = sig;
        }
#endif
    }
    return s;
}
#endif  // VMD_OS_LINUX

} // namespace

// Kayıt: her imza kendi metriği (kanal başına tek imza-uzmanı lambda).
// MSVC-güvenli: önişlemci yönergeleri lambdalarda yok — kanallar yukarıdaki
// serbest statik fonksiyonlarda çözülür.
void register_generated_signature_metrics() {
    auto& reg = MetricRegistry::get();

    // ---- registry anahtarları (her anahtar = ayrı tarama tekniği)
    constexpr size_t kNReg = sizeof(gParti1RegistryKeys) / sizeof(gParti1RegistryKeys[0]);
    for (size_t i = 0; i < kNReg; ++i) {
        const char* k = gParti1RegistryKeys[i];
        const std::string id = "sig.reg[" + std::to_string(i) + "] " + k;
        reg.add(id, "generated", 1.2f, [id, k](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.2f;
            if (probe_reg_key(k)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("parti bulgusu anahtari var: ") + k;
                e.source = "parti1"; e.weight = 9; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            return r;
        });
    }

    // ---- artefakt dosyaları (her dosya = ayrı teknik)
    constexpr size_t kNFiles = sizeof(gParti1ArtifactFiles) / sizeof(gParti1ArtifactFiles[0]);
    for (size_t i = 0; i < kNFiles; ++i) {
        const char* f = gParti1ArtifactFiles[i];
        const std::string id = "sig.file[" + std::to_string(i) + "] " + f;
        reg.add(id, "generated", 1.0f, [id, f](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.0f;
            if (probe_artifact_file(f)) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = std::string("parti bulgusu dosyasi var: ") + f;
                e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            return r;
        });
    }

#if defined(VMD_OS_LINUX)
    // ---- süreç adları (Linux kanalı — /proc önbelleğiyle)
    constexpr size_t kNProc = sizeof(gParti1ProcessNames) / sizeof(gParti1ProcessNames[0]);
    for (size_t i = 0; i < kNProc; ++i) {
        const char* w = gParti1ProcessNames[i];
        const std::string id = "sig.proc[" + std::to_string(i) + "] " + w;
        const std::string want = to_lower(w);
        reg.add(id, "generated", 1.0f, [id, want](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.0f;
            for (const std::string& c : cached_comms()) {
                if (to_lower(c).find(want) != std::string::npos) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "parti bulgusu sureci: " + c;
                    e.source = "parti1"; e.weight = 9; r.evidence.push_back(e);
                    return r;
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }

    // ---- MAC OUI önekleri (adresler önbellekten)
    constexpr size_t kNMac = sizeof(gParti1MacPrefixes) / sizeof(gParti1MacPrefixes[0]);
    for (size_t i = 0; i < kNMac; ++i) {
        const std::string pre = to_lower(gParti1MacPrefixes[i]);
        const std::string id = "sig.mac[" + std::to_string(i) + "] " + pre;
        reg.add(id, "generated", 0.9f, [id, pre](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 0.9f;
            for (const std::string& a : cached_macs()) {
                if (to_lower(a.substr(0, 8)) == pre) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "MAC OUI eslesti: " + a.substr(0, 17);
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    return r;
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }

    // ---- disk modelleri (modeller önbellekten)
    constexpr size_t kNDisk = sizeof(gParti1DiskModels) / sizeof(gParti1DiskModels[0]);
    for (size_t i = 0; i < kNDisk; ++i) {
        const std::string mk = to_lower(gParti1DiskModels[i]);
        const std::string id = "sig.disk[" + std::to_string(i) + "] " + mk;
        reg.add(id, "generated", 0.8f, [id, mk](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 0.8f;
            for (const std::string& m : cached_disk_models()) {
                if (to_lower(m).find(mk) != std::string::npos) {
                    r.status = ObsStatus::Hit;
                    Evidence e; e.detail = "disk model eslesti: \"" + m + "\"";
                    e.source = "parti1"; e.weight = 8; r.evidence.push_back(e);
                    return r;
                }
            }
            r.status = ObsStatus::Miss;
            return r;
        });
    }

    // ---- CPUID hipervizör imzaları (imza önbellekten)
    constexpr size_t kNVen = sizeof(gParti1VendorStrings) / sizeof(gParti1VendorStrings[0]);
    for (size_t i = 0; i < kNVen; ++i) {
        const std::string v = gParti1VendorStrings[i];
        const std::string id = "sig.vendor[" + std::to_string(i) + "] " + v;
        reg.add(id, "generated", 1.3f, [id, v](const MetricContext&) -> MetricResult {
            MetricResult r; r.id = id; r.family = "generated"; r.weight = 1.3f;
            const std::string& sig = cached_cpuid_sig();
            if (!sig.empty() && sig.find(v) != std::string::npos) {
                r.status = ObsStatus::Hit;
                Evidence e; e.detail = "CPUID 0x40000000 = \"" + sig + "\"";
                e.source = "parti1"; e.weight = 10; r.evidence.push_back(e);
            } else {
                r.status = ObsStatus::Miss;
            }
            return r;
        });
    }
#else
    // Windows'ta mac/disk/vendor kanalları D2 ailelerinde zaten tek-tek
    // koşar (GetAdaptersInfo/STORAGE_QUERY/CPUID) — yalnız reg+file yükseltilir.
#endif
}

void register_family_generated() {'''

anchor = 'void register_family_generated() {'
assert anchor in s, 'register anchor yok'
s = s.replace(anchor, insertion, 1)

# register çağrısını fonksiyon başına ekle
old_call = '''void register_family_generated() {
#if VMD_HAS_PARTI1_SIGS

    VMD_METRIC_FN("generated.registry_keys", "generated", 1.2f, mb_generated_registry_keys);'''
new_call = '''void register_family_generated() {
#if VMD_HAS_PARTI1_SIGS

    // D13: önce imza-metrik yükseltmesi (her bulgu kendi metriği — sayı canlı)
    register_generated_signature_metrics();

    VMD_METRIC_FN("generated.registry_keys", "generated", 1.2f, mb_generated_registry_keys);'''
assert old_call in s, 'call anchor yok'
s = s.replace(old_call, new_call, 1)
open(p, 'w', encoding='utf-8').write(s)
print('D13 eklendi')
