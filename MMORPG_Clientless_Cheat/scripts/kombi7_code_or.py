#!/usr/bin/env python3
# Kombi-7: tek-terim CODE motoru (OR desteklenmedigi icin v2)
# State: kombi7_state.json {done_repos: [...], terim: count}
# Cikti: github_raw/search_repos.jsonl (append, repo kartlari code_evidence ile)
import json, sys, time
from pathlib import Path
import requests

BASE = Path("/home/z/my-project")
STATE = BASE / "research/data/kombi7_state.json"
OUT = BASE / "research/data/github_raw/search_repos.jsonl"
TOKEN = (BASE / ".secrets/gh_token_new").read_text().strip()

TERMS = [
    # --- mevcut kuyruktan devam (CN tek-terim) ---
    "外挂", "挂机", "脱机", "透视", "自瞄", "秒杀", "无敌", "加速",
    "破解", "游戏脚本", "修改器", "辅助", "刷金", "打金", "脱机挂",
    # CN ikililer (oyun + hile)
    "梦幻 挂机", "问道 挂机", "传奇 挂机", "大话 挂机", "诛仙 挂机",
    "天龙 挂机", "诛仙 外挂", "天龙 外挂", "梦幻 外挂", "冒险岛 挂机",
    "龙之谷 外挂", "魔域 外挂", "征途 外挂", "逆水寒 辅助", "剑网3 辅助",
    # KR
    "자동사냥", "게임핵", "지멕", "메이플 매크로", "리니지 매크로",
    "검은사막 매크로", "서든어택 핵", "로스트아크 매크로", "지멕 다운로드",
    # JP
    "チートツール", "オートハンティング", "FF チート", "メイプル チート",
    "ラグナロク チート", "アラド チート", "マビノギ チート",
    # RU
    "чит для", "бот для", "чит на", "бот на", "качать чит",
    "накрутка", "читы для", "боты для",
    # VI
    "tool auto", "hack game", "auto farm", "hack đồ", "tool hack",
    # TR
    "koxp", "knight online koxp", "metin2 hile", "metin2 bot",
    # === DUPE / EXPLOIT / BUG / GLITCH (oturum 17 talimati) ===
    # EN
    "dupe", "item dupe", "gold dupe", "dupe exploit", "bug abuse",
    "game exploit", "mmo exploit", "duplication glitch", "glitch mmo",
    "infinite gold", "money glitch game", "xp glitch",
    # CN
    "漏洞利用", "无限刷", "复制 bug", "刷金 漏洞", "刷钱",
    "游戏漏洞", "无限金币",
    # KR
    "버그 악용", "아이템 복사", "골드 복사", "게임 버그", "복사 버그",
    # JP
    "バグ 利用", "アイテム 複製", "増殖 バグ", "ゲーム バグ", "無限 金",
    # RU
    "дюп", "дюп предметов", "багоюз", "чит эксплойт", "баг игра",
    "бесконечное золото",
    # VI
    "bug game", "dupe đồ", "lợi dụng bug", "dup đồ",
    # TR
    "dupe hilesi", "item kopyalama", "hata sömürüsü", "sonsuz para",
    # === RCE (oturum 18 talimati) ===
    "rce", "rce exploit", "rce poc", "remote code execution",
    "game rce", "rce server", "rce cve", "server exploit",
    "exploit poc", "0day poc", "cve poc", "game server exploit",
    "远程代码执行", "远程执行", "удаленное выполнение",
    # === EN teknik (dil filtreli) ===
    "clientless language:cpp", "clientless language:csharp", "clientless language:python",
    "packet bot language:cpp", "opcode dump", "hackshield bypass", "xigncode bypass",
    "mmo bot language:go", "mmo bot language:rust", "farmbot language:python",
    "gold farm bot", "aimbot language:cpp", "wallhack language:cpp",
    "dupe exploit", "packet editor mmo", "opcode hunter", "socket bot mmo",
    "bot engine mmo", "game emulator language:cpp", "server emulator mmo",
]

LANG_FILTERS = ["", " language:cpp", " language:csharp", " language:python", " language:go"]


def main():
    max_minutes = float(sys.argv[sys.argv.index("--max-minutes") + 1]) if "--max-minutes" in sys.argv else 90
    t0 = time.time()
    state = json.loads(STATE.read_text()) if STATE.exists() else {"done_repos": []}
    done = set(state.get("done_repos", []))
    s = requests.Session()
    s.headers.update({"Authorization": f"Bearer {TOKEN}",
                      "Accept": "application/vnd.github+json",
                      "User-Agent": "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36",
                      "X-GitHub-Api-Version": "2022-11-28"})
    total = 0
    # is kuyrugu: tek kelimelik ASCII terimlere dil filtreleri, dilli/ikili terimler filtresiz
    jobs = []
    for t in TERMS:
        if any(ord(c) > 0x2E80 for c in t) or " " in t:
            jobs.append((t, t))
        else:
            for lf in LANG_FILTERS:
                jobs.append((t + lf, t + lf))
    print(f"{len(jobs)} code sorgusu kuyrukta, {len([k for k in state if k != 'done_repos'])} tamamlandi", flush=True)
    for q, key in jobs:
        if key in state:
            continue
        if (time.time() - t0) / 60 > max_minutes:
            print(f"CODE SURE DOLDU — sira: {key}", flush=True)
            break
        got = 0
        for page in (1, 2, 3):  # 300 hit/kullanici
            r = None
            for attempt in range(4):
                r = s.get("https://api.github.com/search/code",
                          params={"q": q, "per_page": 100, "page": page}, timeout=30)
                if r.status_code in (403, 429):
                    try:
                        reset = int(r.headers.get("x-ratelimit-reset", 0)) - int(time.time()) + 2
                    except Exception:
                        reset = 65
                    print(f"  ⏳ 403 bekle {min(reset,120)}s ({key[:20]})", flush=True)
                    time.sleep(max(30, min(reset, 120)))
                    continue
                break
            if not r or r.status_code != 200:
                break
            items = r.json().get("items", [])
            if not items:
                break
            new_repos = []
            for it in items:
                rn = it.get("repository", {}).get("full_name")
                if rn and rn not in done:
                    new_repos.append(rn)
                    done.add(rn)
            # core API ile depo kartlari (kayit zenginligi)
            for rn in new_repos[:60]:
                if (time.time() - t0) / 60 > max_minutes:
                    break
                rr = s.get(f"https://api.github.com/repos/{rn}", timeout=30)
                if rr.status_code == 403:
                    try:
                        reset = int(rr.headers.get("x-ratelimit-reset", 0)) - int(time.time()) + 2
                    except Exception:
                        reset = 60
                    time.sleep(max(30, min(reset, 180)))
                    rr = s.get(f"https://api.github.com/repos/{rn}", timeout=30)
                if rr.status_code != 200:
                    continue
                card = rr.json()
                card["code_evidence"] = q  # hangi CODE sorgusu buldu
                card["found_via"] = f"code:{q}"
                with open(OUT, "a", encoding="utf-8") as f:
                    f.write(json.dumps(card, ensure_ascii=False) + "\n")
                got += 1
                total += 1
            if len(items) < 100:
                break
        state[key] = got
        state["done_repos"] = list(done)
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        print(f"  ⚡ CODE [{key}] → +{got} depo (toplam +{total})", flush=True)
    state["done_repos"] = list(done)
    STATE.write_text(json.dumps(state, ensure_ascii=False))
    print(f"K7 BITTI: +{total} depo, {len([k for k in state if k != 'done_repos'])} sorgu tamamlandi", flush=True)


if __name__ == "__main__":
    main()
