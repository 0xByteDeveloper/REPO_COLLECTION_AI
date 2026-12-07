"""Ağ katmanı denetçisi: hosts dosyası ve güvenlik duvarı kapsamı."""
from ..core.models import Finding, STATUS_PASS, STATUS_FAIL, STATUS_WARN
from .. import data

FW_RULE_PREFIX = "IWX-Block"


def audit(view, profile: str) -> list:
    findings = []
    hosts = view.hosts_domains()

    # 1) spy + extra listesi hosts'ta kaç alan adı kapalı?
    for lid, label in (("spy", "Microsoft telemetri (spy)"),
                       ("extra", "Ek Microsoft uçları (extra)")):
        wanted = set(data.domains(lid))
        hit = hosts & wanted
        findings.append(Finding(
            check_id=f"net:hosts_{lid}", category="ag",
            title=f"hosts: {label} — {len(hit)}/{len(wanted)}",
            status=STATUS_PASS if len(hit) >= len(wanted) * 0.95 else STATUS_FAIL,
            detail=(f"{len(hit)}/{len(wanted)} alan adı hosts ile yönlendirildi "
                    f"(0.0.0.0). Kalan {len(wanted - hit)} uç nokta açık."),
            fix="python -m isowx gen hosts --scope spy,extra -o hosts",
            tier="safe", severity="high" if lid == "spy" else "medium"))

    # 2) update listesi (yalnız maximum/update profili hedeflenir)
    if profile in ("maximum",):
        upd = set(data.domains("update"))
        hit_u = hosts & upd
        findings.append(Finding(
            check_id="net:hosts_update", category="ag",
            title=f"hosts: Windows Update — {len(hit_u)}/{len(upd)}",
            status=STATUS_PASS if len(hit_u) >= len(upd) * 0.95 else STATUS_FAIL,
            detail=(f"Update uçlarının {len(hit_u)}/{len(upd)} kadarı kilitli. "
                    "Tam kilitleme profili bunu ister (risk: docs/GUVENLIK_UYARILARI.md)."),
            fix="python -m isowx gen hosts --scope update -o hosts",
            tier="update", severity="medium"))

    # 3) 3. parti telemetri uçları
    tp = {e["domain"] for e in data.thirdparty_domains() if e["risk"] == "safe"}
    hit_tp = hosts & tp
    findings.append(Finding(
        check_id="net:hosts_thirdparty", category="ag",
        title=f"hosts: 3. parti telemetri — {len(hit_tp)}/{len(tp)}",
        status=STATUS_PASS if len(hit_tp) >= len(tp) * 0.9 else STATUS_FAIL,
        detail=(f"NVIDIA/VS/Office/Edge/Chrome telemetri uçlarının "
                f"{len(hit_tp)}/{len(tp)} kadarı kapalı."),
        fix="python -m isowx gen hosts --scope thirdparty -o hosts",
        tier="safe", severity="medium"))

    # 4) güvenlik duvarı kuralları kurulu mu?
    fw_installed = any(view.firewall_rule_exists(r) for r in
                       (f"{FW_RULE_PREFIX}-Domains", f"{FW_RULE_PREFIX}-Exe",
                        "WindowsSpyBlocker-spy"))
    findings.append(Finding(
        check_id="net:firewall", category="ag",
        title="Güvenlik duvarı giden-kuralları",
        status=STATUS_PASS if fw_installed else STATUS_WARN,
        detail=("Giden trafik kuralları (hosts'un bypass edilme ihtimaline karşı "
                "ikinci kalkan) kurulu" if fw_installed else
                "Giden kuralları YOK — hosts tek başına yeterli değildir "
                "(sabit IP'ye giden trafik hosts'u atlayabilir)."),
        fix="python -m isowx gen firewall -o firewall.ps1",
        tier="safe", severity="medium"))
    return findings
