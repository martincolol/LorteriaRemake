#!/usr/bin/env bash
# start-all.sh - start master server + game server + web server detached (survive terminal close)
set -u

MASTER_DIR="/mnt/d/Roff.io/biggRoff.ioV2/MasterServer"
GAME_DIR="/mnt/d/Roff.io/biggRoff.ioV2/Server/build"
WEB_DIR="/mnt/d/Roff.io/biggRoff.ioV2/Client/public"
WEB_PORT="8080"

pkill -f "node main.js" 2>/dev/null
pkill -f "rrolf-server" 2>/dev/null
pkill -f "http.server 8080" 2>/dev/null
pkill -f "python.*8080" 2>/dev/null
sleep 1

echo "Starting master server..."
cd "$MASTER_DIR" && nohup node main.js > /tmp/master.log 2>&1 < /dev/null &
disown $! 2>/dev/null || true

# Wait for MasterServer (port 55554) to start before launching rrolf-server
for i in $(seq 1 20); do
    if ss -tln | grep -q ":55554 "; then
        break
    fi
    sleep 1
done

echo "Starting game server (with auto-restart watchdog)..."
cd "$GAME_DIR" && nohup bash -c 'while true; do ./rrolf-server >> /tmp/rrolf-server.log 2>&1; echo "rrolf-server exited, restarting in 2s" >> /tmp/rrolf-server.log; sleep 2; done' > /dev/null 2>&1 < /dev/null &
disown $! 2>/dev/null || true

echo "Starting web server on port ${WEB_PORT}..."
cd "$WEB_DIR" && nohup python3 -m http.server ${WEB_PORT} --bind 0.0.0.0 > /tmp/http8080.log 2>&1 < /dev/null &
disown $! 2>/dev/null || true

sleep 4
echo "Ports:"
ss -tln | grep -E ":(1234|55554|8080) "
echo ""
echo "Access:"
echo "  Local:   http://localhost:8080"
echo "  Public:  https://lortflora.taile033ac.ts.net/  (funnel: / -> 8080, /ws -> 1234)"
echo "Logs: /tmp/master.log /tmp/rrolf-server.log /tmp/http8080.log"