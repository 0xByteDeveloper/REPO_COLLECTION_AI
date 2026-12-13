#!/usr/bin/env python3
# d14_battery_deploy.py — guestfix.cpp'e BIOS pili gerçek dağıtımını ekler.
# D14: vekil sürece tek RIP-hijack uyanışıyla TAM BIOS pilini (5 değer)
# yerleştirir — SSN'ler konuğun KENDİ ntdll'sinden canlı çözülür (sabit gömme yok):
#   vekil bul → SSN çöz (ntdll export) → .text mağara (PTE Exec) → 952 baytlık
#   pil kabuğu yaz → KTRAP uyanan thread → syscall sablaması doğrula → RIP atomik yazım.
# Uyanan vmtoolsd thread'i: NtOpenKey → 5×NtSetValueKey → NtClose → özgün dönüş.
# Kanıt zinciri (gerçek VM'de): biosbattery → sonra metrics (gmeasure) → GECTI.
p = '/home/z/my-project/download/DEV/src/mod4/guestfix.cpp'
s = open(p, encoding='utf-8').read()

fn = r'''
// ================================================================== D14
// BIOS PİLİ GERÇEK DAĞITIMI — tek uyanışla tam BIOS maskesi.
// Akış: vekil bul → ntdll'den SSN çöz (canlı — sabit gömme yok) → .text mağara
// (PTE Exec) → çoklu-değer kabuğu (guestfix_build_regshell_multi) yaz → KTRAP
// uyanan thread → syscall sablaması (rip-2'de 0F 05) → RIP'e mağara VA'sı
// (8-bayt ATOMİK yazım — UI:1783-1790). Uyanan vmtoolsd thread'i kabuğu koşar:
// NtOpenKey → 5×NtSetValueKey(REG_SZ) → NtClose → özgün çağırana döner.
// Doğrulama (gerçek VM): biosbattery → metrics (gmeasure bataryası) → BIOS
// değerleri GECTI; ayrıca marker yuvası (kabuk koştu kanıtı) bir sonraki
// döngüde geri-okunur.
BatteryResult guestfix_deploy_bios_battery(const std::wstring& processName) {
    BatteryResult r;
    char want[16] = {};
    {
        std::string n(processName.begin(), processName.end());
        std::strncpy(want, n.c_str(), 15);
    }

    // 1) vekil süreci bul (EPROCESS taraması → DTB)
    ProcHit ph[64];
    int found = vg_scan_processes(ph, 64, want);
    if (!found)
        for (int i = 0; kProxyOrder[i]; ++i)
            if ((found = vg_scan_processes(ph, 64, kProxyOrder[i]))) break;
    if (!found) { r.error = "vekil sureci bulunamadi (EPROCESS taramasi)"; return r; }
    const uint64_t dtb = ph[0].dtb;

    // 2) SSN'leri KONUĞUN KENDİ ntdll'sinden çöz (canlı — yaşıt çözüm)
    const char* wantSsn[3] = {"NtOpenKey", "NtSetValueKey", "NtClose"};
    SsnEntry ssns[3];
    int nSsn = 0;
    if (!guestfix_resolve_ssns(dtb, wantSsn, 3, ssns, &nSsn) || nSsn < 3) {
        r.error = "SSN cozumu eksik (ntdll export) — NtOpenKey/NtSetValueKey/NtClose gerekli";
        return r;
    }
    uint32_t ssnOpen = 0, ssnSvk = 0, ssnClose = 0;
    for (int i = 0; i < 3; ++i) {
        if (std::strcmp(ssns[i].name, "NtOpenKey") == 0) ssnOpen = ssns[i].ssn;
        if (std::strcmp(ssns[i].name, "NtSetValueKey") == 0) ssnSvk = ssns[i].ssn;
        if (std::strcmp(ssns[i].name, "NtClose") == 0) ssnClose = ssns[i].ssn;
    }
    if (!ssnOpen || !ssnSvk || !ssnClose) {
        r.error = "SSN cozumu gecersiz (0 deger)";
        return r;
    }
    r.ssnOpenKey = ssnOpen; r.ssnSetValueKey = ssnSvk; r.ssnClose = ssnClose;

    // 3) .text mağarası (PTE Exec doğrulamalı)
    uint64_t caveVa = 0, imgBase = 0; uint32_t caveLen = 0;
    if (!find_text_cave(dtb, &caveVa, &caveLen, &imgBase)) {
        r.error = "text magarasi bulunamadi"; return r;
    }
    if (!aw_check_pte_exec(dtb, caveVa, caveLen)) {
        r.error = "magara PTE exec dogrulamasi gecmedi"; return r;
    }

    // 4) BIOS pili kabuğunu inşa + yaz (D12: tek uyanış, 5 değer, 7 syscall)
    static const ShellValue kBios[5] = {
        {L"SystemBiosVersion",  L"Dell Inc. 2.9.0"},
        {L"BIOSVersion",        L"2.9.0"},
        {L"SystemManufacturer", L"Dell Inc."},
        {L"SystemProductName",  L"Precision 5820 Tower"},
        {L"VideoBiosVersion",   L"103.02.5B.00.0A"},
    };
    const wchar_t* kPath = L"\\Registry\\Machine\\HARDWARE\\DESCRIPTION\\System\\BIOS";
    ShellLayout S = guestfix_build_regshell_multi(ssnOpen, ssnSvk, ssnClose, kPath, kBios, 5);
    if (S.bytes.empty()) { r.error = "pil kabugu insa edilemedi"; return r; }
    if (caveLen && S.bytes.size() > caveLen) {
        r.error = "magara pil kabuguna yetmiyor"; return r;
    }
    if (!wrV(dtb, caveVa, S.bytes.data(), (uint32_t)S.bytes.size())) {
        r.error = "pil kabugu magaraya yazilamadi"; return r;
    }
    r.caveVa = caveVa; r.shellBytes = S.bytes.size();

    // 5) KTRAP taraması → hedef imaj aralığında rip'e sahip kuyruk
    TrapHit th[256];
    int tf = scan_trap_frames(th, 256);
    int pick = -1;
    for (int i = 0; i < tf; ++i)
        if (th[i].rip >= imgBase && th[i].rip < imgBase + 0x10000000ull) { pick = i; break; }
    if (pick < 0) { r.error = "uyuyan thread (KTRAP) bulunamadi"; return r; }
    const TrapHit& F = th[pick];

    // syscall saplaması doğrulaması (UI:1090-1091): rip-2'de 0F 05
    uint8_t stub[2] = {};
    if (!rdV(dtb, F.rip - 2, stub, 2) || stub[0] != 0x0F || stub[1] != 0x05) {
        r.error = "syscall sablamasi dogrulamasi gecmedi (rip-2)"; return r;
    }
    r.threadFound = true;

    // 6) RIP atomik yazım (UI:1783-1790): 8-bayt hizalı TEK yazış.
    uint64_t cave = caveVa;
    if (!wrP(F.tfGpa, &cave, 8)) {
        r.error = "RIP atomik yazim basarisiz"; return r;
    }
    r.ripSlotGpa = F.tfGpa;
    return r;
}

'''
anchor = '}  // namespace realpc'
assert anchor in s
s = s.replace(anchor, fn + anchor, 1)
open(p, 'w', encoding='utf-8').write(s)
print('guestfix.cpp: biosbattery eklendi')
