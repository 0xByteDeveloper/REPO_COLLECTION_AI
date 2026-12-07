"""Denetçi davranış testleri (mock görünümlerle)."""
from isowx.core.collectors import MockSystemView
from isowx.audit import run_all


def _find(report, check_id):
    for sec in report.sections:
        for f in sec.findings:
            if f.check_id == check_id:
                return f
    return None


def test_vanilla_is_insecure():
    rep = run_all(MockSystemView(), profile="aggressive",
                  target="test-vanilla")
    assert rep.score < 15
    assert rep.failed > 100
    # çekirdek telemetri servisleri AÇIK olmalı
    f = _find(rep, "svc:DiagTrack")
    assert f is not None and f.status == "FAIL"
    f = _find(rep, "reg:HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\\AllowTelemetry")
    assert f is not None and f.status == "FAIL"
    # vanilla'da parmak izi YANLIŞ POZİTİF olmamalı
    strong = [fp for fp in rep.fingerprints if fp["confidence"] in ("yüksek", "olası")]
    assert strong == [], strong


def test_edited_image_has_gaps():
    """Editli (Atlas benzeri) imaj: safe tier kapalı AMA kalanlar açık."""
    view = MockSystemView(edited=True, distro="AtlasOS")
    rep = run_all(view, profile="aggressive", target="test-editli")
    # Atlas tanınmalı
    strong = [fp for fp in rep.fingerprints if fp["confidence"] == "yüksek"]
    assert any("Atlas" in fp["distro"] for fp in strong)
    # safe servis kapalı (PASS), aggressive açık (FAIL)
    f = _find(rep, "svc:DiagTrack")
    assert f is not None and f.status == "PASS"
    f = _find(rep, "svc:WSearch")
    assert f is not None and f.status == "FAIL"
    # hosts katmanı hâlâ açık (editliler hosts kurmaz)
    f = _find(rep, "net:hosts_spy")
    assert f is not None and f.status == "FAIL"
    # 3. parti katmanı hâlâ açık
    f = _find(rep, "tp:policy:visualstudio")
    assert f is not None and f.status == "FAIL"
    # skor vanilla'dan çok ama tam değil
    assert 50 <= rep.score < 95


def test_profile_filtering():
    view = MockSystemView()
    rep_safe = run_all(view, profile="safe", target="t")
    rep_max = run_all(view, profile="maximum", target="t")
    assert rep_safe.total < rep_max.total
    # maximum'ta update denetimi FAIL bekle (kilit yok)
    f = _find(rep_max, "upd:policies")
    assert f is not None and f.status == "FAIL"


def test_report_json_roundtrip(tmp_path):
    from isowx.core.report import write as write_report
    rep = run_all(MockSystemView(), profile="safe", target="t")
    paths = write_report(rep, tmp_path / "r")
    import json
    d = json.loads((tmp_path / "r" / "rapor.json").read_text(encoding="utf-8"))
    assert d["score"] == rep.score
    assert (tmp_path / "r" / "index.html").stat().st_size > 5000
