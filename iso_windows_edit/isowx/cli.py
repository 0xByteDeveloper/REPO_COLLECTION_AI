"""isowx CLI — python -m isowx <komut>"""
import argparse
import json
import sys
from pathlib import Path

from . import __version__, data
from .core.collectors import MockSystemView, PowerShellJsonView, HiveView
from .core.report import write as write_report
from .audit import run_all
from .gen import hosts as gen_hosts
from .gen import firewall as gen_firewall
from .gen import powershell as gen_powershell
from .integrations import adapters


def _cmd_selfcheck(_args) -> int:
    errors = data.selfcheck()
    if errors:
        print("VERİ TABANI HATALARI:")
        for e in errors:
            print("  -", e)
        return 1
    print("Veri tabanı doğrulandı:")
    for k, v in data.stats().items():
        print(f"  {k:22} {v}")
    return 0


def _cmd_list(args) -> int:
    what = args.what
    if what == "services":
        print(f"{'SERVİS':24} {'TIER':12} {'RİSK':10} NE İŞE YARAR")
        for e in data.services():
            print(f"{e['name']:24} {e['tier']:12} {e['tier']:10} {e['role'][:70]}")
    elif what == "tasks":
        for e in data.tasks():
            print(f"[{e['tier']:11}] {e['path']}")
    elif what == "registry":
        for e in data.registry():
            print(f"[{e['tier']:11}] {e['hive']}\\{e['path']}\\{e['name']} = {e['value']}")
    elif what == "appx":
        for e in data.appx():
            print(f"[{e['tier']:11}] {e['name']:42} {e['display']}")
    elif what == "perf":
        print(f"{'PERF TWEAK':42} {'TİER':12} {'RAM':16} ETKİ")
        for e in data.perf():
            print(f"{e['name'][:41]:42} {e['tier']:12} {e['ram']:16} {e['effect'][:60]}")
    elif what == "svchost":
        print("KULLANICI GÖZLEMİ ÇÖZÜMÜ (x3.3): svchost bir kılıftır, suçlu İÇİNDEKİ servistir\n")
        for m in data.svchost_map():
            print(f"▸ {m['service']}  ({m['svchost_group']})")
            print(f"  ne: {m['what']}")
            print(f"  uçlar: {', '.join(m['endpoints'])}")
            print(f"  çözüm: {m['fix']}\n")
    elif what == "drivers":
        print("KERNEL/ETW TARAFI (x3.3) — 'kernel telemetri sürücüsü' yok, ETW oturumları var\n")
        for e in data.drivers():
            print(f"▸ {e['name']} [{e['kind']}]")
            print(f"  ne: {e['what']}")
            print(f"  denetle: {e['check']}")
            print(f"  çözüm: {e['fix']} · risk: {e['risk']}\n")
    elif what == "watchdog":
        w = data.wu_watchdog()
        print("UPDATE GERİ AÇMA VEKTÖRLERİ (x3.3)\n" + w["purpose"] + "\n")
        for v in w["vectors"]:
            print(f"▸ {v['vector']}\n  nasıl: {v['how']}\n  önlem: {v['counter']}\n")
    elif what == "vanilla":
        print("VANILLA DIFF — fabrika değerleri vs kilitli değerler")
        for e in data.vanilla():
            print(f"▸ {e['policy']}: vanilla={e['vanilla']} → kilitli={e['locked']}  ({e['meaning']})")
    elif what == "domains":
        scope = args.scope or "spy"
        doms = data.domains(scope) if scope != "thirdparty" else \
            [d["domain"] for d in data.thirdparty_domains()]
        for d in doms:
            print(d)
        print(f"# toplam {len(doms)} ({scope})", file=sys.stderr)
    else:
        print("liste türü: services | tasks | registry | appx | perf | svchost | "
              "drivers | watchdog | vanilla | domains")
    return 0


def _view_for(target: str):
    p = Path(target)
    if p.suffix.lower() == ".json":
        return PowerShellJsonView(str(p)), str(p)
    if p.is_dir() and (p / "Windows").exists():
        return HiveView(str(p)), str(p)
    if p.suffix.lower() in (".iso", ".wim", ".esd"):
        raise SystemExit(
            "ISO/WIM hedefi için önce ayıkla:\n"
            "  tools/image-audit.sh <iso>        (Linux: 7z + wimlib)\n"
            "  ya da Windows'ta: DISM /Apply-Image ile dizine uygula,\n"
            "  sonra: python -m isowx audit <uygulanmış-dizin>")
    raise SystemExit(f"Hedef anlaşılamadı: {target} "
                     "(.json canlı döküm, dizin offline imaj olur)")


def _cmd_audit(args) -> int:
    view, label = _view_for(args.target)
    report = run_all(view, profile=args.profile, target=label)
    out = Path(args.out) if args.out else Path("iwx-rapor")
    paths = write_report(report, out)
    print(f"Skor: {report.score}/100 · açık: {report.failed} · kapalı: {report.passed}")
    for fp in report.fingerprints:
        print(f"  Parmak izi: {fp['distro']} ({fp['confidence']}, skor {fp['score']})")
    print(f"Rapor: {paths['html']}")
    return 0


def _cmd_live_audit(_args) -> int:
    ps = Path(__file__).resolve().parent.parent / "tools" / "IWX-LiveAudit.ps1"
    print("Canlı Windows'ta (yönetici PowerShell) şunu çalıştır:")
    print(f"  powershell -ExecutionPolicy Bypass -File \"{ps}\" -OutJson iwx-live.json")
    print("Sonra raporu üret:")
    print("  python -m isowx audit iwx-live.json --profile aggressive")
    return 0


def _cmd_demo(args) -> int:
    out = Path(args.out) if args.out else Path("reports/sample-demo")
    results = {}
    for label, edited, distro in (("vanilla Windows 11 (denetim)", False, None),
                                  ("editli imaj - Atlas benzeri (denetim)", True, "AtlasOS")):
        view = MockSystemView(edited=edited, distro=distro, label=label)
        rep = run_all(view, profile=args.profile, target=label)
        sub = out / ("vanilla" if not edited else "editli")
        paths = write_report(rep, sub)
        results["vanilla" if not edited else "editli"] = {
            "score": rep.score, "failed": rep.failed, "passed": rep.passed,
            "total": rep.total, "report": paths["html"],
            "fingerprints": rep.fingerprints}
        print(f"[{label}] skor {rep.score}/100 · açık {rep.failed} · kapalı {rep.passed}")
    # örnek uygulama paketi de üret
    apply_dir = out / "apply"
    apply_dir.mkdir(parents=True, exist_ok=True)
    (apply_dir / "IWX-Apply.ps1").write_text(
        gen_powershell.generate(profile=args.profile), encoding="utf-8")
    (apply_dir / "IWX-Harden.reg").write_text(
        __import__("isowx.apply.harden", fromlist=["reg_file"]).reg_file(args.profile),
        encoding="utf-8")
    (apply_dir / "hosts").write_text(
        gen_hosts.generate("spy,extra,thirdparty"), encoding="utf-8")
    (apply_dir / "firewall.ps1").write_text(
        gen_firewall.generate(), encoding="utf-8")
    results["apply_paketi"] = str(apply_dir)
    (out / "ozet.json").write_text(
        json.dumps(results, indent=1, ensure_ascii=False), encoding="utf-8")
    print(f"Demo raporları: {out}")
    return 0


def _cmd_gen(args) -> int:
    out = Path(args.out)
    if args.what == "hosts":
        text = gen_hosts.generate(scopes=args.scope or "spy,extra,thirdparty",
                                  include_caution=args.include_caution)
    elif args.what == "firewall":
        text = gen_firewall.generate(update=args.update, include_edge=args.include_edge)
    elif args.what == "powershell":
        text = gen_powershell.generate(profile=args.profile, permanent=args.permanent)
    elif args.what == "reg":
        text = __import__("isowx.apply.harden", fromlist=["reg_file"]).reg_file(args.profile)
    elif args.what == "simplewall":
        text = _gen_simplewall()
    elif args.what == "adguard":
        text = _gen_adguard()
    elif args.what == "unattend":
        text = _gen_unattend()
    elif args.what == "watchdog":
        text = _gen_watchdog()
    elif args.what == "playbook":
        text = _gen_playbook(args.profile)
    else:
        raise SystemExit("ne üretilecek: hosts | firewall | powershell | reg | "
                         "simplewall | adguard | unattend | watchdog | playbook")
    out.parent.mkdir(parents=True, exist_ok=True) if str(out.parent) else None
    out.write_text(text, encoding="utf-8")
    print(f"üretildi: {out} ({len(text.splitlines())} satır)")
    return 0


def _gen_simplewall() -> str:
    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<!-- IWX simplewall kuralları — Rules > Import -->', '<rules version="1">']
    for name, path in (("IWX DiagTrack (svchost içi)", "%SystemRoot%\\\\System32\\\\svchost.exe"),
                       ("IWX CompatTelRunner", "%SystemRoot%\\\\System32\\\\CompatTelRunner.exe"),
                       ("IWX DeviceCensus", "%SystemRoot%\\\\System32\\\\DeviceCensus.exe"),
                       ("IWX wsqmcons (CEIP)", "%SystemRoot%\\\\System32\\\\wsqmcons.exe")):
        lines += [f'  <rule name="{name}" action="block" direction="out" '
                  f'protocol="any" enabled="true">',
                  f'    <item>{path}</item>', '  </rule>']
    lines.append('</rules>')
    return "\n".join(lines) + "\n"


def _gen_adguard() -> str:
    out = [f"! IWX telemetri filtresi v{__import__('isowx').__version__}"]
    for tag, lst in (("Microsoft telemetri", data.domains("spy")),
                     ("Microsoft ek", data.domains("extra")),
                     ("3. parti", [d["domain"] for d in data.thirdparty_domains()])):
        out.append(f"\n! --- {tag} ---")
        out += [f"||{d}^" for d in lst]
    return "\n".join(out) + "\n"


def _gen_unattend() -> str:
    return '''<?xml version="1.0" encoding="utf-8"?>
<!-- IWX autounattend — ISO köküne koy -->
<unattend xmlns="urn:schemas-microsoft-com:unattend">
  <settings pass="specialize">
    <component name="Microsoft-Windows-Deployment" processorArchitecture="amd64" publicKeyToken="31bf3856ad364e35" language="neutral" versionScope="nonSxS">
      <RunSynchronous>
        <RunSynchronousCommand wcm:action="add">
          <Order>1</Order>
          <Path>reg add HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection /v AllowTelemetry /t REG_DWORD /d 0 /f</Path>
        </RunSynchronousCommand>
      </RunSynchronous>
    </component>
  </settings>
</unattend>
'''


def _gen_watchdog() -> str:
    out = ["# IWX-Watchdog — update geri açılma bekçisi (x3.3)",
           "# Kayıt: schtasks /Create /TN IWX-Watchdog /SC MINUTE /MO 5 /TR "
           "\"powershell -WindowStyle Hidden -ExecutionPolicy Bypass -File IWX-Watchdog.ps1\" /RU SYSTEM /RL HIGHEST /F",
           "$log = \"$env:ProgramData\\\\IWX\\\\watchdog.log\"",
           "New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null"]
    for s in ("wuauserv", "UsoSvc", "WaaSMedicSvc", "DoSvc", "BITS"):
        out += [f"$svc = Get-Service {s} -ErrorAction SilentlyContinue",
                "if ($svc -and $svc.Status -eq 'Running') {",
                "  Stop-Service $svc -Force -ErrorAction SilentlyContinue",
                f"  Add-Content $log \"$(Get-Date -f s) GERİ AÇILDI+KAPATILDI: {s}\"",
                "}"]
    return "\n".join(out) + "\n"


def _gen_playbook(profile: str) -> str:
    import json as _json
    tiers = data.PROFILES[profile]
    actions = []
    for p in data.registry():
        if p["tier"] not in tiers:
            continue
        actions.append({"action": "registryWrite", "hive": p["hive"],
                        "key": p["path"], "valueName": p["name"],
                        "type": "regDword", "data": p["value"]})
    for s in data.services():
        if s["tier"] not in tiers:
            continue
        actions.append({"action": "serviceState", "service": s["name"],
                        "state": "disabled"})
    return _json.dumps({"name": "IWX telemetri kilidi (AME Wizard playbook)",
                        "version": __import__("isowx").__version__,
                        "description": "iso_windows_edit tarafından üretildi",
                        "actions": actions}, indent=1, ensure_ascii=False)


def _cmd_integrations(_args) -> int:
    print(adapters.report())
    return 0


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        prog="isowx",
        description="iso_windows_edit (IWX) — Windows ISO denetleyici + telemetri kapatma orkestratörü")
    ap.add_argument("--version", action="version", version="isowx " + __version__)
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("selfcheck", help="gömülü veri tabanını doğrula").set_defaults(
        func=_cmd_selfcheck)

    p_list = sub.add_parser("list", help="listeleri göster")
    p_list.add_argument("what", choices=["services", "tasks", "registry", "appx",
                                          "perf", "svchost", "drivers", "watchdog",
                                          "vanilla", "domains"])
    p_list.add_argument("--scope", help="domains için: spy|extra|update|thirdparty")
    p_list.set_defaults(func=_cmd_list)

    p_audit = sub.add_parser("audit", help="imaj/canlı döküm denetle")
    p_audit.add_argument("target", help="iwx-live.json (canlı) veya uygulanmış imaj dizini")
    p_audit.add_argument("--profile", default="aggressive",
                         choices=list(data.PROFILES))
    p_audit.add_argument("--out", default="iwx-rapor")
    p_audit.set_defaults(func=_cmd_audit)

    sub.add_parser("live-audit", help="canlı sistem denetimi talimatı").set_defaults(
        func=_cmd_live_audit)

    p_demo = sub.add_parser("demo", help="örnek denetim raporları üret (mock)")
    p_demo.add_argument("--profile", default="aggressive", choices=list(data.PROFILES))
    p_demo.add_argument("--out", default="reports/sample-demo")
    p_demo.set_defaults(func=_cmd_demo)

    p_gen = sub.add_parser("gen", help="betik/dosya üret")
    p_gen.add_argument("what", choices=["hosts", "firewall", "powershell", "reg",
                                        "simplewall", "adguard", "unattend",
                                        "watchdog", "playbook"])
    p_gen.add_argument("-o", "--out", required=True)
    p_gen.add_argument("--scope", help="hosts: spy,extra,update,thirdparty")
    p_gen.add_argument("--include-caution", action="store_true",
                       help="hosts: işlev bozan uçları da ekle")
    p_gen.add_argument("--update", action="store_true", help="firewall: update uçları")
    p_gen.add_argument("--include-edge", action="store_true",
                       help="firewall: msedge.exe'yi de tam engelle")
    p_gen.add_argument("--profile", default="aggressive", choices=list(data.PROFILES))
    p_gen.add_argument("--permanent", action="store_true",
                       help="powershell: servisleri ACL ile kalıcı kapat")
    p_gen.set_defaults(func=_cmd_gen)

    sub.add_parser("integrations", help="harici araç tespiti").set_defaults(
        func=_cmd_integrations)
    return ap


def main(argv=None) -> int:
    args = build_parser().parse_args(argv)
    return args.func(args)
