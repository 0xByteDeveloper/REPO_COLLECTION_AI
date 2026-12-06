#!/usr/bin/env bash
# ============================================================================
# THANOS+ v2 test paketi — derleme + örnek üretimi + v1-bug regresyonları + doğrulama
# Kullanım: bash tests/run_tests.sh
# Gereksinimler: g++, python3, upx (PATH'te veya /tmp/upx-*/), thanos (kök dizinde)
# ============================================================================
set -u
cd "$(dirname "$0")/.."
THANOS=./thanos
UPX=$(command -v upx || echo /tmp/upx-4.2.4-amd64_linux/upx)
PASS=0; FAIL=0

say() { printf "%s\n" "$*"; }
check() {  # check <beklenen> <açıklama> <gerçek çıktı dosyası>
    if grep -q "$1" "$3"; then PASS=$((PASS+1)); say "  ✓ $2"
    else FAIL=$((FAIL+1)); say "  ✗ HATA: $2 (beklenen: '$1')"; fi
}

say "=== THANOS+ v2.0 TEST PAKETİ ==="

# 1) derleme
say "[1/6] Derleme (Linux)"
make thanos >/dev/null 2>&1 || { say "  ✗ derleme hatası"; exit 1; }
say "  ✓ thanos+ derlendi"

# 2) örnek üretimi
say "[2/6] Test örnekleri"
mkdir -p tests/samples
[ -f tests/samples/hello.c ] || cat > tests/samples/hello.c <<'EOF'
#include <stdio.h>
int main(void){ printf("THANOS test\n"); return 0; }
EOF
g++ -O2 tests/samples/hello.c -o tests/samples/hello_clean.elf 2>/dev/null
"$UPX" -q -o tests/samples/hello_upx.elf tests/samples/hello_clean.elf >/dev/null 2>&1
python3 ../make_test_pes.py >/dev/null 2>&1 || python3 /home/z/my-project/scripts/make_test_pes.py >/dev/null 2>&1
say "  ✓ örnekler hazır"

# 3) temel tespitler
say "[3/6] Temel tespit doğrulamaları"
for f in tests/samples/hello_clean.elf /bin/ls; do
    [ -f "$f" ] && { $THANOS "$f" > /tmp/t_out.txt 2>&1; check "CLEAN" "temiz dosya: $f" /tmp/t_out.txt; }
done
$THANOS tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "UPX paketli ELF tespiti" /tmp/t_out.txt
check "UPX" "UPX aile adı (ELF)" /tmp/t_out.txt

# 4) v1-bug regresyonları (PLUS denetiminde bulunan ve düzeltilen hatalar)
say "[4/6] v1 bug regresyonları"
# BUG-1: .vmp0/.vmp1/.vmp2 bölümleri hiç eşleşmiyordu (off-by-one)
$THANOS /tmp/thanos_plus_tests/pe_vmp.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: VMProtect" "BUG-1 düzeltme: .vmp0 bölümü → VMProtect" /tmp/t_out.txt
# BUG-2: küçük harf bölüm adları eşleşmiyordu ('themida', '.mpress1', 'upx0'...)
$THANOS /tmp/thanos_plus_tests/pe_themida_case.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: Themida" "BUG-2 düzeltme: küçük harf 'themida' bölümü" /tmp/t_out.txt
$THANOS /tmp/thanos_plus_tests/pe_mpress_case.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: MPRESS" "BUG-2 düzeltme: küçük harf '.mpress1'" /tmp/t_out.txt
# BUG-3: yarım-bayt jokerli imzalar bozuluyordu (Aspack v2.12, Armadillo 4.40...)
$THANOS /tmp/thanos_plus_tests/pe_aspack_nibble.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: ASPack" "BUG-3 düzeltme: yarım-bayt jokerli Aspack imzası" /tmp/t_out.txt
# BUG-4: deep tarama no-op'tu (extraBytes=1) — artık 3-mod çalışıyor
$THANOS --mode deep tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "BUG-4 düzeltme: --mode deep çalışıyor" /tmp/t_out.txt
$THANOS --mode hardcore tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "BUG-4 düzeltme: --mode hardcore çalışıyor" /tmp/t_out.txt
# BUG-5: bölüm-başı imzaları hiç taranmıyordu (ölü kod)
$THANOS --info > /tmp/t_out.txt 2>&1
check "7084" "master DB v2 yüklendi (7.084 imza)" /tmp/t_out.txt
check "76 kural" "ThanosRules v2 (76 kural)" /tmp/t_out.txt
# v2 yeni: neoz VMP 3.x sezgiseli
$THANOS /tmp/thanos_plus_tests/pe_vmp3.exe > /tmp/t_out.txt 2>&1
check "VMProtect 3.x şüphesi" "v2 yeni: neoz VMP3 sezgiseli" /tmp/t_out.txt
# v2 yeni: imphash hesaplanıyor (JSON alanı — import'u olmayan sentetik PE'de boş olabilir)
$THANOS --json /tmp/thanos_plus_tests/pe_upx.exe > /tmp/t_out.txt 2>&1
grep -q '"imphash"' /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ v2 yeni: imphash raporlanıyor"; } || { FAIL=$((FAIL+1)); say "  ✗ HATA: imphash yok"; }
# v2 yeni: UPX PE magic kuralı (DIE InterestingThings)
$THANOS /tmp/thanos_plus_tests/pe_upx.exe > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "v2 yeni: UPX PE tespiti" /tmp/t_out.txt

# 5) yanlış pozitif kontrolü (sistem binary'leri)
say "[5/6] Yanlış pozitif kontrolü"
FP=0; N=0
for f in $(ls /usr/bin/* 2>/dev/null | head -60); do
    [ -f "$f" ] && { N=$((N+1)); c=$($THANOS "$f" 2>/dev/null | grep -c "PAKETLENMİŞ"); FP=$((FP+c)); }
done
if [ "$FP" -eq 0 ]; then PASS=$((PASS+1)); say "  ✓ sıfır yanlış pozitif ($N sistem dosyası)"
else FAIL=$((FAIL+1)); say "  ✗ HATA: $FP yanlış pozitif / $N dosya"; fi

# 6) kenar durumları
say "[6/6] Kenar durumları (crash koruması)"
printf '' > /tmp/t_empty.bin
head -c 100 /dev/urandom > /tmp/t_rand.bin
echo "metin" > /tmp/t_text.txt
head -c 2000000 /dev/urandom > /tmp/t_big.bin
for f in /tmp/t_empty.bin /tmp/t_rand.bin /tmp/t_text.txt /tmp/t_big.bin; do
    $THANOS "$f" > /tmp/t_out.txt 2>&1
    if [ $? -le 2 ]; then PASS=$((PASS+1)); say "  ✓ crash yok: $(basename $f)"
    else FAIL=$((FAIL+1)); say "  ✗ HATA: $(basename $f) crash"; fi
done
# JSON çıktı geçerliliği
$THANOS --json tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
python3 -c "import json; json.load(open('/tmp/t_out.txt'))" 2>/dev/null && { PASS=$((PASS+1)); say "  ✓ JSON çıktısı geçerli"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON bozuk"; }
# JSON'da v2 alanları
grep -q "imphash" /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ JSON v2 alanları (imphash)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON'da imphash yok"; }
grep -q "seg_profile" /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ JSON v2 alanları (seg_profile)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON'da seg_profile yok"; }
grep -q "protections" /tmp/t_out.txt && { PASS=$((PASS+1)); say "  ✓ JSON v2 alanları (protections)"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON'da protections yok"; }

say ""
say "=== SONUÇ: $PASS geçti, $FAIL kaldı ==="
[ $FAIL -eq 0 ] && say "TÜM TESTLER GEÇTİ ✓" || exit 1
