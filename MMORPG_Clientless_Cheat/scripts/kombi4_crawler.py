#!/usr/bin/env python3
"""Oturum 15: KOMBİ-4 TERİM-EVRENİ — oyun çapası YOK.

Kullanıcı tespiti: cheat/farmbot/hack/bot terimlerinde OYUN ADI GEÇMEYEN milyonlarca
repo var; oyun-çaplı yaklaşım bu evreni kaçırdı. Bu tur:
  - 45+ evrensel terim (aimbot/spoofer/trainer/executor/clientless/farmbot/...)
  - 30 GitHub TOPIC taraması (topic:game-hacking, topic:aimbot, ...)
  - yıldız bantları: <80 fork:false (bağımsız havuz) + >=80 (popüler)
  - 10 sayfaya kadar sayfalama (1000 sonuç/sorgu)
  - total_count > 1000 ise yıl dilimleme (created:YYYY..YYYY)

Sorgular tek-terim (OR-pack sorunu yok — emprik bulgu #2 sadece farklı OYUN adlarında).
"""
import json
import sys
import time
from pathlib import Path

import requests

ROOT = Path("/home/z/my-project")
DATA = ROOT / "research/data"
OUT = DATA / "github_raw" / "search_repos.jsonl"
STATE = DATA / "kombi4_state.json"
TOKEN = (ROOT / ".secrets/gh_token").read_text().strip()

# (sorgu-çekirdeği, etiket) — çekirdeğe stars/fork qualifier'ları eklenir
TERMS = [
    # --- HİLE ÇEŞİTLERİ ---
    ("gamecheat", "gamecheat"), ('"game cheat"', "game-cheat"),
    ("gamehack", "gamehack"), ('"game hack"', "game-hack"),
    ("gamehacking", "gamehacking"), ('"game hacking"', "game-hacking"),
    ("aimbot", "aimbot"), ("wallhack", "wallhack"),
    ('"esp cheat"', "esp-cheat"), ("triggerbot", "triggerbot"),
    ("multihack", "multihack"), ("speedhack", "speedhack"),
    ("maphack", "maphack"), ('"radar hack"', "radar-hack"),
    ('"skin changer"', "skinchanger"), ('"skinchanger"', "skinchanger2"),
    ("backtrack cheat", "backtrack"), ("resolver cheat", "resolver"),
    ('"no recoil" game', "no-recoil"), ('"recoil script"', "recoil-script"),
    # --- GİZLİ KİMLİK / BYPASS ---
    ('"hwid spoofer"', "hwid-spoofer"), ("spoofer game", "spoofer"),
    ('"anticheat bypass"', "ac-bypass"), ('"anti-cheat bypass"', "ac-bypass2"),
    ("anticheat game", "anticheat-ac"), ('"undetected cheat"', "undetected"),
    ('"ghost client"', "ghost-client"),
    # --- ARAÇLAR ---
    ('"cheat engine" game', "ce"), ("cheatengine", "ce2"), ('"cheat table"', "ct"),
    ('"game trainer"', "trainer"), ("gametrainer", "trainer2"),
    ("clientless", "clientless"), ('"packet bot"', "packet-bot"),
    ('"packet editor" game', "packet-editor"), ("opcode game", "opcode"),
    ('"offset dumper"', "offset-dumper"), ('"pattern scan" game', "pattern-scan"),
    ('"memory hack"', "memhack"), ('"memory editing" game', "memedit"),
    ('"dll inject" game', "dllinject"), ('"dll injection" game', "dllinject2"),
    ("injector game", "injector"),
    # --- MİMARİ ---
    ('"external cheat"', "external"), ('"internal cheat"', "internal"),
    ('"cheat menu"', "cheat-menu"), ('"hack menu"', "hack-menu"), ('"mod menu"', "mod-menu"),
    ('"external overlay" game', "overlay"), ('"imgui" cheat', "imgui-cheat"),
    ('"kernel cheat"', "kernel-cheat"), ('"driver cheat"', "driver-cheat"),
    ('"dma cheat"', "dma-cheat"), ('"fpga" cheat', "fpga-cheat"),
    # --- BOTLAR ---
    ('"farm bot" game', "farmbot"), ("farmbot", "farmbot2"), ('"farming bot"', "farming-bot"),
    ("fishbot", "fishbot"), ('"fish bot" game', "fish-bot"),
    ('"grind bot"', "grind-bot"), ('"mmorpg bot"', "mmorpg-bot"), ('"mmo bot"', "mmo-bot"),
    ("dupe game", "dupe"), ('"item dupe"', "item-dupe"),
    ('"macro" game', "macro"), ("autohotkey game", "ahk"),
    # --- BÖLGESEL EVRENSELLER ---
    ("koxp", "koxp"), ("hile", "hile"), ('"jogo hack"', "jogo-pt"), ('"hack juego"', "juego-es"),
    ('"游戏外挂"', "waigua-cn"), ('"外挂"', "waigua2"), ('"チート"', "cheat-jp"),
    # --- ROBLOX / PLATFORM EVRENSEL ---
    ('"roblox executor"', "rbx-executor"), ('"roblox script" hub', "rbx-hub"),
    ("exploit game", "game-exploit"), ('"game exploit"', "game-exploit2"),
    # --- AC TARAFI (yarışın öbür cephesi) ---
    ('"anti cheat" game', "ac-game"), ("anticheat open-source", "ac-oss"),
]

TOPICS = [
    "game-hacking", "cheat", "game-cheat", "aimbot", "esp", "wallhack",
    "cheat-engine", "trainer", "external", "internal", "mod-menu",
    "spoofer", "hwid-spoofer", "anticheat", "anti-cheat", "bypass",
    "exploit", "game-exploit", "offsets", "pattern-scanning", "hooking",
    "memory-editing", "dll-injection", "injector", "game-reverse-engineering",
    "game-bot", "macro", "roblox", "game-mod",
]

SLEEP_BETWEEN = 2.5
MAX_PAGES = 10  # 1000 sonuç / sorgu
YEAR_SLICES = ["2010-01-01..2014-12-31", "2015-01-01..2017-12-31",
               "2018-01-01..2020-12-31", "2021-01-01..2022-12-31",
               "2023-01-01..2024-12-31", "2025-01-01..2026-12-31"]


def fetch(s, q, label, band, t0, max_minutes):
    """Bir sorguyu (gerekirse yıl dilimleyerek) tamamen çek. Dönen: (toplam, kapatıldı)."""
    total = 0
    # önce total_count'a bak
    while True:
        r = s.get("https://api.github.com/search/repositories",
                  params={"q": q, "per_page": 1, "page": 1}, timeout=30)
        if r.status_code in (403, 429):
            time.sleep(65)
            continue
        break
    if r.status_code != 200:
        return 0, False
    tc = r.json().get("total_count", 0)
    queries = [q]
    if tc > 990:
        queries = [f"{q} created:{sl}" for sl in YEAR_SLICES]
    for qq in queries:
        if (time.time() - t0) / 60 > max_minutes:
            return total, True
        for page in range(1, MAX_PAGES + 1):
            if (time.time() - t0) / 60 > max_minutes:
                return total, True
            while True:
                r = s.get("https://api.github.com/search/repositories",
                          params={"q": qq, "per_page": 100, "page": page}, timeout=30)
                if r.status_code in (403, 429):
                    time.sleep(65)
                    continue
                break
            if r.status_code != 200:
                break
            data = r.json()
            items = data.get("items", [])
            if not items:
                break
            with open(OUT, "a", encoding="utf-8") as f:
                f.write(json.dumps({"q": qq, "game": f"TERİM:{label}|{band}",
                                    "items": items}, ensure_ascii=False) + "\n")
            total += len(items)
            if len(items) < 100 or page * 100 >= min(data.get("total_count", 0), 1000):
                break
            time.sleep(2.2)
        time.sleep(SLEEP_BETWEEN)
    return total, False


def main():
    max_minutes = float(sys.argv[sys.argv.index("--max-minutes") + 1]) if "--max-minutes" in sys.argv else 40
    t0 = time.time()
    state = json.loads(STATE.read_text()) if STATE.exists() else {}
    s = requests.Session()
    s.headers.update({"Authorization": f"Bearer {TOKEN}",
                      "Accept": "application/vnd.github+json",
                      "User-Agent": "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36",
                      "X-GitHub-Api-Version": "2022-11-28"})

    # iş listesi: (sorgu, etiket, bant) — topic'ler önce (en temiz sınıf)
    jobs = []
    for tp in TOPICS:
        jobs.append((f"topic:{tp} stars:<80 fork:false", f"topic:{tp}", "indie"))
        jobs.append((f"topic:{tp} stars:>=80 fork:false", f"topic:{tp}", "popular"))
    for core, label in TERMS:
        jobs.append((f"{core} stars:<80 fork:false", label, "indie"))
        jobs.append((f"{core} stars:>=80 fork:false", label, "popular"))

    print(f"{len(jobs)} TERİM-EVRENİ sorgusu kuyrukta", flush=True)
    grand = 0
    n = 0
    for q, label, band in jobs:
        key = f"{label}|{band}|{q}"
        if key in state:
            continue
        if (time.time() - t0) / 60 > max_minutes:
            print(f"SURE DOLDU — sira: {label}|{band}", flush=True)
            break
        got, _ = fetch(s, q, label, band, t0, max_minutes)
        state[key] = got
        STATE.write_text(json.dumps(state, ensure_ascii=False))
        grand += got
        n += 1
        if got:
            print(f"  ✓ [{label}|{band}] → {got} (+{grand})", flush=True)
        if n % 10 == 0:
            print(f"  ... {n}/{len(jobs)} sorgu, +{grand}, {time.strftime('%H:%M', time.gmtime())}", flush=True)
        time.sleep(SLEEP_BETWEEN)
    print(f"KOMBI-4 DURUM: +{grand}, {n} sorgu, {time.strftime('%H:%M', time.gmtime())}", flush=True)


if __name__ == "__main__":
    main()
