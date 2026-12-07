"""hosts dosyası üretici.

Kapsamlar: spy (347) | extra (400) | update (539) | thirdparty (28)
--include-caution ile işlev bozan 'caution' uçları da eklenir (riskli).
"""
from .. import data

_SCOPES = ("spy", "extra", "update", "thirdparty")


def generate(scopes="spy,extra,thirdparty", include_caution: bool = False) -> str:
    sel = [s.strip() for s in scopes.split(",") if s.strip() in _SCOPES]
    if not sel:
        raise ValueError(f"geçersiz kapsam; seçenekler: {_SCOPES}")

    lines = [
        "# ============================================================",
        "# IWX hosts bloğu — Windows + Microsoft + 3. parti telemetri kilidi",
        "# Kapsamlar: " + ", ".join(sel),
        f"# spy={len(data.domains('spy'))} extra={len(data.domains('extra'))} "
        f"update={len(data.domains('update'))} thirdparty={len(data.thirdparty_domains())}",
        "# Kaynaklar: WindowsSpyBlocker (MIT) + IWX küratörlü liste",
        "# Geri alma: bu bloğu sil veya 'python -m isowx gen hosts' ile yeniden üret",
        "# ============================================================",
    ]
    count = 0
    for scope in sel:
        if scope == "thirdparty":
            entries = [e for e in data.thirdparty_domains()
                       if include_caution or e["risk"] == "safe"]
            domains = [e["domain"] for e in entries]
        else:
            domains = data.domains(scope)
        lines.append(f"# --- {scope} ({len(domains)}) ---")
        for d in domains:
            lines.append(f"0.0.0.0 {d}")
            count += 1
    lines.append(f"# --- toplam {count} girdi ---")
    return "\n".join(lines) + "\n"
