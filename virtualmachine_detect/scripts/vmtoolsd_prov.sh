#!/bin/bash
# vmtoolsd_prov.sh — D11-a DERİN kanıt: kabuğun CANLI-VM doğrulaması
# (vmtoolsd vekilinde koşum) — Unicorn TAM-ISA emülatöründe.
# KOŞUM MODELİ: vekil PE (05_vmtoolsd.exe) + .text sonu mağarasına kabuk
# enjeksiyonu + KTRAP durum (RIP-hijack'ten uyanan vmtoolsd thread'i) +
# syscall (0F 05) tuzağı = gerçek NT çekirdeği semantiği + sanal kovan.
# Kanıt: NtOpenKey→NtSetValueKey→NtClose sırası + UTF-16 argümanlar + özgün
# dönüş + yığın paritesi + callee-saved korunumu + kovan: KALDI→GECTI.
set -u
LS="${LS:-/home/z/my-project/download/livestep}"   # CI: LS=<checkout>/livestep
cd "$LS"
export LD_LIBRARY_PATH="$LS/third_party/lib"
PASS=0; FAIL=0
chk() {
    if printf '%s\n' "$OUT" | grep -qF "$1"; then
        echo "[ok]   $2"; PASS=$((PASS+1))
    else
        echo "[FAIL] $2 (aranan: '$1')"; FAIL=$((FAIL+1))
    fi
}

echo "--- D11-a: vmtoolsd vekilinde TAM-ISA kabuk koşumu ---"
OUT=$(printf 'load pe/05_vmtoolsd.exe\nvmtoolsd\nquit\n' | ./build/livestep 2>/dev/null | strings)
chk "kabuk: 372 bayt"                    "kabuk inşası (kod + RIP-göreli gömülü veri)"
chk "magara: 0x140002e00"                 "mağara: .text sonu (vmxgate PTE-Exec bölgesi)"
chk "KTRAP: RIP=magara"                   "KTRAP kurulumu — RIP-hijack'ten uyanan thread"
chk "[1] NtOpenKey"                       "1. syscall: NtOpenKey yakalandı"
chk "yol=\\Registry\\Machine\\HARDWARE\\DESCRIPTION\\System\\BIOS" "NtOpenKey: UTF-16 anahtar yolu çözüldü"
chk "[2] NtSetValueKey"                   "2. syscall: NtSetValueKey yakalandı"
chk "deger=SystemBiosVersion"             "NtSetValueKey: değer adı UTF-16'dan çözüldü"
chk "veri=Dell Inc."                      "NtSetValueKey: REG_SZ verisi gövdeden okundu"
chk "[3] NtClose"                          "3. syscall: NtClose yakalandı"
chk "parite=1"                            "yığın paritesi korundu (rsp == giriş+16)"
chk "rbx/rbp korunum=1"                   "callee-saved yazmaçlar korunumlu"
chk "syscall=3"                           "tam üç syscall — kabuğun tamamı koştu"
chk "'VMware Virtual BIOS' (VM izi: KALDI)"  "kovan başlangıç: VM deseni (ölçüm: KALDI)"
chk "'Dell Inc.' (VM izi: GECTI)"            "kovan sonrası: temiz değer (ölçüm: GECTI)"
chk "VMTOOLS VEKIL KOSUM KANITI"          "KANIT satırı (kanonik)"

echo "--- D11-a: hata yolu (NtOpenKey 0xC0000034) ---"
OUT=$(printf 'load pe/05_vmtoolsd.exe\nvmtoolsd fail\nquit\n' | ./build/livestep 2>/dev/null | strings)
chk "status=C0000034"                     "hata: OBJECT_NAME_NOT_FOUND döndü"
chk "syscall=1"                            "js güvenlik dalı: tek syscall, kabuk erken çıktı"
chk "(VM izi: KALDI)"                      "hata yolunda kovan DOKUNULMADI (kalıcı değer)"
chk "VMTOOLS VEKIL HATA YOLU KANITI"       "hata yolu KANIT satırı"


echo "--- D12: çoklu-değer BIOS pili (tek uyanış, 7 syscall) ---"
OUT=$(printf 'load pe/05_vmtoolsd.exe\nvmtoolsd multi\nquit\' | ./build/livestep 2>/dev/null | strings)
chk "COKLU KABUK (D12): 952 bayt"          "çoklu kabuk inşası (5 değer + gömülü pil verisi)"
chk "[2] NtSetValueKey"                     "değer 1/5: SystemBiosVersion yazımı"
chk "deger=SystemManufacturer"              "değer 3/5: SystemManufacturer yazımı"
chk "veri=Precision 5820 Tower"             "değer 4/5: SystemProductName verisi (UTF-16)"
chk "syscall=7"                              "tek açılış + 5 yazım + kapat = 7 syscall"
chk "'VMWARE71.00' (KALDI)"              "kovan ölçüm satırı: BIOSVersion önce KALDI"
chk "'2.9.0' (VM izi: GECTI)"             "kovan ölçüm satırı: BIOSVersion sonra GECTI"
chk "'VMware SVGA3D' (KALDI)"            "kovan ölçüm satırı: VideoBiosVersion önce KALDI"
chk "'103.02.5B.00.0A' (VM izi: GECTI)"   "kovan ölçüm satırı: VideoBiosVersion sonra GECTI"
chk "VMTOOLS MULTI KABUK KANITI"            "D12 KANIT satırı — TUM BIYOS DEGERLERI GECTI"

echo "--- Regresyon: Faz 3 korpusu (funcs/sym) ---"
OUT=$(printf 'load pe/04_stacktest.exe\nfuncs 3\nsym ep\nquit\n' | ./build/livestep 2>/dev/null | strings)
chk "sub_140001060"                        "pdbless fonksiyon tablosu çalışıyor"
chk "0x140001000 = entry"                  "EP sembol çözümü çalışıyor"

echo
echo "D11-A/D12 KANIT: kabuk vmtoolsd vekilinde TAM-ISA emülatörde koştu (tek + çoklu değer)"
echo "$PASS/$((PASS+FAIL)) denetim geçti"
[ "$FAIL" -eq 0 ] && exit 0 || exit 1
