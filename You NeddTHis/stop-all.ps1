#Requires -Version 5.1
# stop-all.ps1 - Stop everything: game in WSL + cloudflared + Tailscale Funnel
# Run:  powershell -ExecutionPolicy Bypass -File "D:\Roff.io\biggRoff.ioV2\You NeddTHis\stop-all.ps1"
$ErrorActionPreference = "Continue"

function Step($msg) { Write-Host "`n=== $msg ===" -ForegroundColor Cyan }

# 1. Stop the 3 game processes in WSL
Step "1/3 - Stopping MasterServer + Game server + Web server (WSL)"
wsl bash -lc 'bash /mnt/d/Roff.io/biggRoff.ioV2/stop-all.sh'

# 2. Stop cloudflared on Windows
Step "2/3 - Stopping cloudflared"
$cf = Get-Process cloudflared -ErrorAction SilentlyContinue
if ($cf) {
    $cf | Stop-Process -Force
    Write-Host "cloudflared stopped."
} else {
    Write-Host "cloudflared is not running."
}

# 3. Turn off Tailscale Funnel (if enabled)
Step "3/3 - Turning off Tailscale Funnel (if any)"
$tailscale = "C:\Program Files\Tailscale\tailscale.exe"
if (Test-Path $tailscale) {
    & $tailscale funnel --https=443 off 2>&1 | Out-Null
    Write-Host "Funnel-off command sent (no-op if it was not on)."
} else {
    Write-Host "Tailscale not found, skipping."
}

# 4. Report any leftover ports
Step "Checking leftover ports"
$ports = $(wsl bash -lc 'ss -tln' 2>$null) -join "`n"
$left = @()
foreach ($p in @(":1234", ":55554", ":8080")) {
    if ($ports -match [regex]::Escape($p)) { $left += $p }
}
if ($left.Count -eq 0) {
    Write-Host "Clean - no game ports are LISTENing." -ForegroundColor Green
} else {
    Write-Host ("Ports still up: " + ($left -join ", ") + " - run this script again.") -ForegroundColor Yellow
}
