# Fix Client RAM Growth - Phase C (spritesheet shelf packing)

Date: 2026-10-27
Scope: Client only (1 file: `Client/Renderer/Common.c`). No server, shared, asset-source, `Client/CMakeLists.txt` or `Client/public/` changes.
Status: Implemented and built successfully. Runtime game testing was not performed (per project rule 2).
Follows: `Save Completed and Corrected Tasks/2026-10-27_Fix_Client_RAM_Growth_Phase_B.md`

## 1. Objective

Phase A removed the per-frame Canvas save-state leak. Phase B lowered the fixed
startup baseline. Phase C reduces the memory wasted by the sprite texture atlas
layout itself.

Every mob, tile and prop sheet is baked once at startup by
`rr_renderer_spritesheet_init()` into an offscreen canvas. The historical layout
placed **every sprite in a single row**, so the texture was
`sum(width) x max(height)`. When one part is much taller than the rest, the
entire sheet becomes as tall as that one part, and the leftover space under
every short sprite is pure waste. Example: `elasmosaurus` is baked as
`3600x1700` (23.35 MiB) because its flippers are 1700 px tall while the long
body is only a few hundred px tall.

Phase C replaces the single-row layout with a **shelf packer** that picks the
layout with the smallest area. Pixels are copied unchanged, only their position
inside the atlas moves, so there is **zero visual change** - no sprite is
scaled, resampled, cropped or reordered in draw order.

## 2. Backup

Copied before editing, preserving the relative path:

```
C:\Users\admin\Downloads\backupfile\PhaseC_2026-10-27\Client\Renderer\Common.c
```

SHA-256 before the edit:

```
4689DFAA9D75150DA9851D607311F087B2D7A5254EA4CC15FF69B79EDB1070FE  Client/Renderer/Common.c
```

SHA-256 after the edit:

```
d8218db7365a9bec1fede81ef3e7c2f862628364f6d2df5fb232143df30d6be2  Client/Renderer/Common.c
```

Diff: 147 lines unified diff, additive only (one new static function plus a
rewritten `rr_renderer_spritesheet_init`). No other function was touched.

## 3. Change

### 3.1 New `rr_spritesheet_layout()` in `Client/Renderer/Common.c`

```c
static void rr_spritesheet_layout(struct rr_sprite_bounds *sprites,
                                  uint32_t size, float *out_width,
                                  float *out_height)
```

Algorithm:

1. Compute `total_width`, `max_height`, `area`. Seed the answer with the
   historical single-row layout, so the result can never be worse than before.
2. Sort sprite indices tallest-first (insertion sort, `size <= 32`).
3. For each of 12 candidate shelf widths `target = sqrt(area) * factor`
   (`factor` in 0.6 ... 2.5, clamped to `total_width`), greedily place sprites
   left to right and wrap to a new shelf when the next sprite does not fit.
   Keep the layout with the smallest `width * height`.
4. Replay the winning shelf width to write each sprite's center into
   `bounds->x` / `bounds->y`, and return the final sheet size.

Properties that make this safe:

- `width <= total_width` always, so **no sheet ever gets wider** than the old
  layout. The widest sheet in the game (`beetle_mummy` / `beetle_king`,
  5600 px) is unchanged.
- `width * height <= total_width * max_height` always, so memory can only go
  down.
- The winning layout is exactly reproducible from `best_width`: every sprite of
  that layout satisfied `x + w <= best_width`, and every sprite that was pushed
  to a new shelf satisfied `x_prev + w > target >= best_width`.
- Sprite order inside the texture is irrelevant because
  `rr_renderer_draw_clipped_image()` receives `bounds->x/y` as the **center of
  the source rect** (`Wasm.c:407-412`). The old code also stored centers
  (`curr_x + width / 2`, `height / 2`), so the semantics are identical.

### 3.2 Rewritten `rr_renderer_spritesheet_init()`

Before: sprites were placed immediately while reading the varargs, `curr_x`
accumulated to the right, `curr_y` tracked the max height.

After: varargs are still read in the same order into the same array, but only
collect sizes; then `rr_spritesheet_layout()` decides positions and dimensions,
then `rr_renderer_set_dimensions()` and `rr_renderer_spritesheet_draw()` run
exactly as before.

Two small hardening additions made while rewriting the loop:

- `va_end(args)` is now called (the old code never released the va_list).
- The collection loop is bounded by `spritesheet->size < 32` instead of
  `while (1)`, matching `struct rr_renderer_spritesheet::sprites[32]`. Previously
  a call site with more than 32 sprites would have written out of bounds; the
  largest real call site uses 8.

## 4. Verification

### 4.1 Native test of the real C function (no game runtime needed)

`C:\Users\admin\AppData\Local\Temp\opencode\gen_layout_test.py` extracts the
**verbatim** `rr_spritesheet_layout()` body from `Client/Renderer/Common.c`,
extracts the **verbatim** sprite size lists from all 74 real
`rr_renderer_spritesheet_init()` call sites (72 in `Assets/RenderMobs.c`,
1 in `Assets/RenderMisc.c`, 1 in `Assets/RenderPetals.c`), and generates
`test_layout.c`. Compiled with `gcc -O2 -Wall -Wextra`:

```
sheets=74 before=170.23 MiB after=156.67 MiB saved=13.56 MiB
RESULT: ALL LAYOUTS VALID
```

The test asserts, for every one of the 74 sheets:

- no two sprite rects overlap;
- every rect lies inside the new sheet bounds;
- the new width is never greater than the old single-row width;
- the new area is never greater than the old area;
- `width <= 16384` and `height <= 16384`.

All 74 passed with zero failures and zero warnings.

### 4.2 Worst-case texture dimensions

```
worst width  before: 5600    after: 5600
worst height before: 1700    after: 2320
```

The widest sheet is unchanged. The tallest sheet grows from 1700 to 2320
(`elasmosaurus`, which becomes 2200x2320). Both values are far below the
16384 px canvas limit of mobile browsers, and below the previous 20224 px petal
cache that Phase B already removed.

### 4.3 Call-site audit

`rr_renderer_spritesheet_init` has exactly 74 call sites, all in the three
files covered by the native test:

```
      1 ./Assets/RenderMisc.c
     72 ./Assets/RenderMobs.c
      1 ./Assets/RenderPetals.c
      1 ./Renderer/Common.c   (the definition)
```

Only two places read the baked result:

- `render_sprite_from_cache()` (`Common.c:182`) - uses `bounds->x/y/w/h`, which
  the packer fills correctly.
- `Client/Assets/RenderMobs.c:237` - non-cache fallback that calls
  `mob_sprites[id].sprites[pos].render(renderer)` directly, which draws at the
  sprite's local origin and does not read `x/y` at all.

No code assumes the atlas is a single row, and nothing reads
`spritesheet->renderer.width/height` to compute a UV offset.

## 5. Build

Toolchain: emsdk 6.0.5 (`/root/emsdk/emsdk_env.sh`). The default system
`/usr/bin/emcc` 3.1.69 fails with
`wasm-ld-19: error: Unknown attribute kind (102)` and must not be used.

```
[  0%] Building C object CMakeFiles/rrolf-client.dir/Renderer/Common.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

Artifact checks:

```
node --check rrolf-client.js      -> JS_SYNTAX_OK
WebAssembly.validate(wasm)        -> true
rrolf-client.wasm                 -> 2,384,238 bytes
rrolf-client.js                   -> 19,320 bytes
SHA-256 wasm 4EAEDAFF72E0B8181E9002F3750C36E698E9D0DD5BC003DED586FAA56D26E35C
SHA-256 js   A4AEABDEA984F18D524356F6A946BD3A5177A7AC919C82A708651126D6F1018E
```

Wasm grew by 766 bytes versus Phase B (2,383,472 -> 2,384,238) because of the
new layout function. The JS glue is unchanged in size.

Phase B static checker re-run against the current tree:

```
RESULT: ALL CHECKS PASSED
```

### 5.1 Nothing was deployed

```
D:\Roff.io\biggRoff.ioV2\Client\public\rrolf-client.wasm   2,628,266   10/27/2026 11:35:40 AM
D:\Roff.io\biggRoff.ioV2\Client\public\rrolf-client.js        19,423   10/27/2026 11:35:40 AM
D:\Roff.io\biggRoff.ioV2\public\rrolf-client.wasm           2,628,266   10/27/2026 11:35:41 AM
D:\Roff.io\biggRoff.ioV2\public\rrolf-client.js                19,423   10/27/2026 11:35:41 AM
```

Both `public` folders still hold the older 11:35 build, untouched, as required.

## 6. Measured result

Per-sheet savings (only sheets whose layout changed are listed):

| Sheet | Before | After | Saved |
|---|---|---|---|
| `background_tiles` (tile atlas) | 4022x700 | 1024x1468 | -5.01 MiB |
| `mob_sprites[elasmosaurus]` | 3600x1700 | 2200x2320 | -3.88 MiB |
| `mob_sprites[spinosaurus]` | 4140x400 | 1440x900 | -1.37 MiB |
| `mob_sprites[halloween_spider]` | 1360x480 | 480x1040 | -0.59 MiB |
| `mob_sprites[26]` | 4744x518 | 1575x1467 | -0.56 MiB |
| `mob_sprites[scorpion]` | 1520x288 | 336x1040 | -0.34 MiB |
| `mob_sprites[velociraptor]` | 2880x260 | 1620x420 | -0.26 MiB |
| `mob_sprites[dodo]` | 1300x440 | 560x920 | -0.22 MiB |
| `mob_sprites[ghost]` | 600x360 | 320x520 | -0.19 MiB |
| `mob_sprites[4]` (pteranodon) | 912x432 | 336x1056 | -0.15 MiB |
| `mob_sprites[20]`, `mob_sprites[38]` | 840x400 | 440x680 | -0.14 MiB each |
| `mob_sprites[jack]` | 1880x580 | 1080x980 | -0.12 MiB |
| `mob_sprites[25]` | 1912x192 | 1000x336 | -0.12 MiB |
| `mob_sprites[5]`, `mob_sprites[7]` | 1392x192 | 720x336 | -0.10 MiB each |
| `mob_sprites[trex]`, `mob_sprites[tarbosaurus]`, `friendly_mob_sprites[0]` | 2648x400 | 1040x1000 | -0.07 MiB each |
| `mob_sprites[23]` | 816x300 | 480x492 | -0.03 MiB |
| `mob_sprites[0]`, `mob_sprites[22]` | 1488x240 | 816x432 | -0.02 MiB each |

The other 51 sheets already packed optimally (single sprite, or all sprites the
same height) and are byte-for-byte identical in layout.

Totals:

| Buffer | Before Phase C | After Phase C | Saved |
|---|---|---|---|
| `mob_sprites` (72 sheets) | 159.443 MiB | 150.893 MiB | -8.550 MiB |
| `background_tiles` (1 sheet) | 10.740 MiB | 5.730 MiB | -5.010 MiB |
| `petal_cache` (plain renderer, not a spritesheet) | 4.938 MiB | 4.938 MiB | 0 |
| **Total** | **175.121 MiB** | **161.561 MiB** | **-13.560 MiB** |

Cumulative across all three phases:

```
baseline (before Phase A):  201.233 MiB
after Phase A:              201.233 MiB   (leak fix, no steady-state change)
after Phase B:              175.121 MiB   (-26.112 MiB, -12.98%)
after Phase C:              161.561 MiB   (-39.672 MiB, -19.71%)
```

## 7. Deliberately not done in Phase C

These were considered and rejected for this phase; they are candidates for a
later phase if more memory is needed.

1. **Beetle pincer dedupe (-4.88 MiB).** `beetle_mummy` and `beetle_king` bake
   the same 6 parts twice (5600x800 each, 17.09 MiB each). They could share one
   sheet, but that adds a special case inside the hot `render_sprite()` path
   (`RenderMobs.c:962-981`) and would need runtime verification.
2. **Lazy per-biome mob sheet init (large, ~100+ MiB of the 150.89).** Only
   initialise a mob's sheet the first time that mob is drawn. Risk: `NULL`
   `sprites[pos].render` dereference at `RenderMobs.c:237` for mobs that reach
   the non-cache path, and any code that draws a mob before its sheet exists.
   This needs runtime testing on every biome, so it cannot be validated here.
3. **Halving the 10x beetle bakes or the 2x elasmosaurus/mosasaurus bakes
   (~16-25 MiB).** Rejected: on-screen size at Omega rarity is about
   1243x994 px (beetle) and about 4022 px wide (elasmosaurus), so halving the
   bake would visibly blur those mobs.
4. **Pre-existing renderer save/restore imbalance.** `RenderHellCreekWall.c`
   has 3 `rr_renderer_save` + 1 `context_state_init` versus 4
   `rr_renderer_restore` + 1 `context_state_free`; `Rex.c` (591/596/637),
   `Tarbosaurus.c` (614/619/660) and `Mosasaurus.c` (656/687/692) have a
   redundant outer save/free. Fixing these changes rendered state, which cannot
   be visually validated without runtime testing.

## 8. Rollback

Copy the backup back over the modified file and rebuild:

```
copy "C:\Users\admin\Downloads\backupfile\PhaseC_2026-10-27\Client\Renderer\Common.c" ^
     "D:\Roff.io\biggRoff.ioV2\Client\Renderer\Common.c"
```

Then rebuild with emsdk 6.0.5 using
`C:\Users\admin\AppData\Local\Temp\opencode\build_phaseb.sh`.
