"""Politika matrisi uygulayıcı: .reg dosyası + PowerShell satırları üretir.

Offline ISO için: offline hive eşlemeleri data'daki 'offline' alanındadır;
uygulama tools/IWX-OfflineApply.ps1 (DISM/reg load) üzerinden yapılır.
"""
from .. import data


def reg_file(profile: str = "aggressive") -> str:
    """Windows Kayıt Defteri içe aktarma dosyası (.reg) üretir."""
    tiers = data.PROFILES[profile]
    lines = ["Windows Registry Editor Version 5.00",
             "",
             f"; IWX politika matrisi — profil: {profile} "
             f"(tier'ler: {', '.join(sorted(tiers))})",
             "; isowx " + __import__("isowx").__version__]
    current_key = None
    for e in sorted(data.registry(), key=lambda x: (x["hive"], x["path"])):
        if e["tier"] not in tiers:
            continue
        key = f'[{e["hive"]}\\{e["path"]}]'
        if key != current_key:
            lines += ["", key]
            current_key = key
        if e["tier"] == "extreme":
            lines.append(f"; DİKKAT (extreme/VBS): {e['purpose']}")
        lines.append(f'"{e["name"]}"=dword:{int(e["value"]):08x}')
    return "\r\n".join(lines) + "\r\n"


def powershell_block(profile: str = "aggressive") -> str:
    """Aynı matrisin PowerShell karşılığı (reg add)."""
    tiers = data.PROFILES[profile]
    out = ["# --- Politika matrisi (%s profili, %d politika) ---"
           % (profile, len([e for e in data.registry() if e["tier"] in tiers]))]
    for e in data.registry():
        if e["tier"] not in tiers:
            continue
        out.append(
            'reg add "{hive}\\{path}" /v {name} /t REG_{type} /d {value} /f'
            .format(hive=e["hive"], path=e["path"], name=e["name"],
                    type=e["type"], value=e["value"]))
    return "\n".join(out)


def offline_plan(profile: str = "aggressive") -> list:
    """Offline imaj için plan: hangi kovan dosyasına hangi anahtar.
    tools/IWX-OfflineApply.ps1 bu planı 'reg load' ile uygular."""
    tiers = data.PROFILES[profile]
    plan = []
    for e in data.registry():
        if e["tier"] not in tiers:
            continue
        plan.append({
            "hive_file": e["offline"]["hive_file"],
            "key": e["offline"]["key"],
            "name": e["name"],
            "type": e["type"],
            "value": e["value"],
            "tier": e["tier"],
            "purpose": e["purpose"],
        })
    return plan
