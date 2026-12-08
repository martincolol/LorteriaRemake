# Report: Florr.io-Style Petal Drag Physics & Crafting Animations

- **Date:** 2026-11-26
- **Tasks:**
  1. Analyze the two reference screen recordings (`Screen_Recording_2026-11-26_181638.mp4` for petal dragging and `Screen_Recording_2026-11-26_182016.mp4` for crafting animations).
  2. Upgrade petal drag & drop physics, fly/glide transitions, and inventory interaction to match the reference feel on all screen sizes (desktop & mobile).
  3. Upgrade crafting pentagon ring spin, multi-phase tension/shake, success/failure particle bursts, hero card pop-in bounce, and inventory ↔ ring fly transitions.

## 1. Petal Drag & Fly Animation Upgrades
- **[Client/Ui/InGame/LoadoutDrag.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/LoadoutDrag.h) & [Client/Ui/InGame/LoadoutDrag.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/LoadoutDrag.c):**
  - Preserved grab offset (`click_off_x`, `click_off_y`) with snappy exponential spring-follow (`expf(-32.0f * dt)`).
  - Replaced constant sine-wave wobble with velocity-driven pendulum tilt (`norm_vx * 0.00028f`, clamped `[-0.28, 0.28] rad`, smoothly damping back to `0` when stationary).
  - Rendered dragged petal card at full opacity (`1.0`) and true responsive scale (`ui_scale * (cur_size / 60.0f)`), smoothly interpolating card size between primary (`60`) and secondary (`50`) slots.
  - Added movement threshold (`6.0f * ui_scale`) to separate quick clicks (auto-equip to next empty slot with fly animation) from drags (dropping outside loadout cancels & flies back to inventory/bag).
  - Auto-closes the Inventory panel when dragging a petal outside its bounds.
  - Added smooth snap-glide (`0.14s`) on drop and reciprocal swap-glide (`0.18s`) when swapping two occupied loadout slots.
- **[Client/Ui/InGame/Loadout.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/Loadout.c) & [Client/Ui/TitleScreen/Inventory.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/Inventory.c) & [Client/Ui/Ui.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/Ui.h):**
  - Kept source loadout slot clean empty gray during drag (no 35% ghost) and removed duplicate hover preview inside target slots.
  - Suppressed hover tooltips while dragging so the loadout stays unobstructed.
  - Added `rr_ui_inventory_is_point_inside()` for responsive hit-testing of the Inventory panel.
- **[Client/Ui/InGame/PetalFlyAnim.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/PetalFlyAnim.h) & [Client/Ui/InGame/PetalFlyAnim.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/InGame/PetalFlyAnim.c):**
  - Fixed responsive scaling (`ui_scale * (base_size / 60.0f)` instead of unscaled `0.70f`).
  - Added `rr_petal_fly_anim_start_glide()` and `rr_petal_fly_anim_start_custom()` with smooth tilt recovery.

## 2. Crafting Animation Upgrades
- **[Client/Game.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.h) & [Client/Game.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Game.c):**
  - Added `anim_total` and `result_pop_time` to `struct rr_game_crafting_data`.
  - Replaced upward-only particle burst with a 360° radial burst of 36–64 particles in output rarity color on success.
  - Added failure destruction particle bursts in input rarity color localized at each destroyed pentagon slot (`old_c > new_c`).
- **[Client/Ui/TitleScreen/Crafting.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Ui/TitleScreen/Crafting.c):**
  - Aligned 5-slot pentagon starting at top (`-M_PI / 2`), keeping petal cards upright while orbiting.
  - Implemented 3-phase crafting ring animation: spin acceleration & inward spiral (`0..0.55`) -> high-speed tension pulse & micro-shake (`0.55..0.85`) -> snap collapse (`0.85..1.0`), plus smooth spring-out for surviving petals on failure.
  - Rendered `crafting_particle_manager` over the ring on failure as well as over the result card on success.
  - Added elastic overshoot pop-in bounce (`0.25 -> 1.34 -> 1.18`) for the crafted result card.
  - Added smooth fly animations between craft inventory cells and the 5 pentagon slots (on add, return, and result collect), and removed dizzying 360° self-spin on ring slot scale transitions.
- **[Client/public/index.html](file:///d:/Roff.io/biggRoff.ioV2/Client/public/index.html):**
  - Bumped cache-buster to `?v=20261126183600`.

## Verification Evidence
- `./build_client.sh`: Exited with code `0` (`[100%] Built target rrolf-client`, `CLIENT_BUILD_OK`).
- `firebase deploy --only hosting --project lorteria-game`: Exited with code `0` (`+ Deploy complete!`, `Hosting URL: https://lorteria.web.app`).
