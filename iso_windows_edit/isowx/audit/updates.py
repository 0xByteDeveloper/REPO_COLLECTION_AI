"""Windows Update durumu denetçisi: açık / kilitli / kısmen kilitli.

Kullanıcının hedefi: update'in gizli telemetri taşımasını ve 'yer hazırlamasını'
engellemek. Riskler docs/GUVENLIK_UYARILARI.md'de dürüstçe yazılıdır.
"""
from ..core.models import Finding, STATUS_PASS, STATUS_FAIL, STATUS_WARN
from .. import data

_LOCK_SERVICES = ("wuauserv", "UsoSvc", "WaaSMedicSvc", "DoSvc")
_LOCK_POLICIES = (
    (r"SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU", "NoAutoUpdate", 1),
    (r"SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate",
     "DoNotConnectToWindowsUpdateInternetLocations", 1),
    (r"SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate",
     "ExcludeWUDriversInQualityUpdate", 1),
)


def audit(view, profile: str) -> list:
    findings = []
    want_lock = profile == "maximum"

    for name in _LOCK_SERVICES:
        svc = view.service(name)
        closed = svc is None or svc.get("start") == 4
        findings.append(Finding(
            check_id=f"upd:svc:{name}", category="update",
            title=f"Update servisi: {name}",
            status=(STATUS_PASS if closed else STATUS_FAIL) if want_lock
            else (STATUS_WARN if closed else STATUS_PASS),
            detail=("Kilitli" if closed else "AÇIK — update kanalı faal") +
                   (". WaaSMedicSvc wuauserv'i kendini 'onarmak' için geri açabilir; "
                    "kalıcı kilit için ACL gerekir."
                    if name == "WaaSMedicSvc" and closed else ""),
            fix=f'sc config "{name}" start= disabled',
            tier="update", severity="medium" if want_lock else "low"))

    pol_pass = pol_tot = 0
    for (path, name, value) in _LOCK_POLICIES:
        e = next((r for r in data.registry()
                  if r["path"] == path and r["name"] == name), None)
        if e is None:
            continue
        pol_tot += 1
        if view.reg_get(e["hive"], e["path"], e["name"]) == value:
            pol_pass += 1
    findings.append(Finding(
        check_id="upd:policies", category="update",
        title=f"Update politikaları — {pol_pass}/{pol_tot}",
        status=(STATUS_PASS if pol_pass == pol_tot else STATUS_FAIL) if want_lock
        else STATUS_WARN,
        detail="NoAutoUpdate + internet konum yasağı + sürücü dışlama",
        fix="python -m isowx apply-update-lock -o UpdateLock.ps1",
        tier="update", severity="medium"))

    upd_domains = set(data.domains("update"))
    hosts_hit = len(view.hosts_domains() & upd_domains)
    findings.append(Finding(
        check_id="upd:hosts", category="update",
        title=f"Update uçları hosts'ta — {hosts_hit}/{len(upd_domains)}",
        status=(STATUS_PASS if hosts_hit >= len(upd_domains) * 0.95
                else STATUS_FAIL) if want_lock else STATUS_WARN,
        detail=("Ağ seviyesinde kilitli" if hosts_hit else
                "Ağ seviyesinde AÇIK — hosts engeli yok"),
        fix="python -m isowx gen hosts --scope update -o hosts",
        tier="update", severity="medium" if want_lock else "low"))
    return findings
