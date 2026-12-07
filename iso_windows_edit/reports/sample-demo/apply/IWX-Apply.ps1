<#
================================================================
 IWX-Apply.ps1 — iso_windows_edit (IWX) tek-betik uygulayıcı
 Profil : aggressive  (tier'ler: aggressive, perf, safe)
 Kalıcı servis kilidi (ACL): hayır
 Üretim : isowx 0.1.0 | docs/BLOCKLIST.md

 KULLANIM: Yönetici PowerShell'de:
   powershell -ExecutionPolicy Bypass -File .\IWX-Apply.ps1
 Geri alma (önemli bölümler): docs/GUVENLIK_UYARILARI.md > Geri Alma
================================================================
#>
#Requires -RunAsAdministrator

$ErrorActionPreference = 'Continue'
$script:Applied = 0; $script:Skipped = 0

# ---------- ortak fonksiyon: servis kill switch ----------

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

# ---------- 1) Politika matrisi ----------
# --- Politika matrisi (aggressive profili, 82 politika) ---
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

# ---------- 2) Servis kill switch ----------
# --- Servis kill switch (aggressive, permanent=hayır) ---
IWX-KillService "DiagTrack" $false
IWX-KillService "dmwappushservice" $false
IWX-KillService "WerSvc" $false
IWX-KillService "MapsBroker" $false
IWX-KillService "RemoteRegistry" $false
IWX-KillService "RetailDemo" $false
IWX-KillService "Fax" $false
IWX-KillService "WMPNetworkSvc" $false
IWX-KillService "SEMgrSvc" $false
IWX-KillService "WalletService" $false
IWX-KillService "WpcMonSvc" $false
IWX-KillService "SharedAccess" $false
IWX-KillService "lfsvc" $false
IWX-KillService "PhoneSvc" $false
# şablonlu servis: CDPUserSvc_* varyantları için döngü
Get-Service "CDPUserSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name $false }
# şablonlu servis: OneSyncSvc_* varyantları için döngü
Get-Service "OneSyncSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name $false }
# şablonlu servis: UserDataSvc_* varyantları için döngü
Get-Service "UserDataSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name $false }
# şablonlu servis: UnistoreSvc_* varyantları için döngü
Get-Service "UnistoreSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name $false }
# şablonlu servis: PimIndexMaintenanceSvc_* varyantları için döngü
Get-Service "PimIndexMaintenanceSvc_*" -ErrorAction SilentlyContinue | ForEach-Object { IWX-KillService $_.Name $false }
IWX-KillService "DPS" $false
IWX-KillService "WdiServiceHost" $false
IWX-KillService "WdiSystemHost" $false
IWX-KillService "XblAuthManager" $false
IWX-KillService "XboxGipSvc" $false
IWX-KillService "XboxNetApiSvc" $false
IWX-KillService "XblGameSave" $false
IWX-KillService "GamingServices" $false
IWX-KillService "SysMain" $false
IWX-KillService "WSearch" $false
IWX-KillService "NvTelemetry" $false

# IWX-KillService fonksiyonu tools/IWX-KillSwitch.ps1 içindedir;
# betik tümüyle: python -m isowx gen powershell ile üretilir.

# ---------- 3) Zamanlanmış görevler ----------
# --- Zamanlanmış görev temizliği ---
Unregister-ScheduledTask -TaskName "Microsoft Compatibility Appraiser" -TaskPath "\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "ProgramDataUpdater" -TaskPath "\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "StartupAppTask" -TaskPath "\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "PcaPatchDbTask" -TaskPath "\Microsoft\Windows\Application Experience\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Proxy" -TaskPath "\Microsoft\Windows\Autochk\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Consolidator" -TaskPath "\Microsoft\Windows\Customer Experience Improvement Program\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "UsbCeip" -TaskPath "\Microsoft\Windows\Customer Experience Improvement Program\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Microsoft-Windows-DiskDiagnosticDataCollector" -TaskPath "\Microsoft\Windows\DiskDiagnostic\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "DmClient" -TaskPath "\Microsoft\Windows\Feedback\Siuf\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "DmClientOnScenario" -TaskPath "\Microsoft\Windows\Feedback\Siuf\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "QueueReporting" -TaskPath "\Microsoft\Windows\Windows Error Reporting\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "GatherNetworkInfo" -TaskPath "\Microsoft\Windows\NetTrace\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Device" -TaskPath "\Microsoft\Windows\Device Information\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Device User" -TaskPath "\Microsoft\Windows\Device Information\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "LoginCheck" -TaskPath "\Microsoft\Windows\PushToInstall\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Registration" -TaskPath "\Microsoft\Windows\PushToInstall\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MapsUpdateTask" -TaskPath "\Microsoft\Windows\Maps\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MapsToastTask" -TaskPath "\Microsoft\Windows\Maps\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Automatic App Update" -TaskPath "\Microsoft\Windows\WindowsUpdate\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "WinSAT" -TaskPath "\Microsoft\Windows\Maintenance\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "Office ClickToRun Service Monitor" -TaskPath "\Microsoft\Office\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MicrosoftEdgeUpdateTaskMachineCore" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "MicrosoftEdgeUpdateTaskMachineDefault" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "NvTmMon_{00000000-0000-0000-0000-000000000000}" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "NvTmRep_{00000000-0000-0000-0000-000000000000}" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue
Unregister-ScheduledTask -TaskName "NvTmRepOnLogon_{00000000-0000-0000-0000-000000000000}" -TaskPath "\" -Confirm:$false -ErrorAction SilentlyContinue

# ---------- 4) AppX sökümü ----------
# --- AppX sökümü (korunanlar hariç) ---
# Cortana
Get-AppxPackage "Microsoft.549981C3F5F10" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.549981C3F5F10" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Copilot
Get-AppxPackage "Microsoft.Copilot" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Copilot" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Hava Durumu
Get-AppxPackage "Microsoft.BingWeather" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.BingWeather" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Haberler
Get-AppxPackage "Microsoft.BingNews" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.BingNews" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Bing Arama (görev çubuğu)
Get-AppxPackage "Microsoft.BingSearch" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.BingSearch" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Yardım Al
Get-AppxPackage "Microsoft.GetHelp" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.GetHelp" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Başlarken/İpuçları
Get-AppxPackage "Microsoft.Getstarted" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Getstarted" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# 3B Görüntüleyici
Get-AppxPackage "Microsoft.Microsoft3DViewer" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Microsoft3DViewer" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Office Hub (reklam)
Get-AppxPackage "Microsoft.MicrosoftOfficeHub" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.MicrosoftOfficeHub" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Solitaire
Get-AppxPackage "Microsoft.MicrosoftSolitaireCollection" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.MicrosoftSolitaireCollection" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Karma Gerçeklik
Get-AppxPackage "Microsoft.MixedReality.Portal" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.MixedReality.Portal" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Ücretli Wi-Fi
Get-AppxPackage "Microsoft.OneConnect" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.OneConnect" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Kişiler
Get-AppxPackage "Microsoft.People" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.People" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# 3B Yazdır
Get-AppxPackage "Microsoft.Print3D" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Print3D" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Skype
Get-AppxPackage "Microsoft.SkypeApp" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.SkypeApp" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# To Do
Get-AppxPackage "Microsoft.Todos" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Todos" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Cüzdan
Get-AppxPackage "Microsoft.Wallet" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Wallet" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Geri Bildirim Merkezi
Get-AppxPackage "Microsoft.WindowsFeedbackHub" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.WindowsFeedbackHub" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Haritalar
Get-AppxPackage "Microsoft.WindowsMaps" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.WindowsMaps" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Teams (tüketici)
Get-AppxPackage "Microsoft.MicrosoftTeams" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.MicrosoftTeams" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Power Automate
Get-AppxPackage "Microsoft.PowerAutomateDesktop" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.PowerAutomateDesktop" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Hedefli deneyim
Get-AppxPackage "Microsoft.TailoredExperiencesForEnterprise?" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.TailoredExperiencesForEnterprise?" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Groove Müzik
Get-AppxPackage "Microsoft.ZuneMusic" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.ZuneMusic" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Filmler & TV
Get-AppxPackage "Microsoft.ZuneVideo" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.ZuneVideo" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Widget'lar (Win11)
Get-AppxPackage "MicrosoftWindows.Client.WebExperience" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "MicrosoftWindows.Client.WebExperience" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Clipchamp video
Get-AppxPackage "Clipchamp.Clipchamp" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Clipchamp.Clipchamp" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Aile güvenliği
Get-AppxPackage "MicrosoftCorporationII.MicrosoftFamily" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "MicrosoftCorporationII.MicrosoftFamily" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue
# Reklam çerçevesi (bağımlılık)
Get-AppxPackage "Microsoft.Advertising.Xaml" -AllUsers | Remove-AppxPackage -ErrorAction SilentlyContinue
Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -like "Microsoft.Advertising.Xaml" } | Remove-AppxProvisionedPackage -Online -ErrorAction SilentlyContinue

# Korunanlar (dokunulmaz): Microsoft.Paint, Microsoft.ScreenSketch, Microsoft.WindowsCalculator, Microsoft.WindowsNotepad, Microsoft.WindowsStore, Microsoft.WindowsTerminal

# ---------- 5) hosts kurulumu (yedek alınır) ----------
$hostsPath = "$env:SystemRoot\System32\drivers\etc\hosts"
Copy-Item $hostsPath "$hostsPath.iwx-backup" -Force -ErrorAction SilentlyContinue
# IWX hosts block (ASCII-only; hosts dosyasi Turkce karakter sevmez)
$hostsBlock = @'
# ============================================================
# IWX hosts blo?u ? Windows + Microsoft + 3. parti telemetri kilidi
# Kapsamlar: spy, extra, thirdparty
# spy=347 extra=399 update=538 thirdparty=28
# Kaynaklar: WindowsSpyBlocker (MIT) + IWX k?rat?rl? liste
# Geri alma: bu blo?u sil veya 'python -m isowx gen hosts' ile yeniden ?ret
# ============================================================
# --- spy (347) ---
0.0.0.0 1oavsblobprodcus350.blob.core.windows.net
0.0.0.0 37bvsblobprodcus311.blob.core.windows.net
0.0.0.0 a.ads1.msn.com
0.0.0.0 a.ads2.msads.net
0.0.0.0 a.ads2.msn.com
0.0.0.0 a.rad.msn.com
0.0.0.0 ac3.msn.com
0.0.0.0 adnexus.net
0.0.0.0 adnxs.com
0.0.0.0 ads.msn.com
0.0.0.0 ads1.msads.net
0.0.0.0 ads1.msn.com
0.0.0.0 aidps.atdmt.com
0.0.0.0 aka-cdn-ns.adtech.de
0.0.0.0 alpha.telemetry.microsoft.com
0.0.0.0 api.cortana.ai
0.0.0.0 api.edgeoffer.microsoft.com
0.0.0.0 asimov-win.settings.data.microsoft.com.akadns.net
0.0.0.0 azwancan.trafficmanager.net
0.0.0.0 b.ads1.msn.com
0.0.0.0 b.ads2.msads.net
0.0.0.0 b.rad.msn.com
0.0.0.0 bingads.microsoft.com
0.0.0.0 blobcollector.events.data.trafficmanager.net
0.0.0.0 bn2-ris-ap-prod-atm.trafficmanager.net
0.0.0.0 bn2-ris-prod-atm.trafficmanager.net
0.0.0.0 bn2wns1.wns.windows.com
0.0.0.0 bn3sch020010558.wns.windows.com
0.0.0.0 bn3sch020010560.wns.windows.com
0.0.0.0 bn3sch020010618.wns.windows.com
0.0.0.0 bn3sch020010629.wns.windows.com
0.0.0.0 bn3sch020010631.wns.windows.com
0.0.0.0 bn3sch020010635.wns.windows.com
0.0.0.0 bn3sch020010636.wns.windows.com
0.0.0.0 bn3sch020010650.wns.windows.com
0.0.0.0 bn3sch020011727.wns.windows.com
0.0.0.0 bn3sch020012850.wns.windows.com
0.0.0.0 bn3sch020020322.wns.windows.com
0.0.0.0 bn3sch020020749.wns.windows.com
0.0.0.0 bn3sch020022328.wns.windows.com
0.0.0.0 bn3sch020022335.wns.windows.com
0.0.0.0 bn3sch020022361.wns.windows.com
0.0.0.0 bn4sch101120814.wns.windows.com
0.0.0.0 bn4sch101120818.wns.windows.com
0.0.0.0 bn4sch101120911.wns.windows.com
0.0.0.0 bn4sch101120913.wns.windows.com
0.0.0.0 bn4sch101121019.wns.windows.com
0.0.0.0 bn4sch101121109.wns.windows.com
0.0.0.0 bn4sch101121118.wns.windows.com
0.0.0.0 bn4sch101121223.wns.windows.com
0.0.0.0 bn4sch101121407.wns.windows.com
0.0.0.0 bn4sch101121618.wns.windows.com
0.0.0.0 bn4sch101121704.wns.windows.com
0.0.0.0 bn4sch101121709.wns.windows.com
0.0.0.0 bn4sch101121714.wns.windows.com
0.0.0.0 bn4sch101121908.wns.windows.com
0.0.0.0 bn4sch101122117.wns.windows.com
0.0.0.0 bn4sch101122310.wns.windows.com
0.0.0.0 bn4sch101122312.wns.windows.com
0.0.0.0 bn4sch101122421.wns.windows.com
0.0.0.0 bn4sch101123108.wns.windows.com
0.0.0.0 bn4sch101123110.wns.windows.com
0.0.0.0 bn4sch101123202.wns.windows.com
0.0.0.0 bn4sch102110124.wns.windows.com
0.0.0.0 browser.pipe.aria.microsoft.com
0.0.0.0 bs.serving-sys.com
0.0.0.0 c.atdmt.com
0.0.0.0 c.msn.com
0.0.0.0 ca.telemetry.microsoft.com
0.0.0.0 cache.datamart.windows.com
0.0.0.0 cdn.atdmt.com
0.0.0.0 cds1.stn.llnw.net
0.0.0.0 cds10.stn.llnw.net
0.0.0.0 cds1203.lon.llnw.net
0.0.0.0 cds1204.lon.llnw.net
0.0.0.0 cds1209.lon.llnw.net
0.0.0.0 cds1219.lon.llnw.net
0.0.0.0 cds1228.lon.llnw.net
0.0.0.0 cds1244.lon.llnw.net
0.0.0.0 cds1257.lon.llnw.net
0.0.0.0 cds1265.lon.llnw.net
0.0.0.0 cds1269.lon.llnw.net
0.0.0.0 cds1273.lon.llnw.net
0.0.0.0 cds1285.lon.llnw.net
0.0.0.0 cds1287.lon.llnw.net
0.0.0.0 cds1289.lon.llnw.net
0.0.0.0 cds1293.lon.llnw.net
0.0.0.0 cds1307.lon.llnw.net
0.0.0.0 cds1310.lon.llnw.net
0.0.0.0 cds1325.lon.llnw.net
0.0.0.0 cds1327.lon.llnw.net
0.0.0.0 cds177.dus.llnw.net
0.0.0.0 cds20005.stn.llnw.net
0.0.0.0 cds20404.lcy.llnw.net
0.0.0.0 cds20411.lcy.llnw.net
0.0.0.0 cds20415.lcy.llnw.net
0.0.0.0 cds20416.lcy.llnw.net
0.0.0.0 cds20417.lcy.llnw.net
0.0.0.0 cds20424.lcy.llnw.net
0.0.0.0 cds20425.lcy.llnw.net
0.0.0.0 cds20431.lcy.llnw.net
0.0.0.0 cds20435.lcy.llnw.net
0.0.0.0 cds20440.lcy.llnw.net
0.0.0.0 cds20443.lcy.llnw.net
0.0.0.0 cds20445.lcy.llnw.net
0.0.0.0 cds20450.lcy.llnw.net
0.0.0.0 cds20452.lcy.llnw.net
0.0.0.0 cds20457.lcy.llnw.net
0.0.0.0 cds20461.lcy.llnw.net
0.0.0.0 cds20469.lcy.llnw.net
0.0.0.0 cds20475.lcy.llnw.net
0.0.0.0 cds20482.lcy.llnw.net
0.0.0.0 cds20485.lcy.llnw.net
0.0.0.0 cds20495.lcy.llnw.net
0.0.0.0 cds21205.lon.llnw.net
0.0.0.0 cds21207.lon.llnw.net
0.0.0.0 cds21225.lon.llnw.net
0.0.0.0 cds21229.lon.llnw.net
0.0.0.0 cds21233.lon.llnw.net
0.0.0.0 cds21238.lon.llnw.net
0.0.0.0 cds21244.lon.llnw.net
0.0.0.0 cds21249.lon.llnw.net
0.0.0.0 cds21256.lon.llnw.net
0.0.0.0 cds21257.lon.llnw.net
0.0.0.0 cds21258.lon.llnw.net
0.0.0.0 cds21261.lon.llnw.net
0.0.0.0 cds21267.lon.llnw.net
0.0.0.0 cds21278.lon.llnw.net
0.0.0.0 cds21281.lon.llnw.net
0.0.0.0 cds21293.lon.llnw.net
0.0.0.0 cds21309.lon.llnw.net
0.0.0.0 cds21313.lon.llnw.net
0.0.0.0 cds21321.lon.llnw.net
0.0.0.0 cds27.ory.llnw.net
0.0.0.0 cds299.lcy.llnw.net
0.0.0.0 cds30027.stn.llnw.net
0.0.0.0 cds308.lcy.llnw.net
0.0.0.0 cds310.lcy.llnw.net
0.0.0.0 cds38.ory.llnw.net
0.0.0.0 cds405.lcy.llnw.net
0.0.0.0 cds406.lcy.llnw.net
0.0.0.0 cds407.fra.llnw.net
0.0.0.0 cds416.lcy.llnw.net
0.0.0.0 cds421.lcy.llnw.net
0.0.0.0 cds422.lcy.llnw.net
0.0.0.0 cds425.lcy.llnw.net
0.0.0.0 cds426.lcy.llnw.net
0.0.0.0 cds447.lcy.llnw.net
0.0.0.0 cds458.lcy.llnw.net
0.0.0.0 cds459.lcy.llnw.net
0.0.0.0 cds46.ory.llnw.net
0.0.0.0 cds461.lcy.llnw.net
0.0.0.0 cds468.lcy.llnw.net
0.0.0.0 cds469.lcy.llnw.net
0.0.0.0 cds471.lcy.llnw.net
0.0.0.0 cds483.lcy.llnw.net
0.0.0.0 cds484.lcy.llnw.net
0.0.0.0 cds489.lcy.llnw.net
0.0.0.0 cds493.lcy.llnw.net
0.0.0.0 cds494.lcy.llnw.net
0.0.0.0 cds54.ory.llnw.net
0.0.0.0 cds812.lon.llnw.net
0.0.0.0 cds815.lon.llnw.net
0.0.0.0 cds818.lon.llnw.net
0.0.0.0 cds832.lon.llnw.net
0.0.0.0 cds836.lon.llnw.net
0.0.0.0 cds840.lon.llnw.net
0.0.0.0 cds843.lon.llnw.net
0.0.0.0 cds857.lon.llnw.net
0.0.0.0 cds868.lon.llnw.net
0.0.0.0 cds869.lon.llnw.net
0.0.0.0 ceuswatcab01.blob.core.windows.net
0.0.0.0 ceuswatcab02.blob.core.windows.net
0.0.0.0 compatexchange1.trafficmanager.net
0.0.0.0 corp.sts.microsoft.com
0.0.0.0 corpext.msitadfs.glbdns2.microsoft.com
0.0.0.0 cs1.wpc.v0cdn.net
0.0.0.0 cy2.vortex.data.microsoft.com.akadns.net
0.0.0.0 db3aqu.atdmt.com
0.0.0.0 db5-eap.settings-win.data.microsoft.com.akadns.net
0.0.0.0 db5.settings-win.data.microsoft.com.akadns.net
0.0.0.0 db5.settings.data.microsoft.com.akadns.net
0.0.0.0 db5.vortex.data.microsoft.com.akadns.net
0.0.0.0 df.telemetry.microsoft.com
0.0.0.0 diagnostics.support.microsoft.com
0.0.0.0 eaus2watcab01.blob.core.windows.net
0.0.0.0 eaus2watcab02.blob.core.windows.net
0.0.0.0 ec.atdmt.com
0.0.0.0 flex.msn.com
0.0.0.0 g.msn.com
0.0.0.0 geo.settings-win.data.microsoft.com.akadns.net
0.0.0.0 geo.settings.data.microsoft.com.akadns.net
0.0.0.0 geo.vortex.data.microsoft.com.akadns.net
0.0.0.0 h1.msn.com
0.0.0.0 h2.msn.com
0.0.0.0 hk2.settings.data.microsoft.com.akadns.net
0.0.0.0 hk2.wns.windows.com
0.0.0.0 hk2sch130020721.wns.windows.com
0.0.0.0 hk2sch130020723.wns.windows.com
0.0.0.0 hk2sch130020726.wns.windows.com
0.0.0.0 hk2sch130020729.wns.windows.com
0.0.0.0 hk2sch130020732.wns.windows.com
0.0.0.0 hk2sch130020824.wns.windows.com
0.0.0.0 hk2sch130020843.wns.windows.com
0.0.0.0 hk2sch130020851.wns.windows.com
0.0.0.0 hk2sch130020854.wns.windows.com
0.0.0.0 hk2sch130020855.wns.windows.com
0.0.0.0 hk2sch130020924.wns.windows.com
0.0.0.0 hk2sch130020936.wns.windows.com
0.0.0.0 hk2sch130020940.wns.windows.com
0.0.0.0 hk2sch130020956.wns.windows.com
0.0.0.0 hk2sch130020958.wns.windows.com
0.0.0.0 hk2sch130020961.wns.windows.com
0.0.0.0 hk2sch130021017.wns.windows.com
0.0.0.0 hk2sch130021029.wns.windows.com
0.0.0.0 hk2sch130021035.wns.windows.com
0.0.0.0 hk2sch130021137.wns.windows.com
0.0.0.0 hk2sch130021142.wns.windows.com
0.0.0.0 hk2sch130021153.wns.windows.com
0.0.0.0 hk2sch130021217.wns.windows.com
0.0.0.0 hk2sch130021246.wns.windows.com
0.0.0.0 hk2sch130021249.wns.windows.com
0.0.0.0 hk2sch130021260.wns.windows.com
0.0.0.0 hk2sch130021264.wns.windows.com
0.0.0.0 hk2sch130021322.wns.windows.com
0.0.0.0 hk2sch130021323.wns.windows.com
0.0.0.0 hk2sch130021329.wns.windows.com
0.0.0.0 hk2sch130021334.wns.windows.com
0.0.0.0 hk2sch130021360.wns.windows.com
0.0.0.0 hk2sch130021432.wns.windows.com
0.0.0.0 hk2sch130021433.wns.windows.com
0.0.0.0 hk2sch130021435.wns.windows.com
0.0.0.0 hk2sch130021437.wns.windows.com
0.0.0.0 hk2sch130021440.wns.windows.com
0.0.0.0 hk2sch130021450.wns.windows.com
0.0.0.0 hk2sch130021518.wns.windows.com
0.0.0.0 hk2sch130021523.wns.windows.com
0.0.0.0 hk2sch130021526.wns.windows.com
0.0.0.0 hk2sch130021527.wns.windows.com
0.0.0.0 hk2sch130021544.wns.windows.com
0.0.0.0 hk2sch130021554.wns.windows.com
0.0.0.0 hk2sch130021618.wns.windows.com
0.0.0.0 hk2sch130021634.wns.windows.com
0.0.0.0 hk2sch130021638.wns.windows.com
0.0.0.0 hk2sch130021646.wns.windows.com
0.0.0.0 hk2sch130021652.wns.windows.com
0.0.0.0 hk2sch130021654.wns.windows.com
0.0.0.0 hk2sch130021657.wns.windows.com
0.0.0.0 hk2sch130021723.wns.windows.com
0.0.0.0 hk2sch130021726.wns.windows.com
0.0.0.0 hk2sch130021727.wns.windows.com
0.0.0.0 hk2sch130021730.wns.windows.com
0.0.0.0 hk2sch130021731.wns.windows.com
0.0.0.0 hk2sch130021754.wns.windows.com
0.0.0.0 hk2sch130021829.wns.windows.com
0.0.0.0 hk2sch130021830.wns.windows.com
0.0.0.0 hk2sch130021833.wns.windows.com
0.0.0.0 hk2sch130021840.wns.windows.com
0.0.0.0 hk2sch130021842.wns.windows.com
0.0.0.0 hk2sch130021851.wns.windows.com
0.0.0.0 hk2sch130021852.wns.windows.com
0.0.0.0 hk2sch130021927.wns.windows.com
0.0.0.0 hk2sch130021928.wns.windows.com
0.0.0.0 hk2sch130021929.wns.windows.com
0.0.0.0 hk2sch130021958.wns.windows.com
0.0.0.0 hk2sch130022035.wns.windows.com
0.0.0.0 hk2sch130022041.wns.windows.com
0.0.0.0 hk2sch130022049.wns.windows.com
0.0.0.0 hk2sch130022135.wns.windows.com
0.0.0.0 hk2wns1.wns.windows.com
0.0.0.0 hk2wns1b.wns.windows.com
0.0.0.0 ieonlinews.microsoft.com
0.0.0.0 ieonlinews.trafficmanager.net
0.0.0.0 insideruser.trafficmanager.net
0.0.0.0 kmwatson.events.data.microsoft.com
0.0.0.0 kmwatsonc.events.data.microsoft.com
0.0.0.0 lb1.www.ms.akadns.net
0.0.0.0 live.rads.msn.com
0.0.0.0 m.adnxs.com
0.0.0.0 mobile.pipe.aria.microsoft.com
0.0.0.0 modern.watson.data.microsoft.com.akadns.net
0.0.0.0 msedge.net
0.0.0.0 msntest.serving-sys.com
0.0.0.0 nexus.officeapps.live.com
0.0.0.0 nexusrules.officeapps.live.com
0.0.0.0 nw-umwatson.events.data.microsoft.com
0.0.0.0 oca.telemetry.microsoft.com
0.0.0.0 oca.telemetry.microsoft.us
0.0.0.0 onecollector.cloudapp.aria.akadns.net
0.0.0.0 par02p.wns.windows.com
0.0.0.0 pre.footprintpredict.com
0.0.0.0 presence.teams.live.com
0.0.0.0 preview.msn.com
0.0.0.0 rad.live.com
0.0.0.0 rad.msn.com
0.0.0.0 redir.metaservices.microsoft.com
0.0.0.0 reports.wes.df.telemetry.microsoft.com
0.0.0.0 romeccs.microsoft.com
0.0.0.0 schemas.microsoft.akadns.net
0.0.0.0 secure.adnxs.com
0.0.0.0 secure.flashtalking.com
0.0.0.0 services.wes.df.telemetry.microsoft.com
0.0.0.0 settings-sandbox.data.microsoft.com
0.0.0.0 settings-win-ppe.data.microsoft.com
0.0.0.0 settings.data.glbdns2.microsoft.com
0.0.0.0 settingsfd-geo.trafficmanager.net
0.0.0.0 sg2p.wns.windows.com
0.0.0.0 spynet2.microsoft.com
0.0.0.0 spynetalt.microsoft.com
0.0.0.0 spyneteurope.microsoft.akadns.net
0.0.0.0 sqm.df.telemetry.microsoft.com
0.0.0.0 sqm.telemetry.microsoft.com
0.0.0.0 sqm.telemetry.microsoft.com.nsatc.net
0.0.0.0 ssw.live.com
0.0.0.0 survey.watson.microsoft.com
0.0.0.0 tele.trafficmanager.net
0.0.0.0 telecommand.telemetry.microsoft.com
0.0.0.0 telemetry.appex.bing.net
0.0.0.0 telemetry.microsoft.com
0.0.0.0 telemetry.remoteapp.windowsazure.com
0.0.0.0 telemetry.urs.microsoft.com
0.0.0.0 teredo.ipv6.microsoft.com
0.0.0.0 test.activity.windows.com
0.0.0.0 uks.b.prd.ags.trafficmanager.net
0.0.0.0 umwatson.events.data.microsoft.com
0.0.0.0 umwatsonc.events.data.microsoft.com
0.0.0.0 umwatsonc.telemetry.microsoft.us
0.0.0.0 v10-win.vortex.data.microsoft.com.akadns.net
0.0.0.0 v10.vortex-win.data.microsoft.com
0.0.0.0 v20.vortex-win.data.microsoft.com
0.0.0.0 view.atdmt.com
0.0.0.0 vortex-sandbox.data.microsoft.com
0.0.0.0 vortex.data.glbdns2.microsoft.com
0.0.0.0 vortex.data.microsoft.com
0.0.0.0 watson.live.com
0.0.0.0 watson.microsoft.com
0.0.0.0 watson.ppe.telemetry.microsoft.com
0.0.0.0 watson.telemetry.microsoft.com
0.0.0.0 web.vortex.data.microsoft.com
0.0.0.0 wes.df.telemetry.microsoft.com
0.0.0.0 weus2watcab01.blob.core.windows.net
0.0.0.0 weus2watcab02.blob.core.windows.net
0.0.0.0 win10.ipv6.microsoft.com
0.0.0.0 win1710.ipv6.microsoft.com
0.0.0.0 win8.ipv6.microsoft.com
0.0.0.0 xblgdvrassets3010.blob.core.windows.net
0.0.0.0 ztd.dds.microsoft.com
# --- extra (399) ---
0.0.0.0 a-0001.a-msedge.net
0.0.0.0 a-0001.dc-msedge.net
0.0.0.0 a-0002.a-msedge.net
0.0.0.0 a-0003.a-msedge.net
0.0.0.0 a-0003.dc-msedge.net
0.0.0.0 a-0004.a-msedge.net
0.0.0.0 a-0005.a-msedge.net
0.0.0.0 a-0006.a-msedge.net
0.0.0.0 a-0007.a-msedge.net
0.0.0.0 a-0008.a-msedge.net
0.0.0.0 a-0009.a-msedge.net
0.0.0.0 a-0010.a-msedge.net
0.0.0.0 a-0011.a-msedge.net
0.0.0.0 a-0012.a-msedge.net
0.0.0.0 a-msedge.net
0.0.0.0 a-ring.msedge.net
0.0.0.0 a.config.skype.com
0.0.0.0 activation-v2.sls.microsoft.com
0.0.0.0 activation.sls.microsoft.com
0.0.0.0 activity.windows.com
0.0.0.0 am3pap002.storage.live.com
0.0.0.0 am3pap004.storage.live.com
0.0.0.0 answers.microsoft.com
0.0.0.0 api.bing.com
0.0.0.0 api.cdp.microsoft.com
0.0.0.0 api.msn.com
0.0.0.0 api.onedrive.com
0.0.0.0 appex-rf.msn.com
0.0.0.0 apps.skype.com
0.0.0.0 arc.msn.com
0.0.0.0 arc.msn.com.nsatc.net
0.0.0.0 ars.smartscreen.microsoft.com
0.0.0.0 assets.msn.com
0.0.0.0 assuritystorage.blob.core.windows.net
0.0.0.0 auth.gfx.ms
0.0.0.0 autologon.microsoftazuread-sso.com
0.0.0.0 automatedirstrprdeus.blob.core.windows.net
0.0.0.0 az361816.vo.msecnd.net
0.0.0.0 az512334.vo.msecnd.net
0.0.0.0 az725175.vo.msecnd.net
0.0.0.0 azpglspamprwduateus2.blob.core.windows.net
0.0.0.0 azsc-euw.config.skype.com
0.0.0.0 b-ring.msedge.net
0.0.0.0 b.config.skype.com
0.0.0.0 bingforbusiness.com
0.0.0.0 bl3301-a.1drv.com
0.0.0.0 bl3301-c.1drv.com
0.0.0.0 bl3301-g.1drv.com
0.0.0.0 blob.weather.microsoft.com
0.0.0.0 blobs.officehome.msocdn.com
0.0.0.0 bn2b-cor001.api.p001.1drv.com
0.0.0.0 bn2b-cor002.api.p001.1drv.com
0.0.0.0 bn2b-cor003.api.p001.1drv.com
0.0.0.0 bn2b-cor004.api.p001.1drv.com
0.0.0.0 bn3p-cor001.api.p001.1drv.com
0.0.0.0 browser.events.data.microsoft.com
0.0.0.0 browser.events.data.msn.com
0.0.0.0 by3301-a.1drv.com
0.0.0.0 by3301-c.1drv.com
0.0.0.0 by3301-e.1drv.com
0.0.0.0 c-0001.dc-msedge.net
0.0.0.0 c.bing.com
0.0.0.0 c1.microsoft.com
0.0.0.0 candycrushsoda.king.com
0.0.0.0 cbecloud.com
0.0.0.0 cdn.content.prod.cms.msn.com
0.0.0.0 cdn.onenote.net
0.0.0.0 ch1-cor001.api.p001.1drv.com
0.0.0.0 ch1-cor002.api.p001.1drv.com
0.0.0.0 ch3301-c.1drv.com
0.0.0.0 ch3301-e.1drv.com
0.0.0.0 ch3301-g.1drv.com
0.0.0.0 ch3302-c.1drv.com
0.0.0.0 ch3302-e.1drv.com
0.0.0.0 checkappexec.microsoft.com
0.0.0.0 choice.microsoft.com
0.0.0.0 choice.microsoft.com.nsatc.net
0.0.0.0 client-office365-tas.msedge.net
0.0.0.0 client-s.gateway.messenger.live.com
0.0.0.0 clientconfig.passport.net
0.0.0.0 clients.config.office.net
0.0.0.0 co2.sls.microsoft.com
0.0.0.0 config.edge.skype.com
0.0.0.0 config.teams.microsoft.com
0.0.0.0 continuum.dds.microsoft.com
0.0.0.0 crl.microsoft.com
0.0.0.0 cs.dds.microsoft.com
0.0.0.0 cy2.settings.data.microsoft.com.akadns.net
0.0.0.0 da.xboxservices.com
0.0.0.0 db3pap004.storage.live.com
0.0.0.0 decsitefinitycdn.blob.core.windows.net
0.0.0.0 dev.virtualearth.net
0.0.0.0 developerportalprod.blob.core.windows.net
0.0.0.0 device.auth.xboxlive.com
0.0.0.0 df.csa.teams.live.com
0.0.0.0 dlassets-ssl.xboxlive.com
0.0.0.0 dmd.metaservices.microsoft.com
0.0.0.0 dmd.metaservices.microsoft.com.akadns.net
0.0.0.0 dns.msftncsi.com
0.0.0.0 ecn.dev.virtualearth.net
0.0.0.0 ecs.office.com
0.0.0.0 edge.activity.windows.com
0.0.0.0 edge.microsoft.com
0.0.0.0 edgetipscdn.microsoft.com
0.0.0.0 eu-v10.events.data.microsoft.com
0.0.0.0 eu-v20.events.data.microsoft.com
0.0.0.0 eu.vortex-win.data.microsoft.com
0.0.0.0 eu.vortex.data.microsoft.com
0.0.0.0 europe.cp.wd.microsoft.com
0.0.0.0 europe.smartscreen-prod.microsoft.com
0.0.0.0 events.data.microsoft.com
0.0.0.0 evoke-windowsservices-tas.msedge.net
0.0.0.0 exo.nel.measure.office.net
0.0.0.0 feedback.microsoft-hohm.com
0.0.0.0 feedback.search.microsoft.com
0.0.0.0 feedback.windows.com
0.0.0.0 finance.services.appex.bing.com
0.0.0.0 foodanddrink.tile.appex.bing.com
0.0.0.0 fp.msedge.net
0.0.0.0 fr-fr.appex-rf.msn.com
0.0.0.0 fs.microsoft.com
0.0.0.0 g.bing.com
0.0.0.0 g.live.com
0.0.0.0 global.sam.msn.com
0.0.0.0 go.microsoft.com
0.0.0.0 graph.microsoft.com
0.0.0.0 hel01r3.msedge.net
0.0.0.0 hubstordev3sstor1.blob.core.windows.net
0.0.0.0 i-am3p-cor001.api.p001.1drv.com
0.0.0.0 i-am3p-cor002.api.p001.1drv.com
0.0.0.0 i-am3p-cor003.api.p001.1drv.com
0.0.0.0 i-am3p-cor004.api.p001.1drv.com
0.0.0.0 i-am3p-cor005.api.p001.1drv.com
0.0.0.0 i-bl6p-cor001.api.p001.1drv.com
0.0.0.0 i-bl6p-cor002.api.p001.1drv.com
0.0.0.0 i-bn3p-cor001.api.p001.1drv.com
0.0.0.0 i-bn3p-cor090.api.p001.1drv.com
0.0.0.0 i-by3p-cor001.api.p001.1drv.com
0.0.0.0 i-by3p-cor002.api.p001.1drv.com
0.0.0.0 i-ch1-cor001.api.p001.1drv.com
0.0.0.0 i-ch1-cor002.api.p001.1drv.com
0.0.0.0 i-db3p-cor001.api.p001.1drv.com
0.0.0.0 i-db3p-cor002.api.p001.1drv.com
0.0.0.0 i-db3p-cor003.api.p001.1drv.com
0.0.0.0 i-db3p-cor004.api.p001.1drv.com
0.0.0.0 i-db3p-cor005.api.p001.1drv.com
0.0.0.0 i-sn2-cor001.api.p001.1drv.com
0.0.0.0 i-sn2-cor002.api.p001.1drv.com
0.0.0.0 i-sn3p-cor001.api.p001.1drv.com
0.0.0.0 i-sn3p-cor002.api.p001.1drv.com
0.0.0.0 i1.services.social.microsoft.com
0.0.0.0 ic3.events.data.microsoft.com
0.0.0.0 iecvlist.microsoft.com
0.0.0.0 img-prod-cms-rt-microsoft-com.akamaized.net
0.0.0.0 img-s-msn-com.akamaized.net
0.0.0.0 img.stb.s-msn.com
0.0.0.0 inference.location.live.net
0.0.0.0 insiderservice.microsoft.com
0.0.0.0 insideruser.microsoft.com
0.0.0.0 ipv4.login.live.com
0.0.0.0 isgemail.blob.core.windows.net
0.0.0.0 iteactive-pra.msedge.net
0.0.0.0 k-ring.msedge.net
0.0.0.0 kiwi.blob.core.windows.net
0.0.0.0 licensing.mp.microsoft.com
0.0.0.0 licensingphone.md.mp.microsoft.com
0.0.0.0 location-inference-westus.cloudapp.net
0.0.0.0 login.live.com
0.0.0.0 login.microsoftonline.com
0.0.0.0 login.msa.akadns6.net
0.0.0.0 login.msa.msidentity.com
0.0.0.0 login.windows.net
0.0.0.0 logincdn.msauth.net
0.0.0.0 m.hotmail.com
0.0.0.0 manage.devcenter.microsoft.com
0.0.0.0 maps.windows.com
0.0.0.0 mediaredirect.microsoft.com
0.0.0.0 metadata.templates.cdn.office.net
0.0.0.0 mobile.events.data.microsoft.com
0.0.0.0 mrodevicemgr.officeapps.live.com
0.0.0.0 msagfx.live.com
0.0.0.0 mscrl.microsoft.com
0.0.0.0 msedge.api.cdp.microsoft.com
0.0.0.0 msftncsi.com
0.0.0.0 msgapi.teams.live.com
0.0.0.0 msportal.blob.core.windows.net
0.0.0.0 mucp.api.account.microsoft.com
0.0.0.0 nav.smartscreen.microsoft.com
0.0.0.0 ne-we.cp.wd.microsoft.com
0.0.0.0 ne.cp.wd.microsoft.com
0.0.0.0 neu.notifications.skype.com
0.0.0.0 next-services.apps.microsoft.com
0.0.0.0 nleditor.osi.office.net
0.0.0.0 ntp.msn.com
0.0.0.0 ocos-office365-s2s.msedge.net
0.0.0.0 odc.officeapps.live.com
0.0.0.0 officecdn.microsoft.com
0.0.0.0 officecdn.microsoft.com.edgesuite.net
0.0.0.0 officeclient.microsoft.com
0.0.0.0 officehomeblobs.blob.core.windows.net
0.0.0.0 oneclient.sfx.ms
0.0.0.0 onedrive.live.com
0.0.0.0 onedriveclubprodbn20051.blob.core.windows.net
0.0.0.0 onedriveclubproddm20041.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20001.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20002.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20003.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20004.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20005.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20006.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20007.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20008.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20009.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20010.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20011.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20012.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20013.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20014.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20016.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20017.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20018.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20019.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20020.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20021.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20022.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20023.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20024.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20025.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20026.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20027.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20028.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20029.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20030.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20036.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20037.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20038.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20039.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20040.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20041.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20042.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20043.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20044.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20045.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20046.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20047.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20048.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20049.blob.core.windows.net
0.0.0.0 onedriveclucprodbn20050.blob.core.windows.net
0.0.0.0 onedriveclucproddm20001.blob.core.windows.net
0.0.0.0 onedriveclucproddm20002.blob.core.windows.net
0.0.0.0 onedriveclucproddm20003.blob.core.windows.net
0.0.0.0 onedriveclucproddm20004.blob.core.windows.net
0.0.0.0 onedriveclucproddm20005.blob.core.windows.net
0.0.0.0 onedriveclucproddm20006.blob.core.windows.net
0.0.0.0 onedriveclucproddm20007.blob.core.windows.net
0.0.0.0 onedriveclucproddm20008.blob.core.windows.net
0.0.0.0 onedriveclucproddm20009.blob.core.windows.net
0.0.0.0 onedriveclucproddm20011.blob.core.windows.net
0.0.0.0 onedriveclucproddm20012.blob.core.windows.net
0.0.0.0 onedriveclucproddm20013.blob.core.windows.net
0.0.0.0 onedriveclucproddm20014.blob.core.windows.net
0.0.0.0 onedriveclucproddm20015.blob.core.windows.net
0.0.0.0 onedriveclucproddm20016.blob.core.windows.net
0.0.0.0 onedriveclucproddm20017.blob.core.windows.net
0.0.0.0 onedriveclucproddm20018.blob.core.windows.net
0.0.0.0 onedriveclucproddm20019.blob.core.windows.net
0.0.0.0 onedriveclucproddm20020.blob.core.windows.net
0.0.0.0 onedriveclucproddm20021.blob.core.windows.net
0.0.0.0 onedriveclucproddm20022.blob.core.windows.net
0.0.0.0 onedriveclucproddm20023.blob.core.windows.net
0.0.0.0 onedriveclucproddm20024.blob.core.windows.net
0.0.0.0 onedriveclucproddm20025.blob.core.windows.net
0.0.0.0 onedriveclucproddm20026.blob.core.windows.net
0.0.0.0 onedriveclucproddm20027.blob.core.windows.net
0.0.0.0 onedriveclucproddm20028.blob.core.windows.net
0.0.0.0 onedriveclucproddm20029.blob.core.windows.net
0.0.0.0 onedriveclucproddm20030.blob.core.windows.net
0.0.0.0 onedriveclucproddm20036.blob.core.windows.net
0.0.0.0 onedriveclucproddm20037.blob.core.windows.net
0.0.0.0 onedriveclucproddm20038.blob.core.windows.net
0.0.0.0 onedriveclucproddm20039.blob.core.windows.net
0.0.0.0 onedriveclucproddm20040.blob.core.windows.net
0.0.0.0 onedriveclucproddm20042.blob.core.windows.net
0.0.0.0 onedriveclucproddm20043.blob.core.windows.net
0.0.0.0 onedriveclucproddm20044.blob.core.windows.net
0.0.0.0 onedriveclucproddm20045.blob.core.windows.net
0.0.0.0 onedriveclucproddm20046.blob.core.windows.net
0.0.0.0 onedriveclucproddm20047.blob.core.windows.net
0.0.0.0 onedriveclucproddm20048.blob.core.windows.net
0.0.0.0 onedriveclucproddm20049.blob.core.windows.net
0.0.0.0 onedriveclucproddm20050.blob.core.windows.net
0.0.0.0 oneocsp.microsoft.com
0.0.0.0 optanon.blob.core.windows.net
0.0.0.0 otf.msn.com
0.0.0.0 outlook-1.cdn.office.net
0.0.0.0 outlook-ca-emeawest2.office365.com
0.0.0.0 outlook-emeawest2.office365.com
0.0.0.0 outlook.live.com
0.0.0.0 outlook.office.com
0.0.0.0 outlook.office365.com
0.0.0.0 outlookmobile-office365-tas.msedge.net
0.0.0.0 packages.dmd.metaservices.microsoft.com
0.0.0.0 pipe.skype.com
0.0.0.0 pstrgqp01.blob.core.windows.net
0.0.0.0 pti.store.microsoft.com
0.0.0.0 purchase.mp.microsoft.com
0.0.0.0 query.prod.cms.rt.microsoft.com
0.0.0.0 r20swj13mr.microsoft.com
0.0.0.0 rcr.blob.core.windows.net
0.0.0.0 reactiveassistanceinstance.cognitiveservices.azure.com
0.0.0.0 register.cdpcs.microsoft.com
0.0.0.0 ris.api.iris.microsoft.com
0.0.0.0 roaming-eu.officeapps.live.com
0.0.0.0 roaming.officeapps.live.com
0.0.0.0 rom30r3a.msedge.net
0.0.0.0 romeccs.microsoft.com
0.0.0.0 s.gateway.messenger.live.com
0.0.0.0 s0.2mdn.net
0.0.0.0 s2s.config.skype.com
0.0.0.0 search.msn.com
0.0.0.0 self.events.data.microsoft.com
0.0.0.0 server6.pipe.aria.microsoft.com
0.0.0.0 server7.pipe.aria.microsoft.com
0.0.0.0 service.weather.microsoft.com
0.0.0.0 settings-ssl.xboxlive.com
0.0.0.0 settings-win.data.microsoft.com
0.0.0.0 settings.data.microsoft.com
0.0.0.0 sfdataservice.microsoft.com
0.0.0.0 share.microsoft.com
0.0.0.0 skyapi.live.net
0.0.0.0 smartscreen-prod.microsoft.com
0.0.0.0 sn3301-c.1drv.com
0.0.0.0 sn3301-e.1drv.com
0.0.0.0 sn3301-g.1drv.com
0.0.0.0 staging.to-do.microsoft.com
0.0.0.0 staging.to-do.officeppe.com
0.0.0.0 static.2mdn.net
0.0.0.0 statics.teams.cdn.live.net
0.0.0.0 statics.teams.cdn.office.net
0.0.0.0 stor3.msedge.net
0.0.0.0 storage.live.com
0.0.0.0 store-images.microsoft.com
0.0.0.0 store-images.s-microsoft.com
0.0.0.0 storecatalogrevocation.storequality.microsoft.com
0.0.0.0 storeedgefd.dsx.mp.microsoft.com
0.0.0.0 storesdk.dsx.mp.microsoft.com
0.0.0.0 studytree2.blob.core.windows.net
0.0.0.0 substrate.office.com
0.0.0.0 support.microsoft.com
0.0.0.0 t-ring.msedge.net
0.0.0.0 t.urs.microsoft.com
0.0.0.0 t0.ssl.ak.dynamic.tiles.virtualearth.net
0.0.0.0 t0.ssl.ak.tiles.virtualearth.net
0.0.0.0 teams.events.data.microsoft.com
0.0.0.0 teams.live.com
0.0.0.0 tfl.nel.measure.office.net
0.0.0.0 thestreamstaging.blob.core.windows.net
0.0.0.0 tile-service.weather.microsoft.com
0.0.0.0 time.windows.com
0.0.0.0 tk2.plt.msn.com
0.0.0.0 to-do.microsoft.com
0.0.0.0 troubleshooting.microsoft.com
0.0.0.0 uci.cdn.office.net
0.0.0.0 uhf.microsoft.com
0.0.0.0 ui.skype.com
0.0.0.0 urs.microsoft.com
0.0.0.0 urs.smartscreen.microsoft.com
0.0.0.0 us-v10.events.data.microsoft.com
0.0.0.0 us-v20.events.data.microsoft.com
0.0.0.0 us.vortex-win.data.microsoft.com
0.0.0.0 v10.events.data.microsoft.com
0.0.0.0 v10c.events.data.microsoft.com
0.0.0.0 v20.events.data.microsoft.com
0.0.0.0 validation-v2.sls.microsoft.com
0.0.0.0 validation.sls.microsoft.com
0.0.0.0 version.hybrid.api.here.com
0.0.0.0 videomd.blob.core.windows.net
0.0.0.0 vortex-win-sandbox.data.microsoft.com
0.0.0.0 vortex-win.data.microsoft.com
0.0.0.0 w.apprep.smartscreen.microsoft.com
0.0.0.0 wallet.microsoft.com
0.0.0.0 wdcp.microsoft.com
0.0.0.0 wdcpalt.microsoft.com
0.0.0.0 win10-trt.msedge.net
0.0.0.0 windows.msn.com
0.0.0.0 windows.policies.live.net
0.0.0.0 wpcdn.blob.core.windows.net
0.0.0.0 wscont.apps.microsoft.com
0.0.0.0 wscont.apps.microsoft.com.edgesuite.net
0.0.0.0 wscont1.apps.microsoft.com
0.0.0.0 wscont2.apps.microsoft.com
0.0.0.0 www.msedge.net
0.0.0.0 www.msftconnecttest.com
0.0.0.0 www.msftncsi.com
0.0.0.0 www.telecommandsvc.microsoft.com
0.0.0.0 www.windowssearch.com
0.0.0.0 www.xboxab.com
0.0.0.0 x.urs.microsoft.com
0.0.0.0 xml.login.live.com
# --- thirdparty (13) ---
0.0.0.0 telemetry.gfe.nvidia.com
0.0.0.0 gfwsl.geforce.com
0.0.0.0 assets.nvidiagrid.net
0.0.0.0 vortex.data.microsoft.com
0.0.0.0 watson.telemetry.microsoft.com
0.0.0.0 self-events.data.microsoft.com
0.0.0.0 browser.pipe.aria.microsoft.com
0.0.0.0 browser.events.data.msn.com
0.0.0.0 www.google-analytics.com
0.0.0.0 ssl.google-analytics.com
0.0.0.0 metrics.g.doubleclick.net
0.0.0.0 www.googletagmanager.com
0.0.0.0 incoming.telemetry.mozilla.org
# --- toplam 759 girdi ---
'@
Add-Content -Path $hostsPath -Value "`r`n$hostsBlock" -Encoding Ascii
Write-Host "hosts blogu eklendi (yedek: hosts.iwx-backup)" -ForegroundColor Green
ipconfig /flushdns | Out-Null

# ---------- 7) Doğrulama (audit) ----------
Write-Host "`n=== IWX doğrulama özeti ===" -ForegroundColor Cyan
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


# IWX-Apply.ps1 sonu