// ============================================================================
//  engine/sim/ntkern.cpp — D11-a uygulaması (ntkern.h belgesine bak)
//  Katı NT çekirdeği: syscall ABI çözümü + OBJECT_ATTRIBUTES/UNICODE_STRING
//  ayrıştırma + sanal kovan yazımı. Katı bellek modeli: hatalı işaretçi =
//  syscall STATUS_ACCESS_DENIED (0xC0000022) — çekirdek çökmez, kanıt kalır.
// ============================================================================
#include "sim/ntkern.h"
#include "core/log.h"
#include <cstdio>
#include <cstring>

#include <unicorn/x86.h>

namespace gt {

// ------------------------------------------------------------------ kovan
const NtKern::HiveValue* NtKern::hiveFind(const std::string& key,
                                          const std::string& name) const {
    for (const auto& v : hive)
        if (v.key == key && v.name == name) return &v;
    return nullptr;
}
bool NtKern::hiveLookup(const std::string& key, const std::string& name,
                        const std::string** out) const {
    const HiveValue* v = hiveFind(key, name);
    if (v) { *out = &v->data; return true; }
    return false;
}

// ------------------------------------------------------------------ desenler
bool ntkern_output_has_vm_pattern(const std::string& s) {
    static const char* kSigs[] = {
        "VMware", "vmware", "VMW", "VirtualBox", "VBOX", "innotek", "Oracle",
        "Parallels", "QEMU", "GenuineQemu", "KVM", "Bochs", "Xen", "Hyper-V",
        "Virtual Machine", "VMwareVMware", "vmtoolsd", "vmtools", "vmx_svga",
        "vmxnet", "VMMEMCTL", "vmci", "vsock", "vsep", "vmwgfx", "vboxsf",
        "vboxguest", "VMware-42", "VMware-56", "56 4d", "0x56 0x4d",
        "S3 Trio", "Boxvga", "SVGA3D",
        "00-0C-29", "00:0C:29", "00-50-56", "00:50:56", "08-00-27", "08:00:27",
    };
    for (const char* p : kSigs)
        if (s.find(p) != std::string::npos) return true;
    return false;
}

// ------------------------------------------------------------------ kabuk inşa
// DEV shellbuild.cpp'in birebir taşıması (mm: bayt-uyumluluk kanıt grepsiz —
// aynı iki-geçişli emisyon + yamalar; wchar_t yerine dar dize → UTF-16 üretimi)
std::vector<u8> ntkern_build_regshell(uint32_t ssnOpen, uint32_t ssnSvk,
                                      uint32_t ssnClose,
                                      const std::string& path,
                                      const std::string& name,
                                      const std::string& data) {
    const uint16_t pathChars = (uint16_t)path.size();
    const uint16_t nameChars = (uint16_t)name.size();
    const uint16_t dataChars = (uint16_t)data.size();
    size_t dispPathPos = 0, dispValNamePos = 0, dispValDataPos = 0,
           jsDispPos = 0, lenImmPos = 0, epiloguePos = 0;
    std::vector<u8> c;
    auto e = [&](const void* b, size_t n) {
        const u8* p = (const u8*)b;
        c.insert(c.end(), p, p + n);
    };
    auto u32 = [&](uint32_t v) {
        const u8 b[4] = {(u8)v, (u8)(v >> 8), (u8)(v >> 16), (u8)(v >> 24)};
        e(b, 4);
    };
    auto lea_rax_rip = [&](size_t* mark) {
        e("\x48\x8D\x05", 3); *mark = c.size(); u32(0);
    };
    // ---- prologue (imm8 işaret-uzatma tuzağına karşı imm32 formu)
    e("\x53", 1);                          // push rbx
    e("\x55", 1);                          // push rbp
    e("\x48\x81\xEC\xB8\x00\x00\x00", 7);  // sub rsp, 0xB8
    // ---- path UNICODE_STRING @ [rsp+0x60]
    lea_rax_rip(&dispPathPos);
    e("\x48\x89\x44\x24\x68", 5);          // mov [rsp+0x68], rax
    e("\xB8", 1); u32(pathChars * 2);      // mov eax, Len
    e("\x66\x89\x44\x24\x60", 5);          // mov [rsp+0x60], ax
    e("\x66\x89\x44\x24\x62", 5);          // mov [rsp+0x62], ax
    // ---- OBJECT_ATTRIBUTES @ [rsp+0x30]
    e("\xC7\x44\x24\x30\x30\x00\x00\x00", 8);
    e("\x48\xC7\x44\x24\x38\x00\x00\x00\x00", 9);
    e("\x48\x8D\x44\x24\x60", 5);          // lea rax, [rsp+0x60]
    e("\x48\x89\x44\x24\x40", 5);          // mov [rsp+0x40], rax
    e("\xC7\x44\x24\x48\x40\x00\x00\x00", 8);
    // ---- NtOpenKey
    e("\x48\x8D\x4C\x24\x10", 5);          // lea rcx, [rsp+0x10]
    e("\xBA\x02\x00\x00\x00", 5);          // mov edx, KEY_SET_VALUE
    e("\x4C\x8D\x44\x24\x30", 5);          // lea r8, [rsp+0x30]
    e("\x4C\x8B\xD1", 3);                  // mov r10, rcx
    e("\xB8", 1); u32(ssnOpen);            // mov eax, SSN
    e("\x0F\x05", 2);                      // syscall
    e("\x85\xC0", 2);                      // test eax, eax
    jsDispPos = c.size() + 1;
    e("\x7C\x00", 2);                      // js epilogue (yama)
    // ---- valueName UNICODE_STRING @ [rsp+0x70]
    lea_rax_rip(&dispValNamePos);
    e("\x48\x89\x44\x24\x78", 5);
    e("\xB8", 1); u32(nameChars * 2);
    e("\x66\x89\x44\x24\x70", 5);
    e("\x66\x89\x44\x24\x72", 5);
    // ---- NtSetValueKey
    e("\x48\x8B\x4C\x24\x10", 5);          // mov rcx, [rsp+0x10]
    e("\x48\x8D\x54\x24\x70", 5);          // lea rdx, [rsp+0x70]
    e("\x45\x31\xC0", 3);                  // xor r8d, r8d
    e("\x41\xB9\x01\x00\x00\x00", 6);      // mov r9d, REG_SZ
    lea_rax_rip(&dispValDataPos);
    e("\x48\x89\x44\x24\x28", 5);          // mov [rsp+0x28], rax (arg5)
    lenImmPos = c.size() + 4;
    e("\xC7\x44\x24\x30\x00\x00\x00\x00", 8);  // mov [rsp+0x30], imm32 (arg6)
    e("\x4C\x8B\xD1", 3);                  // mov r10, rcx
    e("\xB8", 1); u32(ssnSvk);             // mov eax, SSN
    e("\x0F\x05", 2);                      // syscall
    // ---- NtClose
    e("\x48\x8B\x4C\x24\x10", 5);          // mov rcx, [rsp+0x10]
    e("\x4C\x8B\xD1", 3);                  // mov r10, rcx
    e("\xB8", 1); u32(ssnClose);           // mov eax, SSN
    e("\x0F\x05", 2);                      // syscall
    // ---- epilogue
    epiloguePos = c.size();
    e("\x48\x81\xC4\xB8\x00\x00\x00", 7);  // add rsp, 0xB8
    e("\x5D", 1);                          // pop rbp
    e("\x5B", 1);                          // pop rbx
    e("\xC3", 1);                          // ret
    // ---- iki-geçiş yamaları
    const size_t pathOff = (c.size() + 7) & ~7;
    const size_t nameOff = (pathOff + (pathChars + 1) * 2 + 7) & ~7;
    const size_t dataOff = (nameOff + (nameChars + 1) * 2 + 7) & ~7;
    auto ripPatch = [&](size_t dispPos, size_t target) {
        uint32_t d = (uint32_t)(target - (dispPos + 4));
        std::memcpy(c.data() + dispPos, &d, 4);
    };
    ripPatch(dispPathPos, pathOff);
    ripPatch(dispValNamePos, nameOff);
    ripPatch(dispValDataPos, dataOff);
    {   // js → epilogue (disp8)
        int8_t d = (int8_t)(epiloguePos - (jsDispPos + 1));
        c[jsDispPos] = (u8)d;
    }
    {   // veri uzunluğu imm32 (REG_SZ: NUL dahil)
        uint32_t len = (uint32_t)((dataChars + 1) * 2);
        std::memcpy(c.data() + lenImmPos, &len, 4);
    }
    auto appendW = [&](const std::string& s) {
        for (size_t i = 0; i < s.size(); ++i) {
            c.push_back((u8)s[i]); c.push_back(0);   // ASCII → UTF-16LE
        }
        c.push_back(0); c.push_back(0);
    };
    while (c.size() < pathOff) c.push_back(0xCC);
    appendW(path);
    while (c.size() < nameOff) c.push_back(0xCC);
    appendW(name);
    while (c.size() < dataOff) c.push_back(0xCC);
    appendW(data);
    return c;
}


// ------------------------------------------------------------------ D12 çoklu-değer pili
// DEV guestfix_build_regshell_multi'nin taşıması — js rel32 (0F 88) uzun formu
// (bulgu: 5 değerli pile disp8 menzili aşılır — derleyicilerin gerçek çözümü).
std::vector<u8> ntkern_build_regshell_multi(uint32_t ssnOpen, uint32_t ssnSvk,
                                             uint32_t ssnClose,
                                             const std::string& path,
                                             const std::vector<NtPair>& values) {
    const size_t N = values.size();
    std::vector<u8> c;
    auto e = [&](const void* b, size_t n) {
        const u8* p = (const u8*)b;
        c.insert(c.end(), p, p + n);
    };
    auto u32 = [&](uint32_t v) {
        const u8 b[4] = {(u8)v, (u8)(v >> 8), (u8)(v >> 16), (u8)(v >> 24)};
        e(b, 4);
    };
    std::vector<size_t> dispNamePos(N), dispDataPos(N), lenImmPos(N);
    size_t dispPathPos = 0, jsDispPos = 0, epiloguePos = 0;
    auto lea_rax_rip = [&](size_t* mark) {
        e("\x48\x8D\x05", 3); *mark = c.size(); u32(0);
    };
    // ---- prologue + path US + OA
    e("\x53", 1);
    e("\x55", 1);
    e("\x48\x81\xEC\xB8\x00\x00\x00", 7);           // sub rsp, 0xB8 (imm32)
    lea_rax_rip(&dispPathPos);
    e("\x48\x89\x44\x24\x68", 5);
    e("\xB8", 1); u32((uint32_t)(path.size() * 2));
    e("\x66\x89\x44\x24\x60", 5);
    e("\x66\x89\x44\x24\x62", 5);
    e("\xC7\x44\x24\x30\x30\x00\x00\x00", 8);       // OA.Length
    e("\x48\xC7\x44\x24\x38\x00\x00\x00\x00", 9);   // OA.Root
    e("\x48\x8D\x44\x24\x60", 5);
    e("\x48\x89\x44\x24\x40", 5);
    e("\xC7\x44\x24\x48\x40\x00\x00\x00", 8);       // OA.Attributes
    // ---- NtOpenKey (tek açılış)
    e("\x48\x8D\x4C\x24\x10", 5);
    e("\xBA\x02\x00\x00\x00", 5);
    e("\x4C\x8D\x44\x24\x30", 5);
    e("\x4C\x8B\xD1", 3);
    e("\xB8", 1); u32(ssnOpen);
    e("\x0F\x05", 2);
    e("\x85\xC0", 2);                                     // test eax, eax
    jsDispPos = c.size() + 2;                               // disp32 @ +2
    e("\x0F\x88\x00\x00\x00\x00", 6);                 // js rel32 (yama)
    // ---- değer döngüsü
    for (size_t i = 0; i < N; ++i) {
        const uint32_t nameChars = (uint32_t)values[i].name.size();
        lea_rax_rip(&dispNamePos[i]);
        e("\x48\x89\x44\x24\x78", 5);
        e("\xB8", 1); u32(nameChars * 2);
        e("\x66\x89\x44\x24\x70", 5);
        e("\x66\x89\x44\x24\x72", 5);
        e("\x48\x8B\x4C\x24\x10", 5);
        e("\x48\x8D\x54\x24\x70", 5);
        e("\x45\x31\xC0", 3);
        e("\x41\xB9\x01\x00\x00\x00", 6);
        lea_rax_rip(&dispDataPos[i]);
        e("\x48\x89\x44\x24\x28", 5);
        lenImmPos[i] = c.size() + 4;
        e("\xC7\x44\x24\x30\x00\x00\x00\x00", 8);
        e("\x4C\x8B\xD1", 3);
        e("\xB8", 1); u32(ssnSvk);
        e("\x0F\x05", 2);
    }
    // ---- NtClose + epilogue
    e("\x48\x8B\x4C\x24\x10", 5);
    e("\x4C\x8B\xD1", 3);
    e("\xB8", 1); u32(ssnClose);
    e("\x0F\x05", 2);
    epiloguePos = c.size();
    e("\x48\x81\xC4\xB8\x00\x00\x00", 7);
    e("\x5D", 1);
    e("\x5B", 1);
    e("\xC3", 1);
    // ---- iki-geçiş yamaları
    auto ripPatch = [&](size_t dispPos, size_t target) {
        uint32_t d = (uint32_t)(target - (dispPos + 4));
        std::memcpy(c.data() + dispPos, &d, 4);
    };
    auto appendW = [&](const std::string& s) {
        for (size_t i = 0; i < s.size(); ++i) {
            c.push_back((u8)s[i]); c.push_back(0);
        }
        c.push_back(0); c.push_back(0);
    };
    size_t cur = (c.size() + 7) & ~7;
    while (c.size() < cur) c.push_back(0xCC);
    ripPatch(dispPathPos, cur);
    appendW(path);
    for (size_t i = 0; i < N; ++i) {
        cur = (c.size() + 7) & ~7;
        while (c.size() < cur) c.push_back(0xCC);
        ripPatch(dispNamePos[i], cur);
        appendW(values[i].name);
        cur = (c.size() + 7) & ~7;
        while (c.size() < cur) c.push_back(0xCC);
        ripPatch(dispDataPos[i], cur);
        appendW(values[i].data);
        uint32_t len = (uint32_t)((values[i].data.size() + 1) * 2);
        std::memcpy(c.data() + lenImmPos[i], &len, 4);
    }
    {   // js rel32 → epilogue
        int32_t d = (int32_t)(epiloguePos - (jsDispPos + 4));
        std::memcpy(c.data() + jsDispPos, &d, 4);
    }
    return c;
}

// ------------------------------------------------------------------ NT çekirdeği
namespace {

// UTF-16LE akıştan dar dize (kanıt çıktısı için)
bool utf16_read(Emulator& emu, u64 va, uint16_t bytes, std::string& out) {
    if (bytes == 0 || bytes & 1) { out.clear(); return bytes == 0; }
    if (bytes > 512) bytes = 512;
    std::vector<u8> buf(bytes);
    if (!emu.ReadMem(va, buf.data(), bytes)) { out.clear(); return false; }
    out.clear();
    for (uint16_t i = 0; i + 1 < bytes; i += 2) {
        uint16_t ch = (uint16_t)(buf[i] | ((uint16_t)buf[i + 1] << 8));
        if (ch == 0) break;
        out.push_back(ch < 0x80 ? (char)ch : '?');
    }
    return true;
}

// OBJECT_ATTRIBUTES → anahtar yolu (UTF-16 UNICODE_STRING)
bool read_key_path(Emulator& emu, u64 oaPtr, std::string& path) {
    uint32_t oaLen = 0;
    if (!emu.ReadMem(oaPtr, (u8*)&oaLen, 4) || oaLen != 48) return false;
    u64 namePtr = 0;
    if (!emu.ReadMem(oaPtr + 0x10, (u8*)&namePtr, 8) || !namePtr) return false;
    uint16_t usLen = 0;
    if (!emu.ReadMem(namePtr, (u8*)&usLen, 2)) return false;
    u64 buf = 0;
    if (!emu.ReadMem(namePtr + 8, (u8*)&buf, 8) || !buf) return false;
    return utf16_read(emu, buf, usLen, path);
}

// NtOpenKey(PHANDLE r10, ACCESS rdx, POBJECT_ATTRIBUTES r8)
u64 sys_open_key(Emulator& emu, NtKern& nk, NtKern::Call& rec) {
    const u64 phOut = emu.GetReg(UC_X86_REG_R10);
    const u64 oaPtr = emu.GetReg(UC_X86_REG_R8);
    std::string path;
    if (!read_key_path(emu, oaPtr, path)) {
        rec.status = 0xC0000005ull;               // STATUS_ACCESS_VIOLATION
        return rec.status;                        // hKey yuvasına DOKUNMA
    }
    rec.key = path;
    if (nk.openFails) { rec.status = 0xC0000034ull; return rec.status; } // NAME_NOT_FOUND
    const u64 h = nk.nextHandle++;
    nk.openHandles[h] = path;
    if (!emu.WriteMem(phOut, (const u8*)&h, 8)) {
        rec.status = 0xC0000005ull;
        return rec.status;
    }
    rec.status = 0;                                // STATUS_SUCCESS
    return rec.status;
}

// NtSetValueKey(hKey r10, PUNICODE_STRING rdx, Title r8, Type r9, Data [rsp+0x28], Size [rsp+0x30])
u64 sys_set_value_key(Emulator& emu, NtKern& nk, NtKern::Call& rec) {
    const u64 hKey = emu.GetReg(UC_X86_REG_R10);
    const u64 usPtr = emu.GetReg(UC_X86_REG_RDX);
    auto it = nk.openHandles.find(hKey);
    if (it == nk.openHandles.end()) {
        rec.status = 0xC0000008ull;               // STATUS_INVALID_HANDLE
        return rec.status;
    }
    uint16_t usLen = 0;
    if (!emu.ReadMem(usPtr, (u8*)&usLen, 2)) {
        rec.status = 0xC0000005ull; return rec.status;
    }
    u64 buf = 0;
    if (!emu.ReadMem(usPtr + 8, (u8*)&buf, 8) || !buf) {
        rec.status = 0xC0000005ull; return rec.status;
    }
    std::string name;
    if (!utf16_read(emu, buf, usLen, name)) {
        rec.status = 0xC0000005ull; return rec.status;
    }
    rec.key = it->second;
    rec.value = name;
    // arg5/arg6: yığından (syscall ABI — kabuğun kurduğu düzen)
    u64 rsp = emu.GetReg(UC_X86_REG_RSP);
    u64 dataPtr = 0, dataLen = 0;
    if (!emu.ReadMem(rsp + 0x28, (u8*)&dataPtr, 8) || !dataPtr ||
        !emu.ReadMem(rsp + 0x30, (u8*)&dataLen, 8) || !dataLen ||
        dataLen > 4096) {
        rec.status = 0xC0000005ull; return rec.status;
    }
    std::string data;
    if (!utf16_read(emu, dataPtr, (uint16_t)dataLen, data)) {
        rec.status = 0xC0000005ull; return rec.status;
    }
    rec.data = data;
    // sanal kovana yaz (varsa güncelle, yoksa ekle — kalıcı kayıt yazımı)
    bool found = false;
    for (auto& v : nk.hive) {
        if (v.key == it->second && v.name == name) { v.data = data; found = true; break; }
    }
    if (!found) nk.hive.push_back({it->second, name, 1 /*REG_SZ*/, data});
    rec.status = 0;
    return rec.status;
}

// NtClose(hKey r10)
u64 sys_close(Emulator& emu, NtKern& nk, NtKern::Call& rec) {
    const u64 hKey = emu.GetReg(UC_X86_REG_R10);
    auto it = nk.openHandles.find(hKey);
    if (it == nk.openHandles.end()) {
        rec.status = 0xC0000008ull;               // STATUS_INVALID_HANDLE
        return rec.status;
    }
    nk.openHandles.erase(it);
    rec.status = 0;
    return rec.status;
}

} // anonim

// ------------------------------------------------------------------ syscall tuzağı
void ntkern_install(Emulator& emu, NtKern& nk) {
    emu.onInsn = [&emu, &nk](u64 addr, u32 /*size*/) {
        u8 op[2] = {0, 0};
        if (!emu.ReadMem(addr, op, 2)) return;            // okunamadı — normal akış
        if (op[0] != 0x0F || op[1] != 0x05) return;      // syscall değil — devam
        ++nk.nSyscall;
        // Windows x64 syscall ABI: rax=SSN, r10=arg1, rdx=arg2, r8=arg3, r9=arg4
        const uint32_t ssn = (uint32_t)emu.GetReg(UC_X86_REG_RAX);
        NtKern::Call rec;
        u64 status = 0xC0000022ull;                      // STATUS_INVALID_SYSTEM_SERVICE
        if (ssn == nk.ssnOpenKey && nk.ssnOpenKey != 0) {
            rec.name = "NtOpenKey";    status = sys_open_key(emu, nk, rec);
        } else if (ssn == nk.ssnSetValueKey && nk.ssnSetValueKey != 0) {
            rec.name = "NtSetValueKey"; status = sys_set_value_key(emu, nk, rec);
        } else if (ssn == nk.ssnClose && nk.ssnClose != 0) {
            rec.name = "NtClose";     status = sys_close(emu, nk, rec);
        } else {
            ++nk.nUnknownSsn;
            rec.name = "Nt?(ssn)";
        }
        rec.status = status;
        nk.calls.push_back(rec);
        emu.SetReg(UC_X86_REG_RAX, status);              // dönüş: rax = NTSTATUS
        emu.SetReg(UC_X86_REG_RIP, addr + 2);             // syscall atlanır (RIP+2)
    };
}

} // namespace gt
