#!/usr/bin/env python3
"""Analiz motoru: ham arama sonuclarini isle -> filtrele -> skorla -> catalog.json uret.

Girdiler:
  research/data/github_raw/search_repos.jsonl   (GitHub repo aramalari)
  research/data/github_raw/search_code.jsonl    (GitHub kod aramalari)
  research/data/external_sources.jsonl          (GitLab/Codeberg/web)
Cikti:
  research/data/catalog.json   (skorlanmis, temizlenmis, oyun bazli katalog)
"""
import json
import math
import re
import time
from collections import defaultdict
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path("/home/z/my-project")
DATA = ROOT / "research" / "data"
GAMES_DB = DATA / "games_db.json"

# ---- gurultu filtreleri -----------------------------------------------------
NOISE_PATTERNS = [
    (r"data[- ]?lineage|sql.?lineage|lineage.*(data|pipeline|observability)", "lineage"),
    (r"(data lineage|dbt|airflow|lineage graph)", "lineage"),
    (r"conquer.*(world|fear|algorithm|leetcode|interview)", "conquer-genel"),
    (r"(perfect world|new world|lost ark|black desert|bless online|aura kingdom|grand fantasia|eden eternal|forsaken world|jade dynasty|ether saga|battle of the immortals|moonlight sculptor|spiral knights|echo of soul|risk your life|priston tale|dragon nest|last chaos|allods|rappelz|4story|kal online|shaiya|cabal|aion|flyff|metin|silkroad|knight online|tera|archeage|vindictus|wildstar|ragnarok|tibia|dofus|wakfu|runescape|maplestory|flyff|habbo|club penguin|trove|rohan|aika|rift|eve|9dragons|eudemons|anarchy|city of heroes|dark age|daoc|pso|phantasy|final fantasy|elder scrolls|guild wars|path of exile|albion|star wars|everquest|ultima|conquer|diablo|world of warcraft|\bwow\b|mu online|muonline|lineage)", None),  # placeholder, asagida oyuncu-atribasyonu ile kullnilir
]

# Bir repoyu GURULTU yapan desenler (oyunla ilgisiz)
HARD_NOISE = re.compile(
    r"data.?lineage|sql.?lineage|lineage.{0,30}(data|pipeline|observability|dbt|airflow|etl)"
    r"|leetcode|algorithm|interview|conquer.{0,15}(sorting|leetcode|algorithm)"
    r"|\bbook\b|\bnovel\b|\bfanfic|course|tutorial[- ]only"
    r"|minecraft.*(skin|texture|map download)"
    r"|lineageos|lineage.?os|lineage ?android"
    # MMORPG olmayan / ilgisiz buyuk projeler (genel sorgu gurultusu)
    r"|command.?(and|&).?conquer|openra|westwood|red.?alert|tiberian"
    # CJK sorgu sizmalari: cok populer genel depolar cince README tasiyor
    r"|x86-bare-metal|public-apis|awesome-(open-source-)?games|funnlp|chinese-?dictionary|learn-?chinese|awesome-?chinese"
    # bot-plugin / genel framework / hava sozlugu gibi ilgisiz populer depolar
    r"|zerobot-?plugin|wttr\.in|awesome-?ddd|eqgrp|understand-?anything|awesome-?mcp"
    r"|/bgfx|bkaradzic"
    r"|dubinc|dub\.link|dplayer|junegunn|fzf$|/fzf"
    r"|apache/burr"
    r"|dogecoin|firefly-?iii"
    r"|pterm/pterm|dots-hyprland"
    r"|learning-zone|rust-bindgen|graphql-spec|graphql/graphql"
    r"|cirosantilli/cirosantilli|awesome-lua|awesome-ai-3d|native-vpn|ros_car|esp8266|syncwatch|lic-proxy"
    r"|aionui|awesome-free-llm|lua-nginx-module|openresty"
    r"|vaixlns|awesome-ai-agents"
    r"|llms-txt-hub|hyperdns|elyon-bot|fm1-custom-fw"
    r"|cheatsandtricks|awesome-jsgames|satoru|hen-cheats|ppsafilter|colecolds|gameplay-frontend|dc-game-strength"
    r"|dlss5oneclick|awesome-bootkits|offensivereading|pspcsdkemulator"
    r"|world-of-warcraft$|world-of-warcraft-e|bothax-mcp"
    r"|openclaw-news|gears-of-aion|free-llm|made-in-belgium|awesome-ai-pulse|freeairouter|all-ai-provider"
    r"warhammer-40k-trainer|space-marine-2|poe2-cheats|poe-2-trainer|path-of-exile-2-trainer|roblox-exploit-2026|minecraf-t-java-unfixed"
    r"ai-game-devtools|controllable-t2i|awesome-gamedev$|awesome-java$|autonomous-agents$|cinlan-douyin|feishu-kb-bot|pricepulse|blok-dunya"
    r"uhub/awesome-|github-university|offensive-resources$|awesome-deepseek|github-emoji-icon|multichannel-rag"
    r"haskell/cabal$|metowolf/meting|bountyhound|enterprise-feishu-cs"
    r"|cenario-de-seguranca|packet-tracer-vpn|irctun|clientless-?ssl|vscheduler"
    r"|bouftou|dofus-?touch|uo-offline|awesome-flame|openspy|corkscrew"
    r"|zhenxun|nonebot|onebot|koishi"
    # genshin "ai" botlari - oyun istemcisi degil, chat botlari
    r"|genshin.{0,20}(chatbot|qq ?bot|onebot|nonebot|discord ?bot)"

    r"|whatsapp|telegram|\bdiscord\b|\bslack\b|\bwechat\b|\bmastodon\b|\btwitter\b"
    r"|counter.?strike|\bcs2\b|\bcsgo\b|\bvalorant\b|\bapex\b|\bfortnite\b|\bpubg\b"
    r"|\bdayz\b|\bterraria\b|\bstardew\b|\bfactorio\b|\brocket.?league\b|\bmoba\b"
    r"|\bchess\b|\bsudoku\b|\btetris\b|\bsnake game\b|\bpong\b|\bflappy\b"
    r"|osrs.{0,20}(osrs client|runelite)|runelite.{0,30}plugin pack"
    r"|\btrading\b|\bstock\b|\bcrypto\b|\bforex\b|\bethereum\b|solana|memecoin|airdrop"
    r"|iot|arduino|raspberry|home.?assistant|smart.?home"
    r"|marketing|seo|crm|invoice|e.?commerce|shopify", re.I)

# Genel ("*") sorgulardan gelen repolar icin MMORPG ilgililik kaniti zorunlu:
# oyun adi eslesmesi YOKSA en azindan guclu MMORPG terimi ve game-baglami gerekir.
MMORPG_EVIDENCE = re.compile(
    r"mmorpg|mmo\b|clientless|world of warcraft|\bwow\b(?!.*office)|metin|silkroad"
    r"|knight online|lineage|ragnarok|tibia|dofus|wakfu|maplestory|flyff|mu online"
    r"|cabal|aion|perfect world|conquer online|private server|server emulator"
    r"|game (bot|hack|cheat)|game.?bot|game.?hack|game.?cheat|packet bot|opcode"
    r"|openkore|kolbot|d2bs|rathena|hercules|trinitycore|mangos|otland|swgemu|eqemu"
    r"|game guard|xigncode|hackshield|anticheat|wpe|cheat engine", re.I)

# Guclu ilgililik anahtarlari (isim+aciklama+topic'lerde aranir)
STRONG_KW = {
    "clientless": 16, "packet bot": 14, "opcode": 10, "injector": 9,
    "anticheat": 9, "bypass": 9, "emulator": 11, "private server": 10,
    "server emulator": 11, "hack": 11, "cheat": 11, "bot": 12, "trainer": 8,
    "proxy": 8, "memory": 7, "reverse engineer": 8, "offset": 7,
    "exploit": 10, "farm": 6, "source": 5, "server files": 9, "dedicated server": 7,
    "packet": 9, "sniffer": 7, "dumper": 6, "hook": 7, "dll": 5, "autopot": 9,
    "fishbot": 10, "wallhack": 12, "aimbot": 12, "speedhack": 12, "esp": 8,
    "multihack": 13, "hacktool": 13,
    # wave5 sahne terimleri
    "elitepvpers": 8, "epvp": 8, "source leak": 9, "files source": 8,
    "mbot": 8, "phbot": 8, "sbot": 8, "farmbot": 10, "tool source": 7,
    # surum bazli server files (5. dalga)
    "40k source": 9, "1298": 8, "1351": 8, "1920": 8, "season 6": 6,
    "v15 source": 8, "v19 source": 8, "ep5 source": 9, "5017": 8, "5165": 8,
    "interlude": 6, "l2j": 8, "vsro": 10, "blackrogue": 10, "chumpy": 9,
    "rathena": 8, "hercules": 6, "v83": 6, "heavenms": 10, "otserv": 8,
    "tfs 1": 8, "1.29": 5, "cmangos": 10, "mobius": 8, "acis": 7,
    "nexusforever": 10, "core3": 5, "dawn of light": 10, "plus emulator": 9,
    "arcturus": 6, "cpps": 8, "newserv": 9, "servuo": 9, "evemu": 10,
}

LANG_OK = {"Python", "C#", "C++", "C", "Java", "JavaScript", "TypeScript", "Go", "Rust", "Ruby", "Perl", "PHP", "Lua", "Kotlin", "Visual Basic .NET", "VB.NET", "Delphi", "Pascal", "Assembly", "Zsh", "PowerShell", "CMake", "D", "Haskell", "Scala", "Elixir", "Vala"}


def now_ts():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def load_jsonl(p):
    out = []
    if Path(p).exists():
        for line in Path(p).read_text(encoding="utf-8").splitlines():
            try:
                out.append(json.loads(line))
            except Exception:
                pass
    return out


def days_since(dstr):
    if not dstr:
        return None
    try:
        dt = datetime.fromisoformat(dstr.replace("Z", "+00:00"))
        return (datetime.now(timezone.utc) - dt).days
    except Exception:
        return None


def text_of(r):
    parts = [r.get("full_name") or "", r.get("desc") or "", " ".join(r.get("topics") or []),
             (r.get("_readme") or "")[:600]]
    return " ".join(parts).lower()


# Cakisma riski yuksek kisaltmalar: sadece guclu baglam icinde oyun sayilir
AMBIGUOUS_ALIAS = {
    "wow": re.compile(r"warcraft|blizzard|azeroth|wow-?server|wowemu|world of warcraft", re.I),  # asagida WOW_CONTEXT ile saglamlastirilir
    "rift": re.compile(r"rift mmo|rift online|planes of telara|telara", re.I),
    "tera": re.compile(r"tera online|tera mmo|emod?t|tera-proxy|tera proxy|caali|pinkie", re.I),
    "cabal": re.compile(r"cabal.?(online|server|eu|br)|cabal.?(alz|hack|bot|cheat)", re.I),
    "poe": re.compile(r"path of exile|poe ?(trade|hud|bot|filter)|exileapi", re.I),
    "l2": re.compile(r"lineage|l2j|l2server|l2 ?(tower|bot|net)", re.I),
    "gw2": re.compile(r"guild ?wars|gw2 ?(bot|api|tex|radar)", re.I),
    "eso": re.compile(r"elder ?scrolls|\beso\b.*(addon|bot|memory|offset)", re.I),
    "mu": re.compile(r"mu ?online|muemu|mu ?server|igcn|season ?[0-9]|muonline|muserver|munique|zteam|webzen", re.I),
    "ro": re.compile(r"ragnarok|openkore|rathena|hercules|gravity", re.I),
    "ko": re.compile(r"knight ?online|\bko\b.*(1298|1351|1920|packet|clientless|server)", re.I),
    "sro": re.compile(r"silkroad|sro ?(bot|clientless|server)", re.I),
    "bdo": re.compile(r"black ?desert|bdo ?(bot|market|radar)", re.I),
    "nw": re.compile(r"new ?world.*(packet|minimap|bot|dumper)", re.I),
    "pso2": re.compile(r"phantasy ?star|pso2", re.I),
    "tosec|msx": None,
    # oturum-3 yeni oyunlarin kisalari
    "rf": re.compile(r"rf ?online|rfonline|rising ?force|rf ?(server|223|poa|eqg)", re.I),
    "tos": re.compile(r"tree ?of ?savior|tos ?(server|bot)", re.I),
    "dfo": re.compile(r"dungeon ?fighter|dfo ?(server|f)|dfof", re.I),
    "aoc": re.compile(r"age ?of ?conan|aoc ?(server|emu)", re.I),
    "war": re.compile(r"warhammer|return ?of ?reckoning|\bror\b ?server|age ?of ?reckoning", re.I),
    "gunz": re.compile(r"gunz", re.I),
    "gtps": re.compile(r"gtps|growtopia", re.I),
    "ttr": re.compile(r"toontown ?(rewritten|offline|source)|ttr", re.I),
    "mxo": re.compile(r"matrix ?online|mxoemu|mxo", re.I),
    "l1j": re.compile(r"lineage ?1|l1j|linlib", re.I),
    "acemu": re.compile(r"asheron|acemu", re.I),
    "rom": re.compile(r"runes ?of ?magic|rom ?server|frogster", re.I),
}


# topic aramasinda cakisan kisalar: topic:tera (Rust sablon motoru), topic:rift (Oculus Rift)
TOPIC_AMBIGUOUS_CHECK = {
    "TERA Online": re.compile(r"tera.?(online|proxy|emu)|emod|caali|pinkie|maiet", re.I),
    "RIFT": re.compile(r"rift.?(mmo|online)|telara|planes of telara|trion", re.I),
    "Aion": re.compile(r"aion.?(emu|server|lightning|core|bot|online)|aion.?lightning|\bal\b", re.I),
    "Cabal Online": re.compile(r"cabal.?(online|server|eu|br)|cabal.?(alz|hack|bot|cheat)", re.I),
    "Perfect World": re.compile(r"perfect.?(world).?(server|pw|1\.[345]|bot|source)|pw.?(server|emu)", re.I),
    "New World": re.compile(r"new.?world.?(packet|minimap|bot|dumper|game)|amazon.?game", re.I),
    "Lost Ark": re.compile(r"lost.?ark.?(packet|bot|source|emulator)", re.I),
    # Minecraft: sadece hack/cheat/utility-client repolari say (launcher/mod/shader degil)
    "Minecraft": re.compile(r"(hack|cheat|utility).?client|meteor|wurst|killaura|baritone"
                            r"|liquid.?bounce|future client|rushstack|injector|hacked"
                            r"|cheat.?mod|hack.?mod|movement.?cheat|xray|freecam", re.I),
    # Roblox: exploit/executor kaniti zorunlu
    "Roblox": re.compile(r"exploit|executor|script.?hub|unc.?environment|byfron|hydrogen"
                         r"|synapse|krnl|fluxus|delta.?executor|cheat.?engine", re.I),
}


# WOW baglam dogrulamasi: warcraft kelimesinin gectigi metinde oyun baglami sart
WOW_CONTEXT = re.compile(
    r"warcraft|wow-?server|wowemu|azerothcore|cmangos|mangos|trinitycore|skyfire"
    r"|wddg|odinms|arcemu|sunwell|warmane|firestorm|nostalrius|corecraft"
    r"|server|emulator|addon|bot|hack|cheat|client|packet|opcode|offset"
    r"|private server|暴雪|魔兽", re.I)


def game_matches(db, text):
    """Metindeki oyun isim/es adlarini bul (kisaltmalar baglam ile dogrulanir)."""
    found = []
    for g in db["games"]:
        matched = False
        for alias in [g["name"].lower()] + [a.lower() for a in g.get("aliases", [])]:
            if alias in AMBIGUOUS_ALIAS and AMBIGUOUS_ALIAS[alias] is not None:
                # kisaltma: sadece baglam deseni eslesirse oyun say
                if AMBIGUOUS_ALIAS[alias].search(text):
                    found.append(g["name"])
                    matched = True
                    break
                continue
            if len(alias) <= 4:
                if re.search(rf"\b{re.escape(alias)}\b", text):
                    found.append(g["name"])
                    matched = True
                    break
            elif alias in text:
                found.append(g["name"])
                matched = True
                break
        if matched:
            continue
        # topic:tera / topic:rift gibi cakisan topicler icin ek baglam dogrulamasi
        chk = TOPIC_AMBIGUOUS_CHECK.get(g["name"])
        if chk and not chk.search(text):
            found = [x for x in found if x != g["name"]]
    # WOW saglamlastirma: "warcraft" gecse bile oyun baglami olmadan WoW sayma
    # (tema/estetik esinlenmeleri: "warcraft-inspired theme" gibi)
    if "World of Warcraft" in found and not WOW_CONTEXT.search(text):
        found = [x for x in found if x != "World of Warcraft"]
    return found


def relevance_score(text, topics):
    s = 0
    hits = []
    for kw, pts in STRONG_KW.items():
        if kw in text:
            s += pts
            hits.append(kw)
    return min(s, 30), hits


def power_score(r, rel):
    stars = r.get("stars") or 0
    forks = r.get("forks") or 0
    size = r.get("size_kb") or 0
    d = days_since(r.get("pushed") or r.get("last_activity") or r.get("updated"))
    if d is None:
        fresh = 3
    elif d < 180:
        fresh = 15
    elif d < 365:
        fresh = 12
    elif d < 730:
        fresh = 8
    elif d < 1460:
        fresh = 4
    else:
        fresh = 1
    size_s = min(math.log10(size + 1) * 6, 15)
    lang = r.get("lang")
    lang_pen = 0 if lang in LANG_OK or lang is None else (-4 if lang in ("HTML", "CSS") else -2)
    score = (min(stars / 200, 25) + min(forks / 80, 15) + fresh + size_s + rel + lang_pen)
    # FORK CEZASI: fork = ayni hilenin kopyasi; ozgunluk (fork degil) daha degerli
    if r.get("is_fork"):
        score -= 8
    return max(0, min(100, round(score)))


def classify(score):
    if score >= 80: return "EFSANE"
    if score >= 60: return "GÜÇLÜ"
    if score >= 40: return "ORTA"
    if score >= 20: return "ZAYIF"
    return "GÜRÜLTÜ/İLGİSİZ"


def normalize_item(it):
    """Ham GitHub search item'ini katalog formatina cevir (desc/stars/forks/lang/pushed)."""
    if "desc" in it or "description" not in it:
        return it  # zaten normalize edilmis (web-kesif/restore kaydi)
    out = dict(it)
    out["desc"] = it.get("description")
    out["stars"] = it.get("stargazers_count") or 0
    out["forks"] = it.get("forks_count") or 0
    out["lang"] = it.get("language")
    out["size_kb"] = (it.get("size") or 0) // 1024
    out["is_fork"] = bool(it.get("fork"))
    out["fork_parent"] = (it.get("parent") or {}).get("full_name") if isinstance(it.get("parent"), dict) else (it.get("parent") if isinstance(it.get("parent"), str) else None)
    p = (it.get("pushed_at") or "")[:10]
    out["pushed"] = p or None
    out["updated"] = p or None
    out["archived"] = bool(it.get("archived"))
    return out


def main():
    db = json.loads(GAMES_DB.read_text())
    repos = {}

    # 1) GitHub repo aramalari
    for rec in load_jsonl(DATA / "github_raw" / "search_repos.jsonl"):
        for raw_it in rec.get("items", []):
            it = normalize_item(raw_it)
            fn = it.get("full_name")
            if not fn:
                continue
            if fn in repos:
                # oyun atribasyonunu zenginlestir
                if rec.get("game") and rec["game"] != "*":
                    repos[fn].setdefault("_games", set()).add(rec["game"])
                repos[fn].setdefault("_queries", set()).add(rec.get("q", ""))
                # ZENGIN KAYIT TERCİHİ: sonraki kayit daha doluysa (desc/stars) onu tut
                cur = repos[fn]
                if ((it.get("desc") or "").strip() and not (cur.get("desc") or "").strip()) \
                   or ((it.get("stars") or 0) > (cur.get("stars") or 0)) \
                   or (it.get("topics") and not cur.get("topics")):
                    new = dict(it)
                    new["_games"] = cur["_games"] | {rec["game"]} - {"*"}
                    new["_queries"] = cur["_queries"] | {rec.get("q", "")}
                    repos[fn] = new
            else:
                it["_games"] = {rec["game"]} - {"*"}
                it["_queries"] = {rec.get("q", "")}
                repos[fn] = it

    # 2) Kod aramasi isaretleri (hangi repolarda kod seviyesi kanit var)
    code_hits = defaultdict(set)  # full_name -> {game,...}
    for rec in load_jsonl(DATA / "github_raw" / "search_code.jsonl"):
        for it in rec.get("items", []):
            if it.get("full_name"):
                code_hits[it["full_name"]].add(rec.get("game") or "*")
    # 3) Harici kaynaklar
    external = load_jsonl(DATA / "external_sources.jsonl")

    # 3a-derin) EFSANE/GUCLU depolarin derin analiz verisi
    deep = {}
    for d in load_jsonl(DATA / "github_raw" / "deep_details.jsonl"):
        if d.get("repo") and not d.get("_gone"):
            deep[d["repo"]] = d

    # 3b) web-kesif: detaylari cekilmis, aramada kacirilan GitHub repolari
    for d in load_jsonl(DATA / "github_raw" / "repo_details.jsonl"):
        if d.get("_gone") or not d.get("full_name"):
            continue
        fn = d["full_name"]
        if fn in repos:
            continue
        repos[fn] = {
            "full_name": fn, "url": d.get("url") or f"https://github.com/{fn}",
            "desc": d.get("desc"), "stars": d.get("stars") or 0, "forks": d.get("forks") or 0,
            "watchers": 0, "lang": d.get("lang"), "topics": d.get("topics") or [],
            "created": d.get("created"), "pushed": d.get("pushed"), "updated": d.get("updated"),
            "archived": d.get("archived", False), "is_fork": False, "size_kb": d.get("size_kb") or 0,
            "_games": {d.get("web_game") or "*"} - {"*"}, "_queries": {"web-kesif"},
            "_web_found": True,
        }

    catalog = []
    noise_count = 0
    for fn, r in repos.items():
        text = text_of(r)
        # README kanitini eslestirmeye kat (deep analizden)
        if fn in deep and deep[fn].get("readme_head"):
            text = text + " " + (deep[fn]["readme_head"] or "")[:600]
        # gurultu filtresi
        if HARD_NOISE.search(text):
            noise_count += 1
            continue
        games = set(r.get("_games", set()))
        matched = game_matches(db, text)
        if matched:
            games |= set(matched)
        # SORGU ATRIBUTUSU GUVENLIK: metin/README kaniti yoksa;
        #  - stars>1500 depo: GitHub sorgulari bu buyuklukte alakasiz sonuc dondurur -> kanit sart
        #  - stars=0 (eksik veri) + sorgu oyunu: kaba filtre - MMORPG kaniti yoksa ele
        if games and not matched:
            stars_q = r.get("stars") or 0
            # istisna: topic'ler oyun kaniti tasirsa (topic:wow-server gibi) guven
            topic_game_evidence = any(
                ta in " ".join(r.get("topics") or []).lower()
                for ta in ("wow-server", "wowemu", "mu-online", "ragnarok", "tibia",
                           "ffxi", "lineage", "maplestory", "metin2", "silkroad",
                           "wow", "wotlk", "mop", "cataclysm", "tbc", "trinitycore",
                           "azerothcore", "mangos", "cmangos", "arcemu", "openmu",
                           "rathena", "hercules", "forgottenserver", "servuo"))
            if stars_q > 1500 and not topic_game_evidence:
                games = set()
            elif stars_q == 0 and not MMORPG_EVIDENCE.search(text) and not (r.get("desc") or "").strip():
                games = set()  # eksik veri + hicbir kanit yok
        # sorgu atribasyonunu cakisan oyunlar icin temizle (zola->TERA, aframe->RIFT gibi)
        for amb_game, chk in TOPIC_AMBIGUOUS_CHECK.items():
            if amb_game in games and not chk.search(text):
                games.discard(amb_game)
        if not games:
            # genel sorgudan gelen ve oyun eslesmeyen -> MMORPG kaniti zorunlu
            rel, hits = relevance_score(text, r.get("topics") or [])
            if rel < 18 or not MMORPG_EVIDENCE.search(text):
                noise_count += 1
                continue
            games = {"Genel / Çoklu Oyun"}
        rel, hits = relevance_score(text, r.get("topics") or [])
        # kod aramasi kaniti bonusu
        code_evidence = fn in code_hits
        score = power_score(r, rel)
        if code_evidence:
            score = min(100, score + 4)
        if r.get("archived"):
            score = max(0, score - 6)
        d = days_since(r.get("pushed") or r.get("updated"))
        catalog.append({
            "repo": fn,
            "url": r.get("url") or f"https://github.com/{fn}",
            "desc": (r.get("desc") or "").strip()[:250],
            "game": "; ".join(sorted(games)),
            "stars": r.get("stars") or 0,
            "forks": r.get("forks") or 0,
            "lang": r.get("lang"),
            "size_kb": r.get("size_kb") or 0,
            "is_fork": bool(r.get("is_fork")),
            "fork_parent": r.get("fork_parent"),
            "pushed": (r.get("pushed") or "")[:10],
            "days_old": d,
            "archived": bool(r.get("archived")),
            "topics": (r.get("topics") or [])[:8],
            "keywords": hits[:8],
            "code_evidence": code_evidence,
            "power": score,
            "tier": classify(score),
            "source": "web-kesif" if r.get("_web_found") else "github",
            **({"license": deep[fn].get("license"),
                "open_issues": deep[fn].get("open_issues"),
                "languages": deep[fn].get("languages"),
                "readme_head": (deep[fn].get("readme_head") or "")[:300]}
               if fn in deep else {}),
        })

    # harici kaynaklari ekle (web'den bulunan github repolari zaten repos icinde olabilir; digerleri ayri)
    seen_urls = {c["url"] for c in catalog}
    web_only = []
    for e in external:
        url = e.get("url") or ""
        if not url or url in seen_urls:
            continue
        if e.get("source") in ("web_search", "web_search2", "web_search3", "web_search4"):
            gh = re.search(r"github\.com/([\w.-]+/[\w.-]+)", url)
            if gh:
                fn = gh.group(1).rstrip(".")
                if fn in repos:
                    continue
                web_only.append({
                    "repo": fn, "url": url, "desc": (e.get("snippet") or e.get("title") or "")[:250],
                    "game": e.get("game") or "*", "stars": None, "forks": None, "lang": None,
                    "size_kb": 0, "pushed": None, "days_old": None, "archived": False,
                    "topics": [], "keywords": ["web-buluntu"], "code_evidence": False,
                    "power": None, "tier": "WEB ADAY (dogrulanmali)", "source": "web_search",
                })
        else:  # gitlab / codeberg
            web_only.append({
                "repo": e.get("full_name") or "?", "url": url, "desc": (e.get("desc") or "")[:250],
                "game": e.get("game") or "*", "stars": e.get("stars"), "forks": e.get("forks"),
                "lang": None, "size_kb": 0, "pushed": (e.get("last_activity") or "")[:10],
                "days_old": days_since(e.get("last_activity")), "archived": False,
                "topics": [], "keywords": [e.get("source")], "code_evidence": False,
                "power": None, "tier": "HARİCİ PLATFORM", "source": e.get("source"),
            })

    catalog.sort(key=lambda x: -(x["power"] or 0))

    # SANDBOX RESET KORUMASI: eski katalogdaki power/tier degerlerini koru
    # (restore_raw sorgu baglamini tam tasiyamaz; eski skor daha dogru)
    prev_path = ROOT / "reverseall" / "research_data" / "catalog.json"
    if prev_path.exists():
        try:
            prev = json.loads(prev_path.read_text())
            prev_map = {r["repo"]: r for r in prev.get("repos", []) if r.get("power")}
            # KAYIT-UNION: ham search_repos.jsonl silinmis olsa bile eski katalogdaki
            # repolar kaybolmamali — yeni katalogda olmayanlari aynen tasi
            new_map = {r["repo"] for r in catalog}
            added_prev = 0
            for fn, p in prev_map.items():
                if fn not in new_map:
                    catalog.append(p)
                    added_prev += 1
            merged = 0
            for r in catalog:
                p = prev_map.get(r["repo"])
                if p and (r.get("power") or 0) < p["power"]:
                    r["power"] = p["power"]
                    r["tier"] = p["tier"]
                    if p.get("readme_head") and not r.get("readme_head"):
                        r["readme_head"] = p.get("readme_head")
                    if p.get("languages") and not r.get("languages"):
                        r["languages"] = p.get("languages")
                    if p.get("license") and not r.get("license"):
                        r["license"] = p["license"]
                    merged += 1
            if merged:
                print(f"power merge: {merged} depo eski skoru korudu")
            if added_prev:
                print(f"kayit-union: {added_prev} depo eski katalogdan geri yuklendi")
        except Exception as ex:
            print(f"power merge atlandi: {ex}")

    out = {
        "generated": now_ts(),
        "stats": {
            "github_unique": len(repos),
            "github_kept": len(catalog),
            "noise_filtered": noise_count,
            "web_candidates": len(web_only),
            "code_evidence_repos": len(code_hits),
        },
        "repos": catalog,
        "external": web_only,
    }
    (DATA / "catalog.json").write_text(json.dumps(out, ensure_ascii=False, indent=1))

    # oyun bazli ozet (tier dagilimi + son 1 yil aktivitesi ile)
    by_game = defaultdict(lambda: {"count": 0, "top": 0, "names": [], "tiers": defaultdict(int),
                                   "active_1y": 0, "stars_sum": 0})
    for c in catalog:
        for g in c["game"].split("; "):
            by_game[g]["count"] += 1
            by_game[g]["top"] = max(by_game[g]["top"], c["power"] or 0)
            by_game[g]["names"].append(c["repo"])
            by_game[g]["tiers"][c["tier"]] += 1
            if c.get("days_old") is not None and c["days_old"] <= 365:
                by_game[g]["active_1y"] += 1
            by_game[g]["stars_sum"] += c.get("stars") or 0
    summary = {g: {"count": v["count"], "top_power": v["top"],
                   "tiers": dict(v["tiers"]), "active_1y": v["active_1y"],
                   "stars_sum": v["stars_sum"],
                   "best": max(v["names"], key=lambda n: 0)} for g, v in by_game.items()}
    (DATA / "game_summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=1))

    print(f"Katalog: {len(catalog)} repo (gurultu: {noise_count}, web aday: {len(web_only)})")
    print("\n--- OYUN BAZLI SAYIM (ilk 25) ---")
    for g, v in sorted(by_game.items(), key=lambda kv: -kv[1]["count"])[:25]:
        print(f"  {v['count']:>4} repo | en yuksek {v['top']:>3} | {g}")
    print("\n--- TOP 20 GUC PUANI ---")
    for c in catalog[:20]:
        print(f"  {c['power']:>3} [{c['tier']:<6}] {c['repo'][:45]:45} | {c['game'][:28]}")


if __name__ == "__main__":
    main()
