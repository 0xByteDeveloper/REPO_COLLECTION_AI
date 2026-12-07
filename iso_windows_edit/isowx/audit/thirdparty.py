"""3. parti telemetri denetçisi: NVIDIA / Visual Studio / Office / Edge / Chrome.

Editli Windows'ların (Atlas, Revi, tiny11...) HİÇBİRİNİN kapatmadığı katman.
"""
from ..core.models import Finding, STATUS_PASS, STATUS_FAIL, STATUS_WARN
from .. import data

# registry matrisindeki satıcıya ait politikalar
_VENDOR_KEYS = {
    "nvidia": [],
    "visualstudio": [(r"SOFTWARE\Policies\Microsoft\VisualStudio\SQM Client", "OptIn"),
                     (r"Software\Microsoft\VSCommon\16.0\SQM", "OptIn"),
                     (r"Software\Microsoft\VSCommon\17.0\SQM", "OptIn")],
    "office": [(r"SOFTWARE\Policies\Microsoft\office\common\clienttelemetry", "DisableTelemetry"),
               (r"SOFTWARE\Policies\Microsoft\office\common\clienttelemetry", "SendTelemetry"),
               (r"Software\Policies\Microsoft\office\16.0\osm", "EnableLogging")],
    "edge": [(r"SOFTWARE\Policies\Microsoft\Edge", "DiagnosticData"),
             (r"SOFTWARE\Policies\Microsoft\Edge", "PersonalizationReportingEnabled"),
             (r"SOFTWARE\Policies\Microsoft\Edge", "SendSiteInfoToImproveServices"),
             (r"SOFTWARE\Policies\Microsoft\Edge", "BackgroundModeEnabled")],
    "chrome": [(r"SOFTWARE\Policies\Google\Chrome", "UrlKeyedAnonymizedDataCollectionEnabled"),
               (r"SOFTWARE\Policies\Google\Chrome", "MetricsReportingEnabled")],
}

_VENDOR_LABEL = {
    "nvidia": "NVIDIA sürücü telemetrisi",
    "visualstudio": "Visual Studio / .NET telemetrisi",
    "office": "Office telemetrisi",
    "edge": "Microsoft Edge telemetrisi",
    "chrome": "Google Chrome telemetrisi",
    "google": "Google telemetri uçları",
    "telemetry-general": "Genel telemetri uçları",
    "windows-update-extra": "Update CDN uçları",
}


def audit(view) -> list:
    findings = []
    reg_entries = {(e["path"], e["name"]): e for e in data.registry()}

    # 1) satıcı bazlı politikalar
    for vendor, keys in _VENDOR_KEYS.items():
        if vendor == "nvidia":
            continue  # NVIDIA politikayla değil servis+görev+hosts üçlüsüyle kapanır
        pass_cnt = tot = 0
        for (path, name) in keys:
            e = reg_entries.get((path, name))
            if e is None:
                continue
            tot += 1
            if view.reg_get(e["hive"], e["path"], e["name"]) == e["value"]:
                pass_cnt += 1
        if tot:
            findings.append(Finding(
                check_id=f"tp:policy:{vendor}", category="ucuncu_parti",
                title=f"{_VENDOR_LABEL[vendor]} — {pass_cnt}/{tot} politika",
                status=STATUS_PASS if pass_cnt == tot else
                (STATUS_WARN if pass_cnt else STATUS_FAIL),
                detail=(_VENDOR_LABEL[vendor] + (" — kapanmış" if pass_cnt == tot
                                                 else " — AÇIK (editli ISO'lar bunu kapatmaz!)")),
                fix="python -m isowx gen powershell --profile aggressive -o IWX-Apply.ps1",
                tier="safe", severity="high" if pass_cnt == 0 else "medium"))

    # 2) NVIDIA: servis + görev + hosts üçlüsü
    nv_svc = view.service("NvTelemetry")
    nv_ok = (nv_svc is None) or (nv_svc.get("start") == 4)
    nv_tasks = [t for t in (r"\NvTmMon_{00000000-0000-0000-0000-000000000000}",
                            r"\NvTmRep_{00000000-0000-0000-0000-000000000000}",
                            r"\NvTmRepOnLogon_{00000000-0000-0000-0000-000000000000}")
                if view.task_exists(t)]
    nv_hosts = {e["domain"] for e in data.thirdparty_domains()
                if e["vendor"] == "nvidia" and e["risk"] == "safe"}
    nv_hosts_hit = len(view.hosts_domains() & nv_hosts)
    nv_state = nv_ok and not nv_tasks and nv_hosts_hit >= len(nv_hosts)
    findings.append(Finding(
        check_id="tp:nvidia", category="ucuncu_parti",
        title="NVIDIA telemetri üçlüsü",
        status=STATUS_PASS if nv_state else STATUS_FAIL,
        detail=(f"servis: {'kapalı' if nv_ok else 'AÇIK'} | "
                f"görev: {len(nv_tasks)} aktif | "
                f"hosts: {nv_hosts_hit}/{len(nv_hosts)} uç kapalı"),
        fix="python -m isowx gen powershell --profile aggressive -o IWX-Apply.ps1",
        tier="safe", severity="medium"))

    # 3) riskli (caution) uçların durumu — bilgi amaçlı
    caution = [e for e in data.thirdparty_domains() if e["risk"] == "caution"]
    findings.append(Finding(
        check_id="tp:caution", category="ucuncu_parti",
        title=f"Dikkat gerektiren {len(caution)} uç nokta",
        status=STATUS_WARN,
        detail="Bunları bloklamak işlev bozar (Chrome/VS Code güncellemesi, "
               "App Insights...). Karar senin: docs/BLOCKLIST.md > 3. parti tablosu.",
        fix="python -m isowx gen hosts --scope thirdparty --include-caution -o hosts",
        tier="choice", severity="low"))
    return findings
