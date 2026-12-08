# LORTERIA — SERVER OPERATIONS GUIDE

> Repo root on this machine: `D:\Roff.io\biggRoff.ioV2`
> Same path inside WSL: `/mnt/d/Roff.io/biggRoff.ioV2`
> Every `bash ...` command below runs in **WSL** (`wsl bash -lc '...'` or an Ubuntu terminal).

---

## 1. Architecture overview

The game is **3 processes** running in WSL + **1 tunnel** running on Windows:

| Process | Where | Port | Job |
|---|---|---|---|
| MasterServer (`node main.js`) | WSL, `MasterServer/` dir | `55554` | Login, accounts, database (`database.json`) |
| Game server (`./rrolf-server`) | WSL, `Server/build/` dir | `1234` | Game logic, WebSocket endpoint for clients |
| Web server (`python3 -m http.server 8080`) | WSL, `Client/public/` dir | `8080` | Serves `index.html`, `rrolf-client.js`, `rrolf-client.wasm` |
| Tunnel (cloudflared **or** Tailscale Funnel) | Windows | `443` | Exposes the game to the Internet over HTTPS |

Player connection flow:

```
Browser --https--> tunnel --http--> localhost:8080 (downloads game files)
Browser --wss /ws--> tunnel --ws--> localhost:1234 (plays the game)
Game server --ws--> localhost:55554 (account auth)
```

**Client URL rule** (`Client/DOM.c`, `rr_dom_get_socket_url`):
- Opened via `https://<domain>/` → client connects `wss://<domain>/ws`
- Opened via `http://localhost:8080/` → client connects `ws://localhost:1234`
- So the tunnel **must** route path `/ws` to port `1234` and `/` to port `8080`.

---

## 2. First-time setup (do once)

### 2.1. Required software
- **WSL2 + Ubuntu** (already on this machine)
- **Python3** in WSL (already present — check: `wsl python3 --version`)
- **Node.js** in WSL for MasterServer (`MasterServer/node_modules/` already installed)
- **Emscripten SDK** bundled in the repo at `emsdk/` (used to build the client)
- **cloudflared** on Windows (installed: `C:\Program Files (x86)\cloudflared\cloudflared.exe`)
- Your own **domain** added to Cloudflare, e.g. `lorteria.com` (Free plan is enough)

### 2.2. Create the Cloudflare tunnel (Windows PowerShell, one time)

```powershell
& "C:\Program Files (x86)\cloudflared\cloudflared.exe" tunnel login
# → opens a browser, log in to Cloudflare, pick the lorteria.com domain

& "C:\Program Files (x86)\cloudflared\cloudflared.exe" tunnel create lorteria
# → note the <tunnel-id> it prints

& "C:\Program Files (x86)\cloudflared\cloudflared.exe" tunnel route dns lorteria play.lorteria.com
# → creates the DNS record play.lorteria.com pointing at the tunnel
```

Create `C:\Users\admin\.cloudflared\config.yml` with this content
(replace `<tunnel-id>` with the real id; change the hostname to your domain):

```yaml
tunnel: <tunnel-id>
credentials-file: C:\Users\admin\.cloudflared\<tunnel-id>.json
ingress:
  - hostname: play.lorteria.com
    path: /ws
    service: http://localhost:1234
  - hostname: play.lorteria.com
    service: http://localhost:8080
  - service: http_status:404
```

> Why this order: Cloudflare matches top-down. Requests to
> `https://play.lorteria.com/ws` hit rule 1 → game server,
> everything else hits rule 2 → web server.

Sanity check: `cloudflared tunnel ingress validate` (OK = done).

---

## 3. Daily usage

All scripts live in this folder (`You NeddTHis/`).

### 3.1. `start-all-cloudflared.ps1` — Start the game + recreate the link

Run in **PowerShell** (Admin not required):

```powershell
D:\Roff.io\biggRoff.ioV2\You NeddTHis\start-all-cloudflared.ps1
```

What it does, in order:
1. Kills leftover processes (avoids port conflicts).
2. Runs `start-all.sh` in WSL → starts MasterServer (55554) + game server
   (1234, with a watchdog that auto-restarts on crash) + web server (8080).
3. Waits until all 3 ports are LISTENing (up to ~30 seconds).
4. Runs `cloudflared tunnel run lorteria` in the background → **recreates the game link**.
5. Prints the URL, e.g. `https://play.lorteria.com`.

Open that URL in a browser and play.

> Quick temporary test without a domain (random link):
> `cloudflared tunnel --url http://localhost:8080`
> Note: a quick tunnel forwards only **one** port, so path `/ws` cannot reach
> the game server — the page will load but you cannot play.
> Real play requires the named tunnel with the config from 2.2.

### 3.2. `stop-all.ps1` — Stop everything

```powershell
D:\Roff.io\biggRoff.ioV2\You NeddTHis\stop-all.ps1
```

Stops everything: MasterServer + game server + watchdog + web 8080 (in WSL),
`cloudflared.exe` (on Windows), and Tailscale Funnel if enabled.
Prints remaining LISTENing ports at the end (empty = fully stopped).

### 3.3. `reset-all.sh` — Clean-rebuild all of Shared + Server + Client

Run in **WSL**:

```bash
bash "/mnt/d/Roff.io/biggRoff.ioV2/You NeddTHis/reset-all.sh"
```

Use after **editing C code** (Shared/Server/Client) when you want a clean build.
It does:
1. Stops the game via `stop-all.sh`.
2. `make clean` in `Server/build`, then `make -j4 rrolf-server`.
3. `make clean` in `Client/build`, then `make -j4 rrolf-client`
   (auto-exports the bundled emsdk `PATH`).
4. Copies the fresh `rrolf-client.js` + `rrolf-client.wasm` into `Client/public/`.
5. Auto-bumps the anti-cache version in `Client/public/index.html`
   (`?v=YYYYMMDDHHMM` — see section 5).
6. Restarts via `start-all.sh` and verifies the 3 ports.

> For **small** code changes you don't need reset-all: normal build + restart
> is enough (see section 4). Reset-all is a clean build and takes minutes.

---

## 4. Edit code → build → deploy (without reset-all)

```bash
# 1. Edit code under Shared/ Server/ Client/ ...

# 2. Build server (WSL)
export PATH=/mnt/d/Roff.io/biggRoff.ioV2/emsdk/upstream/emscripten:/usr/bin:/bin
cd /mnt/d/Roff.io/biggRoff.ioV2/Server/build && make -j4 rrolf-server

# 3. Build client (WSL, same terminal)
cd /mnt/d/Roff.io/biggRoff.ioV2/Client/build && make -j4 rrolf-client

# 4. Deploy the new client files to the web dir
cp rrolf-client.js rrolf-client.wasm /mnt/d/Roff.io/biggRoff.ioV2/Client/public/

# 5. Bump ?v= in Client/public/index.html (script tag line) so browsers drop the old cache
#    e.g.: rrolf-client.js?v=20250829c  →  rrolf-client.js?v=20250829d

# 6. Restart the game
bash /mnt/d/Roff.io/biggRoff.ioV2/start-all.sh
```

---

## 5. Browser caching (important)

Without a cache-buster, browsers keep the old `rrolf-client.js`, causing:
edited code but the Mob Gallery/tooltip still shows old numbers.

- Fix: every client deploy → change `?v=...` in
  `Client/public/index.html` line 85
  (`<script src="rrolf-client.js?v=...">`) to a new value.
- `reset-all.sh` does this automatically.
- Players must **hard-refresh (`Ctrl+Shift+R`)** once after a new release.

---

## 6. Logs and quick checks

| Log | How to view |
|---|---|
| MasterServer | `wsl tail -30 /tmp/master.log` |
| Game server | `wsl tail -30 /tmp/rrolf-server.log` |
| Web 8080 | `wsl tail -10 /tmp/http8080.log` |
| Listening ports | `wsl ss -tln \| grep -E "1234\|55554\|8080"` |
| Cloudflare tunnel | `cloudflared tunnel info lorteria` (PowerShell) |
| Tailscale tunnel (backup) | `"C:\Program Files\Tailscale\tailscale.exe" funnel status` |

Layer-by-layer check when the game won't load:
1. `curl.exe http://localhost:8080/` → must return `200`.
2. `https://play.lorteria.com/` in a browser → must return `200`.
3. Game WebSocket test (needs Node + the `ws` module at `D:/Roff.io/node_modules/ws`):
   `node -e "const W=require('D:/Roff.io/node_modules/ws');const s=new W('wss://play.lorteria.com/ws');s.on('open',()=>{console.log('wss: OPEN');process.exit(0)});s.on('error',e=>{console.log('ERR '+e.message);process.exit(1)});setTimeout(()=>process.exit(2),8000)"`
   → must print `wss: OPEN`.

---

## 7. Common issues

| Symptom | Cause | Fix |
|---|---|---|
| Page shows `HTTP ERROR 502` | Web 8080 in WSL died (common after sleep/WSL restart) | Re-run `start-all-cloudflared.ps1` |
| Game server restarts in a loop, log says `api ws refused to connect` | MasterServer (55554) is dead, game cannot auth | Re-run `start-all-cloudflared.ps1` (kills leftovers, brings all 3 back) |
| Mob Gallery/tooltip still shows old numbers (Kill XP = 0, old drop %) | Browser cached old `rrolf-client.js` | Hard-refresh `Ctrl+Shift+R`; if still old, check `?v=` in `index.html` was bumped |
| Stuck on disconnect screen | Check `/tmp/rrolf-server.log` for dropped `wsisrv` connections; restart | `stop-all.ps1` then `start-all-cloudflared.ps1` |
| `cloudflared tunnel run` config error | Wrong `<tunnel-id>` or `credentials-file` path | Run `cloudflared tunnel list` for the real id, fix `config.yml` |
| Port conflict on start (old process still holds it) | Started twice or unclean stop | `stop-all.ps1` first, then start again |

---

## 8. Technical notes (do not delete)

- The client derives the WS URL in `Client/DOM.c` (`rr_dom_get_socket_url`) with
  `.split("?")[0]` to strip the `?v=` cache-buster before computing the URL —
  **do not remove that line**, otherwise builds with `?v=` connect to the wrong
  `ws://.../rrolf-client.js?v=...` URL.
- The mob tooltip uses its own copy `RR_NEW_DROP_RULES_PREVIEW`
  in `Client/Ui/Tooltip/Mob.c` — every change to the server drop table
  (`RR_NEW_DROP_RULES` in `Shared/Component/Mob.c`) **must be mirrored there**,
  then rebuild the client.
- `inventory[id][rarity]` persists per account in `MasterServer/database.json`
  (server syncs it over the API at login/logout) — do not delete that file on
  reset unless you want to **wipe all accounts** (back it up first).
- The game server has an auto-restart watchdog
  (`while true; do ./rrolf-server ...`), so deploying a new binary **requires
  killing the old process** (the start/stop scripts do this).
  MasterServer currently has **no watchdog** — if it dies, restart it manually.
