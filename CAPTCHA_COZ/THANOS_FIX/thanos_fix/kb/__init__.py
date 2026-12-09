"""GOD MOD SSS TIER knowledge base (v2.0.0).

The KB is distilled from a continuous harvest over the full
1,008,272-repo universe: every repo tarball is streamed, every text
source file line-scanned, and every captcha-family / algorithm /
provider signal is logged with its live evidence count.

  kb_markers.json    — per-family detection markers + evidence counts
  kb_techniques.json — technique -> THANOS_FIX implementation mapping
  kb_endpoints.json  — solver-provider endpoints + evidence counts
  kb_stats.json      — sweep statistics (live rebuild via
                       scripts/thanos/build_kb.py)

The detector consults the KB so new families discovered by the sweep
become detectable without code changes, and high-evidence markers win
over speculative ones.
"""
from __future__ import annotations

import json
import os
from typing import Dict, List, Optional

_KB_DIR = os.path.dirname(os.path.abspath(__file__))


def _load(name: str) -> dict:
    path = os.path.join(_KB_DIR, name)
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    return {}


_MARKERS: Dict[str, dict] = _load("kb_markers.json")
_TECHNIQUES: Dict[str, dict] = _load("kb_techniques.json")
_ENDPOINTS: Dict[str, dict] = _load("kb_endpoints.json")
_STATS: dict = _load("kb_stats.json")


def reload_kb() -> None:
    """Re-read the JSON KB files (after a rebuild)."""
    global _MARKERS, _TECHNIQUES, _ENDPOINTS, _STATS
    _MARKERS = _load("kb_markers.json")
    _TECHNIQUES = _load("kb_techniques.json")
    _ENDPOINTS = _load("kb_endpoints.json")
    _STATS = _load("kb_stats.json")


# ---------------------------------------------------------------------------
# markers
# ---------------------------------------------------------------------------
def all_families() -> List[str]:
    """Families known to the KB (marker table keys)."""
    return sorted(_MARKERS.keys())


def family_markers(family: str) -> List[str]:
    """Detection marker strings for a family (empty if unknown)."""
    entry = _MARKERS.get(family) or {}
    return list(entry.get("markers", []))


def family_evidence(family: str) -> int:
    """Number of corpus repos where this family's signal was seen."""
    entry = _MARKERS.get(family) or {}
    return int(entry.get("evidence_repos", 0))


def evidence_ranked_markers() -> List[tuple]:
    """[(family, markers, evidence)] sorted best-evidence first —
    the detector iterates in this order so the most-proven families
    claim the match first."""
    ranked = [(fam, e.get("markers", []), e.get("evidence_repos", 0))
              for fam, e in _MARKERS.items()]
    ranked.sort(key=lambda t: -t[2])
    return ranked


# ---------------------------------------------------------------------------
# v2.2 evidence-calibrated weights
# ---------------------------------------------------------------------------
import math as _math


def family_weight(family: str) -> float:
    """Corpus-calibrated prior for a family: log-scaled evidence.

    weight = 0.30 + 0.12 * log10(1 + evidence_repos), clamped to [0.30, 0.92].
    A family seen in 5,000 repos (rsa_blob-class) lands ~0.75; a family
    seen in 50 repos lands ~0.50; unseen families floor at 0.30.
    Reflects how reliably a marker implies the family in the wild —
    the rarer the signal, the weaker the prior.
    """
    ev = family_evidence(family)
    if ev <= 0:
        return 0.30
    w = 0.30 + 0.12 * _math.log10(1 + ev)
    return min(0.92, max(0.30, w))


def family_confidence(family: str, marker: str = "") -> float:
    """Final calibrated confidence for a KB marker hit: the family
    prior, boosted by the marker's specificity (longer, rarer markers
    are stronger evidence)."""
    prior = family_weight(family)
    spec = min(0.20, max(0.0, (len(marker) - 6) / 60.0))  # 6..18+ chars
    return min(0.97, prior + spec)


# ---------------------------------------------------------------------------
# techniques
# ---------------------------------------------------------------------------
def technique_info(signal: str) -> Optional[dict]:
    """KB record for an algorithm signal (implementation path, evidence)."""
    return _TECHNIQUES.get(signal)


def techniques_for(module_prefix: str) -> List[str]:
    """Signals whose implementation lives under a module prefix,
    e.g. 'solve.slider' -> all slider techniques in the KB."""
    out = []
    for sig, rec in _TECHNIQUES.items():
        impl = rec.get("implementation", "")
        if impl.startswith(module_prefix):
            out.append(sig)
    return sorted(out)


def total_techniques() -> int:
    return len(_TECHNIQUES)


# ---------------------------------------------------------------------------
# endpoints
# ---------------------------------------------------------------------------
def provider_urls(provider: str) -> List[str]:
    entry = _ENDPOINTS.get(provider) or {}
    return list(entry.get("urls", []))


def provider_evidence(provider: str) -> int:
    entry = _ENDPOINTS.get(provider) or {}
    return int(entry.get("evidence_repos", 0))


def all_providers() -> List[str]:
    return sorted(_ENDPOINTS.keys())


# ---------------------------------------------------------------------------
# stats
# ---------------------------------------------------------------------------
def stats() -> dict:
    return dict(_STATS)


def sweep_progress() -> dict:
    """Live sweep counters (repos processed, signals collected)."""
    return _STATS.get("sweep", {})


def summary() -> str:
    s = _STATS
    sw = s.get("sweep", {})
    return (f"GOD MOD SSS KB: {len(_MARKERS)} families, "
            f"{len(_TECHNIQUES)} techniques, {len(_ENDPOINTS)} providers | "
            f"evidence rows {s.get('evidence_rows', 0)} from "
            f"{s.get('repos_with_signals', 0)} repos | "
            f"sweep: {sw.get('events_total', 0)} repos streamed")
