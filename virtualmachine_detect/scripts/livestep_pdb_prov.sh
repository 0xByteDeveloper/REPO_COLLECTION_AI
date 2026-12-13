#!/bin/bash
# livestep_pdb_prov.sh — D11-b kanıtı: PDBX taşıması gerçek sembollerle çözüyor.
# Koj: test32.exe (mini PE32) + test32.pdb (sentetik MSF 7.00: 3 GPROC32 + 121 PUB32)
# Beklenen: sym 0x401000=Topla · 0x401010=Deneme · 0x401012=Deneme+0x2 · funcs P=kaynak
# Regresyon: PDB'siz semada pdbless çözümü (sub_401010) ve 04_stacktest senaryosu.
set -u
LS="${LS:-/home/z/my-project/download/livestep}"   # CI: LS=<checkout>/livestep
cd "$LS"
export LD_LIBRARY_PATH="$LS/third_party/lib"
PASS=0; FAIL=0
chk() {  # chk <beklenen-dizi> <açıklama>
    if printf '%s\n' "$OUT" | grep -qF "$1"; then
        echo "[ok]   $2"; PASS=$((PASS+1))
    else
        echo "[FAIL] $2 (aranan: '$1')"; FAIL=$((FAIL+1))
    fi
}

OUT=$(printf 'load pe/test32.exe\npdb pe/test32.pdb\nsym 0x401000\nsym 0x401010\nsym 0x401012\nsym 0x401020\nsym 0x401025\nfuncs 5\nquit\n' | ./build/livestep 2>/dev/null | strings)
echo "--- D11-b: PDB GERÇEK SEMBOL ÇÖZÜMÜ ---"
chk "PDB yuklendi: GERCEK semboller devrede" "pdb komutu: yükleme + seg→VA çözümü"
chk "fonksiyon (S_GPROC32)=3"  "S_GPROC32: 3 fonksiyon ayrıştırıldı (Topla/Deneme/Basla)"
chk "public (S_PUB32)=121"     "S_PUB32: 121 public kaydı ayrıştırıldı"
chk "0x401000 = Topla"        "sym 0x401000 → Topla (GERÇEK ad)"
chk "0x401010 = Deneme"       "sym 0x401010 → Deneme"
chk "0x401012 = Deneme+0x2"   "gövde-içi çözüm: Deneme+0x2"
chk "0x401020 = Basla"        "sym 0x401020 → Basla"
chk "0x401025 = Basla+0x5"    "gövde-içi çözüm: Basla+0x5"
chk "[P refs=5001]  Deneme"    "funcs tablosu: P kaynağı + gerçek ad (en üst güven)"
chk "[P refs=5000]  Basla"     "funcs tablosu: P kaynağı (entry dahil)"

echo "--- Regresyon: pdbless katmanı (PDB YOKKEN) ---"
OUT=$(printf 'load pe/test32.exe\nsym 0x401010\nquit\n' | ./build/livestep 2>/dev/null | strings)
chk "0x401010 = sub_401010" "pdbless çözüm PDB yokken aynen çalışır"

echo "--- Regresyon: 04_stacktest (Faz 3 korpusu) ---"
OUT=$(printf 'load pe/04_stacktest.exe\nfuncs 3\nsym ep\nquit\n' | ./build/livestep 2>/dev/null | strings)
chk "sub_140001060" "64-bit pdbless fonksiyon tablosu çalışıyor"
chk "0x140001000 = entry" "EP sembol çözümü çalışıyor"

echo
if [ "$FAIL" -eq 0 ]; then
    echo "D11-B KANIT: PDBX/PDBless motoru livestep'e taşındı — GERÇEK sembol çözümü"
    echo "$PASS/$((PASS+FAIL)) denetim geçti"
    exit 0
fi
echo "$FAIL denetim düştü"
exit 1
