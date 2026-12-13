// vmd — vmrealpc.h (Mod 4: VM_REALPC_controlmanager)
// Görev (ProjectGuided madde 4): VMware/VirtualBox'taki Windows'u tüm metriklerden
// başarıyla geçen "gerçek PC" görünümüne dönüştürmek. Kaynak: CMx1x2_v3.25_PRO
// (vmxgate3.cpp + ControlManagerUI/CMD — dosya:satır kanıtlı kazıma, D4-MODE4-ANALYZE).
//
// Katmanlar (brif D katmanı):
//   Katman 1 (.vmx yaması)  — SMBIOS.reflectHost, bios440.filename, statik MAC,
//                              uuid.bios, cpuid maskeleri, mainMem.useNamedFile.
//                              VM KAPALIYKEN uygulanır (vmrun power fiillerinden önce).
//   Katman 2 (RAM yaması)   — vmxgate VgReadVirt/VgWriteVirt zinciriyle konuk RAM'da
//                              SMBIOS (_SM3_/_DMI_), KUSER_SHARED_DATA, ACPI OEM
//                              düzeltmeleri (açılış sonrası otomatik görev).
//   Katman 3 (Vekil-in-guest) — KTRAP_FRAME imza taraması → syscall-doğrulanmış uyuyan
//                              thread → .text mağarası (PTE Exec/RW doğrulamalı) →
//                              RIP'e atomik yazım → vekil kabuğu kendi usermodunda
//                              Nt* çağırır (vmtoolsd vekili).
//
// Platform: katman-1 metin motoru + skor paneli + denetim TAM taşınabilir (Linux test
// kapsamı); vmrun/vmx/vmem motoru yalnız Windows (VMD_OS_WINDOWS).
#pragma once

#include "vmd/platform.h"

#include <cstdint>
#include <string>
#include <vector>

namespace vmd {
namespace realpc {

// ------------------------------------------------------------------ D5-1: x1 envanteri
// ControlManagerUI.cpp:2189 VmEnt + uiVmRefresh (vmrun list + inventory.vmls + .vmx).
struct VmEntry {
    std::wstring vmxPath;      // tam .vmx yolu
    std::string  displayName;  // .vmx displayName
    std::string  guestOs;      // "Windows 10 x64" (uiGuestOsName osmap)
    std::string  osFamily;     // windows9-64 gibi ham guestOS
    uint32_t     memMB;        // .vmx memsize
    bool         running;      // vmrun -T ws list çıktısında
    bool         suspended;    // .vmem var + listede yok (dosya modu)
};

enum class PowerVerb {
    Start,          // ▶  Başlat (vmrun start "<vmx>")
    Suspend,        // ⏸  Askıya Al
    Resume,         // ⏵  Devam (start ile aynı fiil)
    ShutdownGuest,  // ⏻  Kapat (guest) — vmrun stop (yumuşak)
    StopHard,       // ⏻  Kapat (hard)  — vmrun stop hard
    Reset,          // ⟳  Reset
    Pause,          // ⏲  Pause
    Unpause,        // ⏲  Unpause
};

struct VmrunResult {
    bool ok = false;
    int  exitCode = -1;
    std::string output;   // yakalanan stdout/stderr
    bool timedOut = false;
};

// ------------------------------------------------------------------ Katman 1: .vmx yaması
// Taşınabilir metin katmanı — Linux testleri kapsar.
enum class PatchAction { Set, Remove, Keep };   // Keep = değer zaten doğru (idempotent)

struct VmxPatchOp {
    std::string key;        // örn. "SMBIOS.reflectHost"
    std::string value;      // hedef değer ("TRUE")
    PatchAction action = PatchAction::Set;
    std::string note;       // insan-okur açıklama (denetim izi)
};

struct VmxPatchReport {
    std::vector<VmxPatchOp> ops;        // uygulanan plan
    std::string backupPath;             // <vmx>.vmdbackup (geri alma için)
    int applied = 0;                    // yazılan anahtar sayısı
    int kept = 0;                       // zaten doğru olan
    bool ok = false;
    std::string error;
};

// Brif Katman-1 anahtar seti + her birinin hangi metrik kanalını kapattığı.
struct VmxKeySpec {
    const char* key;
    const char* value;
    const char* channel;    // kapatılan metrik kanalı (denetim için)
};

const std::vector<VmxKeySpec>& vmx_key_catalog();   // katalog (kayıt/bilgi amaçlı)

// .vmx metni ayrıştırma (anahtar=değer satırları; yorumlar '#').
bool vmx_parse(const std::string& text, std::vector<std::pair<std::string, std::string>>& out);

// Katman-1 planı üret (mevcut .vmx metnine göre idempotent).
std::vector<VmxPatchOp> vmx_build_plan(const std::string& vmxText,
                                       const std::string& staticMac = "");

// Uygula: yedek al (<vmx>.vmdbackup), anahtarları yaz/temizle, aynı satır düzenini koru.
VmxPatchReport vmx_apply(const std::wstring& vmxPath,
                          const std::vector<VmxPatchOp>& plan);

// Geri al: yedekten geri kopyala (D5-6 sertleştirme).
bool vmx_rollback(const std::wstring& vmxPath);

// Denetim: .vmx'in katman-1 açısından durumunu listele (D5-6 geri-izleme).
struct VmxAuditRow { std::string key, value, want, verdict; };
std::vector<VmxAuditRow> vmx_audit(const std::string& vmxText);

// ------------------------------------------------------------------ D5-5: skor paneli
// Konukta ölçüm (wmic/reg/getmac) → geçti/kaldı satırları + "TÜM METRİKLER GEÇTİ".
struct MetricRow {
    std::string name;      // metrik adı
    std::string before;    // yama öncesi okunan değer
    std::string after;     // yama sonrası okunan değer
    bool        pass = false;
    std::string channel;   // hangi katman kapattı
};

struct ScorePanel {
    std::vector<MetricRow> rows;
    int passed = 0, total = 0;
    bool allPassed = false;
};

// Katman-2 ölçümünü RAM-okumasından doldurmak için kullanılır (Windows motorundan).
void score_add_row(ScorePanel& p, const MetricRow& r);
std::string score_render(const ScorePanel& p);   // konsol tablosu + varsa GEÇTİ satırı

// ------------------------------------------------------------------ Windows motoru
// vmxgate3.cpp zincirinin DEV taşıması: SeDebugPrivilege → vmware-vmx bul →
// OpenProcess(RW) → .vmem eşleme → GPA aralıkları (PCI deliği atlanır) →
// ReadPhys/WritePhys (+ .vmem DOSYA modu) → 4-düzey sayfa yürüyüşü → Virt R/W.
#if defined(VMD_OS_WINDOWS)

struct RamRegion {          // GPA→konak-VA doğrusal aralık (vmxgate ranges)
    uint64_t gpaStart, gpaEnd;
    uint64_t hostVaBase;
};

struct VgProbe {            // engine durumu (VgState'ın kullanılan alanları)
    void*    hVmx = nullptr;           // OpenProcess handle (vmware-vmx.exe)
    uint32_t vmxPid = 0;
    uint64_t ramBase = 0;              // .vmem bölgesi konak VA tabanı
    uint64_t ramSize = 0;              // .vmem bayt
    RamRegion ranges[2] = {};          // [0]=alt (0-3GB), [1]=üst (4GB+) — delik atlanır
    int      rangeCount = 0;
    bool     fileMode = false;          // .vmem dosyadan (askıdaki VM)
    std::wstring vmemPath;             // dosya modu yolu
    int      lastError = 0;
};

// Motor ömrü
bool vg_enable_debug_privilege();
int  vg_find_vmx_processes(uint32_t* pids, int max, void* /*paths*/);  // basitleştirilmiş: PID listesi
bool vg_open_vmx(uint32_t pid, bool readOnly);
bool vg_locate_guest_ram(bool relaxed);
void vg_shutdown();

// Fiziksel erişim (RPM/WPM veya dosya modu)
bool vg_read_phys(uint64_t gpa, void* buf, uint32_t len);
bool vg_write_phys(uint64_t gpa, const void* buf, uint32_t len);
bool vg_read_phys64(uint64_t gpa, uint64_t* out);
uint64_t vg_ram_size();          // konuk RAM boyutu (.vmem)
uint64_t vg_dtb_system();        // son ksd_find_dtb() sonucu (0 = bilinmiyor)

// Sanal erişim (4-düzey yürüyüş; 1GB/2MB/4K büyük sayfalar)
bool vg_virt_to_phys(uint64_t dtb, uint64_t va, uint64_t* gpaOut, uint64_t* pageSizeOut);
bool vg_read_virt(uint64_t dtb, uint64_t va, void* buf, uint32_t len);
bool vg_write_virt(uint64_t dtb, uint64_t va, const void* buf, uint32_t len);

// x1 (D5-1)
std::vector<VmEntry> x1_inventory(std::string* err = nullptr);
VmrunResult x1_power(const std::wstring& vmxPath, PowerVerb verb);

// D5-2: konuk-içi ölçüm (vmrun Tools RPC: runProgramInGuest) + VM-deseni taraması.
VmrunResult x1_guest_exec(const std::wstring& vmxPath, const char* user,
                          const char* pass, const char* cmd);
bool guest_output_has_vm_signature(const std::string& out);

// Katman 2 (D5-3): tarama-yama-doğrula döngüsü
struct RamPatchHit {
    std::string anchor;     // "_SM3_/_DMI_", "KSD", "regf", "ACPI OEM"
    uint64_t gpa = 0;
    uint64_t va = 0;        // KSD gibi sabit VA hedeflerinde
    std::vector<uint8_t> oldBytes, newBytes;
    bool patched = false, verified = false;
};

struct RamPatchReport {
    std::vector<RamPatchHit> hits;
    int patched = 0, verified = 0;
    bool ok = false;
    std::string error;
};

RamPatchReport rampatch_smbios(const std::string& serialHex);   // _SM3_/_DMI_ çapaları
RamPatchReport rampatch_smbios_type1(const std::string& manufacturer,
                                     const std::string& productName,
                                     const std::string& serial);  // Type 1 gerçek alan yaması (D10-1)
RamPatchReport rampatch_hive_strings();                        // kovan UTF-16 dize yamasi (regf kanali)
RamPatchReport rampatch_ksd();                                  // KUSER_SHARED_DATA (SharedData)
RamPatchReport rampatch_acpi_oem(const std::string& oemId);     // ACPI OEM ID
uint64_t ksd_find_dtb();                                        // PML4[495] yöntemi

// Katman 3 (D5-4): vekil C2
struct ProxyResult {
    bool     threadFound = false;   // syscall-doğrulanmış uyuyan thread
    uint64_t ripSlotGpa = 0;        // KTRAP_FRAME+0x168 GPA'sı
    uint64_t caveVa = 0;            // .text mağarası (PTE Exec/RW doğrulamalı)
    uint64_t markerReadback = 0;    // dataCave'a marker (kabuk koştu kanıtı)
    bool     shellRan = false;
    std::string error;
};

ProxyResult guestfix_proxy(const std::wstring& processName);  // örn. vmtoolsd.exe

// D14: BIOS pili gerçek dağıtımı — tek RIP-hijack uyanışıyla 5 BIOS değeri.
// SSN'ler konuğun ntdll'sinden canlı çözülür; kabuk: NtOpenKey → 5×NtSetValueKey
// → NtClose (D12). Doğrulama: biosbattery → metrics (gmeasure) → BIOS GECTI.
struct BatteryResult {
    bool     threadFound = false;   // syscall-doğrulanmış uyuyan thread (hedef)
    uint64_t ripSlotGpa = 0;       // KTRAP_FRAME+0x168 GPA'sı
    uint64_t caveVa = 0;           // .text mağarası (PTE Exec doğrulamalı)
    uint32_t shellBytes = 0;       // yazılan pil kabuğu baytı (≈952)
    uint32_t ssnOpenKey = 0, ssnSetValueKey = 0, ssnClose = 0;  // canlı çözülen SSN'ler
    std::string error;
};
BatteryResult guestfix_deploy_bios_battery(const std::wstring& processName);

// guestfix v2: vekil süreçte ntdll export çözümü + Nt* syscall numaraları (SSN).
// outEntries: çağıranın SsnTablosu dizisi (aşağıdaki struct — boyut nWant).
#pragma pack(push, 1)
struct GuestSsn {
    char     name[40];              // "NtSetValueKey"
    uint64_t funcVa;                 // konuk VA'sı
    uint32_t ssn;                    // syscall numarası
    uint8_t  ok;                     // çözüldü mü
    uint8_t  pad[7];                 // hizalama
};
#pragma pack(pop)
bool guestfix_ssn_report(const std::wstring& processName, const char** want,
                         int nWant, void* outEntries, int* nResolved);

#endif  // VMD_OS_WINDOWS

// ------------------------------------------------------------------ kabuk inşası (taşınabilir)
// Vekil C2 kayıt-yama kabuğu (guestfix.cpp Katman-3'ün yükü): NtOpenKey →
// NtSetValueKey(REG_SZ) → NtClose; SSN'ler canlı çözümlenir, sabit gömme yok.
// RIP-göreli gömülü veri; yığın paritesi korunur; ret = özgün dönüş adresi.
struct ShellLayout { std::vector<uint8_t> bytes; };
ShellLayout guestfix_build_regshell(uint32_t ssnOpenKey, uint32_t ssnSetValueKey,
                                    uint32_t ssnClose, const wchar_t* keyPath,
                                    const wchar_t* valueName, const wchar_t* valueData);

// D12: çoklu-değer BIOS pili — tek NtOpenKey → N×NtSetValueKey → NtClose.
// Tek RIP-hijack uyanışıyla TÜM BIOS değerleri yamanır (gerçek dağıtım biçimi).
struct ShellValue { const wchar_t* name; const wchar_t* data; };
ShellLayout guestfix_build_regshell_multi(uint32_t ssnOpenKey, uint32_t ssnSetValueKey,
                                           uint32_t ssnClose, const wchar_t* keyPath,
                                           const ShellValue* values, size_t nValues);

// ------------------------------------------------------------------ D11-a: koşum provası
// "Kabuğun canlı-VM doğrulaması (vmtoolsd vekilinde koşum)" — vekil koşum
// provası: RIP-hijack'ten uyanan vmtoolsd thread'inin yerine geçen KOMUT-
// SEVİYESİ yürütme. Katı mini-x64 yorumlayıcı (beyaz liste dışı yönerge = hata)
// + sahte NT çekirdeği (SSN yakalama, kayıt defteri modeli). Tam taşınabilir.
struct ShellRunCall {                 // tek Nt* çağrısının prova kaydı
    uint32_t ssn = 0;
    char     name[24] = {};           // "NtOpenKey" ...
    char     keyPath[96] = {};        // UTF-16'dan çözülen (NtOpenKey/NtSetValueKey)
    char     valueName[64] = {};
    char     valueData[96] = {};
    uint64_t arg1 = 0, arg2 = 0;      // r10/rcx, rdx
    uint64_t arg5 = 0, arg6 = 0;     // veri işaretçisi + uzunluk (NtSetValueKey)
};

struct ShellRunReport {               // koşum provası sonuç raporu
    bool     ok = false;              // tam kanıt: dönüş + parite + callee-saved
    int      nCalls = 0;              // Nt* çağrı sayısı (beklenen: 3; hata yolunda 1)
    ShellRunCall calls[8] = {};
    char     keyPath[96] = {};        // sahte kayıt defterine işlenen: yol
    char     valueName[64] = {};
    char     valueData[96] = {};
    uint32_t valueType = 0;           // REG_SZ(1) beklenir
    uint64_t retTo = 0;               // kabuğun döndüğü adres (özgün çağıran)
    uint64_t rspEntry = 0, rspExit = 0;
    bool     parityOk = false;         // yığın paritesi (exit == entry + 8)
    uint64_t rbx0 = 0, rbp0 = 0;     // callee-saved başlangıç (korunmalı)
    bool     calleeSavedOk = false;
    int      nSyscall = 0;             // 0F 05 sayısı
    char     error[128] = {};
};

ShellRunReport shellrun_rehearse(const ShellLayout& shell, uint32_t ssnOpenKey,
                                 uint32_t ssnSetValueKey, uint32_t ssnClose,
                                 bool openKeyFails);

// ------------------------------------------------------------------ D11-c: ölçüm bataryası
// "metrics panelinin wmic/reg tam ölçüm satırları" — 20 sondalık tam batarya.
// Konukta vmrun Tools RPC ile koşulur (Windows); ayrıştırıcı taşınabilir.
struct GProbeSpec {
    const char* name;      // panel satır adı (örn. "BIOS.Version (reg)")
    const char* cmd;       // konukta koşulacak komut (wmic/reg/getmac/driverquery)
    const char* channel;   // hangi katman kapatır (denetim etiketi)
};

const std::vector<GProbeSpec>& gmeasure_catalog();          // 20 sondalık katalog

// wmic/reg çıktısından ölçülen değer satırı (reg: REG_SZ son sütunu; wmic: son
// anlamlı değer satırı; getmac: MAC satırı). Tam taşınabilir.
std::string gmeasure_extract_value(const std::string& raw);

// Konuk çıktısında VM deseni (VMware/VBox/QEMU dizeleri + kalıntı adları).
bool gmeasure_output_has_vm_pattern(const std::string& out);

// Tek sonda → MetricRow (varlık-sondaları: kalıntı yok = geçti).
MetricRow gmeasure_parse_row(const GProbeSpec& p, bool cmdOk, const std::string& raw);

// Fikstür/toplu yol: (komutOK, çıktı) listesi → satırlar (selftest/CI).
std::vector<MetricRow> gmeasure_parse_battery(
        const std::vector<std::pair<bool, std::string>>& outputs);

// ------------------------------------------------------------------ konsol front-end
// src/dispatch/realpc_main.cpp kullanır; Linux'ta kısıtlı komut seti kalır.
int realpc_main(int argc, char** argv);

}  // namespace realpc
}  // namespace vmd
