#!/usr/bin/env bash
# reset-all.sh - Clean-rebuild all of Shared + Server + Client, then restart the game
# Run in WSL:
#   bash "/mnt/d/Roff.io/biggRoff.ioV2/You NeddTHis/reset-all.sh"
# Note: MasterServer/database.json is NOT touched (accounts are kept).
set -u

ROOT="/mnt/d/Roff.io/biggRoff.ioV2"
export PATH="$ROOT/emsdk/upstream/emscripten:/usr/bin:/bin"

echo "=== 1/6 - Stopping the game ==="
bash "$ROOT/stop-all.sh"

echo ""
echo "=== 2/6 - make clean (Server) ==="
cd "$ROOT/Server/build" && make clean

echo ""
echo "=== 3/6 - Rebuilding Server (rrolf-server) ==="
cd "$ROOT/Server/build" && make -j4 rrolf-server || { echo "SERVER BUILD FAILED"; exit 1; }

echo ""
echo "=== 4/6 - make clean + rebuild Client (rrolf-client) ==="
cd "$ROOT/Client/build" && make clean
cd "$ROOT/Client/build" && make -j4 rrolf-client || { echo "CLIENT BUILD FAILED"; exit 1; }

echo ""
echo "=== 5/6 - Deploying new client + bumping ?v= anti-cache ==="
cp "$ROOT/Client/build/rrolf-client.js" "$ROOT/Client/build/rrolf-client.wasm" "$ROOT/Client/public/"
VER=$(date +%Y%m%d%H%M)
sed -i -E "s#rrolf-client\.js\?v=[^\"']+#rrolf-client.js?v=$VER#" "$ROOT/Client/public/index.html"
grep -o 'rrolf-client\.js?v=[^"]*' "$ROOT/Client/public/index.html"

echo ""
echo "=== 6/6 - Restarting the game ==="
bash "$ROOT/start-all.sh"
