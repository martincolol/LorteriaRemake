# Fix Client RAM Growth - Phase B (baseline reduction)

Date: 2026-10-27
Scope: Client only (5 files). No server, shared, or asset-source changes.
Status: Implemented and built successfully. Runtime game testing was not performed (per project rule 2).
Follows: `Save Completed and Corrected Tasks/2026-10-27_Fix_Client_RAM_Growth_Phase_A.md`

## 1. Objective

Phase A stopped the per-frame Canvas save-state leak. Phase B lowers the fixed
canvas memory that is allocated once at startup, so the client starts from a
smaller baseline before any mob or petal is drawn.

Three independent changes were made:

1. Halve the petal cache texture resolution (256 -> 128 per petal cell).
2. Stop baking four unused 800x800 background prop sheets into the tile atlas.
3. Cap the browser device pixel ratio at 2.0 for the main canvas.

## 2. Backup

All five files were copied before editing, preserving relative paths:

```
C:\Users\admin\Downloads\backupfile\PhaseB_2026-10-27\Client\Assets\RenderMisc.c
C:\Users\admin\Downloads\backupfile\PhaseB_2026-10-27\Client\Assets\RenderFunctions.h
C:\Users\admin\Downloads\backupfile\PhaseB_2026-10-27\Client\Assets\RenderPetals.c
C:\Users\admin\Downloads\backupfile\PhaseB_2026-10-27\Client\Main.c
C:\Users\admin\Downloads\backupfile\PhaseB_2026-10-27\Client\DOM.c
```

SHA-256 of the backup copies:

```
48D432EBFF7D57B4911964DD525704E6EF521CF689D28BDB66156CD4F018865A  Client/Assets/RenderMisc.c
5A27DCA1A60F098CE08886AC834F01B8602667BC7047204F84AA085742DF08CA  Client/Assets/RenderFunctions.h
91AD4876FFA074CD045E956BEFE66B9D2EC2857B47D6A2EAF7364FC5B1037463  Client/Assets/RenderPetals.c
4196F70C57A4697DABB371462E833444CD97C656C960D3C3A2F36E614030D9D0  Client/Main.c
E3E7FB96707153575E75A83BA8E84EE3CB620BB42204EC700C3A56177F414CCD  Client/DOM.c
```

SHA-256 after the edits:

```
CDDF1D3076E6027DC109F859DD7857BE0F74F9621A4083EB81B28D5BE29D3698  Client/Assets/RenderMisc.c
353F6D059EE73B66AFD052DF75E4103C49639C0DAF88253E475F915B7A9F508F  Client/Assets/RenderFunctions.h
0A2C9969B6264D8D8768DDFCD56059D4057825A0E18A28CE76BACC27971A3944  Client/Assets/RenderPetals.c
84BD03FCE1F09E4A2E870475C914DFA64E18F2E7CFE66966A550C5689413863E  Client/Main.c
785C803977777904DBCE2A87E3E4E74411EC9D5AD1BEC884F07E297F6ABFF3F3  Client/DOM.c
```

## 3. Changes

### 3.1 `Client/Assets/RenderPetals.c` - petal cache 256 -> 128

Before:

```c
#define IMAGE_SIZE (256.0f)
```

After:

```c
// Petal cache texture resolution. Each petal is baked into a 128x128 cell
// and drawn at 50 world units, so the cache still supersamples petals on
// desktop and matches native resolution on high-DPI landscape phones while
// using one quarter of the GPU memory of the old 256x256 cells.
#define IMAGE_SIZE (128.0f)
```

Why no layout change:

- Every `IMAGE_SIZE` use is relative (verified by grep: 6 uses in
  `rr_renderer_draw_petal`, `rr_renderer_petal_cache_draw` and
  `rr_renderer_petal_cache_init`). The cache bake scales by `IMAGE_SIZE / 50`
  and the draw scales by `50 / IMAGE_SIZE`, so a petal still occupies exactly
  50 world units regardless of the texture resolution.
- The bake still supersamples: 128 px covers the same 50 world units, i.e.
  2.56x oversampling at bake time. On a 1920x1080 desktop a petal is drawn at
  ~50 device px from a 128 px texture; on a landscape phone with the DPR cap
  it is drawn at ~125 device px, i.e. approximately 1:1.
- `rr_petal_id_max` is 79, so the atlas is now 10112 x 128 instead of
  20224 x 256. Besides the memory saving this also brings the widest client
  canvas back under the 16384 px canvas limit used by some mobile browsers.

Memory: 79 * 256 * 256 * 4 = 20,709,376 bytes -> 79 * 128 * 128 * 4 =
5,177,344 bytes. Saving: 15,532,032 bytes (14.81 MiB).

### 3.2 `Client/Assets/RenderMisc.c` + `RenderFunctions.h` - drop unused prop sheets

The background tile atlas baked four 800x800 prop sheets (`fern`, `moss`,
`palm tree`, `beech tree`) behind `rr_renderer_draw_prop`. That accessor was
never called anywhere in `Client/` or `Shared/` (only its declaration and its
definition existed), so the four cells were pure waste.

Before:

```c
#define TILES_SIZE 3
#define PROP_SIZE 2
#define OCEAN_START (2 * TILES_SIZE + PROP_SIZE + 2)
#define DESERT_START (OCEAN_START + TILES_SIZE + PROP_SIZE)
```

After:

```c
#define TILES_SIZE 3
#define OCEAN_START (2 * TILES_SIZE + 2)
#define DESERT_START (OCEAN_START + TILES_SIZE)
```

The web and nest accessors were re-indexed to close the gap:

```c
void rr_renderer_draw_web(struct rr_renderer *renderer)
{
    render_sprite_from_cache(renderer, &background_tiles, 2 * TILES_SIZE);
}

void rr_renderer_draw_nest(struct rr_renderer *renderer)
{
    render_sprite_from_cache(renderer, &background_tiles,
                             2 * TILES_SIZE + 1);
}
```

`rr_renderer_draw_prop` and its declaration in
`Client/Assets/RenderFunctions.h` were removed.

`rr_prop_palm_tree_draw` is still used directly by
`Client/Renderer/RenderArena.c:121`, so only its baked copy was removed, not
the draw function.

Atlas order after the change (verified by the static checker in section 5):

```
0:rr_hc_tile_1  1:rr_hc_tile_2  2:rr_hc_tile_3
3:rr_ga_tile_1  4:rr_ga_tile_2  5:rr_ga_tile_3
6:asset_web     7:asset_nest
8:rr_oc_tile_1  9:rr_oc_tile_2 10:rr_oc_tile_3
11:rr_de_tile_1 12:rr_de_tile_2 13:rr_de_tile_3
```

`OCEAN_START` evaluates to 8 and `DESERT_START` to 11, so every accessor still
maps to the correct sprite.

Memory: the atlas is a single row, so it is `sum(width) x max(height)`:

- before: 7222 x 800 x 4 = 23,110,400 bytes (22.04 MiB)
- after: 4022 x 700 x 4 = 11,261,600 bytes (10.74 MiB)

Saving: 11,848,800 bytes (11.30 MiB). This is larger than the four removed
cells alone because the atlas height also drops from 800 (props) to 700 (nest).

### 3.3 `Client/Main.c` + `Client/DOM.c` - cap device pixel ratio at 2.0

The canvas backing store was sized with the raw `devicePixelRatio`. On a
phone reporting 3.0 that is 9x the CSS pixel count. The canvas is stretched
back to the viewport by CSS (`#canvas { width: 100%; height: 100%; }`), so the
ratio can be capped without moving anything.

`Client/Main.c` now defines one helper and every consumer of the ratio uses it:

```js
Module.get_dpr = function()
{
    const dpr = window.devicePixelRatio || 1;
    return dpr > 2 ? 2 : dpr;
};
```

Used by:

- canvas size and the `_rr_renderer_main_loop` argument (2 + 1 sites),
- mouse down/move/up (6 sites),
- touch start/move/end (12 sites),
- DOM overlay positioning in `Client/DOM.c` (5 sites).

Why layout is unchanged:

```c
float scale = (this->renderer->scale = max(w / 1920, h / 1080)) * device_pixel_ratio;
this->window->width = width / this->renderer->scale;
```

`width` is `clientWidth * dpr` and `scale` is `base * dpr`, so
`window->width = clientWidth / base` for any dpr. The world viewport, the UI
layout, the touch-control positions (`200 * renderer->scale`) and the mouse to
world mapping all stay identical; only the number of rendered pixels changes.
Input coordinates and DOM overlay coordinates use the same helper as the
canvas, so hit-testing stays aligned.

Measured main-canvas backing store (RGBA, MiB):

| Screen | Before | After | Saving |
| --- | --- | --- | --- |
| Desktop 1920x1080 dpr 1 | 7.91 | 7.91 | 0 |
| Laptop 1512x982 dpr 2 | 22.66 | 22.66 | 0 |
| Phone landscape 915x412 dpr 3 | 12.94 | 5.75 | 7.19 |
| Phone portrait 412x915 dpr 3 | 12.94 | 5.75 | 7.19 |
| Tablet 1024x768 dpr 2 | 12.00 | 12.00 | 0 |

Desktop and dpr <= 2 devices are unaffected. Only dpr > 2 devices render at a
lower resolution.

## 4. Memory result

All values are the real canvas allocations produced by
`rr_renderer_spritesheet_init` / `rr_renderer_set_dimensions`
(`width x height x 4 bytes`), measured by parsing the initialisation calls.

| Cache | Before | After | Saving |
| --- | --- | --- | --- |
| `mob_sprites` (72 sheets) | 159.443 MiB | 159.443 MiB | 0 |
| `background_tiles` | 22.040 MiB | 10.740 MiB | -11.300 MiB |
| `petal_cache` | 19.750 MiB | 4.938 MiB | -14.812 MiB |
| **Total** | **201.233 MiB** | **175.121 MiB** | **-26.112 MiB (-12.98%)** |

On top of that, a dpr-3 phone saves another ~7.19 MB of main-canvas memory,
for roughly 33 MiB less on mobile.

Deliberately not reduced:

- `beetle_mummy` and `beetle_king` use 10x bakes (2 x 1000x800 + 4 x 1000x800
  per mob) and `elasmosaurus` / `mosasaurus` use 2x bakes. Those textures are
  needed so that high-rarity (Hyper/Omega) mobs, which are drawn up to several
  hundred or thousand device pixels wide, do not blur. Reducing them would be
  a visible quality regression.
- Atlas packing was measured but rejected for this phase: with the current
  single-row sheets, a shelf-packing pass over all 72 mob sheets produced a
  net loss (45.37M px -> 45.64M px) because most sheets are already a single
  uniform-height row. It remains a Phase C item for the few sheets with very
  uneven part heights.

## 5. Verification evidence

### 5.1 Build

Toolchain: `emcc 6.0.5 (1db513782be24469589d7cb8a1f1834e9a33f271)`, node
v22.22.1, `Client/build` configured against
`/root/emsdk/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake`.

```
[ 22%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

Every object that depends on the edited files was recompiled after the edits:

```
Assets\RenderPetals.c.obj   10/27/2026 10:24:36 PM   (source 10:23:24 PM)
Assets\RenderMisc.c.obj     10/27/2026 10:24:34 PM   (source 10:22:47 PM)
DOM.c.obj                   10/27/2026 10:24:36 PM   (source 10:23:45 PM)
Main.c.obj                  10/27/2026 10:24:48 PM   (source 10:23:43 PM)
Assets\Init.c.obj           10/27/2026 10:24:35 PM
```

Output:

```
rrolf-client.js     19,320 bytes
rrolf-client.wasm 2,383,472 bytes
```

The wasm is 266,643 bytes (-10.06%) smaller than the Phase A build
(2,650,115 bytes) because the four unused prop draw routines are now
unreachable and are dropped by LTO.

### 5.2 Artifact validation

```
node --check rrolf-client.js        -> JS_SYNTAX_OK
WebAssembly.validate(wasm)          -> true
```

Closure output confirms the helper survived minification and is shared by
every consumer (property renamed to `e.F`, consistently):

```js
e.F=function(){var c=window.devicePixelRatio||1;return c>2?2:c};
a.style.left=(b-c/2)/e.F()+"px"; ...
c=e.F();e.canvas.width=document.documentElement.clientWidth*c; ...
U(a,c.clientX*e.F(),c.clientY*e.F(),1,+!!c.button,+b(c))
```

### 5.3 Static checker

A dedicated checker parsed the modified sources and asserted every mapping.
Full output ended with `RESULT: ALL CHECKS PASSED`:

```
PASS: PROP_SIZE macro removed
PASS: rr_renderer_draw_prop removed from RenderMisc.c
PASS: TILES_SIZE == 3
PASS: OCEAN_START == 8
PASS: DESERT_START == 11
PASS: draw_web index == 6
PASS: draw_nest index == 7
PASS: tile sheet order matches accessor index layout
PASS: background_tiles memory decreased
PASS: IMAGE_SIZE == 128
PASS: petal cache memory decreased
PASS: petal cache width now fits the 16384 mobile canvas cap
PASS: Module.get_dpr defined in Main.c
PASS: DPR clamped at 2
PASS: all Main.c ratio consumers use Module.get_dpr()
PASS: all DOM.c ratio consumers use Module.get_dpr()
PASS: no raw devicePixelRatio left in Main.c
PASS: no raw devicePixelRatio left in DOM.c
```

### 5.4 No stray references

```
grep -rn "PROP_SIZE|rr_renderer_draw_prop" Client (excluding build) -> no matches
grep -rn "background_tiles" Client (excluding build)                 -> RenderMisc.c only
grep -rn "devicePixelRatio" Client/*.c (excluding build)             -> Module.get_dpr body only
```

`rr_prop_fern_draw`, `rr_prop_moss_draw` and `rr_prop_beech_tree_draw` still
exist as definitions but have no callers, so the linker removes them; the
source files were left in place to avoid touching `Client/CMakeLists.txt`.

### 5.5 Deploy state

`Client/public/` and `public/` were **not** updated (per instructions). They
still contain the older 11:35 build:

```
Client/public/rrolf-client.wasm  2,628,266 bytes  10/27/2026 11:35 AM
public/rrolf-client.wasm         2,628,266 bytes  10/27/2026 11:35 AM
```

The new artifacts are only in `Client/build/`.

## 6. Rollback

Copy the five files back from
`C:\Users\admin\Downloads\backupfile\PhaseB_2026-10-27\Client\...` to the same
relative paths under `D:\Roff.io\biggRoff.ioV2\Client\...` and rebuild.

## 7. Remaining Phase C candidates

Ranked by expected gain versus risk:

1. Lazy per-biome mob cache initialisation (largest remaining win, ~159 MiB of
   mob sheets are always resident even though a session only uses one or two
   biomes). Needs a safe "sheet not initialised yet" path in
   `render_sprite_from_cache`.
2. Atlas shelf packing for the few sheets with very uneven part heights
   (`elasmosaurus` alone wastes ~1.25M px, about 5 MB).
3. Mob LOD / off-screen culling.
4. Pre-existing renderer state issues found during Phase A but out of scope:
   extra `rr_renderer_restore` in `Client/Renderer/RenderHellCreekWall.c:1203`
   and redundant outer save/free patterns in `Rex.c`, `Tarbosaurus.c`,
   `Mosasaurus.c`.
