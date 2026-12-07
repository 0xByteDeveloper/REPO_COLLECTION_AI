"""AppX (Mağaza uygulaması) söküm listesi üretici.

İlke: korunan uygulamalar (Store, Terminal, Notepad, Paint, Hesap Makinesi,
Snipping Tool) ASLA silinmez — data/appx.json > protected.
"""
from .. import data


def powershell_block(profile: str = "aggressive") -> str:
    tiers = set(data.PROFILES[profile])
    # appx'te 'choice' however katmanı aggressive'te istenmez; yalnız maximum'da
    if "choice" not in tiers:
        tiers.discard("choice")
    tiers.discard("update")
    tiers.discard("extreme")
    protected = set(data._load("appx")["protected"])
    out = ["# --- AppX sökümü (korunanlar hariç) ---"]
    for e in data.appx():
        if e["name"] in protected:
            continue
        if e["tier"] not in tiers:
            continue
        out.append(
            f'# {e["display"]}')
        out.append(
            f'Get-AppxPackage "{e["name"]}" -AllUsers | Remove-AppxPackage '
            f'-ErrorAction SilentlyContinue')
        out.append(
            f'Get-AppxProvisionedPackage -Online | Where-Object '
            f'{{ $_.DisplayName -like "{e["name"]}" }} | '
            f'Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue')
    out.append("")
    out.append("# Korunanlar (dokunulmaz): " + ", ".join(sorted(protected)))
    return "\n".join(out)
