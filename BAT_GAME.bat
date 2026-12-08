@echo off
chcp 65001 >nul
title [Roff.io] Bat Game
echo ======================================================
echo          DANG BAT SERVER GAME ROFF.IO...
echo ======================================================
echo ======================================================
echo   [OK] Game da san sang!
echo   Local:  http://localhost:8080
echo   Web:    https://lorteria.web.app/
echo   (Giu cua so nay mo de WSL khong tu tat server!)
echo ======================================================
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh && exec tail -f /tmp/master.log"
pause
