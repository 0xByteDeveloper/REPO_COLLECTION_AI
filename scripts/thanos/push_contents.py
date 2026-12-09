#!/usr/bin/env python3
"""Push THANOS_FIX to REPO_COLLECTION_AI (contents API, base64) — fast path."""
import base64
import json
import os
import sys
import urllib.request

TOKEN = open("/home/z/my-project/.ghtoken").read().strip()
REPO = "0xByteDeveloper/REPO_COLLECTION_AI"
BRANCH = "main"
LOCAL = "/home/z/my-project/THANOS_FIX"
REMOTE = "CAPTCHA_COZ/THANOS_FIX"
API = f"https://api.github.com/repos/{REPO}"
HDR = {"Authorization": f"Bearer {TOKEN}",
       "Accept": "application/vnd.github+json",
       "User-Agent": "thanos-push"}


def gh(url, data=None, method=None, headers=None):
    h = dict(HDR)
    if headers:
        h.update(headers)
    req = urllib.request.Request(url, data=data, method=method, headers=h)
    with urllib.request.urlopen(req, timeout=60) as r:
        return json.load(r)


# collect files
files = []
for root, dirs, names in os.walk(LOCAL):
    dirs[:] = [d for d in dirs if d not in
               ("__pycache__", ".pytest_cache", ".git")]
    for n in sorted(names):
        if n.endswith(".pyc"):
            continue
        p = os.path.join(root, n)
        rel = os.path.relpath(p, LOCAL)
        files.append(rel)
files.sort()

# list existing remote files to delete ones that vanished
try:
    tree = gh(f"{API}/git/trees/{BRANCH}?recursive=1")
    remote_files = {t["path"][len(REMOTE)+1:] for t in tree["tree"]
                    if t["path"].startswith(REMOTE + "/")
                    and t["type"] == "blob"}
except Exception:
    remote_files = set()

n_put = 0
n_del = 0
for rel in files:
    path = f"{REMOTE}/{rel}"
    local = os.path.join(LOCAL, rel)
    if os.path.getsize(local) > 25 * 1024 * 1024:
        print(f"skip (too big): {rel}")
        continue
    b64 = base64.b64encode(open(local, "rb").read()).decode()
    body = json.dumps({
        "message": f"THANOS_FIX v2.1.0 GOD MOD SSS TIER deep pass: {rel}",
        "content": b64,
        "branch": BRANCH,
    }).encode()
    # need the existing file's sha to overwrite
    sha = None
    try:
        meta = gh(f"{API}/contents/{path}?ref={BRANCH}")
        sha = meta.get("sha")
        # skip if identical content
        if meta.get("content"):
            if base64.b64decode(meta["content"]) == open(local, "rb").read():
                continue
    except Exception:
        pass
    if sha:
        body = json.dumps({
            "message": f"THANOS_FIX v2.1.0 GOD MOD SSS TIER deep pass: {rel}",
            "content": b64, "branch": BRANCH, "sha": sha,
        }).encode()
    try:
        gh(f"{API}/contents/{path}", data=body, method="PUT")
        n_put += 1
        print(f"put {rel}")
    except Exception as e:
        print(f"FAIL {rel}: {e}")

for rel in sorted(remote_files - set(files)):
    path = f"{REMOTE}/{rel}"
    try:
        meta = gh(f"{API}/contents/{path}?ref={BRANCH}")
        body = json.dumps({"message": f"remove stale: {rel}",
                           "sha": meta["sha"], "branch": BRANCH}).encode()
        gh(f"{API}/contents/{path}", data=body, method="DELETE")
        n_del += 1
        print(f"del {rel}")
    except Exception as e:
        print(f"del FAIL {rel}: {e}")

print(f"done: {n_put} put, {n_del} deleted")
