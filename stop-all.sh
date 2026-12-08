#!/usr/bin/env bash
# stop-all.sh - stop master server + game server + web server
set -u

pkill -f "node main.js" 2>/dev/null
pkill -f "rrolf-server" 2>/dev/null
pkill -f "http.server 8080" 2>/dev/null
pkill -f "python.*8080" 2>/dev/null
sleep 1

echo "Remaining listeners on game ports:"
ss -tln | grep -E ":(1234|55554|8080) " || echo "  (none - all stopped)"