#!/usr/bin/env python3
"""XLSX katalog uretici: catalog.json -> filtrelenebilir/sıralanabilir Excel.

Skill kurallari: xlsx scenes/create.md + engines/design.md (base.py stil sistemi).
Sayfalar:
  1. Ozet       - oyun bazli sayim + KPI
  2. Katalog    - tum degerlendirilen repolar (filtre uygulanmis, autofilter acik)
  3. HariciAday - web/gitlab/codeberg buluntulari
"""
import json
import sys
import os
from pathlib import Path

XLSX_SKILL_DIR = "/home/z/my-project/skills/xlsx"
for sub in [XLSX_SKILL_DIR, os.path.join(XLSX_SKILL_DIR, "templates")]:
    if sub not in sys.path:
        sys.path.insert(0, sub)
from base import (FONT_NAME, HEADER_BOLD, PRIMARY, SECONDARY, NEUTRAL_900, NEUTRAL_600,
                  NEUTRAL_200, NEUTRAL_100, NEUTRAL_0, ACCENT_POSITIVE, ACCENT_NEGATIVE,
                  ACCENT_WARNING, setup_sheet, style_header_row, style_data_row,
                  style_total_row, font_caption, auto_fit_columns)
from openpyxl import Workbook
from openpyxl.styles import Font, PatternFill, Alignment, Border, Side
from openpyxl.utils import get_column_letter

ROOT = Path("/home/z/my-project")
cat = json.loads((ROOT / "research/data/catalog.json").read_text())

# Excel'e yazılamayan kontrol karakterlerini temizle (openpyxl IllegalCharacterError önlemi)
from openpyxl.cell.cell import ILLEGAL_CHARACTERS_RE
def _clean(v):
    return ILLEGAL_CHARACTERS_RE.sub("", v) if isinstance(v, str) else v
for _r in cat["repos"]:
    for _k in ("desc", "game", "lang", "pushed", "tier", "url", "repo"):
        if _r.get(_k):
            _r[_k] = _clean(_r[_k])
    if _r.get("readme_head"):
        _r["readme_head"] = _clean(_r["readme_head"])
    if _r.get("keywords"):
        _r["keywords"] = [_clean(k) for k in _r["keywords"] if k]
    if _r.get("topics"):
        _r["topics"] = [_clean(t) for t in _r["topics"] if t]
CURATED = {}
_cp = ROOT / "research/data/curated_notes.json"
if _cp.exists():
    CURATED = json.loads(_cp.read_text())
game_summary = json.loads((ROOT / "research/data/game_summary.json").read_text())
OUT = ROOT / "download" / "MMORPG_Clientless_Cheat_Source_Catalog.xlsx"

TIER_FILL = {
    "EFSANE": PatternFill('solid', fgColor='FEF3D0'),
    "GÜÇLÜ": PatternFill('solid', fgColor='E3F2FD'),
    "ORTA": PatternFill('solid', fgColor='F1F8E9'),
    "ZAYIF": PatternFill('solid', fgColor='FFF8E1'),
}
TIER_FONT = {
    "EFSANE": Font(name=FONT_NAME, size=11, color='B8860B', bold=HEADER_BOLD),
    "GÜÇLÜ": Font(name=FONT_NAME, size=11, color='1B6B7A'),
    "ORTA": Font(name=FONT_NAME, size=11, color='4E7A34'),
    "ZAYIF": Font(name=FONT_NAME, size=11, color='D4820A'),
}

wb = Workbook()

# ============ Sayfa 1: Ozet ============
ws = wb.active
ws.title = "Özet"
games_sorted = sorted(
    [(g, v) for g, v in game_summary.items() if g != "*" and v.get("count")],
    key=lambda kv: -kv[1]["count"])
headers1 = ["#", "Oyun", "Depo Sayısı", "En Yüksek Puan", "Son 1 Yıl Aktif", "Toplam Yıldız", "EFSANE", "GÜÇLÜ", "Öne Çıkan Depo", "Sahne Notu"]
last_col1 = len(headers1) + 1
setup_sheet(ws, title="MMORPG Clientless & Cheat Kaynak Kataloğu — Oyun Özeti", last_col=last_col1)
for ci, h in enumerate(headers1, start=2):
    ws.cell(row=4, column=ci, value=h)
style_header_row(ws, row_num=4, col_start=2, col_end=last_col1)

row = 5
for i, (g, v) in enumerate(games_sorted):
    best = cat["repos"][0]
    best_of_game = next((r for r in cat["repos"] if g in r["game"]), best)
    tiers = v.get("tiers") or {}
    vals = [i + 1, g, v["count"], v.get("top_power") or 0, v.get("active_1y") or 0,
            v.get("stars_sum") or 0, tiers.get("EFSANE", 0), tiers.get("GÜÇLÜ", 0),
            best_of_game["repo"], best_of_game["tier"]]
    for ci, val in enumerate(vals, start=2):
        ws.cell(row=row, column=ci, value=val)
    style_data_row(ws, row_num=row, col_start=2, col_end=last_col1, row_index=i)
    # en yuksek puan renk vurgusu
    tp = v.get("top_power") or 0
    if tp >= 80:
        ws.cell(row=row, column=5).font = Font(name=FONT_NAME, size=11, color='B8860B', bold=True)
    elif tp >= 60:
        ws.cell(row=row, column=5).font = Font(name=FONT_NAME, size=11, color='1B6B7A', bold=True)
    ws.cell(row=row, column=2).alignment = Alignment(horizontal='center')
    ws.cell(row=row, column=4).alignment = Alignment(horizontal='right')
    ws.cell(row=row, column=5).alignment = Alignment(horizontal='right')
    row += 1

# toplam satiri (yazilabilir deger - programatik dogrulama icin)
total_row = row
ws.cell(row=total_row, column=2, value="")
ws.cell(row=total_row, column=3, value="TOPLAM")
ws.cell(row=total_row, column=4, value=sum(v["count"] for _, v in games_sorted))
ws.cell(row=total_row, column=5, value=cat["stats"]["github_kept"])
style_total_row(ws, row_num=total_row, col_start=2, col_end=last_col1)
ws.cell(row=total_row + 2, column=2,
        value=f"Kaynak: GitHub+GitLab+Codeberg+Web derin tarama | Üretim: {cat['generated']} | Güç puanı 0-100 (yıldız+fork+tazelik+hacim+ilgililik)")
ws.cell(row=total_row + 2, column=2).font = font_caption()
auto_fit_columns(ws, min_width=8, max_width=45, header_row=4, data_start_row=5)
ws.freeze_panes = 'B5'

# ============ Sayfa 2: Katalog (tum repolar) ============
ws2 = wb.create_sheet("Katalog")
headers2 = ["Oyun", "Depo", "Açıklama", "Dil", "Yıldız", "Fork",
            "Son Güncelleme", "Güç Puanı", "Sınıf", "Boyut (KB)", "Anahtar Kelimeler", "Lisans", "README Özeti", "URL", "Analiz Notu"]
last_col2 = len(headers2) + 1
setup_sheet(ws2, title="Tam Kaynak Kataloğu (güç puanına göre azalan)", last_col=last_col2)
for ci, h in enumerate(headers2, start=2):
    ws2.cell(row=4, column=ci, value=h)
style_header_row(ws2, row_num=4, col_start=2, col_end=last_col2)

row = 5
for i, r in enumerate(cat["repos"]):
    note = ""
    if r["repo"] in CURATED:
        note = f"[{CURATED[r['repo']][0]}] {CURATED[r['repo']][1][:120]}"
    vals = [r["game"], r["repo"], (r.get("desc") or "")[:180], r.get("lang") or "-",
            r.get("stars") if r.get("stars") is not None else "-",
            r.get("forks") if r.get("forks") is not None else "-",
            r.get("pushed") or "?", r.get("power") if r.get("power") is not None else "-",
            r["tier"], r.get("size_kb") or 0, ", ".join((r.get("keywords") or [])[:6]),
            r.get("license") or "-", (r.get("readme_head") or "")[:120], r["url"], note]
    for ci, val in enumerate(vals, start=2):
        ws2.cell(row=row, column=ci, value=val)
    style_data_row(ws2, row_num=row, col_start=2, col_end=last_col2, row_index=i)
    # sinif renk vurgusu
    tier = r["tier"]
    if tier in TIER_FILL:
        c = ws2.cell(row=row, column=10)
        c.fill = TIER_FILL[tier]
        c.font = TIER_FONT[tier]
    # guc puani vurgusu
    if isinstance(r.get("power"), int):
        pc = ws2.cell(row=row, column=9)
        if r["power"] >= 80:
            pc.font = Font(name=FONT_NAME, size=11, color='B8860B', bold=True)
        elif r["power"] >= 60:
            pc.font = Font(name=FONT_NAME, size=11, color='1B6B7A', bold=True)
        pc.alignment = Alignment(horizontal='right')
    row += 1

# autofilter (kolay siralama/filtreleme)
ws2.auto_filter.ref = f"B4:P{row - 1}"
# NOT: 143K satirda auto_fit_columns cok yavas + bellek sisirir — sabit genislik kullan
from openpyxl.utils import get_column_letter
_fixed_w = {2: 24, 3: 38, 4: 40, 5: 8, 6: 8, 7: 8, 8: 13, 9: 9, 10: 11, 11: 10, 12: 28, 13: 12, 14: 34, 15: 44, 16: 26}
for _c, _w in _fixed_w.items():
    ws2.column_dimensions[get_column_letter(_c)].width = _w
ws2.freeze_panes = 'D5'  # oyun + depo kolonlari sabit

# ============ Sayfa 3: Harici adaylar ============
ws3 = wb.create_sheet("HariciAday")
headers3 = ["Kaynak", "Oyun", "Depo/Başlık", "Açıklama", "URL", "Yıldız", "Son Aktivite"]
last_col3 = len(headers3) + 1
setup_sheet(ws3, title="Harici Platform ve Web Buluntuları (doğrulama adayı)", last_col=last_col3)
for ci, h in enumerate(headers3, start=2):
    ws3.cell(row=4, column=ci, value=h)
style_header_row(ws3, row_num=4, col_start=2, col_end=last_col3)
row = 5
for i, e in enumerate(cat.get("external", [])[:500]):
    vals = [e.get("source") or "-", e.get("game") or "*", e.get("repo") or (e.get("title") or "")[:60],
            (e.get("desc") or "")[:150], e.get("url") or "",
            e.get("stars") if e.get("stars") is not None else "-",
            (e.get("pushed") or "")[:10] or "?"]
    for ci, val in enumerate(vals, start=2):
        ws3.cell(row=row, column=ci, value=val)
    style_data_row(ws3, row_num=row, col_start=2, col_end=last_col3, row_index=i)
    row += 1
ws3.auto_filter.ref = f"B4:H{row - 1}"
auto_fit_columns(ws3, min_width=8, max_width=45, header_row=4, data_start_row=5)
ws3.freeze_panes = 'B5'

wb.properties.creator = "Z.ai"
OUT.parent.mkdir(parents=True, exist_ok=True)
wb.save(OUT)
print(f"XLSX yazildi: {OUT}")
print(f"  Ozet: {len(games_sorted)} oyun | Katalog: {len(cat['repos'])} repo | Harici: {len(cat.get('external', [])[:500])} aday")
