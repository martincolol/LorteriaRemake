# Report: Fix Discord OAuth2 on Firebase Hosting & Mob Aggro Detection Bugs

- **Date:** 2026-11-26
- **Tasks:**
  1. Fix Discord OAuth2 login issues on Firebase Hosting (`https://lorteria-game.web.app`).
  2. Audit and fix mob player-detection / aggro range bugs and investigate why Common mobs do not auto-attack.

## 1. Discord OAuth2 Fixes (Firebase Hosting)
### Root Causes Identified
- [Client/Oauth2.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Oauth2.c):
  - Sent `window.location.origin + window.location.pathname` as `redirect_uri`, which fails if the page is loaded via `/index.html` or any sub-path instead of `/`.
  - Requested `scope = "identify guilds.join"` even though `BOT_TOKEN` and `GUILD_ID` are unused in `MasterServer/.env`.
  - Did not pass the actual browser `redirect_uri` to `MasterServer`, forcing `MasterServer` to guess through `REDIRECT_URIS` in order.
- [MasterServer/.env](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/.env):
  - Missing `https://lorteria-game.firebaseapp.com/` (Firebase's secondary hosting domain).

### Changes Applied
- [Client/Oauth2.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Oauth2.c):
  - Normalized `redirect_uri` to `window.location.origin + "/"`.
  - Changed `scope` to `"identify"`.
  - Packed `code|redirect_uri` (within the 100-byte `oauth2 code` field) so `MasterServer` knows the exact `redirect_uri` used by the browser without changing the binary protocol.
- [MasterServer/main.js](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/main.js):
  - Updated `discord_oauth2(rawCode)` to parse `code|preferredRedirect` and try `preferredRedirect` first (when whitelisted in `REDIRECT_URIS`), then fall back to remaining `REDIRECT_URIS`.
- [MasterServer/.env](file:///d:/Roff.io/biggRoff.ioV2/MasterServer/.env):
  - Added `https://lorteria-game.firebaseapp.com/` to `REDIRECT_URIS`.
- [Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html):
  - Bumped cache-buster query string to `?v=20261126180400`.

## 2. Mob Aggro Detection & Common Mob Audit
### Real Detection Bugs Found & Fixed
1. **Close-range target selection bug ([Server/EntityDetection.c](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityDetection.c)):**
   - In `rr_simulation_choose_nearby_enemy_custom_pos`, target weight was computed as `1 / dist`, where `dist = distance * aggro_range_multiplier - target->radius`.
   - When a player was very close to a mob (`distance <= radius`), `dist <= 0`, making `1 / dist` negative or `+inf` / `NaN`, causing `rr_simulation_choose_nearby_enemy` to return `RR_NULL_ENTITY` and fail to detect the player.
   - **Fix:** Clamped `dist` to a minimum of `1.0f` when computing `1.0f / d`, and added a fallback return `potential_vector[potential_count - 1]` when `potential_count > 0`.
2. **Uninitialized `aggro_range_multiplier` ([Server/EntityAllocation.c](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityAllocation.c) & [Server/EntityDetection.c](file:///d:/Roff.io/biggRoff.ioV2/Server/EntityDetection.c)):**
   - `physical->aggro_range_multiplier` defaulted to `0.0f` on newly allocated players/mobs/petals until `PetalBehavior` ran (and stayed `0.0f` permanently for non-flower entities), causing `dist = -radius < 0`.
   - **Fix:** Initialized `physical->aggro_range_multiplier = 1.0f` in `Server/EntityAllocation.c`, and added a safety fallback (`> 0.0f ? mult : 1.0f`) in `Server/EntityDetection.c`.

### Why Common Mobs Do Not Auto-Attack (Configuration in `Shared/StaticData.c`)
- Aggro range formula in `Server/EntityAllocation.c` is `800 * sqrtf(rarity_id + 1)` (`800px` for Common).
- However, in [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c#L290-L360), most hostile mobs have `ai_aggro_rarity` set to `rr_rarity_id_unusual` (or `rare`/`epic`), while `ai_neutral_rarity` is `rr_rarity_id_common`:
  - **Auto-aggro at Common:** Only `pachycephalosaurus`, `quetzalcoatlus`, `hornet`, `soldier_ant`, `soldier_fire_ant`, `queen_ant`, `queen_fire_ant`.
  - **Neutral at Common (auto-aggro from Unusual+):** `trex`, `shonisaurus`, `beetle`, `scorpion`, `beetle_mummy`, `beetle_king`, `elasmosaurus`, `diplodocus`, `mosasaurus`, `tarbosaurus`, `ghost`, `jack`, `halloween_bat`, `halloween_spider`, `spinosaurus`, and all 5 Dragons.
  - **Neutral at Common/Unusual (auto-aggro from Rare+/Epic+):** `pteranodon`, `florr_hornet`, `dakotaraptor`, `velociraptor`.

## Verification Evidence
- `node --check MasterServer/main.js`: Exited with code `0`.
- `./build_client.sh`: Exited with code `0` (`CLIENT_BUILD_OK`).
- `./build_server.sh`: Exited with code `0` (`SERVER_BUILD_OK`).
- `firebase deploy --only hosting --project lorteria-game`: Exited with code `0` (`+ Deploy complete!`, Hosting URL: https://lorteria-game.web.app).
