#!/usr/bin/env bash
# update-all.sh - Build server, build client và khởi động lại toàn bộ dịch vụ game
set -e

DIR="/mnt/d/Roff.io/biggRoff.ioV2"
cd "$DIR"

echo "=========================================="
echo "[1/3] Đang biên dịch Server (build_server.sh)..."
echo "=========================================="
./build_server.sh

echo ""
echo "=========================================="
echo "[2/3] Đang biên dịch Web Client (build_client.sh)..."
echo "=========================================="
./build_client.sh

# Tu dong cap nhat version de trinh duyet khong bao gio bi dinh cache cu
TS=$(date +%Y%m%d%H%M%S)
sed -i -E "s/v=[0-9]+/v=${TS}/g" Client/public/index.html
echo "[Cache-Buster] Da cap nhat version Web thanh: v=${TS}"

echo ""
echo "=========================================="
echo "[3/3] Đang khởi động lại dịch vụ game (start-all.sh)..."
echo "=========================================="
./start-all.sh

echo ""
echo "=========================================="
echo ">>> CAP NHAT & KHOI DONG LAI THANH CONG! <<<"
echo "Ban co the vao game tai: http://localhost:8080"
echo "Nho an Ctrl + F5 tren trinh duyet de tai code client moi nhat!"
echo "=========================================="
