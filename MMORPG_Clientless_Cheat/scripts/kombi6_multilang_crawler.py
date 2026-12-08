#!/usr/bin/env python3
# Kombi-6: cok dilli oyun+hile crawler (Faz A: terim*bant, Faz B: oyun adlari, Faz C: ikililer, Faz D: CODE, Faz E: Bati MMO'lari)
# State: kombi6_state.json {done_repos:[...], "terim|s0..1|sorgu": count}
import json, sys, time
from pathlib import Path
import requests

BASE = Path("/home/z/my-project")
STATE = BASE / "research/data/kombi6_state.json"
OUT = BASE / "research/data/github_raw/search_repos.jsonl"
TOKEN = (BASE / ".secrets/gh_token_new").read_text().strip()

CHEAT_TERMS = [
    # EN evrensel
    "game hack", "game cheat", "mmo bot", "mmo hack", "mmo cheat",
    "mmo exploit", "game bot", "game exploit", "game dupe", "mmo dupe",
    # CN: 外挂=hile, 挂机=AFK bot, 脱机=clientless, 辅助=assist, 刷=farm
    "外挂", "挂机", "辅助", "脱机", "刷金", "打金", "封包",
    # KR: 매크로=macro, 지멕=ziac macro?, 핵=hack, 자동사냥=auto hunt
    "매크로", "지멕", "핵", "자동사냥",
    # JP: チート=cheat, 無限=infinite, 自動=auto
    "チート", "自動狩り", "無限",
    # RU: чит=cheat, бот=bot, баг=bug, дюп=dupe
    "чит", "бот", "баг", "дюп",
    # VI: hack/auto/tool
    "hack đồ", "tool auto", "auto farm",
    # TR
    "koxp", "hile", "çoklu istemci",
    # EN evrensel farm
    "gold farm", "farmbot", "farm bot",
]
STAR_BANDS = ["0..1", "2..9", "10..49", "50..199", "200..799", "800..100000"]

# ---- Faz B: bolgesel oyun adlari (kendi basina, tam sayfalama) ----
REGION_GAMES = [
    # KR MMO'lari (hangul)
    "메이플스토리", "메이플M", "리니지", "리니지M", "리니지W", "검은사막",
    "로스트아크", "서든어택", "라테일", "블레이드앤소울", "아이온",
    "나이트크로우", "오딘", "히트2", "천애명월도", "거상", "물약",
    # CN MMO'lari (hanzi)
    "梦幻西游", "大话西游", "问道", "诛仙", "完美世界", "剑网3", "天龙八部",
    "征途", "热血传奇", "传世", "天涯明月刀", "逆水寒", "魔域",
    "地下城与勇士", "龙之谷", "冒险岛", "QQ飞车", "梦幻诛仙", "倩女幽魂",
    "神武", "洛奇英雄传", "剑灵", "石器时代", "仙境传说",
    # JP MMO'lari
    "ラグナロク", "ファンタジーアース", "ドラゴンネスト", "アラド戦記",
    "幻想神域", "トリックスター", "ファンタシースター", "ドラゴンクエストX",
    "マビノギ", "メイプルストーリー",
    # RU MMO'lari
    "аллоды", "идеальный мир", "lineage ru", "rfонлайн", "драконы",
    # VI MMO'lari
    "võ lâm", "ngọc rồng", "cửu long", "kiếm thế", "kiếm tiên", "zumba",
    # TR + global (ozel istek)
    "knight online", "metin2", "silkroad", "cabal", "flyff", "rappelz",
    "last chaos", "4story", "runes of magic", "mu online", "kal online",
    # ---- Faz E: Bati MMO bot sahnesi (oturum 18, "evrende daha cok oyun") ----
    "runescape", "osrs", "oldschool runescape", "wow", "world of warcraft",
    "ffxiv", "ff14", "final fantasy xiv", "eso", "elder scrolls online",
    "guild wars 2", "gw2", "albion online", "black desert", "new world",
    "path of exile", "poe", "tera", "archeage", "tree of savior",
    "revelation online", "ultima online", "everquest", "daoc",
    "camelot unchained", "tibia", "dofus", "wakfu", "trove",
    "maplestory", "maplestory 2", "star wars galaxies", "swgemu",
    "atlantica", "aura kingdom", "echo of soul", "soulworker",
    "elsword", "grand chase", "closers", "kritika", "vindictus",
    "dragon nest", "rust game", "habbo", "club penguin",
    "old school bot", "dreambot", "runemate", "tribot", "epicbot",
    "honorbuddy", "buddy bot", "lazy macros wow", "weakauras",
    "tera toolbox", "tera proxy", "ffxiv bot", "rebornbuddy",
    "mmominion", "eso bot", "gw2 bot", "albion bot", "albion radar",
    "poe bot", "new world bot", "showeq", "macroquest", "injection uo",
    "easyuo", "razor uo",
    # ---- Faz E2: daha fazla KR ----
    "마영전", "사이퍼즈", "엘소드", "그랜드체이스", "카트라이더",
    "아스가르드", "바람의나라", "어둠의전설", "리니지2M", "아덴",
    # ---- Faz E3: daha fazla CN ----
    "九阴真经", "笑傲江湖", "天下3", "天谕", "大唐无双", "蜀门",
    "武林外传", "神魔大陆", "龙武", "剑侠世界", "倩女", "泡泡堂",
    "时空猎人", "镇魔曲", "雪鹰领主", "完美世界国际版", "诛仙3",
    "御龙在天", "轩辕传奇", "斗战神", "火影忍者ol", "梦想世界",
    # ---- Faz E4: daha fazla JP ----
    "ff14 チート", "ログレス", "幻想神域", "ドラゴンクエスト", "モンハン",
    "ラテール", "ベルアイル", "エミルクロニクル", "ルナルサーガ",
    "信長の野望online", "大航海時代", "ファンタジーシルヴァリア",
    # ---- Faz E5: RU + SEA daha fazla ----
    "арейна", "джаггернаут", "королевство", "спарта", "демоны",
    "point blank", "crossfire", "special force", "lost saga", "blast",
]

# ---- Faz C: oyun+hile AND ciftleri (yuksek isabet) ----
PAIRS = [
    ("梦幻西游", "外挂"), ("梦幻西游", "辅助"), ("大话西游", "外挂"),
    ("问道", "外挂"), ("诛仙", "外挂"), ("剑网3", "辅助"), ("天龙八部", "辅助"),
    ("征途", "外挂"), ("热血传奇", "外挂"), ("传奇", "脱机"), ("传奇", "打金"),
    ("地下城与勇士", "外挂"), ("冒险岛", "外挂"), ("龙之谷", "外挂"),
    ("梦幻诛仙", "辅助"), ("魔域", "外挂"), ("逆水寒", "辅助"),
    ("리니지", "매크로"), ("메이플스토리", "핵"), ("검은사막", "매크로"),
    ("로스트아크", "매크로"), ("메이플", "지멕"), ("서든어택", "핵"),
    ("ラグナロク", "チート"), ("メイプルストーリー", "チート"),
    ("アラド戦記", "チート"), ("マビノギ", "チート"),
    ("аллоды", "чит"), ("идеальный мир", "чит"), ("lineage", "чит"),
    ("võ lâm", "hack"), ("ngọc rồng", "hack"), ("kiếm thế", "auto"),
    ("knight online", "koxp"), ("metin2", "hack"), ("metin2", "bot"),
    ("silkroad", "bot"), ("cabal", "bot"), ("flyff", "bot"),
    ("mu online", "bot"), ("perfect world", "bot"), ("dofus", "bot"),
    ("tibia", "bot"), ("wow", "clientless"),
]

# ---- Faz D: CODE arama imzalari ----
CODE_SIGS = [
    "koxp language:cpp", "koxp language:csharp",
    "脱机游戏", "外挂开发", "封包分析",
    "자동사냥 language:python", "게임핵",
    "チートツール", " чит для ",
    "clientless language:cpp", "packet bot language:cpp",
    "opcode dump language:cpp", "hackshield bypass",
    "xigncode bypass", "themida bypass game",
    "farmbot language:python", "mmo bot language:go",
    "mmo bot language:rust", "game hack language:cpp",
    "aimbot yolo language:python", "dupe exploit game",
    "packet editor game language:cpp", "injector dll game language:cpp",
]

SLEEP_SEARCH = 2.4
SLEEP_CODE = 6.5  # code search: 10/dk secondary limit


def search_repos(s, q, label, t0, max_minutes, star_band=None):
    """repo arama + kart yazimi. star_band: 'stars:0..1' gibi"""
    total = 0
    for attempt in range(5):
        r = s.get("https://api.github.com/search/repositories",
                  params={"q": q, "per_page": 1}, timeout=30)
        if r.status_code in (403, 429):
            time.sleep(60)
            continue
        break
    if r.status_code != 200:
        return 0
    tc = min(r.json().get("total_count", 0), 1000)
    if tc == 0:
        return 0
    # sayfalama (10 sayfa x 100)
    seen_repos = []
    for page in range(1, 11):
        if (time.time() - t0) / 60 > max_minutes:
            break
        for attempt in range(4):
            r = s.get("https://api.github.com/search/repositories",
                      params={"q": q, "per_page": 100, "page": page}, timeout=30)
            if r.status_code in (403, 429):
                try:
                    reset = int(r.headers.get("x-ratelimit-reset", 0)) - int(time.time()) + 2
                except Exception:
                    reset = 65
                print(f"  ⏳ 403 bekle {min(reset,120)}s ({label[:25]})", flush=True)
                time.sleep(max(30, min(reset, 120)))
                continue
            break
        if r.status_code != 200:
            break
        items = r.json().get("items", [])
        if not items:
            break
        for it in items:
            seen_repos.append(it)
        time.sleep(SLEEP_SEARCH)
        if len(items) < 100:
            break
    # kartlari yaz (kart zaten search items'indan geliyor)
    with open(OUT, "a", encoding="utf-8") as f:
        for it in seen_repos:
            it["found_via"] = f"search:{label}"
            f.write(json.dumps(it, ensure_ascii=False) + "\n")
            total += 1
    return total


def code_search(s, q, label, t0, max_minutes, done):
    """CODE arama -> repo adlari -> core API kartlari"""
    got = 0
    for page in (1, 2, 3):
        if (time.time() - t0) / 60 > max_minutes:
            return got
        r = None
        for attempt in range(4):
            r = s.get("https://api.github.com/search/code",
                      params={"q": q, "per_page": 100, "page": page}, timeout=30)
            if r.status_code in (403, 429):
                try:
                    reset = int(r.headers.get("x-ratelimit-reset", 0)) - int(time.time()) + 2
                except Exception:
                    reset = 65
                print(f"  ⏳ 403 bekle {min(reset,120)}s ({label[:25]})", flush=True)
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
            card["code_evidence"] = q
            card["found_via"] = f"code:{label}"
            with open(OUT, "a", encoding="utf-8") as f:
                f.write(json.dumps(card, ensure_ascii=False) + "\n")
            got += 1
        if len(items) < 100:
            break
    return got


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
    grand = 0
    # ---- Faz B: oyun adlari tam sayfalama ----
    for g in REGION_GAMES:
        key = f"P:{g}"
        if key in state:
            continue
        if (time.time() - t0) / 60 > max_minutes:
            print(f"SURE DOLDU (Faz B) — sira: {g}", flush=True)
            break
        got = search_repos(s, g, g, t0, max_minutes)
        state[key] = got
        state["done_repos"] = list(done)
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        grand += got
        print(f"  ✓ [P:{g}] → {got} ({grand})", flush=True)
        time.sleep(SLEEP_SEARCH)
    # ---- Faz C: ikililer ----
    for a, b in PAIRS:
        key = f"C:{a}+{b}"
        if key in state:
            continue
        if (time.time() - t0) / 75 > max_minutes:
            break
        got = search_repos(s, f"{a} {b}", f"{a}+{b}", t0, max_minutes)
        state[key] = got
        state["done_repos"] = list(done)
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        grand += got
        print(f"  ✓ [C:{a}+{b}] → {got} ({grand})", flush=True)
        time.sleep(SLEEP_SEARCH)
    # ---- Faz D: CODE imzalari ----
    for sig in CODE_SIGS:
        key = f"D:{sig}"
        if key in state:
            continue
        if (time.time() - t0) / 60 > max_minutes:
            break
        got = code_search(s, sig, sig, t0, max_minutes, done)
        state[key] = got
        state["done_repos"] = list(done)
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        grand += got
        print(f"  ⚡ [D:{sig}] → {got} ({grand})", flush=True)
        time.sleep(SLEEP_CODE)
    # ---- Faz A: terim * bant matrisi (en son, en pahali) ----
    for t in CHEAT_TERMS:
        for band in STAR_BANDS:
            key = f"{t}|s{band}|{t} stars:{band} fork:false"
            if key in state:
                continue
            if (time.time() - t0) / 60 > max_minutes:
                print(f"SURE DOLDU (Faz A) — sira: {t} {band}", flush=True)
                break
            q = f"{t} stars:{band} fork:false"
            got = search_repos(s, q, t, t0, max_minutes)
            state[key] = got
            state["done_repos"] = list(done)
            STATE.write_text(json.dumps(state, ensure_ascii=False))
            grand += got
            print(f"  ✓ [{t} s{band}] → {got} ({grand})", flush=True)
            time.sleep(SLEEP_SEARCH)
    state["done_repos"] = list(done)
    STATE.write_text(json.dumps(state, ensure_ascii=False))
    print(f"K6 BITTI: +{grand} kayit, done={len([k for k in state if k != 'done_repos'])}", flush=True)


if __name__ == "__main__":
    main()
