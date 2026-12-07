"""Kalıcı servis kapatma (kill switch).

İki seviye:
  normal    — Stop + Start=4 (geri açılabilir)
  permanent — üstüne ACL DENY: servis anahtarını herkesten (SYSTEM dahil) yoksayar
              → Windows bile geri AÇAMAZ (kullanıcı istedi: 'bir daha açılmasın')

Geri alma: IWX-KillSwitch.ps1 -Undo servis_adı (ACL'yi temizler).
"""
from .. import data


def powershell_block(profile: str = "aggressive", permanent: bool = False,
                     include_choice: bool = False) -> str:
    tiers = set(data.PROFILES[profile])
    if include_choice:
        tiers.add("choice")
    if "update" in tiers:
        # update servisleri update_block.py'nin işi; burada çakışma olmasın
        tiers.discard("update")
    out = []
    out.append("# --- Servis kill switch (%s, permanent=%s) ---"
               % (profile, "EVET — geri açılamaz" if permanent else "hayır"))
    for e in data.services():
        if e["tier"] not in tiers:
            continue
        name = e["name"]
        is_template = "(" in e["display"] and "şablon" in e["display"]
        if is_template:
            base = name
            out.append(
                f"# şablonlu servis: {base}_* varyantları için döngü")
            out.append(
                f'Get-Service "{base}_*" -ErrorAction SilentlyContinue | '
                f'ForEach-Object {{ IWX-KillService $_.Name ${str(permanent).lower()} }}')
        else:
            out.append(f'IWX-KillService "{name}" ${str(permanent).lower()}')
    out.append("")
    out.append("# IWX-KillService fonksiyonu tools/IWX-KillSwitch.ps1 içindedir;")
    out.append("# betik tümüyle: python -m isowx gen powershell ile üretilir.")
    return "\n".join(out)


def tasks_block(profile: str = "aggressive") -> str:
    tiers = data.PROFILES[profile]
    out = ["# --- Zamanlanmış görev temizliği ---"]
    for e in data.tasks():
        if e["tier"] not in tiers:
            continue
        parts = [p for p in e["path"].split("\\") if p]
        task_name = parts[-1]
        task_path = "\\" + "\\".join(parts[:-1] + [""]) if len(parts) > 1 else "\\"
        out.append(
            f'Unregister-ScheduledTask -TaskName "{task_name}" '
            f'-TaskPath "{task_path}" -Confirm:$false -ErrorAction SilentlyContinue')
    return "\n".join(out)
