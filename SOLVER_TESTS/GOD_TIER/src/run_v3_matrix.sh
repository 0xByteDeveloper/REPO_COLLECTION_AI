#!/usr/bin/env bash
# run_v3_matrix.sh — v3 genel motorunun bir test seti üzerindeki yapı matrisi.
# Aynı 5 yapı dev (set), held-out (set2), kör (set3) ve temiz (setc) setlerde çalıştırılır;
# son yapı (nb + lam=1 + tipografik kural) teslim edilen motordur, diğerleri ablasyondur.
# Kullanım: bash scripts/run_v3_matrix.sh set3
set -u
cd /home/z/my-project
S="$1"
LOG="scripts/logs/v3_matrix_$S.log"
{
  echo "=== $S başladı $(date '+%H:%M:%S') ==="
  python scripts/exp_decode.py --set "$S" --models common --mode levtop3
  python scripts/exp_decode.py --set "$S" --models common,beta --mode greedy
  python scripts/exp_decode.py --set "$S" --models common,beta --mode nb --lam 0
  python scripts/exp_decode.py --set "$S" --models common,beta --mode nb --lam 1
  python scripts/exp_decode.py --set "$S" --models common,beta --mode nb --lam 1 --typo
  echo "=== $S bitti $(date '+%H:%M:%S') ==="
} 2>&1 | tee "$LOG"
