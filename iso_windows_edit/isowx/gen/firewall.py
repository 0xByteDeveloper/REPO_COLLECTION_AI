"""Güvenlik duvarı betiği üretici.

hosts tek başına yetmez: uygulama sabit IP'ye giderse hosts'u atlar.
İki tür kural:
  A) Telemetri İKİLİLERİNE giden kural (en güvenli):
     CompatTelRunner.exe, DeviceCensus.exe, wsqmcons.exe, NvTelemetry*.exe...
  B) (Opsiyonel) -Resolve ile alan adlarını IP'ye çözümleyip IP kuralı kurar
     (WindowsSpyBlocker yaklaşımı; IP'ler değişebilir, betik yenilenmelidir)
"""
from .. import data

# Windows + NVIDIA telemetri ikilileri (göreceli Windows dizininden)
_TELEMETRY_EXES = [
    r"%SystemRoot%\System32\CompatTelRunner.exe",
    r"%SystemRoot%\System32\DeviceCensus.exe",
    r"%SystemRoot%\System32\wsqmcons.exe",
    r"%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe",
    r"%ProgramFiles%\NVIDIA Corporation\NvTelemetry\NvTelemetry.exe",
    r"%ProgramFiles%\NVIDIA Corporation\NvTelemetry\NvTelemetryContainer.exe",
]


def generate(update: bool = False, include_edge: bool = False) -> str:
    lines = [
        "# IWX giden-trafik güvenlik duvarı betiği",
        "# Yönetici PowerShell'de çalıştır: Set-ExecutionPolicy Bypass -Scope Process",
        "# ============================================================",
        "$ErrorActionPreference = 'SilentlyContinue'",
        "",
    ]
    lines.append("# --- A) Telemetri ikililerine giden YASAK ---")
    for exe in _TELEMETRY_EXES:
        if "msedge" in exe and not include_edge:
            lines.append("# (Edge ikilisi varsayılan olarak YASAKLANMAZ: tarayıcı lazım;")
            lines.append("#   -IncludeEdge ile üretirsen tam kilit olur)")
            continue
        name = exe.split("\\")[-1]
        lines.append(
            f'New-NetFirewallRule -DisplayName "IWX-Block-Exe: {name}" '
            f'-Direction Outbound -Program "{exe}" -Action Block | Out-Null')
    lines.append("")
    lines.append("# --- B) WindowsSpyBlocker yaklaşımı: alan adı -> IP kuralları ---")
    lines.append("# IP'ler değişebilir; betiği ayda bir yeniden üret/çalıştır.")
    scopes = ["spy", "extra"] + (["update"] if update else [])
    for scope in scopes:
        lines.append(f"$domains_{scope} = @(")
        doms = data.domains(scope)
        for i in range(0, len(doms), 4):
            chunk = ", ".join(f'"{d}"' for d in doms[i:i + 4])
            lines.append("    " + chunk + ",")
        lines.append(")")
    lines.append("""
foreach ($scope in @('spy','extra'""" + (",'update'" if update else "") + """)) {
    $list = (Get-Variable "domains_$scope").Value
    $ips = foreach ($d in $list) {
        try { (Resolve-DnsName $d -Type A -NoHostsFile -ErrorAction Stop |
               Where-Object { $_.IPAddress }).IPAddress } catch { $null }
    }
    $ips = $ips | Where-Object { $_ } | Sort-Object -Unique
    $i = 0
    foreach ($ip in $ips) {
        New-NetFirewallRule -DisplayName "IWX-Block-Domains-$scope-$i" `
            -Direction Outbound -RemoteAddress $ip -Action Block | Out-Null
        $i++
    }
    Write-Host "$scope : $($ips.Count) IP'ye giden kural kuruldu"
}
Write-Host "IWX giden kuralları tamam."
""")
    return "\n".join(lines)
