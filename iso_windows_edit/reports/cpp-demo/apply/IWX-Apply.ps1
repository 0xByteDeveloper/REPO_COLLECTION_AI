# ============================================================
# IWX tam uygulama betiği
# iso_windows_edit (IWX) v0.2.0 — üretilmiştir, gözden geçirip öyle çalıştır
# ============================================================
# Profil: aggressive · kalıcı ACL: hayır
# Yönetici PowerShell'de: powershell -ExecutionPolicy Bypass -File IWX-Apply.ps1
# Geri alma talimatları dosya sonunda.

$ErrorActionPreference = 'SilentlyContinue'
# Sistem geri yükleme noktası (önce bunu yap!)
Checkpoint-Computer -Description 'IWX oncesi' -RestorePointType 'MODIFY_SETTINGS'

function IWX-KillService {
  # Kullanım: IWX-KillService "DiagTrack" $true
  param([string]$Name, [switch]$Permanent)
  $key = "HKLM:\SYSTEM\CurrentControlSet\Services\$Name"
  if (-not (Test-Path $key)) { Write-Host "yok: $Name"; return }
  try { Stop-Service $Name -Force -ErrorAction SilentlyContinue } catch {}
  Set-ItemProperty -Path $key -Name Start -Value 4 -ErrorAction SilentlyContinue
  if ($Permanent) {
    # Everyone + SYSTEM için tüm erişimi reddet → Windows bile geri açamaz
    $acl = Get-Acl $key
    $deny = New-Object System.Security.AccessControl.RegistryAccessRule(
      [System.Security.Principal.SecurityIdentifier]::new("S-1-1-0"),
      "FullControl", "ContainerInherit", "None", "Deny")
    $acl.AddAccessRule($deny)
    Set-Acl $key $acl
    Write-Host "KİLİTLİ (ACL): $Name"
  } else { Write-Host "kapatıldı (geri alınabilir): $Name" }
}
function IWX-UndoService {
  # Geri açma: ACL'yi temizle + Start=3
  param([string]$Name)
  $key = "HKLM:\SYSTEM\CurrentControlSet\Services\$Name"
  $acl = Get-Acl $key
  $acl.Access | Where-Object { $_.AccessControlType -eq 'Deny' } | ForEach-Object {
    $acl.RemoveAccessRule($_) | Out-Null }
  Set-Acl $key $acl
  Set-ItemProperty -Path $key -Name Start -Value 3
  Write-Host "geri açıldı: $Name"
}

# --- Servis kill switch (profil: aggressive, kalıcı: hayır) ---
IWX-KillService "DiagTrack"
IWX-KillService "dmwappushservice"
IWX-KillService "WerSvc"
IWX-KillService "MapsBroker"
IWX-KillService "RemoteRegistry"
IWX-KillService "RetailDemo"
IWX-KillService "Fax"
IWX-KillService "WMPNetworkSvc"
IWX-KillService "SEMgrSvc"
IWX-KillService "WalletService"
IWX-KillService "WpcMonSvc"
IWX-KillService "SharedAccess"
IWX-KillService "lfsvc"
IWX-KillService "PhoneSvc"
Get-Service "CDPUserSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name }
Get-Service "OneSyncSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name }
Get-Service "UserDataSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name }
Get-Service "UnistoreSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name }
Get-Service "PimIndexMaintenanceSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name }
IWX-KillService "DPS"
IWX-KillService "WdiServiceHost"
IWX-KillService "WdiSystemHost"
IWX-KillService "XblAuthManager"
IWX-KillService "XboxGipSvc"
IWX-KillService "XboxNetApiSvc"
IWX-KillService "XblGameSave"
IWX-KillService "GamingServices"
IWX-KillService "SysMain"
IWX-KillService "WSearch"
IWX-KillService "NvTelemetry"
IWX-KillService "SSDPSRV"
IWX-KillService "upnphost"
IWX-KillService "diagnosticshub.standardcollector.service"
IWX-KillService "edgeupdate"
IWX-KillService "edgeupdatem"
IWX-KillService "MicrosoftEdgeElevationService"
Get-Service "WpcMonSvc2_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name }

# --- Zamanlanmış görev temizliği ---
Unregister-ScheduledTask -TaskName "Microsoft Compatibility Appraiser" -TaskPath "\\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "ProgramDataUpdater" -TaskPath "\\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "StartupAppTask" -TaskPath "\\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "PcaPatchDbTask" -TaskPath "\\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Proxy" -TaskPath "\\Microsoft\Windows\Autochk\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Consolidator" -TaskPath "\\Microsoft\Windows\Customer Experience Improvement Program\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "UsbCeip" -TaskPath "\\Microsoft\Windows\Customer Experience Improvement Program\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Microsoft-Windows-DiskDiagnosticDataCollector" -TaskPath "\\Microsoft\Windows\DiskDiagnostic\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "DmClient" -TaskPath "\\Microsoft\Windows\Feedback\Siuf\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "DmClientOnScenario" -TaskPath "\\Microsoft\Windows\Feedback\Siuf\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "QueueReporting" -TaskPath "\\Microsoft\Windows\Windows Error Reporting\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "GatherNetworkInfo" -TaskPath "\\Microsoft\Windows\NetTrace\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Device" -TaskPath "\\Microsoft\Windows\Device Information\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Device User" -TaskPath "\\Microsoft\Windows\Device Information\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "LoginCheck" -TaskPath "\\Microsoft\Windows\PushToInstall\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Registration" -TaskPath "\\Microsoft\Windows\PushToInstall\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MapsUpdateTask" -TaskPath "\\Microsoft\Windows\Maps\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MapsToastTask" -TaskPath "\\Microsoft\Windows\Maps\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Automatic App Update" -TaskPath "\\Microsoft\Windows\WindowsUpdate\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "WinSAT" -TaskPath "\\Microsoft\Windows\Maintenance\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Office ClickToRun Service Monitor" -TaskPath "\\Microsoft\Office\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MicrosoftEdgeUpdateTaskMachineCore" -TaskPath "\\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MicrosoftEdgeUpdateTaskMachineDefault" -TaskPath "\\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "NvTmMon_{00000000-0000-0000-0000-000000000000}" -TaskPath "\\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "NvTmRep_{00000000-0000-0000-0000-000000000000}" -TaskPath "\\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "NvTmRepOnLogon_{00000000-0000-0000-0000-000000000000}" -TaskPath "\\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName ".NET Framework NGEN v4.0.30319 Critical" -TaskPath "\\Microsoft\Windows\.NET Framework\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName ".NET Framework NGEN v4.0.30319" -TaskPath "\\Microsoft\Windows\.NET Framework\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "FeatureUsage" -TaskPath "\\Microsoft\Windows\Flighting\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "FamilySafetyMonitor" -TaskPath "\\Microsoft\Windows\Shell\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "FamilySafetyRefreshTask" -TaskPath "\\Microsoft\Windows\Shell\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "License Acquisition" -TaskPath "\\Microsoft\Windows\CloudContent\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "DsSvcCleanup" -TaskPath "\\Microsoft\Windows\ApplicationData\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "CacheTask" -TaskPath "\\Microsoft\Windows\Wininet\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Reporting Task" -TaskPath "\\Microsoft\Windows\OneDrive\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "GoogleUpdateTaskMachineCore" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "GoogleUpdateTaskMachineUA" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue

# Görev klasörü kilidi: UpdateOrchestrator geri kayıt etmesin (superuser 1705378)
$to = "HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Schedule\TaskCache\Tree\Microsoft\Windows\UpdateOrchestrator"
if (Test-Path $to) {
  $acl = Get-Acl $to
  $deny = New-Object System.Security.AccessControl.RegistryAccessRule(`
    [System.Security.Principal.SecurityIdentifier]::new("S-1-1-0"),`
    "FullControl", "ContainerInherit", "None", "Deny")
  $acl.AddAccessRule($deny); Set-Acl $to $acl
}

# --- Politika matrisi (aggressive, 92 politika) ---
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v AllowTelemetry /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v AllowDeviceNameInTelemetry /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v DisableOneSettingsDownloads /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DataCollection" /v DoNotShowFeedbackNotifications /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\DataCollection" /v AllowTelemetry /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Privacy" /v TailoredExperiencesWithDiagnosticDataEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Policies\Microsoft\Windows\CloudContent" /v DisableTailoredExperiencesWithDiagnosticData /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\AdvertisingInfo" /v Enabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableWindowsConsumerFeatures /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableSoftLanding /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableCloudOptimizedContent /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\CloudContent" /v DisableConsumerAccountStateContent /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Policies\Microsoft\Windows\CloudContent" /v DisableThirdPartySuggestions /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SilentInstalledAppsEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v PreInstalledAppsEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v OemPreInstalledAppsEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SoftLandingEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SystemPaneSuggestionsEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-310093Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-338387Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-338388Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-338389Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-338393Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-353694Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\ContentDeliveryManager" /v SubscribedContent-353696Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Search" /v BingSearchEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Search" /v CortanaConsent /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v AllowCortana /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v DisableWebSearch /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v AllowCloudSearch /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v ConnectedSearchUseWeb /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Search" /v AllowSearchToUseLocation /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\System" /v EnableActivityFeed /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\System" /v PublishUserActivities /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\System" /v UploadUserActivities /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessLocation /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessMicrophone /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessCamera /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessAccountInfo /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessContacts /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessCalendar /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsAccessTrustedDevices /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\AppPrivacy" /v LetAppsRunInBackground /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\LocationAndSensors" /v DisableLocation /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\InputPersonalization" /v RestrictImplicitInkCollection /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\InputPersonalization" /v RestrictImplicitTextCollection /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\InputPersonalization\TrainedDataStore" /v HarvestContacts /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\InputPersonalization" /v AllowInputPersonalization /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Speech_OneCore\Settings\OnlineSpeechPrivacy" /v HasAccepted /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\HandwritingErrorReports" /v PreventHandwritingErrorReports /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\TabletPC" /v PreventHandwritingDataSharing /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\SQMClient\Windows" /v CEIPEnable /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\Windows Error Reporting" /v Disabled /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\DeliveryOptimization" /v DODownloadMode /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Siuf\Rules" /v NumberOfSIUFInPeriod /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v DiagnosticData /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v PersonalizationReportingEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v SendSiteInfoToImproveServices /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v EdgeShoppingAssistantEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v ShowRecommendationsEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v BackgroundModeEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v StartupBoostEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v HubsSidebarEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v UrlKeyedAnonymizedDataCollectionEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v SafeBrowsingExtendedReportingEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v MetricsReportingEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Google\Chrome" /v NetworkPredictionOptions /t REG_DWORD /d 2 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\VisualStudio\SQM Client" /v OptIn /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\VSCommon\16.0\SQM" /v OptIn /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\VSCommon\17.0\SQM" /v OptIn /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\office\common\clienttelemetry" /v DisableTelemetry /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\office\common\clienttelemetry" /v SendTelemetry /t REG_DWORD /d 3 /f
reg add "HKCU\Software\Policies\Microsoft\office\16.0\osm" /v EnableLogging /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsAI" /v DisableAIDataAnalysis /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Policies\Microsoft\Windows\WindowsCopilot" /v TurnOffWindowsCopilot /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsCopilot" /v TurnOffWindowsCopilot /t REG_DWORD /d 1 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced" /v ShowCopilotButton /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Dsh" /v AllowNewsAndInterests /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\GameDVR" /v AllowGameDVR /t REG_DWORD /d 0 /f
reg add "HKCU\System\GameConfigStore" /v GameDVR_Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\GameDVR" /v AppCaptureEnabled /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\BackgroundAccessApplications" /v GlobalUserDisabled /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v ExperimentationAndConfigurationServiceControl /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Services\NlaSvc\Parameters\Internet" /v EnableActiveProbing /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows NT\DNSClient" /v EnableMulticast /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Control\WMI\Autologger\AutoLogger-Diagtrack-Listener" /v Start /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Control\WMI\Autologger\SQMLogger" /v Start /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management" /v MemoryCompression /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management" /v PageCombining /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters" /v EnableSuperfetch /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management\PrefetchParameters" /v EnablePrefetcher /t REG_DWORD /d 0 /f
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\SearchSettings" /v IsDynamicSearchBoxEnabled /t REG_DWORD /d 0 /f

# --- AppX/UWP söküm (korunan set hariç) ---
$korunan = @('Microsoft.WindowsStore','Microsoft.WindowsTerminal','Microsoft.WindowsNotepad','Microsoft.Paint','Microsoft.WindowsCalculator','Microsoft.ScreenSketch')
Get-AppxPackage -AllUsers | Where-Object { $_.Name -match 'Microsoft\.549981C3F5F10|Microsoft\.Copilot|Microsoft\.BingWeather|Microsoft\.BingNews|Microsoft\.BingSearch|Microsoft\.GetHelp|Microsoft\.Getstarted|Microsoft\.Microsoft3DViewer|Microsoft\.MicrosoftOfficeHub|Microsoft\.MicrosoftSolitaireCollection|MixedReality\.Portal|Microsoft\.OneConnect|Microsoft\.People|Microsoft\.Print3D|Microsoft\.SkypeApp|Microsoft\.Todos|Microsoft\.Wallet|Microsoft\.Whiteboard|Microsoft\.WindowsAlarms|Microsoft\.WindowsFeedbackHub|Microsoft\.WindowsMaps|Microsoft\.WindowsCommunicationsApps|Microsoft\.WindowsSoundRecorder|Microsoft\.MicrosoftStickyNotes|Microsoft\.OutlookForWindows|Microsoft\.MicrosoftTeams|Microsoft\.PowerAutomateDesktop|Microsoft\.TailoredExperiencesForEnterprise?|Microsoft\.YourPhone|Microsoft\.ZuneMusic|Microsoft\.ZuneVideo|Microsoft\.XboxGameOverlay|Microsoft\.XboxGamingOverlay|Microsoft\.XboxIdentityProvider|Microsoft\.XboxSpeechToTextOverlay|Microsoft\.GamingApp|Client\.WebExperience|Clipchamp\.Clipchamp|MicrosoftCorporationII\.QuickAssist|MicrosoftCorporationII\.MicrosoftFamily|Advertising\.Xaml' -and $korunan -notcontains $_.Name } | ForEach-Object { Write-Host "sökülüyor: $($_.Name)"; Remove-AppxPackage $_.PackageFullName -AllUsers -ErrorAction SilentlyContinue }

# Provision temizliği (yeni kullanıcı hesaplarına bulaşmasın)
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -match 'Microsoft\.549981C3F5F10|Microsoft\.Copilot|Microsoft\.BingWeather|Microsoft\.BingNews|Microsoft\.BingSearch|Microsoft\.GetHelp|Microsoft\.Getstarted|Microsoft\.Microsoft3DViewer|Microsoft\.MicrosoftOfficeHub|Microsoft\.MicrosoftSolitaireCollection|MixedReality\.Portal|Microsoft\.OneConnect|Microsoft\.People|Microsoft\.Print3D|Microsoft\.SkypeApp|Microsoft\.Todos|Microsoft\.Wallet|Microsoft\.Whiteboard|Microsoft\.WindowsAlarms|Microsoft\.WindowsFeedbackHub|Microsoft\.WindowsMaps|Microsoft\.WindowsCommunicationsApps|Microsoft\.WindowsSoundRecorder|Microsoft\.MicrosoftStickyNotes|Microsoft\.OutlookForWindows|Microsoft\.MicrosoftTeams|Microsoft\.PowerAutomateDesktop|Microsoft\.TailoredExperiencesForEnterprise?|Microsoft\.YourPhone|Microsoft\.ZuneMusic|Microsoft\.ZuneVideo|Microsoft\.XboxGameOverlay|Microsoft\.XboxGamingOverlay|Microsoft\.XboxIdentityProvider|Microsoft\.XboxSpeechToTextOverlay|Microsoft\.GamingApp|Client\.WebExperience|Clipchamp\.Clipchamp|MicrosoftCorporationII\.QuickAssist|MicrosoftCorporationII\.MicrosoftFamily|Advertising\.Xaml' } | ForEach-Object { Remove-AppxProvisionedPackage -Online -PackageName $_.PackageName -ErrorAction SilentlyContinue }

# --- DISM offline paket/capability/feature hattı (MSMG/NTLite/Tiny11 algoritması) ---
# UYGULANMIŞ imaj dizinine karşı (DISM /Image:C:\mount):
$dism = @"
Dism /Image:%MOUNT% /Get-Packages | Out-File iwx-paketler.txt
Dism /Image:%MOUNT% /Get-Capabilities | Out-File iwx-capabilities.txt
Dism /Image:%MOUNT% /Get-Features | Out-File iwx-features.txt
# Örnek söküm (isimleri iwx-paketler.txt'ten seç, tek tek gözden geçir):
Dism /Image:%MOUNT% /Remove-Package /PackageName:Microsoft-Windows-InternetExplorer-Optional-Package~31.0...
Dism /Image:%MOUNT% /Remove-Capability /CapabilityName:App.Support.QuickAssist~~~~0.0.1.0
Dism /Image:%MOUNT% /Disable-Feature /FeatureName:MicrosoftWindows.PowerShellV2 /Remove
# Appx offline (kurulumdan önce):
Dism /Image:%MOUNT% /Remove-ProvisionedAppxPackage /PackageName:Microsoft.BingWeather_...
# WinSxS bileşen temizliği (Dism++ yaklaşımı):
Dism /Image:%MOUNT% /Cleanup-Image /StartComponentCleanup /ResetBase
"@
# Bu blok ELLE gözden geçirilerek çalıştırılır — paket adları sürüme göre değişir.
Write-Host $dism

# --- Windows Update tam kilidi (3 kuşak + watchdog) ---
# DUR: güvenlik güncellemeleri de kesilir (docs/GUVENLIK_UYARILARI.md)
# 1) Servisler
IWX-KillService "wuauserv" -Permanent
IWX-KillService "UsoSvc" -Permanent
IWX-KillService "DoSvc" -Permanent
IWX-KillService "BITS" -Permanent
# 1a) WaaSMedicSvc — İKİ konumda Start=4 (tomshardware) + ACL (tenforums 179827)
foreach ($cs in 'CurrentControlSet','ControlSet001') {
  $k = "HKLM:\SYSTEM\$cs\Services\WaaSMedicSvc"
  if (Test-Path $k) { Set-ItemProperty $k -Name Start -Value 4 }
}
IWX-KillService "WaaSMedicSvc" -Permanent
# 1b) Update görevleri
Get-ScheduledTask -TaskPath "\Microsoft\Windows\WindowsUpdate\","\Microsoft\Windows\UpdateOrchestrator\","\Microsoft\Windows\WaaSMedic\" -ErrorAction SilentlyContinue | Unregister-ScheduledTask -Confirm:$false
# 2) Politikalar
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU" /v NoAutoUpdate /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate" /v DoNotConnectToWindowsUpdateInternetLocations /t REG_DWORD /d 1 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate" /v ExcludeWUDriversInQualityUpdate /t REG_DWORD /d 1 /f
# 3) Ağ: update alan adları (hosts) + svchost firewall
#    iwx gen hosts --scope update,update -o hosts-update.txt

# --- Performans/RAM katmanı (perf.json — FR33THY: ölçmeden inanma) ---

# [safe] FTH (Fault Tolerant Heap)
#   etki: Çöken uygulamalar için yedek yığın mantığını kapat; bellek israfı azalır · RAM: ~10-50MB
#   risk: Uygulama çökme 'toleransı' gider
reg add "HKLM\SOFTWARE\Microsoft\FTH" /v Enabled /t REG_DWORD /d 0 /f

# [perf] Bellek sıkıştırma
#   etki: Sıkıştırma CPU'su kalkar; takas artar (16GB+ RAM'de mantıklı) · RAM: CPU kazancı / RAM dengesi değişir
#   risk: 8GB altı RAM'de ÖNERİLMEZ — sıkıştırma RAM kazandırıyordu
reg add "HKLM\SYSTEM\...\Memory Management" /v MemoryCompression /t REG_DWORD /d 0 (Disable-MMAgent -mc) /f
Disable-MMAgent -mc -mp   # bellek sıkıştırma + sayfa birleştirme

# [perf] SysMain/Superfetch
#   etki: Arka plan önden yükleme kalkar; SSD'de fark edilir azalma · RAM: ~100-300MB
#   risk: HDD sistemlerde ilk açılış yavaşlar
IWX-KillService "SysMain"   # Superfetch servisi

# [perf] WSearch (arama indeksleme)
#   etki: SearchIndexer.exe'nin sürekli indeksleme RAM/CPU'su kalkar · RAM: ~100-500MB
#   risk: Başlat menüsü dosya araması gider
IWX-KillService "WSearch"

# [safe] Görsel efektler (DWM)
#   etki: Animasyon/transparanlık kalkar; DWM GPU/RAM yükü düşer · RAM: ~50-150MB
#   risk: Görsel sadelik
reg add "HKCU\...\Explorer\VisualEffects" /v VisualFXSetting /t REG_DWORD /d 2 (özelleştir) +  HKCU\...\Themes\Personalize: EnableTransparency=0 /f

# [safe] Widgets
#   etki: Widget süreci tamamen kalkar · RAM: ~100-300MB
#   risk: Haber akışı gider (telemetri de kesilir)
reg add "HKLM\SOFTWARE\Policies\Microsoft\Dsh" /v AllowNewsAndInterests /t REG_DWORD /d 0 /f

# [safe] Copilot
#   etki: Kenar çubuğu AI'sı kalkar · RAM: ~100-200MB
#   risk: Copilot kullanılamaz

# [safe] Recall (AI ekran kaydı)
#   etki: Ekran görüntüsü analizi + veritabanı kalkar · RAM: RAM+disk (GB'larca)
#   risk: Recall kullanılamaz (gizlilik KAZANCI)
reg add "HKLM\SOFTWARE\Policies\Microsoft\Windows\WindowsAI" /v DisableAIDataAnalysis /t REG_DWORD /d 1 /f

# [safe] GameDVR / Game Bar
#   etki: Arka plan kayıt zinciri kalkar; oyun FPS artar · RAM: ~100-200MB
#   risk: Oyun kaydı alınamaz
reg add "HKCU\System\GameConfigStore" /v GameDVR_Enabled /t REG_DWORD /d 0 /f
reg add "HKCU\...\GameDVR" /v AppCaptureEnabled /t REG_DWORD /d 0 /f
reg add "HKLM policy" /v AllowGameDVR /t REG_DWORD /d 0 /f

# [perf] Nagle algoritması
#   etki: Küçük paket gecikmesi kalkar (oyun/VOIP latency) · RAM: yok (latency)
#   risk: Bant genişliği verimsizliği artar
reg add "HKLM\SYSTEM\CurrentControlSet\Services\Tcpip\Parameters\Interfaces\{GUID}" /v TcpAckFrequency /t REG_DWORD /d 1 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Services\Tcpip\Parameters\Interfaces\{GUID}" /v TCPNoDelay /t REG_DWORD /d 1 /f

# [perf] svchost servis ayrıştırma eşiği
#   etki: Düşük RAM'de svchost sayısını azaltır — her svchost ~10-20MB taşır; eski/eksik RAM makinelerde gerçek kazanç · RAM: ~100-300MB (RAM<=4GB)
#   risk: Servis izolasyonu azalır (biri çökerse grubu götürür)
reg add "HKLM\SYSTEM\CurrentControlSet\Control" /v SvcHostSplitThresholdInKB /t REG_DWORD /d <RAM KB> /f

# [safe] Edge StartupBoost + arka plan
#   etki: Edge pencere kapalıyken süreç kalmaz · RAM: ~100-300MB
#   risk: Edge açılışı yavaşlar
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v StartupBoostEnabled /t REG_DWORD /d 0 /f
reg add "HKLM\SOFTWARE\Policies\Microsoft\Edge" /v BackgroundModeEnabled /t REG_DWORD /d 0 /f

# [aggressive] OneDrive kaldırma
#   etki: Bulut eşitleme süreci + filtre sürücüsü kalkar · RAM: ~100-400MB
#   risk: OneDrive dosyaları yerelde kalmaz (önce senkron et)
# OneDrive: winget uninstall Microsoft.OneDrive veya setup.exe /uninstall

# --- Geri alma ---
# 1) Görevler geri: 'IWX*' firewall kurallarını ve hosts satırlarını sil
# 2) Servisler: IWX-UndoService 'DiagTrack' (tools/IWX-KillSwitch.ps1 -Undo)
# 3) Politika matrisi: rapor/geri-al.reg (audit raporuyla üretilir)
