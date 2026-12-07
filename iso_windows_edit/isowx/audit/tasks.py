"""Zamanlanmış görev denetçisi."""
from ..core.models import Finding, STATUS_PASS, STATUS_FAIL
from .. import data


def _fix_cmd(path: str) -> str:
    """PowerShell görev silme komutu üretir."""
    parts = [p for p in path.split("\\") if p]
    task_name = parts[-1]
    task_path = "\\" + "\\".join(parts[:-1] + [""]) if len(parts) > 1 else "\\"
    return (f'Unregister-ScheduledTask -TaskName "{task_name}" '
            f'-TaskPath "{task_path}" -Confirm:$false')


def audit(view, tiers) -> list:
    findings = []
    for e in data.tasks():
        if e["tier"] not in tiers:
            continue
        path = e["path"]
        if view.task_exists(path):
            findings.append(Finding(
                check_id=f"task:{path}", category="gorevler",
                title=path, status=STATUS_FAIL,
                detail=f"GÖREV AKTİF — {e['purpose']}",
                fix=_fix_cmd(path),
                tier=e["tier"], severity="medium"))
        else:
            findings.append(Finding(
                check_id=f"task:{path}", category="gorevler",
                title=path, status=STATUS_PASS,
                detail=f"Kayıtlı değil — {e['purpose']}",
                tier=e["tier"], severity="low"))
    return findings
