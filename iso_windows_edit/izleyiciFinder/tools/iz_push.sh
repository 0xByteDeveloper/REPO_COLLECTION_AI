#!/bin/bash
# iz_push.sh — izleyiciFinder ilerlemesini commit + push (rebase-güvenli)
# Token: scripts/.ghtoken (chmod 600, asla echo'lanmaz)
set -u
MY=/home/z/my-project
TREE=$MY/iz/rcai
IZ=$TREE/iso_windows_edit/izleyiciFinder
SCRIPTS=$MY/scripts
LOG=$SCRIPTS/deep/tier3_loop.log
TOKF=$SCRIPTS/.ghtoken

log() { echo "[$(date '+%F %H:%M:%S')] $*" >> "$LOG"; }

# --- push hız sınırı: en fazla 10 dk'da bir gerçek push ------------------------
LASTPUSH=$SCRIPTS/deep/.last_push_ts
NOW=$(date +%s)
if [ -f "$LASTPUSH" ]; then
  LAST=$(cat "$LASTPUSH" 2>/dev/null || echo 0)
  AGE=$(( NOW - LAST ))
  if [ "$AGE" -lt 540 ]; then
    log "push atlandı (son push ${AGE}s önce — 10 dk ritmi)"
    exit 0
  fi
fi
echo "$NOW" > "$LASTPUSH"

cd "$TREE" || exit 1
# token'ı remote'a koy (recycle sonrası yeniden kurulmuş olabilir)
TOK=$(cat "$TOKF" 2>/dev/null)
[ -n "$TOK" ] && git remote set-url origin "https://x-access-token:${TOK}@github.com/0xByteDeveloper/REPO_COLLECTION_AI.git" 2>/dev/null
git config user.email "izleyici@finder.local" 2>/dev/null
git config user.name "izleyiciFinder Bot" 2>/dev/null

# pipeline scriptlerini ağaca senkronize et
for f in iz_tier3.py iz_deep.py iz_x8.py iz_regfilter.py md_gap_scan.py md_repo_gap.py hosts_to_findings.py; do
  [ -f "$SCRIPTS/$f" ] && cp "$SCRIPTS/$f" "$IZ/tools/$f"
done
# DB üretildiyse ağaca al
[ -f "$SCRIPTS/deep/izleyici_db.json" ] && cp "$SCRIPTS/deep/izleyici_db.json" "$IZ/data/izleyici_db.json"

if git status --porcelain -- iso_windows_edit/izleyiciFinder | grep -q .; then
  git add iso_windows_edit/izleyiciFinder
  MSG="izleyiciFinder tier3 otomatik: $(cd $SCRIPTS && python3 iz_tier3.py status 2>/dev/null | head -1)"
  git commit -m "$MSG" >> "$LOG" 2>&1 && log "commit OK"
else
  log "commitlenecek değişiklik yok"
fi

git fetch origin main >> "$LOG" 2>&1
COUNT=$(git rev-list --count HEAD..origin/main 2>/dev/null || echo 1)
if [ "$COUNT" -gt 0 ]; then
  git rebase origin/main >> "$LOG" 2>&1 && log "rebase OK ($COUNT commit)"
fi
git push origin HEAD:main >> "$LOG" 2>&1 && log "push OK" || { log "push FAIL — hız sınırı sıfırlandı, sonraki tık yeniden dener"; rm -f "$LASTPUSH"; }
