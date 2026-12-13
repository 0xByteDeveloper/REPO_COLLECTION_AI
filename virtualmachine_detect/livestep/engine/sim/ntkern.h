// ============================================================================
//  engine/sim/ntkern.h — D11-a: "kabuğun canlı-VM doğrulaması (vmtoolsd
//  vekilinde koşum)" — NT syscall çekirdeği + sanal kayıt kovanı.
//
//  Amaç: DEV/src/mod4/shellrun.cpp'in 30-opcode'lu mini yorumlayıcısı yerine
//  TAM-ISA kanıt: vmtoolsd vekil PE'sinin .text sonu mağarasına yazılan GERÇEK
//  kabuk (guestfix v2 kayıt-yama kabuğu), Unicorn tam x86-64 emülatöründe,
//  syscall (0F 05) dizeğine SAHTE DEĞİL GERÇEK NT semantiğiyle koşar:
//
//    RIP  = mağara VA'sı (vmxgate zinciri RIP-hijack'in yazardığı yer)
//    RSP  = KTRAP kullanıcı yığını ([rsp]=özgün çağıran dönüşü, [rsp+8]=bitiş)
//    syscall yakalama: Emulator::onInsn kancası 0F 05 bayt çiftini görünce
//      Windows x64 syscall ABI'sini çözür: rax=SSN, r10=arg1, rdx=arg2,
//      r8=arg3, r9=arg4, [rsp+0x28]=arg5, [rsp+0x30]=arg6 → NtOpenKey /
//      NtSetValueKey / NtClose sanal kovana uygular → rax=STATUS → RIP+2.
//
//  Kovan: gerçek kayıt-defteri modeli (anahtar aç → değer yaz → kap) — koşum
//  sonrası kovan gmeasure desen taramasıyla ölçülür: VM yanlıtı KALDI iken
//  kabuk gerçek-PC değerini yazdıysa GECTI (D5-5 skor mantığının kapanışı).
// ============================================================================
#pragma once
#include "emulate/emulator.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace gt {

// ------------------------------------------------------------------ sanal kovan
struct NtKern {
    // kayıt-değeri (REG_SZ: dar dizge olarak saklanır, UTF-16'ya çevrilir)
    struct HiveValue {
        std::string key;       // "\Registry\Machine\...\BIOS"
        std::string name;       // "SystemBiosVersion"
        uint32_t    type = 1;   // REG_SZ
        std::string data;       // "VMware Virtual BIOS" → "Dell Inc."
    };
    std::vector<HiveValue> hive;            // başlangıçta VM-bulaşmış
    std::map<u64, std::string> openHandles; // tanıtıcı → anahtar yolu
    u64 nextHandle = 0x00DE0001;

    // koşum izi (kanıt çıktısı)
    struct Call {
        std::string name;                    // NtOpenKey/NtSetValueKey/NtClose
        std::string key, value, data;        // çözülen UTF-16 argümanlar
        u64 status = 0;                       // NTSTATUS
    };
    std::vector<Call> calls;

    // SSN'ler (yaşıt makineden çözülür — provada Win10 1909 değerleri)
    uint32_t ssnOpenKey = 0x25, ssnSetValueKey = 0x117, ssnClose = 0x19;
    bool     openFails = false;               // hata yolu provası (0xC0000034)
    int      nSyscall = 0;                    // yakalanan 0F 05 sayısı
    int      nUnknownSsn = 0;                 // tanımsız SSN (kanıt: katı çekirdek)

    bool hiveLookup(const std::string& key, const std::string& name,
                    const std::string** out) const;
    const HiveValue* hiveFind(const std::string& key, const std::string& name) const;
};

// syscall tuzağını emülatöre tak (Emulator::onInsn — her komut öncesi çağrılır;
// 0F 05 bayt çiftini görünce NT çekirdeğini işletir ve komutu atlatır).
void ntkern_install(Emulator& emu, NtKern& nk);

// DEV shellbuild.cpp ile BAYT-AYNI kabuk inşacısı (iki-geçişli,
// RIP-göreli veri + js disp8 + veri-uzunluğu imm32 yamaları).
// Kabuk: NtOpenKey → NtSetValueKey(REG_SZ) → NtClose → özgün çağırana ret.
std::vector<u8> ntkern_build_regshell(uint32_t ssnOpen, uint32_t ssnSvk,
                                      uint32_t ssnClose,
                                      const std::string& path,
                                      const std::string& name,
                                      const std::string& data);


// D12: çoklu-değer BIOS pili — tek NtOpenKey → N×NtSetValueKey → NtClose
// (js rel32 uzun formuyla — DEV'deki D12 bulgusu: disp8 menzili N>2 pile aşılır).
struct NtPair { std::string name, data; };
std::vector<u8> ntkern_build_regshell_multi(uint32_t ssnOpen, uint32_t ssnSvk,
                                             uint32_t ssnClose,
                                             const std::string& path,
                                             const std::vector<NtPair>& values);

// gmeasure desen taraması (DEV/src/mod4/gmeasure.cpp ile aynı katalog):
// true = VM izi bulundu (KALDI), false = temiz (GECTI).
bool ntkern_output_has_vm_pattern(const std::string& s);

} // namespace gt
