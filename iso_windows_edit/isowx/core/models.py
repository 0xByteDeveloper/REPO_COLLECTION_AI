"""isowx.core.models — denetim bulguları ve rapor modelleri."""
from dataclasses import dataclass, field, asdict

STATUS_FAIL = "FAIL"   # izleme açık / istenen durum yok
STATUS_PASS = "PASS"   # kapalı / istenen durumda
STATUS_WARN = "WARN"   # kısmen kapalı / bilgi


@dataclass
class Finding:
    check_id: str
    category: str          # servisler | gorevler | politika | ag | ucuncu_parti | update | parmak_izi
    title: str
    status: str            # PASS | FAIL | WARN
    detail: str
    fix: str = ""          # uygulanabilir komut / politika
    tier: str = "safe"
    severity: str = "high"  # high | medium | low

    def to_dict(self) -> dict:
        return asdict(self)


@dataclass
class Section:
    title: str
    findings: list = field(default_factory=list)

    @property
    def pass_count(self) -> int:
        return sum(1 for f in self.findings if f.status == "PASS")

    @property
    def fail_count(self) -> int:
        return sum(1 for f in self.findings if f.status == "FAIL")


@dataclass
class AuditReport:
    target: str                     # denetlenen hedefin adı (iso, json, mock profili)
    profile: str = "aggressive"     # hangi tier profiliyle karşılaştırıldı
    os_info: dict = field(default_factory=dict)
    sections: list = field(default_factory=list)
    fingerprints: list = field(default_factory=list)
    meta: dict = field(default_factory=dict)

    @property
    def total(self) -> int:
        return sum(len(s.findings) for s in self.sections)

    @property
    def passed(self) -> int:
        return sum(s.pass_count for s in self.sections)

    @property
    def failed(self) -> int:
        return sum(s.fail_count for s in self.sections)

    @property
    def score(self) -> int:
        """0-100: gizlilik/performans kapanış skoru."""
        if self.total == 0:
            return 0
        return round(100 * self.passed / self.total)

    def to_dict(self) -> dict:
        return {
            "target": self.target,
            "profile": self.profile,
            "score": self.score,
            "os_info": self.os_info,
            "passed": self.passed,
            "failed": self.failed,
            "total": self.total,
            "fingerprints": self.fingerprints,
            "sections": [
                {"title": s.title, "pass": s.pass_count, "fail": s.fail_count,
                 "findings": [f.to_dict() for f in s.findings]}
                for s in self.sections
            ],
            "meta": self.meta,
        }
