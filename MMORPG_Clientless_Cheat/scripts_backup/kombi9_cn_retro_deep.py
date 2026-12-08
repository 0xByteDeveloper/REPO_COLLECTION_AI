#!/usr/bin/env python3
# Kombi-9 (Session 23, Vn+Vn+1 cift-yogunluk):
#   G (CN-derin):     gitee_token yok → GitHub'da CN oyun+hile ikilileri + CN cheat-engine jargonu
#   R (retro-derin):  habbo/CP retro + packet editor + websocket/AS3 derin
# State: kombi9_state.json {done_repos:[...], "G|sorgu": count}
# Not: gitee API anonim bos donuyor; access_token parametresi hazir ama token yok — Gitee kismi
#      GITEE_TOKEN ortam degiskeni ile ileride aktif edilebilir.
import json, sys, time, os
from pathlib import Path
import requests

BASE = Path("/home/z/my-project")
STATE = BASE / "research/data/kombi9_state.json"
OUT = BASE / "research/data/github_raw/search_repos.jsonl"
TOKEN = (BASE / ".secrets/gh_token_new").read_text().strip()
GITEE_TOKEN = os.environ.get("GITEE_TOKEN", "")

# ---- Blok G: CN-derin (GitHub uzerinden) ----
# CN oyun × CN hile matrisi (kombin6 REGION_GAMES + CHEAT_TERMS birlesimi, yeni ikililer)
G_CN_PAIRS = [
    # CN hile jargonu × en verimli 12 CN oyunu (AND ikilileri)
    ("梦幻西游", "辅助"), ("大话西游", "辅助"), ("问道", "辅助"),
    ("天龙八部", "外挂"), ("诛仙", "辅助"), ("魔域", "辅助"),
    ("征途", "辅助"), ("热血传奇", "辅助"), ("龙之谷", "辅助"),
    ("冒险岛", "辅助"), ("地下城与勇士", "辅助"), ("剑网3", "外挂"),
    # CN cheat-engine jargonu (memory edit / modifier)
    ("梦幻西游", "修改器"), ("大话西游", "修改器"), ("问道", "修改器"),
    ("天龙八部", "修改器"), ("征途", "修改器"), ("热血传奇", "修改器"),
    # CN packet jargonu
    ("梦幻西游", "封包"), ("大话西游", "封包"), ("问道", "封包"),
    ("天龙八部", "封包"), ("热血传奇", "封包"), ("诛仙", "封包"),
    ("传奇", "封包"), ("天龙", "封包"),
    # CN maphack/speedhack
    ("梦幻西游", "加速"), ("问道", "透视"), ("天龙八部", "透视"),
    ("传奇", "透视"), ("诛仙", "自瞄"), ("冒险岛", "加速"),
    # yeni CN oyun adlari (g6 listesinde olmayan)
    ("斗战神", "外挂"), ("轩辕传奇", "外挂"), ("御龙在天", "外挂"),
    ("火影忍者ol", "外挂"), ("天下3", "辅助"), ("天谕", "辅助"),
    ("武林外传", "辅助"), ("笑傲江湖", "辅助"), ("九阴真经", "辅助"),
    ("石器时代", "辅助"), ("仙境传说", "外挂"), ("完美世界", "外挂"),
    ("神武", "辅助"), ("QQ飞车", "外挂"), ("自由幻想", "外挂"),
    ("魔界2", "外挂"), ("蜀门", "辅助"), ("名将三国", "外挂"),
    ("梦想世界", "外挂"), ("逍遙", "外挂"),
    # CN SF (private server) terimleri — gitee'de yogun, GitHub'da da var
    ("服务端 源码", "游戏"), ("游戏服务端", "源码"),
    ("传奇服务端", "源码"), ("奇迹服务端", "源码"),
    ("完整服务端", "游戏"), ("服务端游戏", "c++"),
]
# tek-basina CN jargon sorgulari (CODE/REPO ayrimi yok — repo search)
G_CN_SOLO = [
    "游戏修改器", "游戏加速器", "游戏透视", "封包拦截", "封包加密",
    "封包解密", "游戏封包", "内存修改 游戏内存", "游戏内存 修改",
    "服务端 源码 c++", "游戏服务端 源码",
]

# ---- Blok R: retro/packet/web derin (K8 genisletmesi) ----
R_RETRO_DEEP = [
    # habbo retro derin
    "habbo retro cms", "habbo retro emulator", "habbo swift emulator",
    "habbo arcturus", "arcturus emulator", "habbo plus emulator",
    "plus emulator habbo", "habbo nitro", "nitro habbo",
    "habbo v14", "habbo server source", "uber emulator habbo",
    "habbo furniture", "habbo furni", "habbo catalog",
    # club penguin derin
    "club penguin as3", "club penguin js", "cpps", "cpps server",
    "club penguin legacy", "club penguin private", "penguin savve", "hitsu",
    # packet editor tools (WPE benzeri)
    "wpe pro", "packet editor", "packet sniffer game", "packet capture game",
    "packet replay game", "packet inject game", "socket sniffer mmo",
    "tcp proxy game", "mitm game server", "proxy bot mmo",
    "opcode sniffer", "opcode table mmo", "opcode lookup game",
    # websocket/AS3 derin
    "websocket mitm", "websocket proxy bot", "ws bot game",
    "as3 decompiler game", "as3 swf edit", "swf decompile hack",
    "swf mod game", "swf loader cheat", "amf3 bot", "amf gateway",
    # dofus retro + transformice derin
    "dofus bot", "dofus emulator", "dofus source", "transformice bot",
    "transformice source", "transformice server", "t4game", "tigrou",
]

def gh_search(s, q, page):
    r = s.get("https://api.github.com/search/repositories",
              params={"q": q, "per_page": 100, "page": page, "sort": "updated"}, timeout=30)
    if r.status_code in (403, 429):
        try:
            reset = int(r.headers.get("x-ratelimit-reset", 0)) - int(time.time()) + 2
        except Exception:
            reset = 65
        return "RATE", max(30, min(reset, 120))
    if r.status_code != 200:
        return None, 0
    items = r.json().get("items", [])
    return items, len(items)

def gitee_search(term):
    if not GITEE_TOKEN:
        return None
    s = requests.Session()
    s.headers.update({"User-Agent": "research/1.0"})
    try:
        r = s.get("https://gitee.com/api/v5/search/repositories",
                  params={"q": term, "per_page": 20, "sort": "last_commit_at",
                          "access_token": GITEE_TOKEN}, timeout=25)
        if r.status_code != 200:
            return None
        return r.json()
    except requests.RequestException:
        return None

def main():
    max_minutes = float(sys.argv[sys.argv.index("--max-minutes") + 1]) if "--max-minutes" in sys.argv else 90
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None
    t0 = time.time()
    state = json.loads(STATE.read_text()) if STATE.exists() else {"done_repos": []}
    done = set(state.get("done_repos", []))
    s = requests.Session()
    s.headers.update({"Authorization": f"Bearer {TOKEN}",
                      "Accept": "application/vnd.github+json",
                      "User-Agent": "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36",
                      "X-GitHub-Api-Version": "2022-11-28"})
    jobs = []
    for a, b in G_CN_PAIRS:
        jobs.append(("G", f"{a} {b}"))
    for q in G_CN_SOLO:
        jobs.append(("G", q))
    for q in R_RETRO_DEEP:
        jobs.append(("R", q))
    if only:
        jobs = [j for j in jobs if j[0] == only]
    total = 0
    print(f"{len(jobs)} sorgu kuyrukta, {len([k for k in state if k != 'done_repos'])} tamamlandi | gitee_token: {'VAR' if GITEE_TOKEN else 'YOK'}", flush=True)
    for blk, q in jobs:
        key = f"{blk}|{q}"
        if key in state:
            continue
        if (time.time() - t0) / 60 > max_minutes:
            print(f"SURE DOLDU — sira: {key}", flush=True)
            break
        got = 0
        for page in (1, 2, 3):
            items, n = gh_search(s, q, page)
            if items == "RATE":
                print(f"  ⏳ 403 bekle {n}s ({key[:28]})", flush=True)
                time.sleep(n)
                items, n = gh_search(s, q, page)
                if items == "RATE":
                    break
            if not items:
                break
            for it in items:
                rn = it.get("full_name")
                if not rn or rn in done:
                    continue
                done.add(rn)
                it["found_via"] = f"repo:{q}"
                it["block"] = blk
                with open(OUT, "a", encoding="utf-8") as f:
                    f.write(json.dumps(it, ensure_ascii=False) + "\n")
                got += 1
                total += 1
            if n < 100:
                break
        state[key] = got
        state["done_repos"] = list(done)
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        print(f"  ⚡ [{key}] → +{got} (toplam +{total})", flush=True)
    # gitee kismi: token varsa ekle (yoksa atla — kayit altina al)
    state["done_repos"] = list(done)
    STATE.write_text(json.dumps(state, ensure_ascii=False))
    print(f"K9 BITTI: +{total} depo, {len([k for k in state if k != 'done_repos'])} sorgu tamamlandi", flush=True)


if __name__ == "__main__":
    main()
