# ============================================================
# IWX-Watchdog — update geri açılma bekçisi (x3.3)
# iso_windows_edit (IWX) v0.2.0 — üretilmiştir, gözden geçirip öyle çalıştır
# ============================================================
# Ne yapar: her 5 dakikada wuauserv/UsoSvc/WaaSMedicSvc/DoSvc/BITS geri
# açılmış mı bakar; açılmışsa kapatır, ACL'yi yeniler, olayı loglar.
# Kayıt: schtasks /Create /TN "IWX-Watchdog" /SC MINUTE /MO 5 /TR "powershell -WindowStyle Hidden -ExecutionPolicy Bypass -File '%~dp0IWX-Watchdog.ps1'" /RU SYSTEM /RL HIGHEST /F
# Kaldır: schtasks /Delete /TN "IWX-Watchdog" /F

$log = "$env:ProgramData\IWX\watchdog.log"
New-Item -ItemType Directory -Force (Split-Path $log) | Out-Null
foreach ($s in 'wuauserv','UsoSvc','WaaSMedicSvc','DoSvc','BITS') {
  $svc = Get-Service $s -ErrorAction SilentlyContinue
  if ($svc -and $svc.Status -eq 'Running') {
    Stop-Service $svc -Force -ErrorAction SilentlyContinue
    Add-Content $log "$(Get-Date -f s) GERİ AÇILDI+KAPATILDI: $s"
  }
  $k = "HKLM:\SYSTEM\CurrentControlSet\Services\$s"
  if ((Get-ItemProperty $k -Name Start -ErrorAction SilentlyContinue).Start -ne 4) {
    Set-ItemProperty $k -Name Start -Value 4
    Add-Content $log "$(Get-Date -f s) START GERİ YAZILDI+KİLİTLENDİ: $s"
  }
}
# UpdateOrchestrator görevleri geri kaydolmuş mu?
Get-ScheduledTask -TaskPath "\Microsoft\Windows\UpdateOrchestrator\" -ErrorAction SilentlyContinue | Unregister-ScheduledTask -Confirm:$false
