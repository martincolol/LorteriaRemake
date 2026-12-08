#Requires -Version 5.1
# start-all-cloudflared.ps1 - Start the game + recreate the Cloudflare link
# Run:  powershell -ExecutionPolicy Bypass -File "D:\Roff.io\biggRoff.ioV2\You NeddTHis\start-all-cloudflared.ps1"
$ErrorActionPreference = "Continue"

$Cloudflared = "C:\Program Files (x86)\cloudflared\cloudflared.exe"
$TunnelName  = "lorteria"

function Step($msg) { Write-Host "`n=== $msg ===" -ForegroundColor Cyan }

# 0. cloudflared must exist
if (-not (Test-Path $Cloudflared)) {
    Write-Host "cloudflared NOT FOUND: $Cloudflared" -ForegroundColor Red
    Write-Host "Install cloudflared first (see HuongDan/README.md section 2.1)."
    exit 1
}

# 1. Start the 3 game processes in WSL (master 55554 + game 1234 + web 8080)
Step "1/3 - Starting MasterServer + Game server + Web server (WSL)"
wsl bash -lc 'bash /mnt/d/Roff.io/biggRoff.ioV2/start-all.sh'
if ($LASTEXITCODE -ne 0) {
    Write-Host "start-all.sh failed (exit $LASTEXITCODE). Aborting." -ForegroundColor Red
    exit 1
}

# 2. Wait until all 3 ports are LISTENing (up to ~30s)
Step "2/3 - Waiting for ports 1234 / 55554 / 8080"
$ok = $false
for ($i = 0; $i -lt 15; $i++) {
    Start-Sleep -Seconds 2
    $ports = $(wsl bash -lc 'ss -tln' 2>$null) -join "`n"
    if ($ports -match ":1234" -and $ports -match ":55554" -and $ports -match ":8080") { $ok = $true; break }
    Write-Host "  waiting... ($($i + 1)/15)"
}
if (-not $ok) {
    Write-Host "Timed out after 30s, not all ports are up. Check logs: wsl tail -30 /tmp/master.log ; wsl tail -30 /tmp/rrolf-server.log" -ForegroundColor Red
    exit 1
}
Write-Host "All 3 ports are up." -ForegroundColor Green

# 3. Kill any leftover cloudflared, then run the tunnel in the background
Step "3/3 - Recreating the game link with Cloudflare tunnel '$TunnelName'"
Get-Process cloudflared -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 1
Start-Process -FilePath $Cloudflared -ArgumentList "tunnel", "run", $TunnelName `
    -WindowStyle Minimized -WorkingDirectory $env:USERPROFILE
Start-Sleep -Seconds 5
if (-not (Get-Process cloudflared -ErrorAction SilentlyContinue)) {
    Write-Host "cloudflared did not stay running. Check:" -ForegroundColor Red
    Write-Host "  - $env:USERPROFILE\.cloudflared\config.yml has the correct <tunnel-id>"
    Write-Host "  - Run manually: & '$Cloudflared' tunnel run $TunnelName"
    exit 1
}

Write-Host ""
Write-Host "GAME IS UP. Play at the URL from config.yml (e.g. https://play.lorteria.com)" -ForegroundColor Green
Write-Host "Check the tunnel: & '$Cloudflared' tunnel info $TunnelName"
