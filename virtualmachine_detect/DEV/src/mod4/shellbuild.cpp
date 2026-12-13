// vmd — shellbuild.cpp (Mod 4, Katman 3 — vekil C2 kabuk inşası, TAŞINABİLİR)
// Brif Katman-3: "C2 proxy kabuğu Nt* çağrıları: NtSetValueKey/NtCreateKey ile
// kalıcı kayıt/dosya düzeltmeleri". Kabuk RIP-hijack'ten girilir; akış:
//   NtOpenKey(&hKey, KEY_SET_VALUE, &OA) → NtSetValueKey(hKey, &name, 0, REG_SZ,
//   data, len) → NtClose(hKey) → ret: özgün çağıranın dönüş adresine döner
//   (KTRAP'dan uyanan thread'in kullanıcı yığını bozulmaz — yığın paritesi korunur).
// SSN'ler yaşıt makineden çözülür (guestfix_ssn_report) — sabit gömme yok.
//
// Yerleşim (rsp'ye göre; çakışmasız ayrı bölgeler):
//   [rsp+0x10] hKey yuvası          [rsp+0x28] SVK arg5: data ptr
//   [rsp+0x30] OBJECT_ATTRIBUTES    [rsp+0x30] SVK arg6: data len (OA sonrası yeniden kullanım)
//     OA: Len@+0x00 Root@+0x08 NamePtr@+0x10 Attr@+0x18 (48 bayt)
//   [rsp+0x60] path UNICODE_STRING  (Len@+0x00 Max@+0x02 Buf@+0x08)
//   [rsp+0x70] valueName US         (aynı düzen)
// Doğru-by-inşa: konum-izleyici emisyon — RIP-göreli disp alanları, js disp8'i,
// veri-uzunluğu imm32'si işaretlenir; veri bölümü eklendikten sonra yamalanır
// (RIP-göreli: disp = hedef - disp-alanı-sonu). Linux testleri yapısal olarak
// doğrular (test_engine.cpp — bayt desenleri + gömülü veri + syscall sayısı).
#include "vmd/vmrealpc.h"

#include <cstring>
#include <cwchar>

namespace vmd {
namespace realpc {

namespace shelldetail {

inline std::vector<uint8_t> regshell_code(uint32_t ssnOpenKey, uint32_t ssnSetValueKey,
                                          uint32_t ssnClose, size_t* dispPathPos,
                                          size_t* dispValNamePos, size_t* dispValDataPos,
                                          size_t* jsDispPos, size_t* lenImmPos,
                                          size_t* epiloguePos,
                                          uint16_t pathChars, uint16_t valNameChars) {
    std::vector<uint8_t> c;
    auto e = [&](const void* b, size_t n) {
        const uint8_t* p = (const uint8_t*)b;
        c.insert(c.end(), p, p + n);
    };
    auto u32 = [&](uint32_t v) {
        const uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
        e(b, 4);
    };
    // lea rax, [rip+disp32] = 48 8D 05 disp32 (disp alanını işaretle)
    auto lea_rax_rip = [&](size_t* mark) {
        e("\x48\x8D\x05", 3); *mark = c.size(); u32(0);
    };
    // ---- prologue: parite + yerel alan
    // D11-a düzeltmesi: imm8 İŞARET-uzatılır (0xB8 = -72 → rsp ARTARDI!). Yerel
    // alan 0xB8 bayt > int8 üst sınırı (0x7F) → imm32 formu kullanılır:
    // sub rsp, imm32 = 48 81 EC <imm32> (7 bayt, işaret-sız net etki).
    e("\x53", 1);                          // push rbx
    e("\x55", 1);                          // push rbp
    e("\x48\x81\xEC\xB8\x00\x00\x00", 7);  // sub rsp, 0xB8 (imm32 — işaret tuzağı kapalı)
    // ---- path UNICODE_STRING @ [rsp+0x60]
    lea_rax_rip(dispPathPos);              // lea rax, [rip+pathData]
    e("\x48\x89\x44\x24\x68", 5);          // mov [rsp+0x68], rax (US.Buffer)
    e("\xB8", 1); u32(pathChars * 2);      // mov eax, Len
    e("\x66\x89\x44\x24\x60", 5);          // mov [rsp+0x60], ax (US.Length)
    e("\x66\x89\x44\x24\x62", 5);          // mov [rsp+0x62], ax (US.Max)
    // ---- OBJECT_ATTRIBUTES @ [rsp+0x30]
    e("\xC7\x44\x24\x30\x30\x00\x00\x00", 8);        // OA.Length = 48
    e("\x48\xC7\x44\x24\x38\x00\x00\x00\x00", 9);  // OA.RootDirectory = NULL (9 bayt!)
    e("\x48\x8D\x44\x24\x60", 5);                    // lea rax, [rsp+0x60] (US)
    e("\x48\x89\x44\x24\x40", 5);                    // mov [rsp+0x40], rax (OA.ObjectName)
    e("\xC7\x44\x24\x48\x40\x00\x00\x00", 8);       // OA.Attributes = OBJ_CASE_INSENSITIVE
    // ---- NtOpenKey(rcx=&hKey[rsp+0x10], rdx=KEY_SET_VALUE, r8=&OA[rsp+0x30])
    e("\x48\x8D\x4C\x24\x10", 5);           // lea rcx, [rsp+0x10]
    e("\xBA\x02\x00\x00\x00", 5);           // mov edx, KEY_SET_VALUE
    e("\x4C\x8D\x44\x24\x30", 5);           // lea r8, [rsp+0x30]
    e("\x4C\x8B\xD1", 3);                   // mov r10, rcx
    e("\xB8", 1); u32(ssnOpenKey);          // mov eax, SSN
    e("\x0F\x05", 2);                       // syscall
    e("\x85\xC0", 2);                       // test eax, eax
    *jsDispPos = c.size() + 1;               // js disp8 konumu (işaretle)
    e("\x7C\x00", 2);                       // js epilogue (yama)
    // ---- valueName UNICODE_STRING @ [rsp+0x70]
    lea_rax_rip(dispValNamePos);            // lea rax, [rip+valNameData]
    e("\x48\x89\x44\x24\x78", 5);           // mov [rsp+0x78], rax (US.Buffer)
    e("\xB8", 1); u32(valNameChars * 2);    // mov eax, Len
    e("\x66\x89\x44\x24\x70", 5);           // mov [rsp+0x70], ax
    e("\x66\x89\x44\x24\x72", 5);           // mov [rsp+0x72], ax
    // ---- NtSetValueKey(rcx=hKey, rdx=&US[rsp+0x70], r8=0, r9=REG_SZ,
    //                    [rsp+0x28]=data, [rsp+0x30]=len)
    e("\x48\x8B\x4C\x24\x10", 5);           // mov rcx, [rsp+0x10]
    e("\x48\x8D\x54\x24\x70", 5);           // lea rdx, [rsp+0x70]
    e("\x45\x31\xC0", 3);                   // xor r8d, r8d
    e("\x41\xB9\x01\x00\x00\x00", 6);       // mov r9d, REG_SZ
    lea_rax_rip(dispValDataPos);            // lea rax, [rip+valData]
    e("\x48\x89\x44\x24\x28", 5);           // mov [rsp+0x28], rax (arg5)
    *lenImmPos = c.size() + 4;               // C7 44 24 30 <imm32> — imm konumu
    e("\xC7\x44\x24\x30\x00\x00\x00\x00", 8);  // mov [rsp+0x30], imm32 (arg6 — OA ölü)
    e("\x4C\x8B\xD1", 3);                   // mov r10, rcx
    e("\xB8", 1); u32(ssnSetValueKey);      // mov eax, SSN
    e("\x0F\x05", 2);                       // syscall
    // ---- NtClose(hKey)
    e("\x48\x8B\x4C\x24\x10", 5);           // mov rcx, [rsp+0x10]
    e("\x4C\x8B\xD1", 3);                   // mov r10, rcx
    e("\xB8", 1); u32(ssnClose);            // mov eax, SSN
    e("\x0F\x05", 2);                       // syscall
    // ---- epilogue (yığın paritesi geri; ret = özgün dönüş adresine)
    *epiloguePos = c.size();
    e("\x48\x81\xC4\xB8\x00\x00\x00", 7);  // add rsp, 0xB8 (imm32 — prologue eşiti)
    e("\x5D", 1);                           // pop rbp
    e("\x5B", 1);                           // pop rbx
    e("\xC3", 1);                           // ret
    return c;
}

}  // namespace shelldetail

// İki-geçişli inşa: geçiş-1 (işaretli ölçüm) → veri ofsetleri → disp yamaları.
// Dönen kabuk cave'a yazılır (PTE Exec doğrulamasından sonra) ve RIP'e cave VA'sı
// yazılır (tek 8-bayt atomik yazım — UI:1783-1790 deseni).
ShellLayout guestfix_build_regshell(uint32_t ssnOpenKey, uint32_t ssnSetValueKey,
                                    uint32_t ssnClose, const wchar_t* keyPath,
                                    const wchar_t* valueName, const wchar_t* valueData) {
    const uint16_t pathChars = (uint16_t)std::wcslen(keyPath);
    const uint16_t nameChars = (uint16_t)std::wcslen(valueName);
    const uint16_t dataChars = (uint16_t)std::wcslen(valueData);
    size_t dispPathPos = 0, dispValNamePos = 0, dispValDataPos = 0,
           jsDispPos = 0, lenImmPos = 0, epiloguePos = 0;
    std::vector<uint8_t> c = shelldetail::regshell_code(
        ssnOpenKey, ssnSetValueKey, ssnClose, &dispPathPos, &dispValNamePos,
        &dispValDataPos, &jsDispPos, &lenImmPos, &epiloguePos, pathChars, nameChars);
    // veri bölümü ofsetleri (8-hizalı ardışık: path → valName → valData)
    const size_t pathOff = (c.size() + 7) & ~7;
    const size_t nameOff = (pathOff + (pathChars + 1) * 2 + 7) & ~7;
    const size_t dataOff = (nameOff + (nameChars + 1) * 2 + 7) & ~7;
    // RIP-göreli disp yamaları: disp = hedef - (disp alanının SONU)
    auto ripPatch = [&](size_t dispPos, size_t target) {
        uint32_t d = (uint32_t)(target - (dispPos + 4));
        std::memcpy(c.data() + dispPos, &d, 4);
    };
    ripPatch(dispPathPos, pathOff);
    ripPatch(dispValNamePos, nameOff);
    ripPatch(dispValDataPos, dataOff);
    // js → epilogue (disp8): NtOpenKey başarısızsa kabuk temiz çıkar
    {
        int8_t d = (int8_t)(epiloguePos - (jsDispPos + 1));
        c[jsDispPos] = (uint8_t)d;
    }
    // veri uzunluğu imm32 (REG_SZ: NUL dahil)
    {
        uint32_t len = (uint32_t)((dataChars + 1) * 2);
        std::memcpy(c.data() + lenImmPos, &len, 4);
    }
    // veri bölümü (CC hizalama doldurması)
    auto appendW = [&](const wchar_t* w) {
        for (size_t i = 0; w[i]; ++i) {
            c.push_back((uint8_t)w[i]); c.push_back((uint8_t)(w[i] >> 8));
        }
        c.push_back(0); c.push_back(0);
    };
    while (c.size() < pathOff) c.push_back(0xCC);
    appendW(keyPath);
    while (c.size() < nameOff) c.push_back(0xCC);
    appendW(valueName);
    while (c.size() < dataOff) c.push_back(0xCC);
    appendW(valueData);
    ShellLayout S; S.bytes = c;
    return S;
}

// ------------------------------------------------------------------ D12: çoklu-değer kabuğu
// BIOS pili: tek NtOpenKey → N adet NtSetValueKey → tek NtClose. Gerçek
// vekil dağıtımında tek RIP-hijack uyanışı TÜM BIOS değerlerini yamalar
// (kanıt: vmtoolsd multi — kovan TÜM değerlerde GECTI kapanışı).
// Yayım: tek-değer formlarının birebir döngüsü — her değer kendi
// RIP-göreli ad/veri disp32'sini ve veri-uzunluğu imm32'sini taşır.
ShellLayout guestfix_build_regshell_multi(uint32_t ssnOpenKey, uint32_t ssnSetValueKey,
                                           uint32_t ssnClose, const wchar_t* keyPath,
                                           const ShellValue* values, size_t nValues) {
    std::vector<uint8_t> c;
    auto e = [&](const void* b, size_t n) {
        const uint8_t* p = (const uint8_t*)b;
        c.insert(c.end(), p, p + n);
    };
    auto u32 = [&](uint32_t v) {
        const uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
        e(b, 4);
    };
    std::vector<size_t> dispNamePos(nValues), dispDataPos(nValues), lenImmPos(nValues);
    size_t dispPathPos = 0, jsDispPos = 0, epiloguePos = 0;
    auto lea_rax_rip = [&](size_t* mark) {
        e("\x48\x8D\x05", 3); *mark = c.size(); u32(0);
    };
    // ---- prologue + path US + OA (tek-değer formları)
    e("\x53", 1);
    e("\x55", 1);
    e("\x48\x81\xEC\xB8\x00\x00\x00", 7);   // sub rsp, 0xB8 (imm32)
    lea_rax_rip(&dispPathPos);
    e("\x48\x89\x44\x24\x68", 5);
    e("\xB8", 1); u32((uint32_t)(std::wcslen(keyPath) * 2));
    e("\x66\x89\x44\x24\x60", 5);
    e("\x66\x89\x44\x24\x62", 5);
    e("\xC7\x44\x24\x30\x30\x00\x00\x00", 8);       // OA.Length
    e("\x48\xC7\x44\x24\x38\x00\x00\x00\x00", 9);   // OA.Root
    e("\x48\x8D\x44\x24\x60", 5);
    e("\x48\x89\x44\x24\x40", 5);
    e("\xC7\x44\x24\x48\x40\x00\x00\x00", 8);       // OA.Attributes
    // ---- NtOpenKey (tek açılış — tanıtıcı TÜM yazımlar için)
    e("\x48\x8D\x4C\x24\x10", 5);
    e("\xBA\x02\x00\x00\x00", 5);
    e("\x4C\x8D\x44\x24\x30", 5);
    e("\x4C\x8B\xD1", 3);
    e("\xB8", 1); u32(ssnOpenKey);
    e("\x0F\x05", 2);
    e("\x85\xC0", 2);                          // test eax, eax
    jsDispPos = c.size() + 2;                   // disp32 @ +2 (0F 88 <disp32>)
    e("\x0F\x88\x00\x00\x00\x00", 6);        // js rel32 (uzun form — D12 bulgusu:
    //                                            // 5 değerli pile disp8 menzili aşılır)
    // ---- değer döngüsü: her değer kendi ad US'sini kurar + NtSetValueKey
    for (size_t i = 0; i < nValues; ++i) {
        const uint16_t nameChars = (uint16_t)std::wcslen(values[i].name);
        (void)nameChars;
        lea_rax_rip(&dispNamePos[i]);               // lea rax, [rip+nameData_i]
        e("\x48\x89\x44\x24\x78", 5);          // mov [rsp+0x78], rax (US.Buffer)
        e("\xB8", 1); u32(nameChars * 2);         // mov eax, Len_i
        e("\x66\x89\x44\x24\x70", 5);
        e("\x66\x89\x44\x24\x72", 5);
        e("\x48\x8B\x4C\x24\x10", 5);          // mov rcx, [rsp+0x10] (hKey)
        e("\x48\x8D\x54\x24\x70", 5);          // lea rdx, [rsp+0x70]
        e("\x45\x31\xC0", 3);                    // xor r8d, r8d
        e("\x41\xB9\x01\x00\x00\x00", 6);      // mov r9d, REG_SZ
        lea_rax_rip(&dispDataPos[i]);               // lea rax, [rip+valData_i]
        e("\x48\x89\x44\x24\x28", 5);          // mov [rsp+0x28], rax (arg5)
        lenImmPos[i] = c.size() + 4;
        e("\xC7\x44\x24\x30\x00\x00\x00\x00", 8);  // mov [rsp+0x30], imm32 (arg6)
        e("\x4C\x8B\xD1", 3);                    // mov r10, rcx
        e("\xB8", 1); u32(ssnSetValueKey);
        e("\x0F\x05", 2);                         // syscall
    }
    // ---- NtClose + epilogue (tek-değer formları)
    e("\x48\x8B\x4C\x24\x10", 5);
    e("\x4C\x8B\xD1", 3);
    e("\xB8", 1); u32(ssnClose);
    e("\x0F\x05", 2);
    epiloguePos = c.size();
    e("\x48\x81\xC4\xB8\x00\x00\x00", 7);   // add rsp, 0xB8
    e("\x5D", 1);
    e("\x5B", 1);
    e("\xC3", 1);
    // ---- iki-geçiş yamaları: veri bölümü path → (ad_i, veri_i)×N
    size_t cur = (c.size() + 7) & ~7;
    std::vector<size_t> nameOff(nValues), dataOff(nValues);
    auto ripPatch = [&](size_t dispPos, size_t target) {
        uint32_t d = (uint32_t)(target - (dispPos + 4));
        std::memcpy(c.data() + dispPos, &d, 4);
    };
    ripPatch(dispPathPos, cur);
    auto appendW = [&](const wchar_t* w) {
        for (size_t i = 0; w[i]; ++i) {
            c.push_back((uint8_t)w[i]); c.push_back((uint8_t)(w[i] >> 8));
        }
        c.push_back(0); c.push_back(0);
    };
    while (c.size() < cur) c.push_back(0xCC);
    appendW(keyPath);
    for (size_t i = 0; i < nValues; ++i) {
        cur = (c.size() + 7) & ~7;
        while (c.size() < cur) c.push_back(0xCC);
        ripPatch(dispNamePos[i], cur);
        appendW(values[i].name);
        cur = (c.size() + 7) & ~7;
        while (c.size() < cur) c.push_back(0xCC);
        ripPatch(dispDataPos[i], cur);
        appendW(values[i].data);
    }
    {   // js rel32 → epilogue: disp = hedef − (disp alanının SONU)
        int32_t d = (int32_t)(epiloguePos - (jsDispPos + 4));
        std::memcpy(c.data() + jsDispPos, &d, 4);
    }
    // her değerin veri uzunluğu imm32'ini yamala (REG_SZ: NUL dahil)
    for (size_t i = 0; i < nValues; ++i) {
        uint32_t len = (uint32_t)((std::wcslen(values[i].data) + 1) * 2);
        std::memcpy(c.data() + lenImmPos[i], &len, 4);
    }
    ShellLayout S; S.bytes = c;
    return S;
}

}  // namespace realpc
}  // namespace vmd
