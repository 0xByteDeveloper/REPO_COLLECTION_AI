"""isowx.data — gömülü veri tabanları (üretici: scripts/build_data.py).

Kaynaklar:
- WindowsSpyBlocker (crazy-max, MIT): spy 347 / extra 400 / update 539 alan adı
- Küratörlü matris: Sophia Script, O&O ShutUp10++, Atlas OS, Win11Debloat,
  Winhance, EXLOUD ve resmî Microsoft/Edge/Chrome/VS dokümanlarından derlenen
  kamuya açık ayarlar (bkz. docs/KAYNAK_ESLEME.md).
"""
import json
from functools import lru_cache
from pathlib import Path

DATA_DIR = Path(__file__).resolve().parent

TIERS = ("safe", "aggressive", "choice", "perf", "extreme", "update")
PROFILES = {
    # profil -> dahil edilen tier'ler (kademeli)
    "safe": {"safe"},
    "aggressive": {"safe", "aggressive", "perf"},
    "maximum": {"safe", "aggressive", "perf", "choice", "extreme", "update"},
}


@lru_cache(maxsize=None)
def _load(name: str) -> dict:
    path = DATA_DIR / f"{name}.json"
    if not path.exists():
        raise FileNotFoundError(f"Veri dosyası yok: {path} (scripts/build_data.py çalıştır)")
    return json.loads(path.read_text(encoding="utf-8"))


def domains(list_id: str) -> list[str]:
    """list_id: spy | extra | update | thirdparty"""
    if list_id == "thirdparty":
        return [e["domain"] for e in _load("domains_thirdparty")["entries"]]
    return _load(f"domains_{list_id}")["domains"]


def services() -> list[dict]:
    return _load("services")["entries"]


def tasks() -> list[dict]:
    return _load("tasks")["entries"]


def registry() -> list[dict]:
    return _load("registry")["entries"]


def appx() -> list[dict]:
    return _load("appx")["entries"]


def thirdparty_domains() -> list[dict]:
    return _load("domains_thirdparty")["entries"]


def fingerprints() -> list[dict]:
    return _load("fingerprints")["entries"]


def stats() -> dict:
    return {
        "domains_spy": len(domains("spy")),
        "domains_extra": len(domains("extra")),
        "domains_update": len(domains("update")),
        "domains_thirdparty": len(thirdparty_domains()),
        "services": len(services()),
        "tasks": len(tasks()),
        "registry": len(registry()),
        "appx": len(appx()),
        "fingerprints": len(fingerprints()),
    }


def selfcheck() -> list[str]:
    """Veri bütünlüğü denetimi; hata listesi döndürür (boş = sorunsuz)."""
    errors = []
    s = stats()
    if s["domains_spy"] != 347:
        errors.append(f"spy listesi 347 tekil olmalı, {s['domains_spy']} geldi")
    if s["domains_extra"] != 399:
        errors.append(f"extra listesi 399 tekil olmalı (400 satır, 1 tekrar), "
                      f"{s['domains_extra']} geldi")
    if s["domains_update"] != 538:
        errors.append(f"update listesi 538 tekil olmalı (539 satır, 1 tekrar), "
                      f"{s['domains_update']} geldi")
    # alan adı benzersizliği (liste İÇİNDE) + biçim
    for lid in ("spy", "extra", "update"):
        seen_in_list = set()
        for d in domains(lid):
            if d in seen_in_list:
                errors.append(f"liste içi tekrar ({lid}): {d}")
            seen_in_list.add(d)
            if not d or " " in d:
                errors.append(f"bozuk alan adı: {d!r}")
    # not: listeler ARASI kesişim (spy∩update vb.) normaldir — kapanış sırası
    # hosts dosyasında tekrar üretmez (gen/hosts kapsam bazlı yazar)
    # tier geçerliliği
    for e in services():
        if e["tier"] not in TIERS:
            errors.append(f"servis tier bozuk: {e['name']}")
    for e in registry():
        if e["tier"] not in TIERS:
            errors.append(f"registry tier bozuk: {e['path']}\\{e['name']}")
        if e["type"] != "DWORD":
            errors.append(f"DWORD dışı tür: {e['path']}\\{e['name']}")
    # appx korumalıları asla listede olmasın
    protected = set(_load("appx")["protected"])
    for e in appx():
        if e["name"] in protected:
            errors.append(f"korumalı appx silme listesinde: {e['name']}")
    # parmak izi işaretleri
    for f in fingerprints():
        if not f["markers"]:
            errors.append(f"parmak izi işareti yok: {f['distro']}")
    return errors
