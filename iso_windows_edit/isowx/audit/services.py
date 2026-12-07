"""Servis denetçisi: telemetri/performans servisleri kapanmış mı?"""
from ..core.models import Finding, STATUS_PASS, STATUS_FAIL, STATUS_WARN
from .. import data


def audit(view, tiers) -> list:
    findings = []
    for e in data.services():
        if e["tier"] not in tiers:
            continue
        svc = view.service(e["name"])
        if svc is None:
            findings.append(Finding(
                check_id=f"svc:{e['name']}", category="servisler",
                title=e["name"], status=STATUS_PASS,
                detail=f"{e['display']} — sistemde yok (zaten sökülmüş)",
                tier=e["tier"], severity="low"))
        elif svc.get("start") == 4:
            findings.append(Finding(
                check_id=f"svc:{e['name']}", category="servisler",
                title=e["name"], status=STATUS_PASS,
                detail=f"{e['display']} — devre dışı. {e['role']}",
                fix="sc config \"" + e["name"] + "\" start= disabled",
                tier=e["tier"], severity="low"))
        else:
            start = svc.get("start", 3)
            mod = {2: "OTOMATİK", 3: "elle", 9: None}.get(start, str(start))
            findings.append(Finding(
                check_id=f"svc:{e['name']}", category="servisler",
                title=e["name"], status=STATUS_FAIL,
                detail=(f"{e['display']} — ÇALIŞIYOR/AYAKTA ({mod}). "
                        f"Görevi: {e['role']}. Risk notu: {e['risk']}"),
                fix=(f"sc stop \"{e['name']}\" & sc config \"{e['name']}\" "
                     f"start= disabled"),
                tier=e["tier"],
                severity="high" if e["tier"] == "safe" else "medium"))
    return findings
