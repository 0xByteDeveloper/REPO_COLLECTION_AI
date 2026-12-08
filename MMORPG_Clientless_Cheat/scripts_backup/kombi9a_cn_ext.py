#!/usr/bin/env python3
# Kombi-9a (Session 23, ikinci dal): K9 G/R bloklarini genisleten YENI sorgular
#   GA: yeni CN oyun × CN hile ikilileri (K9 G'sinde olmayan oyunlar)
#   GP: packet/MITM/opcode jargon genisletmesi
#   GW: websocket/flash/tool genisletmesi (wpe, pro mitm, rpc sniffer)
# State: kombi9_state.json ile ayni (blok etiketi farkli: GA|, GP|, GW|)
import json, sys, time
from pathlib import Path
import requests

BASE = Path("/home/z/my-project")
STATE = BASE / "research/data/kombi9_state.json"
OUT = BASE / "research/data/github_raw/search_repos.jsonl"
TOKEN = (BASE / ".secrets/gh_token_new").read_text().strip()

GA_CN = [
    # yeni CN oyunlari (K9 G'sinde olmayan) x hile jargonu
    ("天涯明月刀", "外挂"), ("逆水寒", "外挂"), ("古剑奇谭ol", "外挂"),
    ("轩辕传奇", "辅助"), ("斗战神", "辅助"), ("名将三国", "辅助"),
    ("魔界2", "辅助"), ("武林外传", "外挂"), ("神武", "外挂"),
    ("自由幻想", "外挂"), ("逍遥传说", "外挂"), ("功夫世界", "外挂"),
    ("成吉思汗", "外挂"), ("梦幻诛仙", "外挂"), ("神鬼传奇", "外挂"),
    ("预言", "外挂"), ("梦幻国度", "外挂"), ("生肖传说", "外挂"),
    ("浪漫庄园", "外挂"), ("大明龙权", "外挂"), ("汉武大帝", "外挂"),
    ("佣兵天下", "外挂"), ("天之痕", "外挂"), ("梦幻武林", "外挂"),
    ("飘流幻境", "外挂"), ("石器时代", "外挂"), ("灵域", "外挂"),
    ("奇天", "外挂"), ("万王之王", "外挂"), ("千年", "外挂"),
    ("红月", "外挂"), ("倚天", "外挂"), ("美丽世界", "外挂"),
    ("使命", "外挂"), ("猎人mm", "外挂"), ("密传", "外挂"),
    ("海盗王", "外挂"), ("风云", "外挂"), ("机战", "外挂"),
    # CN "wai gua" transliterasyonu + pinyin cesitleri
    "waigua c++", "waigua source", "wg game", "tuoji bot", "tuoji game",
    "guaji game", "guaji bot", "da jin youxi", "dajin game",
]
GP_PACKET = [
    "wpe pro game", "wpe filters", "wpe custom filter", "packet filter game",
    "sendpacket game", "send packet bot", "packet crafting game",
    "packet forge game", "packet builder mmo", "packet replay attack",
    "opcode extractor", "opcode finder mmo", "opcode scan game",
    "header decrypt game", "packet decrypt game", "packet encrypt game",
    "packet parser mmo", "protocol reverse mmo", "protocol analysis game",
    "sniff bot mmo", "mitm proxy game", "game mitm tool",
    "rpc sniffer", "rpcap game", "raw socket bot",
    "tcp proxy bot", "udp bot game", "ssl strip game",
]
GW_TOOLS = [
    "flash decompiler", "swf decompiler", "as3 decompiler",
    "jmp flash", "swf alchemy", "avm2 hack", "avm2 bot",
    "abc patch", "abc hack swf", "haxe game bot",
    "openfl bot", "starling bot", "away3d bot",
    "pixi js bot", "phaser bot", "phaser cheat",
    "cocos cheat", "cocos2d hack", "unity browser hack",
    "webgl cheat", "webgl esp", "webgl radar",
    "tampermonkey game", "userscript game", "greasemonkey game",
    "greasyfork game", "userscript mmo", "tampermonkey mmo",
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

def main():
    max_minutes = float(sys.argv[sys.argv.index("--max-minutes") + 1]) if "--max-minutes" in sys.argv else 70
    t0 = time.time()
    state = json.loads(STATE.read_text()) if STATE.exists() else {"done_repos": []}
    done = set(state.get("done_repos", []))
    s = requests.Session()
    s.headers.update({"Authorization": f"Bearer {TOKEN}",
                      "Accept": "application/vnd.github+json",
                      "User-Agent": "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36",
                      "X-GitHub-Api-Version": "2022-11-28"})
    jobs = []
    for a, b in GA_CN[:36]:  # ikililer
        jobs.append(("GA", f"{a} {b}"))
    for q in GA_CN[36:]:     # pinyin solo
        jobs.append(("GA", q))
    for q in GP_PACKET:
        jobs.append(("GP", q))
    for q in GW_TOOLS:
        jobs.append(("GW", q))
    total = 0
    print(f"{len(jobs)} sorgu kuyrukta, {len([k for k in state if k != 'done_repos'])} tamamlandi", flush=True)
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
    state["done_repos"] = list(done)
    STATE.write_text(json.dumps(state, ensure_ascii=False))
    print(f"K9A BITTI: +{total} depo", flush=True)


if __name__ == "__main__":
    main()
