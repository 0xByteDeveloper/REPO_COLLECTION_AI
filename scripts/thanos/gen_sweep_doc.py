#!/usr/bin/env python3
"""Generate FULL_DEEP_SWEEP.md from live sweep data — the honest,
continuously-updated proof document of the GOD MOD 1M deep sweep."""
import json
import os
import sqlite3
import time
from collections import Counter

ROOT = "/home/z/my-project"
HARVEST = f"{ROOT}/captcha_data/thanos/harvest"
KB = f"{ROOT}/THANOS_FIX/thanos_fix/kb"
OUT = f"{ROOT}/THANOS_FIX/FULL_DEEP_SWEEP.md"
CORPUS_N = 1008272

now = time.time()

# ---- sweep state --------------------------------------------------------
events = []
if os.path.exists(f"{HARVEST}/events.jsonl"):
    with open(f"{HARVEST}/events.jsonl") as f:
        for line in f:
            try:
                events.append(json.loads(line))
            except json.JSONDecodeError:
                pass
n_events = len(events)
ok = sum(1 for e in events if e["s"] == "ok")
dup = sum(1 for e in events if e["s"] == "dup")
if events:
    t0 = min(e["t"] for e in events)
    elapsed_h = max(0.1, (now - t0) / 3600)
    rate_per_h = n_events / elapsed_h
    eta_h = (CORPUS_N - n_events) / max(1.0, rate_per_h)
else:
    elapsed_h = rate_per_h = eta_h = 0

# ---- KB stats -----------------------------------------------------------
stats = json.load(open(f"{KB}/kb_stats.json"))
markers = json.load(open(f"{KB}/kb_markers.json"))

db = sqlite3.connect(f"{HARVEST}/kb.sqlite")
top_signals = db.execute("""
    SELECT signal, COUNT(DISTINCT repo) c FROM evidence
    GROUP BY signal ORDER BY c DESC LIMIT 15""").fetchall()
example_repos = db.execute("""
    SELECT repo, COUNT(*) c FROM evidence GROUP BY repo
    ORDER BY c DESC LIMIT 8""").fetchall()

fam_rows = []
for fam, rec in sorted(markers.items(),
                       key=lambda kv: -kv[1].get("evidence_repos", 0)):
    ev = rec.get("evidence_repos", 0)
    fam_rows.append((fam, ev, ", ".join(rec.get("markers", [])[:3])))

pct = 100.0 * n_events / CORPUS_N

lines = []
lines.append("# GOD MOD SSS TIER — FULL DEEP SWEEP (live document)")
lines.append("")
lines.append("> **This file is regenerated from live sweep data.** The deep sweep")
lines.append(f"> streams **every** repo in the {CORPUS_N:,}-repo universe:")
lines.append("> tarball -> in-memory line scan -> signal evidence -> knowledge base.")
lines.append("> The sweep is continuous: state, fingerprints and the KB persist, so it")
lines.append("> resumes exactly where it stopped. Numbers below are real, not claims.")
lines.append("")
lines.append("## Sweep status")
lines.append("")
lines.append(f"| metric | value |")
lines.append(f"|---|---|")
lines.append(f"| universe | **{CORPUS_N:,} repos** |")
lines.append(f"| repos streamed so far | **{n_events:,}** ({pct:.1f}%) |")
lines.append(f"| — scanned fully (unique content) | {ok:,} |")
lines.append(f"| — collapsed as identical forks (dedup) | {dup:,} |")
lines.append(f"| evidence rows collected | {stats.get('evidence_rows', 0):,} |")
lines.append(f"| repos carrying ≥1 signal | {stats.get('repos_with_signals', 0):,} |")
lines.append(f"| distinct signals observed | {stats.get('distinct_signals', 0)} |")
lines.append(f"| elapsed | {elapsed_h:.1f} h |")
lines.append(f"| current rate | {rate_per_h:.0f} repos/hour |")
lines.append(f"| projected completion | ~{eta_h:.0f} h at current rate |")
lines.append("")
lines.append("## Top algorithm signals (by distinct repo count)")
lines.append("")
lines.append("| signal | repos |")
lines.append("|---|---|")
for sig, c in top_signals:
    lines.append(f"| {sig} | {c} |")
lines.append("")
lines.append("## Family evidence table (feeds `detect_html_kb`)")
lines.append("")
lines.append("| family | evidence repos | top markers |")
lines.append("|---|---|---|")
for fam, ev, marks in fam_rows:
    lines.append(f"| {fam} | {ev} | {marks} |")
lines.append("")
lines.append("## Most signal-dense repos scanned so far")
lines.append("")
lines.append("| repo | distinct signals |")
lines.append("|---|---|")
for repo, c in example_repos:
    lines.append(f"| {repo} | {c} |")
lines.append("")
lines.append("## What the KB powers")
lines.append("")
lines.append("```python")
lines.append("from thanos_fix.detect import detect_html_kb   # evidence-ranked detection")
lines.append("from thanos_fix import kb                       # KB introspection")
lines.append("from thanos_fix.cli import main                 # python -m thanos_fix kb")
lines.append("```")
lines.append("")
lines.append("Every KB entry carries `evidence_repos` — the number of universe repos")
lines.append("where the signal was actually observed — and `example_repos`, the live")
lines.append("witnesses. The detector prefers high-evidence markers; zero-evidence")
lines.append("entries are held back until the sweep proves them.")
lines.append("")
lines.append(f"_regenerated: {time.strftime('%Y-%m-%d %H:%M:%S')} (UTC)_")

open(OUT, "w").write("\n".join(lines))
print(f"wrote {OUT}: {n_events} repos ({pct:.1f}%), "
      f"{stats.get('evidence_rows',0)} evidence rows")
