#!/bin/bash
# sync_push.sh — DEV projesini + belgeleri REPO_COLLECTION_AI/virtualmachine_detect altına
# senkronize eder, taahhüt eder, push eder. Token ASLA kopyalanmaz/push edilmez.
# Kullanım: sync_push.sh [mesaj] [--with-data]
set -u
REPO=/home/z/my-project/repo/REPO_COLLECTION_AI
DL=/home/z/my-project/download
SCR=/home/z/my-project/scripts
VMD="$REPO/virtualmachine_detect"

MSG="${1:-auto: vmd sync}"
WITH_DATA="${2:-}"

cd "$REPO" || exit 1

# uzak ilerlediyse güncelle (rebase)
git -c credential.helper=/home/z/my-project/scripts/git_cred.sh fetch --filter=blob:none origin main 2>/dev/null
git rebase origin/main >/dev/null 2>&1 || git rebase --abort >/dev/null 2>&1

mkdir -p "$VMD"/{scripts/data,scripts/ai_tools/GithubEater} "$REPO/.github/workflows"

# 1) DEV C++ projesi + Mod-3 livestep aracı
rsync -a --delete --exclude build "$DL/DEV/" "$VMD/DEV/"
if [ -d "$DL/livestep" ]; then
    rsync -a --delete --exclude build "$DL/livestep/" "$VMD/livestep/"
fi

# 2) belgeler + raporlar
for f in ProjectGuided.md guided.md virtualmachine_detect.md favorite.md firstscan.md README.md; do
    [ -f "$DL/$f" ] && cp "$DL/$f" "$VMD/$f"
done
cp "$DL"/parti*_report.md "$VMD/" 2>/dev/null

# 3) pipeline scriptleri (token HARİÇ)
rsync -a --exclude '.gh_token' --exclude '__pycache__' --exclude '*.pyc' \
    --include '*.py' --include '*.sh' --include '*.md' --exclude '*' \
    "$SCR/" "$VMD/scripts/"
cp "$SCR/ai_tools/GithubEater/gh_lib.py" "$VMD/scripts/ai_tools/GithubEater/gh_lib.py"

# 4) parti verisi (yalnız --with-data ile: jsonl her partida değişir)
if [ "$WITH_DATA" = "--with-data" ]; then
    cp "$SCR/data/parti1_findings.jsonl" "$VMD/scripts/data/" 2>/dev/null
fi
for f in parti1_done.txt parti1_status.json; do
    [ -f "$SCR/data/$f" ] && cp "$SCR/data/$f" "$VMD/scripts/data/$f"
done

# 5) Windows CI iş akışı + livestep Linux CI (D11-a/b kanıtları kalıcı)
if [ -f "$DL/../scripts/vmd_windows_ci.yml" ]; then
    cp "$DL/../scripts/vmd_windows_ci.yml" "$REPO/.github/workflows/vmd-windows.yml"
fi
if [ -f "$DL/../scripts/vmd_livestep_ci.yml" ]; then
    cp "$DL/../scripts/vmd_livestep_ci.yml" "$REPO/.github/workflows/vmd-livestep.yml"
fi

# 6) .gitignore (token + önbellek)
cat > "$VMD/.gitignore" <<'EOF'
scripts/.gh_token
__pycache__/
*.pyc
DEV/build/
EOF

git add -A "$VMD" "$REPO/.github" >/dev/null 2>&1
if git diff --cached --quiet 2>/dev/null; then
    echo "[sync_push] değişiklik yok"
    exit 0
fi
git commit -q -m "$MSG"
# uzak başka otomasyonla sürekli ilerliyor → fetch+rebase+push döngüsü
for i in 1 2 3 4 5 6; do
    git -c credential.helper=/home/z/my-project/scripts/git_cred.sh fetch --filter=blob:none origin main 2>/dev/null
    git rebase origin/main >/dev/null 2>&1
    if GIT_TERMINAL_PROMPT=0 git -c credential.helper=/home/z/my-project/scripts/git_cred.sh push origin main 2>/dev/null; then
        echo "[sync_push] OK (deneme $i): $MSG"
        exit 0
    fi
    sleep 10
done
echo "[sync_push] PUSH BAŞARISIZ (6 deneme)"
exit 2
