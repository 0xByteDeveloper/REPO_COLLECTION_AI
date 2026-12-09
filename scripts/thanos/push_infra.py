#!/usr/bin/env python3
"""Push scripts/thanos/ (the loop infrastructure) to REPO_COLLECTION_AI.

Snapshot-recycle immunity: the deep_loop engine, scanner, KB builder and
watchdog live only on this sandbox otherwise. This mirrors them to
scripts/thanos/ on the remote so any future recycle is a fresh clone, not
a rebuild from memory.
"""
import base64
import hashlib
import json
import os
import urllib.request

TOKEN = open("/home/z/my-project/.ghtoken").read().strip()
REPO = "0xByteDeveloper/REPO_COLLECTION_AI"
BRANCH = "main"
LOCAL = "/home/z/my-project/scripts/thanos"
REMOTE = "scripts/thanos"
API = f"https://api.github.com/repos/{REPO}"
HDR = {"Authorization": f"Bearer {TOKEN}",
       "Accept": "application/vnd.github+json",
       "User-Agent": "thanos-infra-push"}


def gh(url, data=None, method=None):
    req = urllib.request.Request(url, data=data, method=method, headers=HDR)
    with urllib.request.urlopen(req, timeout=60) as r:
        return json.load(r)


def main():
    # remote tree snapshot
    tree = gh(f"{API}/git/trees/{BRANCH}?recursive=1")
    remote = {}
    for t in tree.get("tree", []):
        if t["path"].startswith(REMOTE + "/") and t["type"] == "blob":
            remote[t["path"]] = t["sha"]

    put = 0
    for name in sorted(os.listdir(LOCAL)):
        p = os.path.join(LOCAL, name)
        if not os.path.isfile(p) or name.startswith("."):
            continue
        content = open(p, "rb").read()
        blob_sha = hashlib.sha1(b"blob %d\0" % len(content) + content).hexdigest()
        rpath = f"{REMOTE}/{name}"
        if remote.get(rpath) == blob_sha:
            continue
        b64 = base64.b64encode(content).decode()
        # contents API needs the existing file's sha to update; a missing
        # parent dir is fine (GitHub creates it)
        url = f"{API}/contents/{rpath}"
        body = {"message": f"thanos-infra: {name}", "branch": BRANCH,
                "content": b64}
        if rpath in remote:
            meta = gh(f"{API}/contents/{rpath}?ref={BRANCH}")
            body["sha"] = meta["sha"]
        gh(url, data=json.dumps(body).encode(), method="PUT")
        print(f"put {rpath}")
        put += 1
    print(f"done: {put} put")


if __name__ == "__main__":
    main()
