"""Kayıt defteri politika matrisi denetçisi: 92 politikanın anlık durumu."""
from ..core.models import Finding, STATUS_PASS, STATUS_FAIL, STATUS_WARN
from .. import data


def _fix_cmd(e) -> str:
    return (f'reg add "{e["hive"]}\\{e["path"]}" /v {e["name"]} '
            f'/t REG_{e["type"]} /d {e["value"]} /f')


def audit(view, tiers) -> list:
    findings = []
    for e in data.registry():
        if e["tier"] not in tiers:
            continue
        current = view.reg_get(e["hive"], e["path"], e["name"])
        key = f'{e["hive"]}\\{e["path"]}\\{e["name"]}'
        if current == e["value"]:
            findings.append(Finding(
                check_id=f"reg:{key}", category="politika",
                title=f'{e["name"]} = {e["value"]}', status=STATUS_PASS,
                detail=f"KAPALI/uygulanmış — {e['purpose']}",
                fix=_fix_cmd(e), tier=e["tier"],
                severity="low" if e["tier"] != "extreme" else "medium"))
        elif current is None:
            findings.append(Finding(
                check_id=f"reg:{key}", category="politika",
                title=f"{e['name']} (yok → varsayılan: AÇIK)", status=STATUS_FAIL,
                detail=f"Politika yok — {e['purpose']}",
                fix=_fix_cmd(e), tier=e["tier"],
                severity="high" if e["tier"] == "safe" else "medium"))
        else:
            findings.append(Finding(
                check_id=f"reg:{key}", category="politika",
                title=f'{e["name"]} = {current} (hedef: {e["value"]})',
                status=STATUS_FAIL,
                detail=f"Değer yanlış — {e['purpose']}",
                fix=_fix_cmd(e), tier=e["tier"], severity="medium"))
    return findings
