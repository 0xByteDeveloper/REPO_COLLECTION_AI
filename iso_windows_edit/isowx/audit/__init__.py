"""isowx.audit — denetim algoritmaları (tespit katmanı).

Her denetçi bir SystemView alır ve Finding listesi üretir.
run_all() hepsini çalıştırıp AuditReport döndürür.
"""
from ..core.models import AuditReport, Section, Finding
from .. import data
from . import services as audit_services
from . import tasks as audit_tasks
from . import policies as audit_policies
from . import domains as audit_domains
from . import thirdparty as audit_thirdparty
from . import updates as audit_updates
from . import fingerprints as audit_fingerprints

TIER_LABEL = {
    "safe": "riski yok",
    "aggressive": "işlev kaybı olabilir",
    "choice": "tercihe bağlı",
    "perf": "performans",
    "extreme": "GÜVENLİK KAYBI",
    "update": "update kilidi",
}


def run_all(view, profile: str = "aggressive", target: str = None) -> AuditReport:
    if profile not in data.PROFILES:
        raise ValueError(f"profil {profile} yok; seçenekler: {list(data.PROFILES)}")
    tiers = data.PROFILES[profile]
    report = AuditReport(
        target=target or getattr(view, "_label", str(view)),
        profile=profile,
        os_info=view.os_info(),
    )

    report.sections.append(Section(
        "Servisler", audit_services.audit(view, tiers)))
    report.sections.append(Section(
        "Zamanlanmış Görevler", audit_tasks.audit(view, tiers)))
    report.sections.append(Section(
        "Kayıt Defteri Politika Matrisi", audit_policies.audit(view, tiers)))
    report.sections.append(Section(
        "Ağ Katmanı (hosts + güvenlik duvarı)", audit_domains.audit(view, profile)))
    report.sections.append(Section(
        "3. Parti (NVIDIA / VS / Office / Edge / Chrome)", audit_thirdparty.audit(view)))
    report.sections.append(Section(
        "Windows Update Kilidi", audit_updates.audit(view, profile)))
    report.fingerprints = audit_fingerprints.scan(view)
    report.meta = {
        "profil": profile,
        "tierler": sorted(tiers),
        "istatistik": data.stats(),
    }
    return report
