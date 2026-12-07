#!/usr/bin/env bash
# image-audit.sh — herhangi bir Windows ISO'sunu Linux'ta denetle.
# Kullanım: ./image-audit.sh <windows.iso> [--profile aggressive]
# Zincir: 7z (ISO ayıkla) -> wimlib-imagex (WIM uygula) -> isowx audit (rapor)
set -euo pipefail

ISO="${1:?Kullanim: $0 <windows.iso> [--profile aggressive]}"
PROFILE="${3:-aggressive}"
WORK="${WORK:-$HOME/.iwx-work}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PKG_DIR="$(dirname "$SCRIPT_DIR")"

echo "=== IWX image-audit: $ISO ==="

for tool in 7z wimlib-imagex; do
    command -v "$tool" >/dev/null || { echo "HATA: $tool kurulu degil."; 
        echo "  Ubuntu/Debian: sudo apt install p7zip-full wimtools"; exit 1; }
done
command -v python3 >/dev/null || { echo "HATA: python3 yok"; exit 1; }

EXTRACT="$WORK/extract"
APPLIED="$WORK/applied"
rm -rf "$EXTRACT" "$APPLIED"
mkdir -p "$EXTRACT" "$APPLIED"

echo "[1/4] ISO ayiklaniyor (7z)..."
7z x -y -o"$EXTRACT" "$ISO" >/dev/null

WIM="$EXTRACT/sources/install.wim"
ESD="$EXTRACT/sources/install.esd"
IMG="$WIM"; [ -f "$ESD" ] && [ ! -f "$WIM" ] && IMG="$ESD"
if [ ! -f "$IMG" ]; then
    echo "HATA: install.wim/esd bulunamadi — bu bir Windows kurulum ISO'su degil."
    exit 1
fi

echo "[2/4] Görüntü içerigi uygulanıyor (wimlib-imagex, index 1)..."
wimlib-imagex apply "$IMG" 1 "$APPLIED"

echo "[3/4] Özelleştirme izleri taranıyor..."
for f in "$EXTRACT/autounattend.xml" "$EXTRACT/sources/\$OEM\$"; do
    [ -e "$f" ] && echo "  BULUNDU: $f (özelleştirme kanıtı)"
done

echo "[4/4] IWX denetimi çalışıyor (profil: $PROFILE)..."
cd "$PKG_DIR"
python3 -m isowx audit "$APPLIED" --profile "$PROFILE" --out "$WORK/rapor"

echo
echo "Bitti. Rapor: $WORK/rapor/index.html"
echo "Not: HiveView tam kapasite için 'pip install regipy' önerir."
