# Report: Fix Firebase Hosting Disconnected, Center Loadout Bar, and Shorten URL to `https://lorteria.web.app/`

- **Date:** 2026-11-26
- **Tasks:**
  1. Resolve `Disconnected` state on Firebase Hosting.
  2. Center the primary & secondary loadout rows symmetrically (responsive on desktop & mobile).
  3. Shorten Firebase Hosting URL from `https://lorteria-game.web.app/` to `https://lorteria.web.app/`.

## 1. Fixed `Disconnected` on Firebase Hosting
### Root Cause
- Tailscale Funnel (`https://lortflora.taile033ac.ts.net/ws -> http://127.0.0.1:1234`) was active, **but WSL2 automatically shut down the Ubuntu VM ~15s after `BAT_GAME.bat` / `./start-all.sh` exited**, terminating both `MasterServer` (port `55554`) and `rrolf-server` (port `1234`).
- Additionally, `start-all.sh` launched `rrolf-server` before `MasterServer` finished listening on port `55554`.

### Fixes Applied
- [start-all.sh](file:///d:/Roff.io/biggRoff.ioV2/start-all.sh): Added a readiness wait loop (up to 20s) for port `55554` before starting `rrolf-server`.
- [BAT_GAME.bat](file:///d:/Roff.io/biggRoff.ioV2/BAT_GAME.bat): Updated to keep `wsl.exe` open (`exec tail -f /tmp/master.log`) so WSL2 never auto-shuts down the game servers while the window is open, and updated the displayed URL to `https://lorteria.web.app/`.
- Launched the WSL game server daemon so `MasterServer` (`55554`), `rrolf-server` (`1234`), and `http.server` (`8080`) stay running continuously.

## 2. Centered Loadout Bar (Title Screen & In-Game, Responsive)
### Root Cause
- On Title Screen ([Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)): The primary loadout row had `rr_ui_loadout_actions_button_init()` (`46px` Reset/Clear) on the left with nothing balancing it on the right, shifting the primary slots right by `30.5px` relative to the secondary slots and Level Bar.
- In-Game ([Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c)): Primary row had `46px` on left vs `26px` (`SavedLoadouts` toggle) on right; secondary row had `rr_ui_loadout_r_button_init(46.0f)` hidden when Soul Splitter was inactive vs `60px` (`Speed` widget) always visible on right.

### Fixes Applied
- [Client/Ui/Ui.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Ui.h) & [Client/Ui/InGame/Loadout.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Loadout.c):
  - Added transparent layout spacer `rr_ui_loadout_spacer_init(float w)`.
  - Updated `rr_ui_loadout_r_button_init(float w)` to always reserve `w` (`60.0f`) when the in-game HUD is visible, rendering & handling clicks only when `soul_splitter_active` is enabled.
- [Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c):
  - Title Screen primary row: added `rr_ui_loadout_spacer_init(46.0f)` on the right (`46px` left = `46px` right).
  - In-Game primary row: added `rr_ui_loadout_spacer_init(5.0f)` after `SavedLoadouts` toggle (`46 + 15 = 61px` left = `15 + 26 + 15 + 5 = 61px` right).
  - In-Game secondary row: set `rr_ui_loadout_r_button_init(60.0f)` (`60px` left = `60px` right `Speed` widget).
- Automatically scales and centers across desktop and mobile screen sizes via `rr_ui_h_container` / `rr_ui_v_container` and `renderer->scale`.

## 3. Shortened Firebase Hosting URL to `https://lorteria.web.app/`
- Created Firebase Hosting site `lorteria` in project `lorteria-game`:
  - `firebase hosting:sites:create lorteria --project lorteria-game` -> `https://lorteria.web.app`.
- Updated [firebase.json](file:///d:/Roff.io/biggRoff.ioV2/firebase.json) with `"site": "lorteria"`.
- Updated [MasterServer/.env](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/.env) `REDIRECT_URIS` to include `https://lorteria.web.app/` and `https://lorteria.firebaseapp.com/` first.
- Bumped cache-buster in [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html) to `?v=20261126181600`.

## Verification Evidence
- `./build_client.sh`: Exited with code `0` (`CLIENT_BUILD_OK`).
- `firebase deploy --only hosting --project lorteria-game`: Exited with code `0` (`+ Deploy complete!`, `Hosting URL: https://lorteria.web.app`).
- WSL server ports `55554` (`MasterServer`), `1234` (`rrolf-server`), `8080` (`http.server`) verified active.
