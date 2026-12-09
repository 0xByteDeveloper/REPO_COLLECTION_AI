#!/usr/bin/env bash
# Push THANOS_FIX to github.com/0xByteDeveloper/REPO_COLLECTION_AI/CAPTCHA_COZ/THANOS_FIX
set -euo pipefail

TOKEN=$(cat /home/z/my-project/.ghtoken | tr -d '[:space:]')
REPO="0xByteDeveloper/REPO_COLLECTION_AI"
BRANCH="main"
LOCAL_DIR="/home/z/my-project/THANOS_FIX"
REMOTE_PATH="CAPTCHA_COZ/THANOS_FIX"

API="https://api.github.com/repos/$REPO"
AUTH="Authorization: Bearer $TOKEN"

cd "$LOCAL_DIR"

FILES=$(find . -type f \
  -not -path "*/__pycache__/*" -not -path "*/.pytest_cache/*" \
  -not -name "*.pyc" | sed 's|^\./||' | sort)

# build the tree (blob per file, under REMOTE_PATH)
TREE_ARGS=()
for f in $FILES; do
  BLOB=$(curl -s -X POST -H "$AUTH" -H "Accept: application/vnd.github+json" \
    --data-binary "@$f" \
    "https://uploads.github.com/repos/$REPO/git/blobs" \
    | python3 -c "import json,sys; print(json.load(sys.stdin)['sha'])" 2>/dev/null || true)
  if [ -z "$BLOB" ]; then
    echo "blob upload failed for $f" >&2
    exit 1
  fi
  TREE_ARGS+=("100644 blob $BLOB" "$REMOTE_PATH/$f")
done

printf '%s\n' "${TREE_ARGS[@]}" > /tmp/tree_entries.txt

BASE_SHA=$(curl -s -H "$AUTH" "$API/git/ref/heads/$BRANCH" \
  | python3 -c "import json,sys; print(json.load(sys.stdin)['object']['sha'])")
BASE_TREE=$(curl -s -H "$AUTH" "$API/commits/$BASE_SHA" \
  | python3 -c "import json,sys; print(json.load(sys.stdin)['tree']['sha'])")

python3 - "$API" "$AUTH" "$BASE_TREE" "$REMOTE_PATH" <<'PYEOF' > /tmp/tree_sha.txt
import json, sys, urllib.request
api, auth, base_tree, remote_path = sys.argv[1:5]
entries = []
lines = open('/tmp/tree_entries.txt').read().splitlines()
for i in range(0, len(lines), 2):
    mode, typ, sha = lines[i].split()
    path = lines[i+1]
    entries.append({"mode": mode, "type": typ, "sha": sha, "path": path})
# include the rest of the repo tree (other top-level dirs) unchanged:
# use base_tree so other paths carry over
payload = json.dumps({"base_tree": base_tree, "tree": entries}).encode()
req = urllib.request.Request(f"{api}/git/trees", data=payload, method="POST",
                             headers={"Authorization": auth,
                                      "Accept": "application/vnd.github+json",
                                      "Content-Type": "application/json"})
with urllib.request.urlopen(req) as r:
    print(json.load(r)["sha"])
PYEOF

TREE_SHA=$(cat /tmp/tree_sha.txt)

COMMIT=$(curl -s -X POST -H "$AUTH" -H "Accept: application/vnd.github+json" \
  --data "{\"message\":\"THANOS_FIX v2.1.0 — GOD MOD SSS TIER deep pass (top-100K priority, 167 signals, func-level extraction)\",\"tree\":\"$TREE_SHA\",\"parents\":[\"$BASE_SHA\"]}" \
  "$API/git/commits" | python3 -c "import json,sys; print(json.load(sys.stdin)['sha'])")

curl -s -X PATCH -H "$AUTH" -H "Accept: application/vnd.github+json" \
  --data "{\"sha\":\"$COMMIT\",\"force\":false}" \
  "$API/git/ref/heads/$BRANCH" > /dev/null

echo "commit: $COMMIT"
echo "pushed: $COMMIT"
echo "verifying..."
sleep 3
curl -s -H "$AUTH" "$API/contents/$REMOTE_PATH?ref=$BRANCH" \
  | python3 -c "import json,sys; d=json.load(sys.stdin); print(f'{len(d)} entries at $REMOTE_PATH')"
