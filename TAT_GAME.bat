@echo off
chcp 65001 >nul
title [Roff.io] Tat Toan Bo Server
echo ======================================================
echo          DANG TAT CAC TIEN TRINH GAME ROFF.IO...
echo ======================================================
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./stop-all.sh"
echo.
echo ======================================================
echo   [OK] Tat ca cac Server da duoc tat an toan!
echo ======================================================
pause
