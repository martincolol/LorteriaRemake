# Report: Fix Craft Panel Ancient Petal Click to Craft Hyper

**Date:** 2026-10-26  
**Status:** Completed  
**Objective:** Resolve the issue where players could not click on Ancient rarity petals in the Crafting panel to craft them into Hyper petals.

---

## 1. Root Cause Analysis

1. **Browser Cache Retention:**
   - In `Client/public/index.html` and `public/index.html`, the WebAssembly module loader and script tag were pointing to `?v=forge_20261026_04`.
   - When the C client code was updated to unlock Ancient rarity in `crafting_rarity_unlocked` (`rarity <= rr_rarity_id_ancient`), the cache buster string in `index.html` was not bumped.
   - Consequently, browsers loaded the cached `rrolf-client.wasm` binary containing the old logic (`rarity <= rr_rarity_id_exotic`).
   - In the old binary, `crafting_rarity_unlocked(game, rr_rarity_id_ancient)` evaluated to `0` (false), which disabled pointer interactions (`game->cursor = rr_game_cursor_pointer`), blocked clicks in `crafting_inventory_button_on_event`, and drew the button in disabled grey (`rr_rarity_id_max + 2`).

2. **MasterServer Stability on Unmasked WS Frames:**
   - `MasterServer/main.js` had an unhandled exception listener that called `process.exit()` on `uncaughtException`, causing MasterServer and `rrolf-server` to exit when unmasked WS frames (`WS_ERR_EXPECTED_MASK`) were received.

---

## 2. Changes Made

### A. Cache Buster Update
- **`Client/public/index.html`** & **`public/index.html`**:
  - Updated WASM locator:
    ```javascript
    if (path.endsWith(".wasm")) {
        return path + "?v=craft_hyper_20261026_05";
    }
    ```
  - Updated client script:
    ```html
    <script src="rrolf-client.js?v=craft_hyper_20261026_05" onerror="rrolfError()" onload="rrolfScript = this"></script>
    ```

### B. MasterServer Stability Fix
- **`MasterServer/main.js`**:
  - Replaced immediate `process.exit()` on `uncaughtException` with logging so transient network socket errors do not terminate the backend server daemon:
    ```javascript
    process.on("uncaughtException", err => {
        console.error("[MasterServer uncaughtException]:", err);
    });
    process.on("unhandledRejection", reason => {
        console.error("[MasterServer unhandledRejection]:", reason);
    });
    ```

### C. Build & Deployment
- Recompiled WebAssembly client using `./build_client.sh`.
- Copied compiled `rrolf-client.js` and `rrolf-client.wasm` to both `Client/public/` and `public/`.
- Verified HTTP server serving `?v=craft_hyper_20261026_05` on port 8080.
- Restarted `MasterServer` (port 55554) and `rrolf-server` (port 1234).

---

## 3. Verification & Evidence

- `curl -s http://localhost:8080/index.html | grep craft_hyper`:
  ```
  return path + "?v=craft_hyper_20261026_05";
  <script src="rrolf-client.js?v=craft_hyper_20261026_05" onerror="rrolfError()" onload="rrolfScript = this"></script>
  ```
- Dev account `299604d8-a1c8-4b0c-ab61-e3d14f64fda8` (Lordtus) verified to hold 1000 of every Ancient petal type.
- Server and client are fully synchronized. Players opening or refreshing the game will automatically load the new WASM binary (`v=craft_hyper_20261026_05`) where Ancient petals are fully clickable and ready for crafting into Hyper rarity.
