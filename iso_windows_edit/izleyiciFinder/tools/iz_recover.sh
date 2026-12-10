#!/bin/bash
# ============================================================================
# iz_recover.sh — TAM RECYCLE KURTARMA (sandbox sıfırlansa bile kendini onarır)
#   Durum A: ağaç yok            -> sparse re-clone (token gerekli)
#   Durum B: scripts/ boş (reset) -> ağacın tools/ + state/ dizinlerinden geri yükle
#   Durum C: .ghtoken kayıp       -> ağacın remote URL'sinden kurtar
# Kullanım: bash iz_recover.sh  (idempotent — her tıkta güvenle çalışır)
# ============================================================================
set -u
MY=/home/z/my-project
TREE=$MY/iz/rcai
IZ=$TREE/iso_windows_edit/izleyiciFinder
SCRIPTS=$MY/scripts
TOKF=$SCRIPTS/.ghtoken
mkdir -p "$SCRIPTS/deep/findings" "$MY/iz" "$MY/work" 2>/dev/null

# --- C) token kayıp ama ağaç duruyorsa: remote URL'den kurtar -------------------
if [ ! -s "$TOKF" ] && [ -d "$TREE/.git" ]; then
  URL=$(git -C "$TREE" remote get-url origin 2>/dev/null || true)
  case "$URL" in
    https://x-access-token:*@github.com/*)
      TOK="${URL#https://x-access-token:}"; TOK="${TOK%%@github.com*}"
      if [ -n "$TOK" ]; then
        printf '%s' "$TOK" > "$TOKF"; chmod 600 "$TOKF"
        echo "iz_recover: token ağacın remote URL'sinden kurtarıldı"
      fi
      ;;
  esac
fi

# --- A) ağaç yoksa: sparse re-clone ---------------------------------------------
if [ ! -d "$IZ/src" ]; then
  TOK=$(cat "$TOKF" 2>/dev/null)
  if [ -z "$TOK" ]; then
    echo "iz_recover: TOKEN YOK ve ağaç yok — kullanıcıdan yeni PAT gerekli (exit 2)"
    exit 2
  fi
  echo "iz_recover: ağaç yok — sparse re-clone"
  cd "$MY/iz" || exit 1
  git clone --filter=blob:none --sparse --depth 100 \
    "https://x-access-token:${TOK}@github.com/0xByteDeveloper/REPO_COLLECTION_AI.git" rcai2 \
    && rm -rf rcai && mv rcai2 rcai \
    && cd rcai \
    && git sparse-checkout set iso_windows_edit/izleyiciFinder \
    && git config user.email "izleyici@finder.local" \
    && git config user.name "izleyiciFinder Bot" \
    || { echo "iz_recover: re-clone BAŞARISIZ"; exit 3; }
fi

# --- symlinkler ----------------------------------------------------------------
ln -sfn "$TREE" "$MY/work/rcai"
ln -sfn "$TREE" "$MY/repo"

# --- B) scripts/ boşsa (tam reset): ağaçtan geri yükle --------------------------
if [ ! -f "$SCRIPTS/iz_deep.py" ] && [ -d "$IZ/tools" ]; then
  echo "iz_recover: scripts/ boş — ağacın tools/ dizininden geri yükleniyor"
  cp "$IZ/tools/"*.py "$IZ/tools/"*.sh "$SCRIPTS/" 2>/dev/null || true
  for f in done.txt queue_tier3.jsonl md_gap.json freelunch_new.txt; do
    [ -f "$IZ/state/$f" ] && cp "$IZ/state/$f" "$SCRIPTS/deep/$f"
  done
  [ -f "$IZ/data/izleyici_db.json" ] && cp "$IZ/data/izleyici_db.json" "$SCRIPTS/deep/izleyici_db.json"
fi

echo "iz_recover: ağaç=$([ -d "$IZ/src" ] && echo OK || echo YOK) · iz_deep.py=$([ -f "$SCRIPTS/iz_deep.py" ] && echo OK || echo YOK) · token=$([ -s "$TOKF" ] && echo OK || echo YOK) · done.txt=$([ -f "$SCRIPTS/deep/done.txt" ] && wc -l < "$SCRIPTS/deep/done.txt" || echo 0)"
