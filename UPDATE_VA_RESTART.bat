@echo off
chcp 65001 >nul
title [Roff.io] Update va Restart Game
echo ======================================================
echo    DANG BIEN DICH CAP NHAT (UPDATE) VA KHOI DONG LAI
echo ======================================================
echo Tien trinh gom:
echo   1. Build lai Server (C code)
echo   2. Build lai Client (WebAssembly / JS)
echo   3. Restart toan bo Service Game
echo Vui long cho trong giay lat...
echo.
wsl -d Ubuntu -- bash -c "cd /mnt/d/Roff.io/biggRoff.ioV2 && ./update-all.sh"
echo.
echo ======================================================
echo   [OK] Cap nhat hoan tat!
echo   Luu y: Tren trinh duyet hay bam Ctrl + F5 de xoa cache va tai giao dien moi!
echo   Dia chi Web Game: http://localhost:8080
echo ======================================================
pause
