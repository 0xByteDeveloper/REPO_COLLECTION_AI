<#
.SYNOPSIS
  IWX-OfflineApply.ps1 — uygulanmış (mount edilmiş) Windows imajına offline politika enjeksiyonu.
.DESCRIPTION
  registry.json'daki offline eşlemeleri kullanır: hangi kovan dosyasına
  (SOFTWARE / SYSTEM / NTUSER.DAT) hangi anahtar yazılacak.
  Kovanlar 'reg load' ile geçici olarak bağlanır, değerler yazılır, kapatılır.

  Windows'ta WIM'i önce DISM ile aç:
    dism /Mount-Wim /WimFile:C:\iso\sources\install.wim /Index:1 /MountDir:C:\mount
    powershell -ExecutionPolicy Bypass -File .\IWX-OfflineApply.ps1 -ImageDir C:\mount -Profile aggressive
    dism /Unmount-Wim /MountDir:C:\mount /Commit
#>
param(
    [Parameter(Mandatory = $true)][string]$ImageDir,
    [ValidateSet("safe", "aggressive", "maximum")][string]$Profile = "aggressive",
    [string]$DataDir = ""
)
$ErrorActionPreference = "Stop"
if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
    ).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Error "Yönetici olmalisin (reg load icin)."; exit 1
}
if (-not $DataDir) {
    foreach ($c in @("$PSScriptRoot\..\isowx\data", ".\isowx\data")) {
        if (Test-Path "$c\registry.json") { $DataDir = (Resolve-Path $c).Path; break }
    }
}
$registryData = (Get-Content "$DataDir\registry.json" -Raw | ConvertFrom-Json).entries
$tierMap = @{
    safe        = @("safe")
    aggressive  = @("safe", "aggressive", "perf")
    maximum     = @("safe", "aggressive", "perf", "choice", "extreme", "update")
}
$tiers = $tierMap[$Profile]

$hiveMap = @{
    "SOFTWARE"  = "HKLM\IWX_SOFTWARE"
    "SYSTEM"    = "HKLM\IWX_SYSTEM"
    "NTUSER.DAT" = "HKLM\IWX_DEFAULT_USER"
}
$mounted = @{}
function Mount-Hive([string]$file) {
    if ($mounted.ContainsKey($file)) { return }
    $p = if ($file -eq "NTUSER.DAT") { "$ImageDir\Users\Default\NTUSER.DAT" }
         else { "$ImageDir\Windows\System32\config\$file" }
    if (-not (Test-Path $p)) { Write-Warning "kovan yok: $p"; return }
    reg load $hiveMap[$file] $p | Out-Null
    $mounted[$file] = $true
    Write-Host "kovan baglandi: $file"
}

$applied = 0
foreach ($e in $registryData) {
    if ($tiers -notcontains $e.tier) { continue }
    $hiveFile = $e.offline.hive_file
    Mount-Hive $hiveFile
    if (-not $mounted.ContainsKey($hiveFile)) { continue }
    $key = "$($hiveMap[$hiveFile])\$($e.offline.key)"
    reg add "$key" /v $e.name /t REG_$($e.type) /d $e.value /f | Out-Null
    $applied++
    if ($e.tier -eq "extreme") {
        Write-Warning "EXTREME uygulandi: $($e.name) — $($e.purpose)"
    }
}
foreach ($file in $mounted.Keys) {
    [gc]::Collect(); [gc]::WaitForPendingFinalizers()  # kovan kilitini bırak
    reg unload $hiveMap[$file] | Out-Null
    Write-Host "kovan kapatildi: $file"
}
Write-Host "Toplam $applied politika offline imaja yazildi (profil: $Profile)."
Write-Host "SIMDI: dism /Unmount-Wim /MountDir:$ImageDir /Commit"
