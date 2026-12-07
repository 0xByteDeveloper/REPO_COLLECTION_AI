"""Windows Update tam kilidi üretici.

Kullanıcının isteği: update'in gizli telemetri taşımasını / 'yer hazırlamasını'
engellemek. Üç kuşak kilit:
  1. Servisler (wuauserv, UsoSvc, WaaSMedicSvc, DoSvc) + WaaSMedic ACL'si
  2. Politikalar (NoAutoUpdate, internet konum yasağı, sürücü dışlama)
  3. Ağ: 539 update alan adı hosts + giden firewall kuralları

Uyarı: güvenlik yamaları da kesilir. Alternatif 'güvenlik-öncelikli' mod için
docs/GUVENLIK_UYARILARI.md.
"""
from .. import data


def powershell_block() -> str:
    out = []
    out.append("# --- Windows Update tam kilidi (profil: maximum) ---")
    out.append("# DUR: Bu blok güvenlik güncellemelerini de keser!")
    out.append("# Alternatif: yalnız telemetri profilini kullan (safe/aggressive).")
    out.append("")
    out.append("# 1) Servisler")
    for name in ("wuauserv", "UsoSvc", "DoSvc"):
        out.append(f'sc.exe stop "{name}"')
        out.append(f'sc.exe config "{name}" start= disabled')
    out.append("")
    out.append("# 1a) WaaSMedicSvc — korumalı servis; Start=4 çoğu sürümde yeterli,")
    out.append("#     ACL DENY ile kalıcı kilit (geri açmak: -Undo)")
    out.append('IWX-KillService "WaaSMedicSvc" $true')
    out.append("")
    out.append("# 1b) Update zamanlanmış görevleri")
    out.append(r'Get-ScheduledTask -TaskPath "\Microsoft\Windows\WindowsUpdate\" '
               r'-ErrorAction SilentlyContinue | Disable-ScheduledTask')
    out.append(r'Get-ScheduledTask -TaskPath "\Microsoft\Windows\UpdateOrchestrator\" '
               r'-ErrorAction SilentlyContinue | Disable-ScheduledTask')
    out.append(r'Get-ScheduledTask -TaskPath "\Microsoft\Windows\WaaSMedic\" '
               r'-ErrorAction SilentlyContinue | Disable-ScheduledTask')
    out.append("")
    out.append("# 2) Politikalar")
    for path, name, value in (
        (r"SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU", "NoAutoUpdate", 1),
        (r"SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate",
         "DoNotConnectToWindowsUpdateInternetLocations", 1),
        (r"SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate",
         "ExcludeWUDriversInQualityUpdate", 1),
    ):
        out.append(f'reg add "HKLM\\{path}" /v {name} /t REG_DWORD /d {value} /f')
    out.append("")
    out.append("# 3) Ağ kilidi (hosts + firewall) — ayrı dosyalar:")
    out.append("#     python -m isowx gen hosts --scope update -o hosts-update.txt")
    out.append("#     python -m isowx gen firewall --update -o firewall.ps1")
    return "\n".join(out)


def hosts_entries() -> list:
    """Update alan adlarının hosts girdileri."""
    return data.domains("update")
