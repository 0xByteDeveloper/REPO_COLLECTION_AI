// apply_gen.cpp — uygulama planı + çıktı üreticileri:
// kill switch, politika matrisi, appx/DISM, update kilidi + watchdog, perf,
// hosts, firewall, simplewall XML, AdGuard filtresi, autounattend, AME playbook
#include "modules.hpp"

namespace iwx {
namespace gen {

static std::string banner(const std::string& title) {
    return "# ============================================================\n# " + title +
           "\n# iso_windows_edit (IWX) v" + VERSION + " — üretilmiştir, gözden geçirip öyle çalıştır\n"
           "# ============================================================\n";
}

// ---------------------------------------------------------------------------
// hosts — WSB spy/extra/update + thirdparty
// ---------------------------------------------------------------------------
std::string hosts(const std::string& scopes, bool include_caution) {
    std::ostringstream o;
    o << banner("IWX hosts — telemetri/update/3.parti alan adı kilidi");
    o << "# Kapsam: " << scopes << " · caution uçlar: "
      << (include_caution ? "DAHİL (işlev bozulabilir!)" : "hariç") << "\n\n";
    auto dump = [&](const std::vector<std::string>& list, const char* title) {
        o << "\n# --- " << title << " (" << list.size() << " alan adı) ---\n";
        for (auto& d : list) o << "0.0.0.0 " << d << "\n";
    };
    if (util::contains(scopes, "spy")) dump(data::db().spy, "Microsoft telemetri (WSB spy)");
    if (util::contains(scopes, "extra")) dump(data::db().extra, "Microsoft ek uçlar (WSB extra)");
    if (util::contains(scopes, "update")) dump(data::db().update, "Windows Update (tam kilit)");
    if (util::contains(scopes, "thirdparty"))
        dump(data::db().thirdparty_domains, "3. parti telemetri (NVIDIA/VS/Office/Edge/Google)");
    o << "\n# Uygulama: bu dosyayı yönetici olarak:\n"
      << "#   copy /Y hosts %SystemRoot%\\System32\\drivers\\etc\\hosts\n"
      << "#   ipconfig /flushdns\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// firewall — PowerShell New-NetFirewallRule (exe + çözümlenmiş IP bazlı)
// ---------------------------------------------------------------------------
std::string firewall(bool update_scope, bool include_edge) {
    std::ostringstream o;
    o << banner("IWX firewall — giden telemetri kilidi");
    o << "# Yönetici PowerShell'de çalıştır.\n\n";
    o << "# 1) svchost.exe (telemetri servislerinin evi) → Microsoft uçlarına giden DENY\n"
      << "$svc = Get-ChildItem \"$env:windir\\System32\\svchost.exe\"\n"
      << "New-NetFirewallRule -DisplayName 'IWX svchost telemetri-giden' -Direction Outbound "
         "-Program \"$env:windir\\System32\\svchost.exe\" -RemoteAddress "
         "'13.64.0.0/11','13.96.0.0/13','20.33.0.0/16','20.34.0.0/15','20.36.0.0/14',"
         "'20.40.0.0/13','20.128.0.0/16','23.98.128.0/17','51.10.0.0/15','51.103.0.0/16',"
         "'52.96.0.0/11','52.138.0.0/15','52.224.0.0/12','104.40.0.0/13','104.208.0.0/13',"
         "'168.61.0.0/16','191.232.0.0/13' -Action Block\n\n";
    if (include_edge)
        o << "# 1a) Edge tam kilit (tarayıcıyı KULLANMIYORSAN)\n"
          << "New-NetFirewallRule -DisplayName 'IWX edge-giden' -Direction Outbound "
             "-Program \"$env:ProgramFiles (x86)\\Microsoft\\Edge\\Application\\msedge.exe\" "
             "-Action Block\n\n";
    o << "# 2) Telemetri süreçleri\n";
    const char* exes[] = {"compatTelRunner.exe", "CompatTelRunner.exe",
                          "DeviceCensus.exe", "wsqmcons.exe",
                          "RuntimeBroker.exe"};
    for (auto* e : exes)
        o << "New-NetFirewallRule -DisplayName 'IWX block " << e
          << "' -Direction Outbound -Program \"$env:windir\\System32\\" << e
          << "\" -Action Block -ErrorAction SilentlyContinue\n";
    o << "\n# 3) CompatTelRunner (Appraiser'ın çalıştırıcısı)\n"
      << "$p = \"$env:windir\\System32\\CompatTelRunner.exe\"\n"
      << "if (Test-Path $p) {\n"
      << "  icacls $p /inheritance:r /deny \"*S-1-1-0:(X)\"  # çalıştırma iznini herkesten al\n"
      << "}\n\n";
    if (update_scope)
        o << "# 4) Update uçları (tam kilit profili)\n"
          << "# hosts dosyasına update kapsamını ekle:\n"
          << "#   isowx gen hosts --scope update\n";
    o << "\n# Geri alma: Get-NetFirewallRule -DisplayName 'IWX*' | Remove-NetFirewallRule\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// simplewall XML (WFP tabanlı, açık kaynak giden güvenlik duvarı)
// ---------------------------------------------------------------------------
std::string simplewall_xml() {
    std::ostringstream o;
    o << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    o << "<!-- IWX simplewall kuralları — simplewall'da Rules > Import -->\n";
    o << "<rules version=\"1\">\n";
    auto rule = [&o](const std::string& name, const std::string& path, bool block) {
        o << "  <rule name=\"" << name << "\" action=\"" << (block ? "block" : "allow")
          << "\" direction=\"out\" protocol=\"any\" enabled=\"true\">\n"
          << "    <item>" << path << "</item>\n"
          << "  </rule>\n";
    };
    rule("IWX DiagTrack (svchost içi)", "%SystemRoot%\\System32\\svchost.exe", true);
    rule("IWX CompatTelRunner", "%SystemRoot%\\System32\\CompatTelRunner.exe", true);
    rule("IWX DeviceCensus", "%SystemRoot%\\System32\\DeviceCensus.exe", true);
    rule("IWX wsqmcons (CEIP)", "%SystemRoot%\\System32\\wsqmcons.exe", true);
    rule("IWX NVIDIA telemetri", "%ProgramFiles%\\NVIDIA Corporation\\NvTelemetry\\NvTelemetryContainer.exe", true);
    rule("IWX VS istemci telemetri", "%ProgramFiles%\\Microsoft Visual Studio\\*\\Common7\\IDE\\vsregedit.exe", false);
    o << "</rules>\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// AdGuard Home / DNS filtre formatı (hagezi yaklaşımı — abonelik dosyası)
// ---------------------------------------------------------------------------
std::string adguard_filter() {
    std::ostringstream o;
    o << "! IWX telemetri filtresi — AdGuard Home / pi-hole / dnscrypt-proxy aboneliği\n"
      << "! Sürüm: IWX v" << VERSION << "\n";
    auto dump = [&](const std::vector<std::string>& list, const char* tag) {
        o << "\n! --- " << tag << " ---\n";
        for (auto& d : list) o << "||" << d << "^\n";
    };
    dump(data::db().spy, "Microsoft telemetri");
    dump(data::db().extra, "Microsoft ek");
    dump(data::db().thirdparty_domains, "3. parti");
    return o.str();
}

// ---------------------------------------------------------------------------
// Kill switch — servis kalıcı kilidi (Start=4 + ACL DENY)
// ---------------------------------------------------------------------------
static std::string kill_switch_ps_function() {
    return R"PS(function IWX-KillService {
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
})PS";
}

static std::string kill_switch_block(const std::string& profile, bool permanent) {
    const auto& tiers = data::profile_tiers(profile);
    std::set<std::string> tier_set(tiers.begin(), tiers.end());
    std::ostringstream o;
    o << "\n# --- Servis kill switch (profil: " << profile
      << ", kalıcı: " << (permanent ? "EVET — geri açılamaz" : "hayır") << ") ---\n";
    for (auto& svc : data::db().services) {
        if (!tier_set.count(svc.tier)) continue;
        bool perm = permanent && (svc.tier == "safe" || svc.tier == "update");
        bool is_template = util::contains(svc.display, "şablon");
        if (is_template)
            o << "Get-Service \"" << svc.name << "_*\" -ErrorAction SilentlyContinue | "
              << "ForEach-Object { IWX-KillService $_.Name" << (perm ? " -Permanent" : "")
              << " }\n";
        else
            o << "IWX-KillService \"" << svc.name << "\"" << (perm ? " -Permanent" : "")
              << "\n";
    }
    return o.str();
}

// ---------------------------------------------------------------------------
// Görev temizliği
// ---------------------------------------------------------------------------
static std::string tasks_block(const std::string& profile) {
    const auto& tiers = data::profile_tiers(profile);
    std::set<std::string> tier_set(tiers.begin(), tiers.end());
    std::ostringstream o;
    o << "\n# --- Zamanlanmış görev temizliği ---\n";
    for (auto& t : data::db().tasks) {
        if (!tier_set.count(t.tier)) continue;
        auto parts = util::split(t.path, '\\');
        std::string name = parts.back();
        std::string path;
        for (size_t i = 0; i + 1 < parts.size(); ++i) path += parts[i] + "\\";
        o << "Unregister-ScheduledTask -TaskName \"" << name << "\" -TaskPath \"\\" << path
          << "\" -Confirm:$false -ErrorAction SilentlyContinue\n";
    }
    o << "\n# Görev klasörü kilidi: UpdateOrchestrator geri kayıt etmesin (superuser 1705378)\n"
      << "$to = \"HKLM:\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Schedule\\TaskCache\\Tree\\Microsoft\\Windows\\UpdateOrchestrator\"\n"
      << "if (Test-Path $to) {\n"
      << "  $acl = Get-Acl $to\n"
      << "  $deny = New-Object System.Security.AccessControl.RegistryAccessRule(`\n"
      << "    [System.Security.Principal.SecurityIdentifier]::new(\"S-1-1-0\"),`\n"
      << "    \"FullControl\", \"ContainerInherit\", \"None\", \"Deny\")\n"
      << "  $acl.AddAccessRule($deny); Set-Acl $to $acl\n"
      << "}\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// Politika matrisi (reg add)
// ---------------------------------------------------------------------------
static std::string policy_block(const std::string& profile) {
    const auto& tiers = data::profile_tiers(profile);
    std::set<std::string> tier_set(tiers.begin(), tiers.end());
    std::ostringstream o;
    int n = 0;
    for (auto& p : data::db().policies)
        if (tier_set.count(p.tier)) n++;
    o << "\n# --- Politika matrisi (" << profile << ", " << n << " politika) ---\n";
    for (auto& p : data::db().policies) {
        if (!tier_set.count(p.tier)) continue;
        if (p.tier == "extreme")
            o << "# DİKKAT (güvenlik kaybı): " << p.purpose << "\n";
        o << "reg add \"" << p.hive << "\\" << p.path << "\" /v " << p.name
          << " /t REG_" << p.type << " /d " << p.value << " /f\n";
    }
    return o.str();
}

// ---------------------------------------------------------------------------
// AppX söküm + DISM offline paket hattı (x1 eksiği: MSMG/NTLite/Tiny11 algoritması)
// ---------------------------------------------------------------------------
static std::string appx_block() {
    std::ostringstream o;
    o << "\n# --- AppX/UWP söküm (korunan set hariç) ---\n";
    o << "$korunan = @(";
    bool first = true;
    for (auto& a : data::db().appx)
        if (a.tier == "protect") {
            o << (first ? "'" : ",'") << a.name << "'";
            first = false;
        }
    o << ")\n";
    o << "Get-AppxPackage -AllUsers | Where-Object { $_.Name -match '";
    // anahtar kelime tabanlı: liste isimleriyle eşleş
    std::string pattern;
    for (auto& a : data::db().appx) {
        if (a.tier == "protect" || a.name.empty()) continue;
        // Microsoft.Xxx.Yyy → eşleşme için son iki bölüm
        auto parts = util::split(a.name, '.');
        std::string tail = parts.size() >= 2 ? parts[parts.size() - 2] + "." + parts.back()
                                             : a.name;
        if (!pattern.empty()) pattern += "|";
        pattern += util::replace_all(tail, ".", "\\.");
    }
    o << pattern << "' -and $korunan -notcontains $_.Name } | "
      << "ForEach-Object { Write-Host \"sökülüyor: $($_.Name)\"; "
      << "Remove-AppxPackage $_.PackageFullName -AllUsers -ErrorAction SilentlyContinue }\n";
    o << "\n# Provision temizliği (yeni kullanıcı hesaplarına bulaşmasın)\n"
      << "Get-AppxProvisionedPackage -Online | Where-Object { $_.DisplayName -match '"
      << pattern << "' } | ForEach-Object { "
      << "Remove-AppxProvisionedPackage -Online -PackageName $_.PackageName -ErrorAction SilentlyContinue }\n";
    return o.str();
}

static std::string dism_offline_block() {
    return R"DISM(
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
)DISM";
}

// ---------------------------------------------------------------------------
// Update kilidi + watchdog (x3.3: 'kapatsan bile zorla açması')
// ---------------------------------------------------------------------------
static std::string update_block() {
    std::ostringstream o;
    o << "\n# --- Windows Update tam kilidi (3 kuşak + watchdog) ---\n"
      << "# DUR: güvenlik güncellemeleri de kesilir (docs/GUVENLIK_UYARILARI.md)\n";
    o << "# 1) Servisler\n";
    for (auto* s : {"wuauserv", "UsoSvc", "DoSvc", "BITS"})
        o << "IWX-KillService \"" << s << "\" -Permanent\n";
    o << "# 1a) WaaSMedicSvc — İKİ konumda Start=4 (tomshardware) + ACL (tenforums 179827)\n"
      << "foreach ($cs in 'CurrentControlSet','ControlSet001') {\n"
      << "  $k = \"HKLM:\\SYSTEM\\$cs\\Services\\WaaSMedicSvc\"\n"
      << "  if (Test-Path $k) { Set-ItemProperty $k -Name Start -Value 4 }\n"
      << "}\n"
      << "IWX-KillService \"WaaSMedicSvc\" -Permanent\n";
    o << "# 1b) Update görevleri\n"
      << "Get-ScheduledTask -TaskPath \"\\Microsoft\\Windows\\WindowsUpdate\\\",\"\\Microsoft\\Windows\\UpdateOrchestrator\\\",\"\\Microsoft\\Windows\\WaaSMedic\\\" "
         "-ErrorAction SilentlyContinue | Unregister-ScheduledTask -Confirm:$false\n";
    o << "# 2) Politikalar\n";
    o << "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU\" /v NoAutoUpdate /t REG_DWORD /d 1 /f\n"
      << "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\" /v DoNotConnectToWindowsUpdateInternetLocations /t REG_DWORD /d 1 /f\n"
      << "reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\" /v ExcludeWUDriversInQualityUpdate /t REG_DWORD /d 1 /f\n";
    o << "# 3) Ağ: update alan adları (hosts) + svchost firewall\n"
      << "#    iwx gen hosts --scope update,update -o hosts-update.txt\n";
    return o.str();
}

std::string watchdog_ps1() {
    std::ostringstream o;
    o << banner("IWX-Watchdog — update geri açılma bekçisi (x3.3)");
    o << "# Ne yapar: her 5 dakikada wuauserv/UsoSvc/WaaSMedicSvc/DoSvc/BITS geri\n"
      << "# açılmış mı bakar; açılmışsa kapatır, ACL'yi yeniler, olayı loglar.\n"
      << "# Kayıt: schtasks /Create /TN \"IWX-Watchdog\" /SC MINUTE /MO 5 /TR "
         "\"powershell -WindowStyle Hidden -ExecutionPolicy Bypass -File '%~dp0IWX-Watchdog.ps1'\" /RU SYSTEM /RL HIGHEST /F\n"
      << "# Kaldır: schtasks /Delete /TN \"IWX-Watchdog\" /F\n\n"
      << "$log = \"$env:ProgramData\\IWX\\watchdog.log\"\n"
      << "New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null\n"
      << "foreach ($s in 'wuauserv','UsoSvc','WaaSMedicSvc','DoSvc','BITS') {\n"
      << "  $svc = Get-Service $s -ErrorAction SilentlyContinue\n"
      << "  if ($svc -and $svc.Status -eq 'Running') {\n"
      << "    Stop-Service $svc -Force -ErrorAction SilentlyContinue\n"
      << "    Add-Content $log \"$(Get-Date -f s) GERİ AÇILDI+KAPATILDI: $s\"\n"
      << "  }\n"
      << "  $k = \"HKLM:\\SYSTEM\\CurrentControlSet\\Services\\$s\"\n"
      << "  if ((Get-ItemProperty $k -Name Start -ErrorAction SilentlyContinue).Start -ne 4) {\n"
      << "    Set-ItemProperty $k -Name Start -Value 4\n"
      << "    Add-Content $log \"$(Get-Date -f s) START GERİ YAZILDI+KİLİTLENDİ: $s\"\n"
      << "  }\n"
      << "}\n"
      << "# UpdateOrchestrator görevleri geri kaydolmuş mu?\n"
      << "Get-ScheduledTask -TaskPath \"\\Microsoft\\Windows\\UpdateOrchestrator\\\" "
         "-ErrorAction SilentlyContinue | Unregister-ScheduledTask -Confirm:$false\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// Performans katmanı (x3) — FR33THY ölçüm disipliniyle
// ---------------------------------------------------------------------------
static std::string perf_block(const std::string& profile) {
    const auto& tiers = data::profile_tiers(profile);
    std::set<std::string> tier_set(tiers.begin(), tiers.end());
    std::ostringstream o;
    o << "\n# --- Performans/RAM katmanı (perf.json — FR33THY: ölçmeden inanma) ---\n";
    for (auto& p : data::db().perf) {
        if (!tier_set.count(p.tier)) continue;
        o << "\n# [" << p.tier << "] " << p.name << "\n"
          << "#   etki: " << p.effect << " · RAM: " << p.ram << "\n"
          << "#   risk: " << p.risk << "\n";
        if (p.kind == "registry" || p.kind == "service+registry") {
            // action alanındaki 'HK...: Name=Value' çiftlerini reg add'e çevir
            std::string act = p.action;
            size_t pos = 0;
            while ((pos = act.find("HK", pos)) != std::string::npos) {
                size_t colon = act.find(':', pos);
                if (colon == std::string::npos) break;
                std::string key = act.substr(pos, colon - pos);
                // satır sonuna kadar: Name=Value[, Name=Value]
                size_t eol = act.find_first_of("\n;", colon);
                std::string rest = act.substr(colon + 1,
                    eol == std::string::npos ? std::string::npos : eol - colon - 1);
                for (auto& nv : util::split(rest, ',')) {
                    auto t = util::trim(nv);
                    size_t eq = t.find('=');
                    if (eq == std::string::npos) continue;
                    std::string n = util::trim(t.substr(0, eq));
                    std::string v = util::trim(t.substr(eq + 1));
                    o << "reg add \"" << key << "\" /v " << n << " /t REG_DWORD /d "
                      << v << " /f\n";
                }
                pos = (eol == std::string::npos) ? act.size() : eol;
            }
            if (util::contains(p.action, "Disable-MMAgent"))
                o << "Disable-MMAgent -mc -mp   # bellek sıkıştırma + sayfa birleştirme\n";
            if (util::contains(p.action, "EnableSuperfetch") &&
                util::contains(p.kind, "service"))
                o << "IWX-KillService \"SysMain\"   # Superfetch servisi\n";
        } else if (p.kind == "bcdedit") {
            o << p.action << "\n";
        } else if (p.kind == "powercfg") {
            o << p.action << "\n";
        } else if (p.kind == "uninstall") {
            o << "# OneDrive: winget uninstall Microsoft.OneDrive veya setup.exe /uninstall\n";
        } else if (p.kind == "service") {
            if (util::contains(util::to_lower(p.name), "wsearch"))
                o << "IWX-KillService \"WSearch\"\n";
        } else if (p.kind == "reference") {
            o << "# (bkz. update kilidi bloğu)\n";
        }
    }
    return o.str();
}

// ---------------------------------------------------------------------------
// Tam uygulama betiği (her şey bir arada)
// ---------------------------------------------------------------------------
std::string powershell_full(const std::string& profile, bool permanent) {
    std::ostringstream o;
    o << banner("IWX tam uygulama betiği");
    o << "# Profil: " << profile << " · kalıcı ACL: " << (permanent ? "EVET" : "hayır")
      << "\n# Yönetici PowerShell'de: powershell -ExecutionPolicy Bypass -File IWX-Apply.ps1\n"
      << "# Geri alma talimatları dosya sonunda.\n\n"
      << "$ErrorActionPreference = 'SilentlyContinue'\n"
      << "# Sistem geri yükleme noktası (önce bunu yap!)\n"
      << "Checkpoint-Computer -Description 'IWX oncesi' -RestorePointType 'MODIFY_SETTINGS'\n\n";
    o << kill_switch_ps_function() << "\n";
    o << kill_switch_block(profile, permanent);
    o << tasks_block(profile);
    o << policy_block(profile);
    o << appx_block();
    o << dism_offline_block();
    o << update_block();
    o << perf_block(profile);
    o << "\n# --- Geri alma ---\n"
      << "# 1) Görevler geri: 'IWX*' firewall kurallarını ve hosts satırlarını sil\n"
      << "# 2) Servisler: IWX-UndoService 'DiagTrack' (tools/IWX-KillSwitch.ps1 -Undo)\n"
      << "# 3) Politika matrisi: rapor/geri-al.reg (audit raporuyla üretilir)\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// .reg dosyası (offline/online kolay geri alma)
// ---------------------------------------------------------------------------
std::string reg_file(const std::string& profile) {
    const auto& tiers = data::profile_tiers(profile);
    std::set<std::string> tier_set(tiers.begin(), tiers.end());
    std::ostringstream o;
    o << "Windows Registry Editor Version 5.00\r\n\r\n";
    o << "; IWX politika matrisi — profil: " << profile << "\r\n";
    std::string current_key;
    for (auto& p : data::db().policies) {
        if (!tier_set.count(p.tier)) continue;
        std::string key = "[" + p.hive + "\\" + p.path + "]";
        if (key != current_key) {
            o << "\r\n" << key << "\r\n";
            current_key = key;
        }
        char val[16];
        std::snprintf(val, sizeof val, "%08lx", static_cast<unsigned long>(p.value));
        o << "\"" << p.name << "\"=dword:" << val << "\r\n";
    }
    return o.str();
}

// ---------------------------------------------------------------------------
// autounattend.xml (v0.3 yol haritası — şimdi)
// ---------------------------------------------------------------------------
std::string unattend_xml() {
    std::ostringstream o;
    o << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
      << "<!-- IWX autounattend — ISO'nun sources/ köküne koy (kurulum sırasında uygular) -->\n"
      << "<unattend xmlns=\"urn:schemas-microsoft-com:unattend\">\n"
      << "  <settings pass=\"specialize\">\n"
      << "    <component name=\"Microsoft-Windows-Deployment\" processorArchitecture=\"amd64\" "
         "publicKeyToken=\"31bf3856ad364e35\" language=\"neutral\" versionScope=\"nonSxS\">\n"
      << "      <RunSynchronous>\n"
      << "        <RunSynchronousCommand wcm:action=\"add\">\n"
      << "          <Order>1</Order>\n"
      << "          <Path>reg add HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection /v AllowTelemetry /t REG_DWORD /d 0 /f</Path>\n"
      << "        </RunSynchronousCommand>\n"
      << "        <RunSynchronousCommand wcm:action=\"add\">\n"
      << "          <Order>2</Order>\n"
      << "          <Path>reg add HKLM\\SYSTEM\\CurrentControlSet\\Services\\DiagTrack /v Start /t REG_DWORD /d 4 /f</Path>\n"
      << "        </RunSynchronousCommand>\n"
      << "      </RunSynchronous>\n"
      << "    </component>\n"
      << "  </settings>\n"
      << "</unattend>\n";
    return o.str();
}

// ---------------------------------------------------------------------------
// AME Wizard playbook (privacy_plus biçimi — insan-okur JSON)
// ---------------------------------------------------------------------------
std::string ame_playbook(const std::string& profile) {
    const auto& tiers = data::profile_tiers(profile);
    Json root;
    root.type = Json::Type::Obj;
    auto put_str = [&](Json* j, const std::string& k, const std::string& v) {
        auto s = std::make_shared<Json>(); s->type = Json::Type::Str; s->str = v;
        j->obj.emplace_back(k, s);
    };
    put_str(&root, "name", "IWX telemetri kilidi (AME Wizard playbook)");
    put_str(&root, "version", VERSION);
    put_str(&root, "description",
            "iso_windows_edit tarafından üretilen playbook — AME Wizard ile uygulanabilir");

    auto actions = std::make_shared<Json>();
    actions->type = Json::Type::Arr;
    std::set<std::string> tier_set(tiers.begin(), tiers.end());
    for (auto& p : data::db().policies) {
        if (!tier_set.count(p.tier)) continue;
        auto a = std::make_shared<Json>();
        a->type = Json::Type::Obj;
        put_str(a.get(), "action", "registryWrite");
        put_str(a.get(), "hive", p.hive);
        put_str(a.get(),("key"), p.path);
        put_str(a.get(), "valueName", p.name);
        put_str(a.get(), "type", p.type == "DWORD" ? "regDword" : p.type);
        auto v = std::make_shared<Json>(); v->type = Json::Type::Num;
        v->num = static_cast<double>(p.value);
        a->obj.emplace_back("data", v);
        actions->arr.push_back(a);
    }
    for (auto& svc : data::db().services) {
        if (!tier_set.count(svc.tier)) continue;
        auto a = std::make_shared<Json>();
        a->type = Json::Type::Obj;
        put_str(a.get(), "action", "serviceState");
        put_str(a.get(), "service", svc.name);
        put_str(a.get(), "state", "disabled");
        actions->arr.push_back(a);
    }
    root.obj.emplace_back("actions", actions);
    return root.dump(1);
}

}  // namespace gen
}  // namespace iwx
