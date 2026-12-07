# ============================================================
# IWX firewall — giden telemetri kilidi
# iso_windows_edit (IWX) v0.2.0 — üretilmiştir, gözden geçirip öyle çalıştır
# ============================================================
# Yönetici PowerShell'de çalıştır.

# 1) svchost.exe (telemetri servislerinin evi) → Microsoft uçlarına giden DENY
$svc = Get-ChildItem "$env:windir\System32\svchost.exe"
New-NetFirewallRule -DisplayName 'IWX svchost telemetri-giden' -Direction Outbound -Program "$env:windir\System32\svchost.exe" -RemoteAddress '13.64.0.0/11','13.96.0.0/13','20.33.0.0/16','20.34.0.0/15','20.36.0.0/14','20.40.0.0/13','20.128.0.0/16','23.98.128.0/17','51.10.0.0/15','51.103.0.0/16','52.96.0.0/11','52.138.0.0/15','52.224.0.0/12','104.40.0.0/13','104.208.0.0/13','168.61.0.0/16','191.232.0.0/13' -Action Block

# 2) Telemetri süreçleri
New-NetFirewallRule -DisplayName 'IWX block compatTelRunner.exe' -Direction Outbound -Program "$env:windir\System32\compatTelRunner.exe" -Action Block -ErrorAction SilentlyContinue
New-NetFirewallRule -DisplayName 'IWX block CompatTelRunner.exe' -Direction Outbound -Program "$env:windir\System32\CompatTelRunner.exe" -Action Block -ErrorAction SilentlyContinue
New-NetFirewallRule -DisplayName 'IWX block DeviceCensus.exe' -Direction Outbound -Program "$env:windir\System32\DeviceCensus.exe" -Action Block -ErrorAction SilentlyContinue
New-NetFirewallRule -DisplayName 'IWX block wsqmcons.exe' -Direction Outbound -Program "$env:windir\System32\wsqmcons.exe" -Action Block -ErrorAction SilentlyContinue
New-NetFirewallRule -DisplayName 'IWX block RuntimeBroker.exe' -Direction Outbound -Program "$env:windir\System32\RuntimeBroker.exe" -Action Block -ErrorAction SilentlyContinue

# 3) CompatTelRunner (Appraiser'ın çalıştırıcısı)
$p = "$env:windir\System32\CompatTelRunner.exe"
if (Test-Path $p) {
  icacls $p /inheritance:r /deny "*S-1-1-0:(X)"  # çalıştırma iznini herkesten al
}


# Geri alma: Get-NetFirewallRule -DisplayName 'IWX*' | Remove-NetFirewallRule
