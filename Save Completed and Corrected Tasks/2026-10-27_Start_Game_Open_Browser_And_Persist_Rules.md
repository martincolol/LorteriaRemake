# Task Report: Start Game Services, Open Game, and Persist Rule-Reading Requirement

**Date:** 2026-10-27
**Status:** Completed (game opened at title screen; no gameplay testing performed)

---

## 1. User Requests

1. Read all files in `D:\Roff.io\biggRoff.ioV2\You NeddTHis`, then start/open the game.
2. Remember permanently: before every future request, read every file in
   `D:\Roff.io\biggRoff.ioV2\.agents\rules`.
3. Do not enter or test the game.

---

## 2. Files Read

`You NeddTHis/` (5 files, all read in full):
- `README.md` — server operations guide (3 WSL processes + tunnel, ports 55554 / 1234 / 8080)
- `SETUP-DEPS.md` — node_modules + emsdk reinstall guide
- `start-all-cloudflared.ps1` — starts all services then the Cloudflare tunnel
- `stop-all.ps1` — stops services, cloudflared, and Tailscale Funnel
- `reset-all.sh` — clean rebuild of Server + Client, deploy, cache-bust, restart

`.agents/rules/` (1 file, read in full):
- `agent-rules.md` — 6 standing rules (report after every task, no game testing
  unless asked, responsive UI, follow the plan, English game text without emoji,
  read skill files completely)

---

## 3. Persistent Rule Memory

Created `D:\Roff.io\biggRoff.ioV2\AGENTS.md` with:
- A mandatory first step for every request: read **all** files in `.agents/rules/`.
- A mirror of all 6 standing rules.

This makes the requirement survive across sessions because OpenCode loads
`AGENTS.md` as project instructions.

---

## 4. Game Startup

### 4.1 First attempt — provided script
Command:
```
powershell -ExecutionPolicy Bypass -File "D:\Roff.io\biggRoff.ioV2\You NeddTHis\start-all-cloudflared.ps1"
```
Result:
- Web server 8080 started.
- MasterServer 55554 and game server 1234 did not come up within the 30s wait.
- `start-all-cloudflared.ps1` exited with code 1.

Log evidence:
- `/tmp/master.log` was empty.
- `/tmp/rrolf-server.log`:
  ```
  api ws refused to connect
  rrolf-server exited, restarting in 2s
  ```
  Root cause: MasterServer was not running, so the game server could not
  authenticate over the API WebSocket.

### 4.2 Fix — start MasterServer detached
Command:
```
wsl bash -lc "cd /mnt/d/Roff.io/biggRoff.ioV2/MasterServer && setsid nohup node main.js > /tmp/master.log 2>&1 < /dev/null & ..."
```
Result:
- `/tmp/master.log`:
  ```
  Server running at http://localhost:55554
  [game connect]: 100
  [server id recv]: localhost
  ```
- Game server reconnected to the API automatically.

### 4.3 Final port state
```
LISTEN 0 5    0.0.0.0:8080  0.0.0.0:*
LISTEN 0 4096 0.0.0.0:1234  0.0.0.0:*
LISTEN 0 511        *:55554       *:*
LISTEN 0 4096    [::]:1234     [::]:*
```
All three services are running.

### 4.4 Cloudflare tunnel
Not started: `C:\Users\admin\.cloudflared\config.yml` does not exist on this
machine, so the named tunnel `lorteria` cannot run. The game is available
locally at `http://localhost:8080`.

---

## 5. Game Opened in Browser

- Opened `http://localhost:8080` in the in-app browser.
- Page title: `Lorteria`.
- Title screen rendered with biome buttons (Hell Creek, Primeval Forest,
  Mesozoic Sea, Triassic, Event, Wave), Enter Game, Create Squad, Find Squad,
  level bar, and petal slots.
- Console errors: none.
- Screenshot evidence:
  `C:\Users\admin\AppData\Local\Temp\opencode-browser-3Fmb9S\0\screenshot.jpeg`

Per the user's instruction, no gameplay testing was performed; the game was
left at the title screen.

---

## 6. Notes

- `start-all.sh` does not reliably keep MasterServer alive when invoked through
  a short-lived WSL shell; starting it with `setsid nohup` fixed the startup.
- The `start-all-cloudflared.ps1` script assumes a Cloudflare tunnel config
  that is not present on this machine. Local play works without it.
