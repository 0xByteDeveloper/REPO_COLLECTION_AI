#!/usr/bin/env python3
# Kombi-8 (Session 22): web/browser MMORPG + Metin2-ailesi RCE/dupe + 8 yeni dil + PC teknik
# Bloklar: W (web/browser), M (metin2-ailesi dupe/rce), X (yeni diller), P (PC teknik)
# State: kombi8_state.json {done_repos:[...], "W|sorgu": count}
import json, sys, time
from pathlib import Path
import requests

BASE = Path("/home/z/my-project")
STATE = BASE / "research/data/kombi8_state.json"
OUT = BASE / "research/data/github_raw/search_repos.jsonl"
TOKEN = (BASE / ".secrets/gh_token_new").read_text().strip()

# ---- Blok W: web/browser MMORPG platformlari (SWF, AS3, HTML5, JS, Java) ----
W_WEB = [
    # SWF / Flash / AS3
    "swf hack", "swf cheat", "swf edit", "swf exploit", "flash game hack",
    "flash game cheat", "actionscript mmo", "actionscript game hack",
    "as3 bot", "as3 cheat", "as3 hack", "flash mmorpg", "flash mmo",
    "swf packet", "flash socket", "as3 socket", "flash game server",
    # HTML5 / JS / canvas
    "html5 mmorpg", "html5 mmo", "html5 game hack", "html5 game cheat",
    "javascript mmo bot", "js game hack", "node mmo server",
    "canvas game cheat", "browser game hack", "browser game cheat",
    "browser mmorpg", "browser mmo", "web mmo bot", "webgl game hack",
    "websocket mmo", "websocket bot", "websocket game hack",
    # Java tabanli (client java + server java)
    "java mmorpg", "java mmo", "java game server", "java mmo server",
    "java game hack", "applet game", "java bot mmo",
    # platform-retro ekosistemleri
    "habbo retro", "habbo emulator", "habbo hotel", "retro habbo",
    "transformice", "dofus retro", "club penguin", "penguin island",
    "cp private server", "cp rewritten", "club penguin rewritten",
    "panfu", "mazey", "xat bots", "omegle bots",
]

# ---- Blok M: Metin2-ailesi dupe/rce (core files + packer/lua imzalari) ----
M_METIN = [
    # oyun adi + dupe/rce kombinasyonlari
    "metin2 dupe", "metin2 rce", "metin2 exploit", "metin2 hack",
    "metin2 cheat", "metin2 macro", "metin2 packet", "metin2 root",
    "flyff dupe", "flyff exploit", "flyff rce", "flyff hack",
    "silkroad dupe", "silkroad exploit", "silkroad rce", "silkroad hack",
    "cabal dupe", "cabal exploit", "cabal rce", "cabal hack",
    "mu online dupe", "mu online exploit", "mu online rce",
    "knight online dupe", "knight online exploit", "knight online rce",
    "lineage dupe", "lineage exploit", "lineage rce",
    "perfect world dupe", "perfect world exploit", "perfect world rce",
    "kal online dupe", "kal exploit", "4story dupe", "4story exploit",
    "last chaos exploit", "metin2 pack", "metin2 source", "metin2 core",
    "metin2 sf", "mt2 source", "mt2 files", "sf source",
    "root server files", "root files game", "files root metin2",
    # packer/lua/vhost imzalari (priv-server dunyasinin olmazsa olmazi)
    "hackshield root", "hackshield game", "sf packer", "packer root",
    "mt2 packer", "lua hack game", "vhost game", "vhost mmo",
]

# ---- Blok X: 8 yeni dil (TH, AR, ID, ES, PT, PL, DE, FR) ----
X_NEWLANG = [
    # TH Tayland dili
    "บอท เกม", "แฮ็ก เกม", "มาโคร เกม", "บอท เกมออนไลน์", "โปรแกรม บอท",
    "โกง เกม", "มิว ออนไลน์ บอท", "แร็ค บอท",
    # AR Arapca
    "هاك لعبة", "هاك ألعاب", "بوت لعبة", "غش لعبة", "برنامج هاك",
    "خدع الألعاب", "شفرات الألعاب", "سيرفر خاص",
    # ID Endonezce
    "bot game", "cheat game", "hack game online", "auto hunting",
    "cheat engine", "top up bug", "npc hack", "script auto",
    # ES Ispanyolca
    "hack de juegos", "bot para juego", "trampa juego", "cheat mmorpg",
    "hack mmorpg", "bug de juego", "servidor privado mmorpg",
    # PT Portekizce
    "hack de jogo", "bot para jogo", "cheat mmorpg pt", "hack online jogo",
    "servidor privado brasileiro", "bug de jogo", "trapaça jogo",
    # PL Lehce
    "bot do gry", "hack do gry", "czity do gry", "program do botów",
    "własny serwer gry", "prywatny serwer gry",
    # DE Almanca
    "game hack german", "bot für spiel", "hack für spiel", "cheat engine spiel",
    "privat server spiel", "mmorpg bot deutsch",
    # FR Fransizca
    "bot de jeu", "hack de jeu", "cheat mmorpg français", "serveur privé jeu",
    "duplication d'objet", "bug de jeu", "triche jeu",
]

# ---- Blok P: PC teknik (cheat engine, memory edit, packet) ----
P_PC = [
    "cheat engine table mmo", "ct file mmo", "cheat engine mmorpg",
    "pointer scan game", "memory editor game", "mem write mmo",
    "dll inject game", "injector game", "pattern scan game",
    "opcode dump mmo", "packet editor mmo", "packet tool game",
    "multi box mmo", "multibox mmo", "macro recorder game",
    "auto clicker mmo", "autoit game", "autohotkey mmo",
    "speed hack game", "teleport hack mmo", "noclip mmo", "fly hack mmo",
    "esp mmo", "radar hack mmo", "map hack mmo", "maphack game",
    "stat edit game", "gold hack game", "coin hack game",
    "item hack mmo", "level hack game", "exp hack game", "exp bot mmo",
    "grind bot mmo", "gather bot mmo", "fishing bot mmo", "craft bot mmo",
    "rotation bot wow", "heal bot mmo", "tank bot mmo", "dps rotation bot",
    "queue bot game", "login bot game", "account checker game",
    "credential stuffer game", "combo list game", "crack game account",
]

# kuyrugu olustur: (blok, sorgu, key)
def build_jobs():
    jobs = []
    for q in W_WEB:   jobs.append(("W", q))
    for q in M_METIN: jobs.append(("M", q))
    for q in X_NEWLANG: jobs.append(("X", q))
    for q in P_PC:    jobs.append(("P", q))
    return jobs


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
    jobs = build_jobs()
    if only:
        jobs = [j for j in jobs if j[0] == only]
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
        for page in (1, 2, 3):  # 300 hit/kullanici
            r = None
            for attempt in range(4):
                r = s.get("https://api.github.com/search/repositories",
                          params={"q": q, "per_page": 100, "page": page,
                                  "sort": "updated"}, timeout=30)
                if r.status_code in (403, 429):
                    try:
                        reset = int(r.headers.get("x-ratelimit-reset", 0)) - int(time.time()) + 2
                    except Exception:
                        reset = 65
                    print(f"  ⏳ 403 bekle {min(reset,120)}s ({key[:30]})", flush=True)
                    time.sleep(max(30, min(reset, 120)))
                    continue
                break
            if not r or r.status_code != 200:
                break
            items = r.json().get("items", [])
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
            if len(items) < 100:
                break
        state[key] = got
        state["done_repos"] = list(done)
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        print(f"  ⚡ [{key}] → +{got} (toplam +{total})", flush=True)
    state["done_repos"] = list(done)
    STATE.write_text(json.dumps(state, ensure_ascii=False))
    print(f"K8 BITTI: +{total} depo, {len([k for k in state if k != 'done_repos'])} sorgu tamamlandi", flush=True)


if __name__ == "__main__":
    main()
