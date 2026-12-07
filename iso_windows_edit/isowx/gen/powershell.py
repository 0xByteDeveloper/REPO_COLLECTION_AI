"""Ana PowerShell uygulama betiği üretici (IWX-Apply.ps1).

Tüm katmanları tek betikte birleştirir:
  IWX-KillService fonksiyonu (normal + ACL kalıcı kilit)
  → politika matrisi → görev temizliği → appx sökümü → hosts kurulumu
  → (maximum ise) update kilidi → sonunda otomatik DOĞRULAMA (audit)

Bu, 'tüm projeleri tek projede birleştir' hedefinin çıktı yüzeyidir.
"""
from .. import data, __version__
from . import hosts as gen_hosts
from ..apply import harden, kill_switch, debloat, update_block


def generate(profile: str = "aggressive", permanent: bool = False,
             include_hosts: bool = True) -> str:
    tiers = sorted(data.PROFILES[profile])
    hosts_txt = gen_hosts.generate(
        scopes="spy,extra,thirdparty" + (",update" if profile == "maximum" else ""))
    hosts_lines = hosts_txt.splitlines()

    parts = []
    a = parts.append
    a("<#")
    a("================================================================")
    a(" IWX-Apply.ps1 — iso_windows_edit (IWX) tek-betik uygulayıcı")
    a(f" Profil : {profile}  (tier'ler: {', '.join(tiers)})")
    a(f" Kalıcı servis kilidi (ACL): {'EVET — servisler geri AÇILAMAZ' if permanent else 'hayır'}")
    a(f" Üretim : isowx {__version__} | docs/BLOCKLIST.md")
    a("")
    a(" KULLANIM: Yönetici PowerShell'de:")
    a("   powershell -ExecutionPolicy Bypass -File .\\IWX-Apply.ps1")
    a(" Geri alma (önemli bölümler): docs/GUVENLIK_UYARILARI.md > Geri Alma")
    a("================================================================")
    a("#>")
    a("#Requires -RunAsAdministrator")
    a("")
    a("$ErrorActionPreference = 'Continue'")
    a("$script:Applied = 0; $script:Skipped = 0")
    a("")
    a("# ---------- ortak fonksiyon: servis kill switch ----------")
    a(r"""
function IWX-KillService {
    param([string]$Name, [bool]$Permanent = $false)
    $svc = Get-Service -Name $Name -ErrorAction SilentlyContinue
    if (-not $svc) { Write-Host "  yok (zaten sökülmüş): $Name" -ForegroundColor DarkGray; return }
    try { Stop-Service -Name $Name -Force -ErrorAction SilentlyContinue } catch {}
    sc.exe config "$Name" start= disabled | Out-Null
    if ($Permanent) {
        # ACL DENY: Everyone'in anahtarı değiştirmesini engelle -> Windows bile
        # servisi geri açamaz (WaaSMedic gibi 'onarıcılar' devre dışı).
        $key = "HKLM:\SYSTEM\CurrentControlSet\Services\$Name"
        try {
            $acl = Get-Acl $key
            $rule = New-Object System.Security.AccessControl.RegistryAccessRule(
                "Everyone", "FullControl",
                [System.Security.AccessControl.AccessControlType]::Deny)
            $acl.ResetAccessRule($rule)
            Set-Acl -Path $key -AclObject $acl
            Write-Host "  KALICI kilit: $Name (ACL deny)" -ForegroundColor Yellow
        } catch { Write-Host "  ACL kurulamadi ($Name): $($_.Exception.Message)" -ForegroundColor Red }
    }
    Write-Host "  kapatildi: $Name" -ForegroundColor Green
    $script:Applied++
}
""")
    a("# ---------- 1) Politika matrisi ----------")
    a(harden.powershell_block(profile))
    a("")
    a("# ---------- 2) Servis kill switch ----------")
    a(kill_switch.powershell_block(profile, permanent=permanent))
    a("")
    a("# ---------- 3) Zamanlanmış görevler ----------")
    a(kill_switch.tasks_block(profile))
    a("")
    a("# ---------- 4) AppX sökümü ----------")
    a(debloat.powershell_block(profile))
    a("")
    if include_hosts:
        a("# ---------- 5) hosts kurulumu (yedek alınır) ----------")
        a(r"""$hostsPath = "$env:SystemRoot\System32\drivers\etc\hosts"
Copy-Item $hostsPath "$hostsPath.iwx-backup" -Force -ErrorAction SilentlyContinue
# IWX hosts block (ASCII-only; hosts dosyasi Turkce karakter sevmez)
$hostsBlock = @'
""".rstrip())
        for hl in hosts_lines:
            # sadece girdi satırları + ASCII yorumlar gömülür
            if hl.startswith("0.0.0.0 ") or hl.startswith("# ---") or \
               hl.startswith("# ===="):
                a(hl)
            elif hl.startswith("#"):
                a("# " + hl[2:].encode("ascii", "replace").decode())
        a(r"""'@
Add-Content -Path $hostsPath -Value "`r`n$hostsBlock" -Encoding Ascii
Write-Host "hosts blogu eklendi (yedek: hosts.iwx-backup)" -ForegroundColor Green
ipconfig /flushdns | Out-Null
""")
    if profile == "maximum":
        a("# ---------- 6) Windows Update tam kilidi ----------")
        a(update_block.powershell_block())
        a("")
    a("# ---------- 7) Doğrulama (audit) ----------")
    a(r"""Write-Host "`n=== IWX doğrulama özeti ===" -ForegroundColor Cyan
$fail = 0
foreach ($s in @('DiagTrack','dmwappushservice','WerSvc','MapsBroker')) {
    $svc = Get-Service $s -ErrorAction SilentlyContinue
    if ($svc -and $svc.StartType -ne 'Disabled') { Write-Host "  HALEN ACIK: $s" -ForegroundColor Red; $fail++ }
}
if ((Get-ItemProperty "HKLM:\SOFTWARE\Policies\Microsoft\Windows\DataCollection" -ErrorAction SilentlyContinue).AllowTelemetry -ne 0) {
    Write-Host "  AllowTelemetry hala acik" -ForegroundColor Red; $fail++
}
if ($fail -eq 0) { Write-Host "  temel katmanlar KAPALI - basari" -ForegroundColor Green }
else { Write-Host "  $fail ogre dikkat!" -ForegroundColor Yellow }
Write-Host "Kanitlama icin Wireshark/tshark calistir (docs/BLOCKLIST.md > Doğrulama)."
""")
    a("")
    a("# IWX-Apply.ps1 sonu")
    return "\n".join(parts)
