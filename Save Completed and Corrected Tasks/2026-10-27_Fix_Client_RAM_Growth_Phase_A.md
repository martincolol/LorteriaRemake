# Fix Client RAM Growth - Phase A

Date: 2026-10-27
Scope: Client renderer only (5 files). No server, shared, or asset changes.
Status: Implemented and built successfully. Runtime game testing was not performed (per project rule 2).

## 1. Root cause

`render_petal_component` in `Client/Game.c` called
`rr_renderer_context_state_init()` and then returned early when
`hide_other_petals` was enabled and the petal belonged to another player.
The matching `rr_renderer_context_state_free()` was never reached.

Each skipped petal therefore pushed one Canvas2D save state per frame and
added one clone to `Module.lastStateStack`. With `low_performance_mode`
(which sets `hide_other_petals = 1`) or the Settings toggle, the stacks grew
continuously. Higher FOV and the Crest petal made more petals visible, so the
growth scaled with them.

## 2. Backup

All five files were copied before editing, preserving relative paths:

```
C:\Users\admin\Downloads\backupfile\PhaseA_2026-10-27\Client\Game.c
C:\Users\admin\Downloads\backupfile\PhaseA_2026-10-27\Client\Renderer\Renderer.h
C:\Users\admin\Downloads\backupfile\PhaseA_2026-10-27\Client\Renderer\Common.c
C:\Users\admin\Downloads\backupfile\PhaseA_2026-10-27\Client\Renderer\RenderMob.c
C:\Users\admin\Downloads\backupfile\PhaseA_2026-10-27\Client\Renderer\Wasm.c
```

SHA-256 of the backup copies:

```
9c3e055aa7c29bb8409dc48044b99527c4dfbcece8094a014b9eb90eb0a7904e  Client/Game.c
5189ae24958c0b5dd6fbf800980403eadd6d193a1ed13924374d715ba9abfa4c  Client/Renderer/Renderer.h
f48e0e277e792344b7d6f8f2f26ca52c34f35b71fba2430cc7067a7a75722211  Client/Renderer/Common.c
9b29912e770dd1e0bb593470cfaed7f20b94e28d9a0cfa13c7cb9d2e2d50c280  Client/Renderer/RenderMob.c
48a9c99a8ea296328e71b2a0b76c68841dc0187629000cd31f287b020c49d203  Client/Renderer/Wasm.c
```

## 3. Changes

### 3.1 `Client/Game.c` - stop the petal save leak

The ownership check now runs before the renderer state is pushed, so the
early return cannot skip a matching free.

Before:

```c
struct rr_renderer_context_state state1;
struct rr_renderer_context_state state2;
rr_renderer_context_state_init(this->renderer, &state1);
if (this->cache.hide_other_petals && ...)
    return;
```

After:

```c
struct rr_renderer_context_state state1;
struct rr_renderer_context_state state2;
if (this->cache.hide_other_petals && ...)
    return;
rr_renderer_context_state_init(this->renderer, &state1);
```

No pixel output changes: the predicate only reads simulation data.

### 3.2 `Client/Game.c` - save-depth diagnostic

After `rr_renderer_execute_instructions()` the frame checks the renderer save
depth and prints only when it changes:

```c
if (rr_renderer_get_save_depth(this->renderer) != last_save_depth)
    printf("<rr_renderer::save_depth::%d>\n", save_depth);
```

A balanced frame stays at `0` and prints nothing. If a future code path leaks
or double-frees a renderer state, the console shows the depth change.

### 3.3 `Client/Renderer/Renderer.h` - save depth field and accessors

Added `int32_t save_depth` to `struct rr_renderer` and declared:

```c
int32_t rr_renderer_get_save_depth(struct rr_renderer *);
void rr_renderer_reset_save_depth(struct rr_renderer *);
```

### 3.4 `Client/Renderer/Common.c` - maintain the counter

`rr_renderer_context_state_init` increments `save_depth`;
`rr_renderer_context_state_free` decrements it. The two accessors were added.

### 3.5 `Client/Renderer/RenderMob.c` - remove an uninitialized pointer read

When `game->cache.hide_damage` was on, `health` was left uninitialized but was
still read later by `use_cache`. The damage value is now stored in a local
`float damage_animation = 0.0f`, set only when the health component is valid.

This removes undefined behavior without changing visible output: when damage
flash is disabled the value is `0`, which keeps the cached sprite path.

### 3.6 `Client/Renderer/Wasm.c` - remove per-instruction typed-array allocation

Before, every queued instruction created a new `Float32Array` view:

```js
const args = HEAPF32.subarray(instr + 8 >> 2, instr + 32 >> 2);
```

Now the base index is computed once and arguments are read directly:

```js
const args_base = (instr + 8) >> 2;
HEAPF32[args_base + k]
```

All 113 argument reads in the interpreter were converted. This removes one
short-lived object per instruction, which reduces GC churn in proportion to
the number of visible mobs and petals. The values read are identical.

## 4. Verification

### 4.1 Full clean build

Toolchain note: the build directory was configured against
`/root/emsdk/upstream/emscripten` (Emscripten 6.0.5 / LLVM 24). The shell's
default `emcc` is `/usr/bin/emcc` 3.1.69 / LLVM 19; mixing the two produces
`wasm-ld-19: error: Unknown attribute kind (102)`. The build must be run with
the emsdk environment active.

Command used:

```bash
source /root/emsdk/emsdk_env.sh
cd /mnt/d/Roff.io/biggRoff.ioV2/Client/build
make clean
make -j4 rrolf-client
```

Result:

```
[100%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
```

Build log error count: `0`.

Outputs:

```
rrolf-client.js    19,547 bytes
rrolf-client.wasm  2,650,115 bytes
```

Follow-up `make -j4 rrolf-client` reports `[100%] Built target rrolf-client`
(no pending work).

### 4.2 Generated JavaScript and WebAssembly

```
node --check rrolf-client.js  -> JS_SYNTAX_OK
WebAssembly.validate(wasm)    -> true
WebAssembly.compile(wasm)     -> success, 17 exports
```

The diagnostic format string `<rr_renderer::save_depth::%d>` is present in the
built wasm, confirming the new Game.c code was linked.

The built JS no longer contains the interpreter's `HEAPF32.subarray` view; the
remaining `subarray` calls belong to `TextDecoder` and the WebSocket path.

### 4.3 Differential test of the instruction interpreter

A Node harness extracted the old EM_ASM block from the backup and the new block
from the edited file, ran both against the same 4,096-instruction tape covering
all 31 opcodes, and compared every recorded canvas operation.

```
old ops: 3431
new ops: 3431
MATCH: old and new interpreters produced identical canvas operations
```

The tape covered colors, line width, font, alpha, transforms, paths, arcs,
ellipses, rects, drawImage, text, composite modes, save and restore.

### 4.4 Static save/restore analysis

- All 113 argument reads were converted (113 old `args[` reads, 113 new
  `HEAPF32[args_base + ...]` reads, 0 remaining `args` references in the block).
- Prefix (lines 1-654) and suffix (lines 946-end) of `Wasm.c` are byte-identical
  to the backup; the file still has 1,025 lines.
- A scan of every `Client/**/*.c` file paired each
  `rr_renderer_context_state_init` with its `free` and checked for jumps that
  skip the free. The only real skip was the fixed petal path. The other
  reported matches were `goto done` labels that land on the free, loop
  `continue` statements, or shadowed variables in nested blocks.
- A scan of direct `rr_renderer_save`/`restore` calls found no unmatched save.
  One pre-existing extra restore is listed in section 6.

### 4.5 Diffs

Only the five intended files differ from the backup. The diffs contain:

- `Game.c`: one moved init line, one diagnostic block.
- `Renderer.h`: one field, two declarations.
- `Common.c`: two counter updates, two accessor functions.
- `RenderMob.c`: local damage value replacing the uninitialized pointer.
- `Wasm.c`: only the interpreter argument reads.

## 5. Expected result

- The per-frame save-stack growth from hidden other-player petals is gone.
- `Module.lastStateStack` no longer accumulates one clone per hidden petal.
- The renderer instruction loop allocates no per-instruction typed-array view.
- Baseline canvas memory is unchanged by Phase A (still about 202 MB from the
  fixed spritesheet, background tile, and petal caches). Reducing that baseline
  is Phase B/C work and was not part of this change.

## 6. Pre-existing issues found but not modified

These were present before Phase A and are outside its five-file scope. They do
not grow memory, but they can desynchronize the C renderer state from the
Canvas save stack:

1. `Client/Renderer/RenderHellCreekWall.c:1203` - `draw_hc_fossil_mosasaurus`
   has one extra `rr_renderer_restore(r)` after the pair at lines 1145/1201 and
   1165/1186. It pops the function's own `context_state_init` save, then the
   `context_state_free` at line 1205 pops an outer save.
2. `Client/Assets/Mob/Rex.c` (591/596/637), `Tarbosaurus.c` (614/619/660), and
   `Mosasaurus.c` (656/687/692) reuse the same `state` variable for an outer
   save and later inner saves. The save/restore counts balance, but the final
   free restores the most recent snapshot rather than the outer one.

Recommendation: fix these in a separate, visually verified change. They are not
touched here to keep Phase A's rendered output identical.

## 7. Deferred to Phase B/C

- Spritesheet atlas packing and `petal_cache` 256 to 128.
- Background tile packing.
- Device pixel ratio clamp.
- Lazy per-biome asset initialization.
- Bake-scale reduction.
- Mob LOD and culling.

## 8. How to confirm at runtime (optional, user-run)

Open the browser console and play with the Crest petal or a high FOV while
`Low Performance Mode` is on. The console should stay free of
`<rr_renderer::save_depth::...>` lines. Any printed non-zero value identifies a
new unbalanced path.

## 9. Deployment note

The verified build is in `Client/build/rrolf-client.js` and
`Client/build/rrolf-client.wasm`. The copies in `Client/public/` and `public/`
still hold the 11:35 build and were intentionally not replaced during Phase A.
Deploying to the public folders is a separate step and should be done only when
you are ready to reload the game.

