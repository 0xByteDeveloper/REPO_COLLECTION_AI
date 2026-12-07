"""HTML + JSON rapor motoru — denetim sonuçlarını tek sayfada gösterir.

Rapor tarayıcıda çalışır, dış bağımlılık içermez (offline güvenli).
"""
import html
import json
from datetime import datetime, timezone

from .. import __version__
from .models import STATUS_FAIL, STATUS_PASS, STATUS_WARN

_CSS = """
:root{--bg:#0b0f1a;--card:#131a2b;--line:#223047;--tx:#dbe4f3;--dim:#8296b5;
--good:#2dd4a7;--bad:#ff5d73;--warn:#ffb84d;--acc:#4da3ff}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--tx);font:15px/1.55 'Segoe UI',system-ui,sans-serif;padding:24px}
.wrap{max-width:1100px;margin:0 auto}
h1{font-size:24px;margin-bottom:4px}
h2{font-size:18px;margin:26px 0 10px;color:#fff}
h3{font-size:15px}
.sub{color:var(--dim);margin-bottom:18px}
.grid{display:grid;gap:12px;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));margin:14px 0}
.stat{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px}
.stat .n{font-size:26px;font-weight:700}
.stat .l{color:var(--dim);font-size:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:16px;margin:10px 0}
.score{font-size:44px;font-weight:800}
table{width:100%;border-collapse:collapse;font-size:13px}
th,td{text-align:left;padding:7px 9px;border-bottom:1px solid var(--line);vertical-align:top}
th{color:var(--dim);font-weight:600;font-size:12px;text-transform:uppercase}
.badge{display:inline-block;padding:1px 8px;border-radius:20px;font-size:11px;font-weight:700}
.b-fail{background:#3d1620;color:var(--bad)}
.b-pass{background:#0e332a;color:var(--good)}
.b-warn{background:#3a2c10;color:var(--warn)}
code{background:#0a0e17;border:1px solid var(--line);padding:1px 6px;border-radius:6px;font-size:12px;word-break:break-all}
.dim{color:var(--dim)}
.fix{color:#9fd0ff}
.footer{color:var(--dim);font-size:12px;margin-top:28px;border-top:1px solid var(--line);padding-top:12px}
ul.fp{list-style:none}ul.fp li{padding:6px 0;border-bottom:1px dashed var(--line)}
"""


def _badge(status: str) -> str:
    if status == STATUS_FAIL:
        return '<span class="badge b-fail">AÇIK</span>'
    if status == STATUS_PASS:
        return '<span class="badge b-pass">KAPALI</span>'
    return '<span class="badge b-warn">DİKKAT</span>'


def _tier_badge(tier: str) -> str:
    color = {"safe": "var(--good)", "aggressive": "var(--warn)",
             "choice": "var(--dim)", "perf": "var(--acc)",
             "extreme": "var(--bad)", "update": "var(--acc)"}[tier]
    return (f'<span class="badge" style="background:#0a0e17;color:{color};'
            f'border:1px solid {color}">{tier}</span>')


def render_html(report) -> str:
    e = html.escape
    now = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    parts = []
    a = parts.append
    a("<!doctype html><html lang='tr'><head><meta charset='utf-8'>")
    a("<meta name='viewport' content='width=device-width,initial-scale=1'>")
    a(f"<title>IWX Denetim — {e(report.target)}</title>")
    a(f"<style>{_CSS}</style></head><body><div class='wrap'>")

    # başlık
    a(f"<h1>IWX Denetim Raporu — {e(report.target)}</h1>")
    os = report.os_info or {}
    a(f"<div class='sub'>{e(str(os.get('product','?')))} · build {e(str(os.get('build','?')))} "
      f"· profil: <b>{e(report.profile)}</b> · isowx {__version__} · {now}</div>")

    # skor kartları
    a("<div class='grid'>")
    score_color = ("var(--good)" if report.score >= 80 else
                   "var(--warn)" if report.score >= 50 else "var(--bad)")
    a(f"<div class='stat'><div class='n' style='color:{score_color}'>{report.score}<span style='font-size:16px'>/100</span></div><div class='l'>KAPANIŞ SKORU</div></div>")
    a(f"<div class='stat'><div class='n' style='color:var(--bad)'>{report.failed}</div><div class='l'>AÇIK BULGU</div></div>")
    a(f"<div class='stat'><div class='n' style='color:var(--good)'>{report.passed}</div><div class='l'>KAPALI</div></div>")
    a(f"<div class='stat'><div class='n'>{report.total}</div><div class='l'>TOPLAM DENETİM</div></div>")
    a("</div>")

    # parmak izleri
    if report.fingerprints:
        a("<h2>Editli ISO Parmak İzleri</h2><div class='card'><ul class='fp'>")
        for fp in report.fingerprints:
            oss = "açık kaynak" if fp["open_source"] else "KAPALI KAYNAK — güvenme"
            a(f"<li><b>{e(fp['distro'])}</b> · skor {fp['score']} · {e(fp['confidence'])} · "
              f"<span class='dim'>{oss}</span><br><span class='dim'>{e(fp['note'])}</span></li>")
        a("</ul></div>")

    # bölümler
    for sec in report.sections:
        a(f"<h2>{e(sec.title)} <span class='dim'>({sec.pass_count}/{len(sec.findings)} kapalı)</span></h2>")
        a("<div class='card'><table><tr><th>Durum</th><th>Denetim</th><th>Detay</th><th>Seviye</th></tr>")
        for f in sec.findings:
            a(f"<tr><td>{_badge(f.status)}</td>"
              f"<td><b>{e(f.title)}</b><br><code>{e(f.check_id)}</code></td>"
              f"<td>{e(f.detail)}{('<br><span class=fix>ÇÖZÜM: </span><code>' + e(f.fix) + '</code>') if f.fix and f.status == STATUS_FAIL else ''}</td>"
              f"<td>{_tier_badge(f.tier)}</td></tr>")
        a("</table></div>")

    a(f"<div class='footer'>iso_windows_edit (IWX) v{__version__} — "
      f"veri tabanı: {report.meta.get('istatistik', {})} · "
      f"docs/BLOCKLIST.md · docs/GUVENLIK_UYARILARI.md</div>")
    a("</div></body></html>")
    return "\n".join(parts)


def write(report, out_dir) -> dict:
    """index.html + rapor.json yazar; dosya yollarını döndürür."""
    import pathlib
    out = pathlib.Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    html_path = out / "index.html"
    json_path = out / "rapor.json"
    html_path.write_text(render_html(report), encoding="utf-8")
    json_path.write_text(
        json.dumps(report.to_dict(), indent=1, ensure_ascii=False),
        encoding="utf-8")
    return {"html": str(html_path), "json": str(json_path)}
