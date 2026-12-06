#!/usr/bin/env bash
# ============================================================================
# THANOS test paketi — derleme + örnek üretimi + doğrulama
# Kullanım: bash tests/run_tests.sh
# Gereksinimler: g++, upx (PATH'te veya /tmp/upx-*/upx), thanos (kök dizinde)
# ============================================================================
set -u
cd "$(dirname "$0")/.."
THANOS=./thanos
PYREF=python3
UPX=$(command -v upx || echo /tmp/upx-4.2.4-amd64_linux/upx)
PASS=0; FAIL=0

say() { printf "%s\n" "$*"; }
check() {  # check <beklenen> <açıklama> <gerçek çıktı dosyası>
    if grep -q "$1" "$3"; then PASS=$((PASS+1)); say "  ✓ $2"
    else FAIL=$((FAIL+1)); say "  ✗ HATA: $2 (beklenen: '$1', çıktı: $(head -c 200 $3))"; fi
}

say "=== THANOS TEST PAKETİ ==="

# 1) derleme
say "[1/5] Derleme (Linux)"
make thanos >/dev/null 2>&1 || { say "  ✗ derleme hatası"; exit 1; }
say "  ✓ thanos derlendi"

# 2) örnek üretimi
say "[2/5] Test örnekleri"
mkdir -p tests/samples
[ -f tests/samples/hello.c ] || cat > tests/samples/hello.c <<'EOF'
#include <stdio.h>
int main(void){ printf("THANOS test\n"); return 0; }
EOF
g++ -O2 tests/samples/hello.c -o tests/samples/hello_clean.elf 2>/dev/null
x86_64-w64-mingw32-g++ -O2 tests/samples/hello.c -o tests/samples/hello_clean.exe -static 2>/dev/null \
  || cp tests/samples/hello_clean.elf tests/samples/hello_clean_win_fallback.elf 2>/dev/null
"$UPX" -q -o tests/samples/hello_upx.elf tests/samples/hello_clean.elf >/dev/null 2>&1
if [ -f tests/samples/hello_clean.exe ]; then
    "$UPX" -q -o tests/samples/hello_upx.exe tests/samples/hello_clean.exe >/dev/null 2>&1
fi
say "  ✓ örnekler hazır"

# 3) taramalar
say "[3/5] Tespit doğrulamaları"
for f in tests/samples/hello_clean.elf /bin/ls; do
    [ -f "$f" ] && { $THANOS "$f" > /tmp/t_out.txt 2>&1; check "CLEAN" "temiz dosya: $f" /tmp/t_out.txt; }
done
[ -f tests/samples/hello_clean.exe ] && { $THANOS tests/samples/hello_clean.exe > /tmp/t_out.txt 2>&1; check "CLEAN" "temiz PE (MinGW)" /tmp/t_out.txt; }
$THANOS tests/samples/hello_upx.elf > /tmp/t_out.txt 2>&1
check "PAKETLENMİŞ: UPX" "UPX paketli ELF tespiti" /tmp/t_out.txt
check "UPX" "UPX aile adı (ELF)" /tmp/t_out.txt
[ -f tests/samples/hello_upx.exe ] && { $THANOS tests/samples/hello_upx.exe > /tmp/t_out.txt 2>&1; check "PAKETLENMİŞ: UPX" "UPX paketli PE tespiti" /tmp/t_out.txt; }

# 4) kenar durumları
say "[4/5] Kenar durumları (crash koruması)"
printf '' > /tmp/t_empty.bin
head -c 100 /dev/urandom > /tmp/t_rand.bin
echo "metin" > /tmp/t_text.txt
for f in /tmp/t_empty.bin /tmp/t_rand.bin /tmp/t_text.txt; do
    $THANOS "$f" > /tmp/t_out.txt 2>&1
    rc=$?
    if [ $rc -lt 2 ]; then PASS=$((PASS+1)); say "  ✓ crash yok: $f"
    else FAIL=$((FAIL+1)); say "  ✗ hata kodu $rc: $f"; fi
done
head -c 1048576 /dev/urandom > /tmp/t_enc.bin
$THANOS /tmp/t_enc.bin > /tmp/t_out.txt 2>&1
check "ŞÜPHELİ" "yüksek entropili bilinmeyen biçim → şüpheli" /tmp/t_out.txt

# 5) JSON + Python referans çapraz kontrolü
say "[5/5] JSON ve Python referans"
$THANOS --json tests/samples/hello_upx.elf > /tmp/t_out.json 2>&1
python3 -c "import json; j=json.load(open('/tmp/t_out.json')); assert j['verdict']=='PACKED' and j['family']=='UPX'; assert len(j['votes'])==5; assert 'profile' in j.get('entropy_detail',{})" \
  && { PASS=$((PASS+1)); say "  ✓ JSON şeması geçerli"; } || { FAIL=$((FAIL+1)); say "  ✗ JSON şeması bozuk"; }
if [ -f python/thanos_ref.py ]; then
    $PYREF python/thanos_ref.py tests/samples/hello_upx.elf > /tmp/t_ref.txt 2>&1
    check "UPX" "Python referans: UPX tespiti" /tmp/t_ref.txt
    $PYREF python/thanos_ref.py /bin/ls > /tmp/t_ref.txt 2>&1
    check "CLEAN" "Python referans: temiz /bin/ls" /tmp/t_ref.txt
fi

say ""
say "=== SONUÇ: $PASS başarılı, $FAIL başarısız ==="
[ $FAIL -eq 0 ] && say "TÜM TESTLER GEÇTİ ✓" || exit 1
