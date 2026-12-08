#!/usr/bin/env python3
"""Katalog MD uretici: catalog.json -> MMORPG_Clientless_Cheat_Source_Catalog.md

Yapi:
  - Yonetici ozeti (istatistikler, oyun sayimalari)
  - Guc siralamasi (top 100 tum oyunler)
  - Oyun bazli bolumler: oyun adi, repo sayisi, tablo (repo, aciklama, son guncelleme, guc puani, tier)
  - Harici platform buluntulari (GitLab/Codeberg/web)
Cikti: download/MMORPG_Clientless_Cheat_Source_Catalog.md
"""
import json
from collections import defaultdict
from pathlib import Path

ROOT = Path("/home/z/my-project")
DATA = ROOT / "research" / "data"
OUT = ROOT / "download" / "MMORPG_Clientless_Cheat_Source_Catalog.md"

TIER_ORDER = {"EFSANE": 0, "GÜÇLÜ": 1, "ORTA": 2, "ZAYIF": 3, "GÜRÜLTÜ/İLGİSİZ": 4}


def esc(s):
    return (s or "").replace("|", "\\|").replace("\n", " ").strip()


def md_table_row(repo, url, desc, pushed, power, tier, stars):
    return f"| [{esc(repo)}]({url}) | {esc(desc)[:150]} | {pushed or '?'} | **{power if power is not None else '—'}** | {tier} | {stars if stars is not None else '—'} |"


def main():
    cat = json.loads((DATA / "catalog.json").read_text())
    repos = cat["repos"]
    external = cat.get("external", [])
    stats = cat["stats"]
    notes = {}
    notes_path = DATA / "curated_notes.json"
    if notes_path.exists():
        notes = json.loads(notes_path.read_text())

    by_game = defaultdict(list)
    for r in repos:
        for g in r["game"].split("; "):
            by_game[g].append(r)

    # oyunlari (a) repo sayisina gore azalan sirala
    games_sorted = sorted(by_game.items(), key=lambda kv: (-len(kv[1]), kv[0]))

    lines = []
    lines.append("# MMORPG Clientless & Cheat Source Kataloğu")
    lines.append("")
    lines.append(f"> Derin araştırma raporu — üretilme: {cat['generated']} | "
                 f"GitHub benzersiz repo: {stats['github_unique']} | değerlendirilen: {stats['github_kept']} | "
                 f"gürültü filtrelenen: {stats['noise_filtered']} | web/harici aday: {stats['web_candidates']}")
    lines.append("")
    lines.append("**Güç Puanı (0–100):** yıldız (max 25) + fork (max 15) + tazelik (max 15) + kod hacmi (max 15) + "
                 "anahtar kelime ilgililiği (max 30) + kod-araması kanıtı bonusu (+4). Sınıflar: "
                 "**EFSANE** ≥80, **GÜÇLÜ** 60–79, **ORTA** 40–59, **ZAYIF** 20–39, altı gürültü/ilgisiz.")
    lines.append("")
    lines.append("---")
    lines.append("")
    lines.append("## İçindekiler")
    lines.append("")
    for g, lst in games_sorted:
        if len(lst) >= 1:
            anchor = g.lower().replace(" ", "-").replace("/", "").replace(":", "").replace("&", "ve").replace("ı", "i").replace("ş", "s").replace("ü", "u")
            lines.append(f"- [{g}](#{anchor}) — {len(lst)} repo")
    lines.append("")
    lines.append("---")
    lines.append("")

    # Oyun bazli bolumler
    for g, lst in games_sorted:
        lst_sorted = sorted(lst, key=lambda r: (-(r["power"] or 0), r["repo"]))
        top = lst_sorted[0]["power"] or 0
        n_efstane = sum(1 for r in lst if r["tier"] == "EFSANE")
        n_guclu = sum(1 for r in lst if r["tier"] == "GÜÇLÜ")
        lines.append(f"## {g}")
        lines.append("")
        lines.append(f"**Bulunan repo sayısı: {len(lst)}** | En yüksek güç puanı: **{top}** | "
                     f"EFSANE: {n_efstane} | GÜÇLÜ: {n_guclu}")
        lines.append("")
        lines.append("| Repo | Açıklama | Son Güncelleme | Güç Puanı | Sınıf | Yıldız | Lisans |")
        lines.append("|------|----------|----------------|-----------|-------|--------|--------|")
        for r in lst_sorted:
            lines.append(md_table_row(r["repo"], r["url"], r["desc"], r.get("pushed"), r["power"], r["tier"], r["stars"])
                         + f" | {r.get('license') or '—'} |")
        # EFSANE/GÜÇLÜ depolar için derin analiz notu
        deep_notes = [r for r in lst_sorted if r.get("power") and r["power"] >= 55 and r.get("readme_head")]
        if deep_notes:
            lines.append("")
            lines.append("### Derin Analiz Notları (güç puanı ≥ 55)")
            lines.append("")
            for r in deep_notes[:12]:
                lic = f" · Lisans: {r['license']}" if r.get("license") and r["license"] != "NOASSERTION" else ""
                langs = ", ".join(list((r.get("languages") or {}).keys())[:3])
                lang_s = f" · Diller: {langs}" if langs else ""
                lines.append(f"- **{r['repo']}** ({r['power']} puan{lic}{lang_s}): {(r.get('readme_head') or '')[:220]}")
        # elle-analiz notlari (curated)
        noted = [(r, notes[r["repo"]]) for r in lst_sorted if r["repo"] in notes]
        if noted:
            lines.append("")
            lines.append("### Elle-Analiz Notları (araştırmacı değerlendirmesi)")
            lines.append("")
            for r, (cat_name, note) in noted:
                lines.append(f"- **{r['repo']}** — *{cat_name}*: {note}")
        lines.append("")

    # Harici platformlar
    lines.append("---")
    lines.append("")
    lines.append("## Harici Platform ve Web Buluntuları (Doğrulama Bekleyen)")
    lines.append("")
    lines.append("Aşağıdaki kaynaklar web araması ve GitLab/Codeberg taramasından geldi; GitHub API detayı henüz çekilmedi "
                 "veya platform dışı. Aday olarak listelenir (güç puanı verilmedi).")
    lines.append("")
    lines.append("| Kaynak | Platform | Oyun | Açıklama | URL |")
    lines.append("|--------|----------|------|----------|-----|")
    ext_sorted = sorted(external, key=lambda e: (e.get("game") or "*", e.get("repo") or ""))
    for e in ext_sorted[:400]:
        lines.append(f"| {esc(e.get('repo'))} | {e.get('source')} | {esc(e.get('game'))} | "
                     f"{esc(e.get('desc'))[:120]} | {e.get('url') or ''} |")
    lines.append("")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Yazildi: {OUT} ({len(lines)} satir, {len(by_game)} oyun bolumu, {len(repos)} repo)")

    # GitHub'a pushlanacak kopya
    gh = ROOT / "reverseall" / "MMORPG_Clientless_Cheat_Source_Catalog.md"
    gh.write_text("\n".join(lines), encoding="utf-8")
    print(f"GitHub kopyasi: {gh}")


if __name__ == "__main__":
    main()
