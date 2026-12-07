<#
.SYNOPSIS
  IWX-LiveAudit.ps1 — iso_windows_edit canlı sistem toplayıcısı.
.DESCRIPTION
  Çalışan Windows'tan IWX denetçilerinin ihtiyaç duyduğu TÜM veriyi toplar ve
  JSON'a yazar. Sonra: python -m isowx audit iwx-live.json --profile aggressive
  Veri listeleri paketle birlikte gelir (isowx/data/*.json) — betik onları okur.
.NOTES
  Yönetici PowerShell'de çalıştır:
    powershell -ExecutionPolicy Bypass -File .\IWX-LiveAudit.ps1 -OutJson iwx-live.json
#>
param(
    [string]$OutJson = "iwx-live.json",
    [string]$DataDir = ""
)
$ErrorActionPreference = "Continue"
if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
    ).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Warning "Yönetici değilsin — bazı veriler eksik toplanabilir."
}

# --- veri dizinini bul ---
if (-not $DataDir) {
    $cand = @("$PSScriptRoot\..\isowx\data", "$PSScriptRoot\isowx\data", ".\isowx\data")
    foreach ($c in $cand) { if (Test-Path "$c\services.json") { $DataDir = (Resolve-Path $c).Path; break } }
}
if (-not (Test-Path "$DataDir\services.json")) {
    Write-Error "Veri dizini bulunamadi (services.json yok). -DataDir ile belirt."
    exit 1
}
Write-Host "IWX-LiveAudit: veri dizini $DataDir"

# --- yardımcılar ---
function Read-RegSafe([string]$Hive, [string]$Path, [string]$Name) {
    try {
        $k = "$(if ($Hive -eq 'HKCU') {'HKCU:'} else {'HKLM:'})\$Path"
        $v = Get-ItemProperty -Path $k -Name $Name -ErrorAction Stop
        return [int]($v.$Name)
    } catch { return $null }
}

$servicesData   = (Get-Content "$DataDir\services.json"   -Raw | ConvertFrom-Json).entries
$tasksData      = (Get-Content "$DataDir\tasks.json"      -Raw | ConvertFrom-Json).entries
$registryData   = (Get-Content "$DataDir\registry.json"   -Raw | ConvertFrom-Json).entries
$fpData         = (Get-Content "$DataDir\fingerprints.json" -Raw | ConvertFrom-Json).entries

# --- 1) işletim sistemi bilgisi ---
$nt = Get-ItemProperty "HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion"
$os = @{
    product  = [string]$nt.ProductName
    version  = [string]$nt.DisplayVersion
    build    = [string]$nt.CurrentBuildNumber
    edition  = [string]$nt.EditionID
    label    = $env:COMPUTERNAME + " (canli)"
}

# --- 2) servisler (şablonlu olanlar taban adıyla kaydedilir) ---
$servicesOut = @{}
foreach ($s in $servicesData) {
    $name = $s.name
    $svc = Get-Service -Name $name -ErrorAction SilentlyContinue
    if (-not $svc) { $svc = Get-Service -Name "$($name)_*" -ErrorAction SilentlyContinue | Select-Object -First 1 }
    if ($svc) {
        # StartType yerine kayıt defterinden Start değeri (kesin sonuç)
        $startVal = Read-RegSafe "HKLM" "SYSTEM\CurrentControlSet\Services\$($svc.Name)" "Start"
        if ($null -eq $startVal) {
            $startVal = switch ($svc.StartType) { "Automatic" {2} "Manual" {3} "Disabled" {4} default {3} }
        }
        $servicesOut[$name] = @{ start = [int]$startVal; display = [string]$svc.DisplayName }
    }
}

# --- 3) zamanlanmış görevler ---
$taskPaths = @()
foreach ($t in (Get-ScheduledTask -ErrorAction SilentlyContinue)) {
    $taskPaths += ($t.TaskPath + $t.TaskName)
}

# --- 4) kayıt defteri matrisi ---
$regOut = @{}
foreach ($r in $registryData) {
    $regOut["$($r.hive)\$($r.path)\$($r.name)"] = (Read-RegSafe $r.hive $r.path $r.name)
}

# --- 5) appx paketleri ---
$appxNames = @(Get-AppxPackage -AllUsers -ErrorAction SilentlyContinue | ForEach-Object { $_.Name })

# --- 6) hosts dosyasındaki alan adları ---
$hostsDomains = @()
$hostsFile = "$env:SystemRoot\System32\drivers\etc\hosts"
if (Test-Path $hostsFile) {
    foreach ($line in (Get-Content $hostsFile)) {
        $p = ($line -split '\s+') | Where-Object { $_ }
        if ($p.Count -ge 2 -and $p[0] -notmatch '^#') { $hostsDomains += $p[1].ToLower() }
    }
}

# --- 7) IWX/güvenlik duvarı kuralları ---
$fwRules = @(Get-NetFirewallRule -ErrorAction SilentlyContinue |
    Where-Object { $_.DisplayName -like "IWX-*" -or $_.DisplayName -like "WindowsSpyBlocker*" } |
    ForEach-Object { $_.DisplayName })

# --- 8) parmak izi dosya işaretleri ---
$files = @()
foreach ($fp in $fpData) {
    foreach ($m in $fp.markers) {
        if ($m.kind -eq "file") {
            $p = Join-Path "$env:SystemDrive\" $m.path
            if (Test-Path $p) { $files += $m.path }
        }
    }
}

# --- çıktı ---
$out = @{
    os             = $os
    services       = $servicesOut
    tasks          = $taskPaths
    registry       = $regOut
    appx           = $appxNames
    hosts          = $hostsDomains
    firewall_rules = $fwRules
    files          = $files
}
$out | ConvertTo-Json -Depth 5 | Out-File $OutJson -Encoding utf8
Write-Host "Toplama bitti: $OutJson"
Write-Host "Rapor için: python -m isowx audit $OutJson --profile aggressive"
