@echo off
chcp 65001 >nul
title [Roff.io] Restart Game
echo ======================================================
echo          DANG KHOI DONG LAI GAME ROFF.IO...
echo ======================================================
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./start-all.sh"
echo.
echo ======================================================
echo   [OK] Game da duoc khoi dong lai thanh cong!
echo   Dia chi Web Game: http://localhost:8080
echo ======================================================
pause
