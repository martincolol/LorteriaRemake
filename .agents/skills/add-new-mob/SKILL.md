---
name: add-new-mob
description: >-
  Comprehensive guide and technical specification for integrating a new mob into Roff.io.
  Covers HTML5 Canvas vector graphics translation into C WebAssembly, Mob ID allocation,
  Shared metadata configuration, Server-side AI & locomotion, accurate Hitbox and Render Scaling,
  Biome Spawning configuration, Developer Tooltips, and Deploy/Cache-Busting workflows.
---

# Complete Guide: Integrating a New Mob into Roff.io

This document distills battle-tested engineering practices from integrating prehistoric creatures such as **Diplodocus (Mob 50)**, **Elasmosaurus (Mob 49)**, **Scorpion (Mob 40)**, **Beetle (Mob 39)**, and various apex predators into Roff.io. Every developer and AI assistant must adhere strictly to this 7-step standard operating procedure to ensure flawless visual presentation, physical hitbox synchronization, and seamless client-server parity.

---

## 1. Architectural Overview of Mobs in Roff.io

Each entity (Mob) in Roff.io is split across three synchronized layers:

```mermaid
graph TD
    A[Client C/WebAssembly] <-->|Network Packets / Entity State| B[Server ECS Engine]
    A --- C[Shared Metadata & Constants]
    B --- C
```

1. **Shared (`Shared/`)**: The single source of truth defining Mob IDs, human-readable names, descriptions, base health (`hp`), damage (`dmg`), collision radii (`rad`), AI temperament thresholds, difficulty multipliers, and biome spawn chance matrices.
2. **Server (`Server/`)**: Entity Component System (ECS) simulation handling entity lifecycle, server-side movement velocity, pathfinding & target acquisition (Mob AI), physical hitboxes, damage mitigation, loot drop tables, and developer debug commands.
3. **Client (`Client/`)**: High-performance C code compiled to WebAssembly (Wasm) via Emscripten. Executes procedural spline/Bézier curve rendering, continuous locomotion animations (spine bending, foot stepping, paddle swimming), health bar rendering, and dynamic tooltip UI.

---

## 2. The 7-Step Integration Pipeline

```mermaid
graph TD
    S1[Step 1: Design Analysis & Combat Tuning] --> S2[Step 2: Shared Metadata & ID Allocation]
    S2 --> S3[Step 3: Canvas to C Wasm Translation]
    S3 --> S4[Step 4: Client Render Pipeline & Scaling]
    S4 --> S5[Step 5: Server AI & Locomotion Tuning]
    S5 --> S6[Step 6: Build Configuration in CMake]
    S6 --> S7[Step 7: Compilation, Cache-Buster & Verification]
```

---

### Step 1: Design Analysis & Combat Stat Tuning

1. **Inspect the Prototype Art:**
   - Locate the reference HTML5 Canvas file (commonly stored in `NewMob(Late)/<MobName>.html` or provided directly by the user).
   - Extract the color palette in hex (e.g. `#D89735` body fill, `#BB822C` band stroke, `#E3A542` bevel light).
   - Identify the centerline, spine knots, and pivot anchors (`REF_CX`, `REF_CY`).
2. **Establish Combat Stats (Normalized against T-Rex):**
   - **Health (`hp`)**: Baseline T-Rex is `40`. Example: 3x T-Rex durability $\rightarrow$ `hp = 120`.
   - **Damage (`dmg`)**: Baseline T-Rex is `25`. Example: Equivalent to T-Rex $\rightarrow$ `dmg = 25.0f`.
   - **Hitbox Radius (`rad`)**: Measured as half of the main body width. T-Rex is `32.0f`. Sauropods (Diplodocus) are `48.0f`. Marine reptiles (Elasmosaurus) are `34.0f`.
   - **Speed (`speed`)**: Calculated relative to T-Rex (e.g., 65% of T-Rex speed).
   - **AI Temperament by Rarity:**
     - `ai_passive_rarity`: Rarity threshold where the mob flees or remains passive.
     - `ai_neutral_rarity`: Rarity threshold where the mob retaliates only when attacked.
     - `ai_aggro_rarity`: Rarity threshold where the mob attacks players on sight (e.g. `rr_rarity_id_unusual`).

---

### Step 2: Shared Metadata & ID Allocation

#### 2.1. Allocate Mob ID
In [Shared/StaticData.h](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.h), add the new ID to `enum rr_mob_id` directly before `rr_mob_id_max`:
```c
enum rr_mob_id
{
    // ... preceding mob IDs ...
    rr_mob_id_elasmosaurus, // 49
    rr_mob_id_diplodocus,   // 50
    rr_mob_id_max           // Must always remain at the end!
};
```

#### 2.2. Configure Static Tables in `Shared/StaticData.c`
In [Shared/StaticData.c](file:///d:/Roff.io/biggRoff.ioV2/Shared/StaticData.c):

1. **Mob Display Name (`RR_MOB_NAMES`):**
   ```c
   "Elasmosaurus",
   "Diplodocus",
   ```
2. **Mob Tooltip Description (`RR_MOB_DESCRIPTIONS`):**
   ```c
   // 50: Diplodocus
   "A colossal long-necked sauropod with [#ffd700]immense vitality[] and a whipping tail.\n"
   "Dominates prehistoric landscapes with sheer size."
   ```
3. **Core Mob Entity Record (`RR_MOB_DATA`):**
   ```c
   // id, min_rarity, max_rarity, hp, dmg, rad, passive, neutral, aggro, loot
   {rr_mob_id_diplodocus, rr_rarity_id_common, rr_rarity_id_max - 1, 120, 25.0f, 48.0f,
    rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
   ```
4. **Difficulty Coefficient (`RR_MOB_DIFFICULTY_COEFFICIENTS`):**
   ```c
   4, // diplodocus (3 to 5 depending on size & threat level)
   ```
5. **Biome Spawning Matrices:**
   - If the mob is **summon-only or developer-spawned** (not naturally spawning in the wild yet):
     Set the spawn weight to `0` in all biome tables:
     - `RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[50] = 0;`
     - `RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[50] = 0;`
     - `RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[50] = 0;`
     - `RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[50] = 0;`
   - If naturally spawning, set weight between `0.5` (rare) to `3.0` (common).

---

### Step 3: Translating HTML5 Canvas Vector Graphics to C

Create two new files:
- `Client/Assets/Mob/<MobName>.h`
- `Client/Assets/Mob/<MobName>.c`

#### 3.1. Header File (`<MobName>.h`)
```c
#ifndef RR_ASSETS_MOB_<MOBNAME>_H
#define RR_ASSETS_MOB_<MOBNAME>_H

struct rr_renderer;

void rr_<mobname>_draw(struct rr_renderer *renderer, float raw_time);
void rr_<mobname>_static_draw(struct rr_renderer *renderer);

#endif
```

#### 3.2. Canvas API to C Renderer API Mapping:
| HTML5 Canvas API | Roff.io Renderer API (`rr_renderer_*`) |
|---|---|
| `ctx.save()` / `ctx.restore()` | `struct rr_renderer_context_state state;`<br>`rr_renderer_context_state_init(renderer, &state);`<br>...<br>`rr_renderer_context_state_free(renderer, &state);` |
| `ctx.fillStyle = hex` | `rr_renderer_set_fill(renderer, 0xffRRGGBB);` *(0xAARRGGBB format)* |
| `ctx.strokeStyle = hex` | `rr_renderer_set_stroke(renderer, 0xffRRGGBB);` |
| `ctx.lineWidth = w` | `rr_renderer_set_line_width(renderer, w);` |
| `ctx.beginPath()` | `rr_renderer_begin_path(renderer);` |
| `ctx.moveTo(x, y)` | `rr_renderer_move_to(renderer, x, y);` |
| `ctx.lineTo(x, y)` | `rr_renderer_line_to(renderer, x, y);` |
| `ctx.bezierCurveTo(cp1x, cp1y, cp2x, cp2y, x, y)` | `rr_renderer_bezier_curve_to(renderer, cp1x, cp1y, cp2x, cp2y, x, y);` |
| `ctx.fill()` / `ctx.stroke()` | `rr_renderer_fill(renderer);` / `rr_renderer_stroke(renderer);` |
| `ctx.translate(x, y)` | `rr_renderer_translate(renderer, x, y);` |
| `ctx.rotate(angle)` | `rr_renderer_rotate(renderer, angle);` |
| `ctx.scale(sx, sy)` | `rr_renderer_scale2(renderer, sx, sy);` (or `rr_renderer_scale(renderer, s)`) |

#### 3.3. Animation Speed Scaling:
Colossal beasts require slower, weightier locomotive cycles:
```c
void rr_<mobname>_draw(struct rr_renderer *renderer, float raw_time)
{
    // Slow down raw locomotion cycle (e.g. 2.25x slower for colossal sauropods)
    float t = raw_time / 2.25f;
    // ... compute kinematic neck/spine/tail deformation using t ...
}
```

#### 3.4. Export Prototypes in `Client/Assets/Render.h`:
In [Client/Assets/Render.h](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/Render.h):
```c
void rr_<mobname>_draw(struct rr_renderer *, float);
void rr_<mobname>_static_draw(struct rr_renderer *);
```

---

### Step 4: Client Render Pipeline & Hitbox Scale Synchronization

#### 4.1. Apply Exact Scale in `Client/Assets/RenderMobs.c`
In [Client/Assets/RenderMobs.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Assets/RenderMobs.c):
1. Inside `rr_mob_render()`, add the dispatch case:
   ```c
   case rr_mob_id_<mobname>:
       // Scale visual representation to match physical radius (rad) 100%
       rr_renderer_scale(renderer, 1.0f);
       rr_<mobname>_draw(renderer, raw_animation_tick);
       break;
   ```
2. Inside `rr_renderer_mob_cache_init()`, register the static sprite entry:
   ```c
   rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_<mobname>], NULL,
                                300, 300, rr_<mobname>_static_draw, 0);
   ```

#### 4.2. Configure Live Rendering in `Client/Renderer/RenderMob.c`
In [Client/Renderer/RenderMob.c](file:///d:/Roff.io/biggRoff.ioV2/Client/Renderer/RenderMob.c):
1. **Force Live Rendering (`use_cache = 0`)**: Ensure entities with continuous kinematic animations do not draw from stale cached textures:
   ```c
   if (mob->id == rr_mob_id_cactus || mob->id == rr_mob_id_rock ||
       mob->id == rr_mob_id_boulder || mob->id == rr_mob_id_elasmosaurus ||
       mob->id == rr_mob_id_diplodocus || mob->id == rr_mob_id_<mobname>)
       use_cache = 0;
   ```
2. **Bypass 2*PI Clamp for Continuous Time**: Prevent animation glitches or frame resets on long animations:
   ```c
   if (mob->id != rr_mob_id_elasmosaurus && mob->id != rr_mob_id_diplodocus &&
       mob->id != rr_mob_id_<mobname> && physical->animation_timer > 2 * M_PI)
       physical->animation_timer = fmod(physical->animation_timer, 2 * M_PI);
   ```
3. **Friendly Pet Color Filter**: If the mob can be hatched or summoned by players, apply the allied tint:
   ```c
   else if ((... || mob->id == rr_mob_id_<mobname>) && is_friendly)
       rr_renderer_add_color_filter(renderer, 0xffffff63, 0.3);
   ```

---

### Step 5: Server-Side AI & Locomotion Tuning

In [Server/MobAi/Hybrid.c](file:///d:/Roff.io/biggRoff.ioV2/Server/MobAi/Hybrid.c):
- Set target velocity and locomotion parameters:
  ```c
  if (mob->id == rr_mob_id_diplodocus)
  {
      // 65% of T-Rex movement speed
      speed = TREX_BASE_SPEED * 0.65f;
  }
  ```
- Increment `physical->animation_timer` smoothly by delta tick: `physical->animation_timer += dt * speed_factor`.

---

### Step 6: Build Configuration in `Client/CMakeLists.txt`

In [Client/CMakeLists.txt](file:///d:/Roff.io/biggRoff.ioV2/Client/CMakeLists.txt), append the new C file to the `rrolf-client` source list:
```cmake
    Assets/Mob/<MobName>.c
```

---

### Step 7: Compilation, Cache-Busting & In-Game Verification

1. **Execute the All-in-One Build & Restart Script:**
   ```bash
   ./update-all.sh
   ```
   *This compiles the Server binary (`rrolf-server`), compiles WebAssembly Client (`rrolf-client.wasm` & `rrolf-client.js`), updates the query timestamp `v=$(date +%Y%m%d%H%M%S)` in `Client/public/index.html` to eliminate stale browser caching, and restarts Master Server, Game Server, and Web Server.*

2. **In-Game Developer Verification:**
   - Verify developer authorization (configured in `Server/Server.c` by Account UUID).
   - In-game, press `Enter` to open chat and summon the entity:
     ```text
     /spawn <mob_id> [rarity]
     ```
     *Example: `/spawn 50 8` spawns a Hyper Diplodocus.*
   - Test collision circles, rotation around center, walking animation cadence, and taking damage.

---

## 3. Critical Gotchas & Best Practices

> [!WARNING]
> ### 1. Array Size Must Match `rr_rarity_id_max` (Rarity 10 / Omega)
> Whenever initializing tables indexed by rarity (such as `count[rr_rarity_id_max]`):
> **Always provide all 10 entries!** If you provide only 9 entries (indices 0 through 8 for Common through Hyper), C will initialize index 9 (Omega) to `0`. When tooltips or server damage logic divide by `count[rarity]`, dividing by zero causes floating-point `+inf`, displaying infinite damage (`∞`) or breaking gameplay!

> [!IMPORTANT]
> ### 2. Visual Render Scale vs. Hitbox Radius Parity
> - Vector drawings often have arbitrary coordinate spans (e.g. 200–600 units wide).
> - **The Parity Rule**: The rendered outer diameter of the main torso must coincide exactly with $2 \times \text{rad}$.
> - If user feedback indicates the mob is "~30% smaller than hitbox" or needs "15% more render scale", adjust `rr_renderer_scale(renderer, ...)` inside `Client/Assets/RenderMobs.c`.

> [!TIP]
> ### 3. Eliminating Browser Wasm Caching (Hard Refresh)
> Web browsers aggressively cache `.wasm` binaries. When deploying graphical updates:
> - `update-all.sh` stamps `index.html` with a new `v=<timestamp>`.
> - Always instruct users to press **`Ctrl + F5`** (or `Cmd + Shift + R`) when navigating to `http://localhost:8080`.

> [!CAUTION]
> ### 4. Mandatory User Rule (Task Completion Reports)
> Whenever completing a task or bug fix in this repository, **you must automatically write a detailed report with code evidence** into `Save Completed and Corrected Tasks/` following the naming format: `YYYY-MM-DD_<Task_Name>.md`.

And NexT render
florr-mob-renderer
Design, construct, and render 2D top-down flat vector mobs, monsters, and creatures in the florr.io visual style using HTML5 Canvas 2D API and biggRoff.ioV2 C/WebAssembly spritesheet cache architecture. Includes mandatory image research, a 7-point pre-creation clarification questionnaire, straight-axis spine geometry, angry vs. neutral florr eye discipline, ultra-minimal 1-button UI, and zero-lag multi-part spritesheet baking across HTML5 Canvas and C engine files (Render.h, RenderMobs.c, RenderMob.c).

Instructions
Florr Mob Renderer
A comprehensive guide for designing, rendering, and integrating 2D top-down flat vector mobs, bosses, and creatures adhering strictly to the florr.io visual identity and the biggRoff.ioV2 zero-lag spritesheet cache architecture.

Core Philosophy
florr.io art is defined by bold geometric simplicity, clean harmonic palettes, and instant silhouette readability:

Strict top-down 2D perspective (dorsal bird's-eye view).
Heavy tinted borders (never pitch black #000000; always a darker harmonic tint or exact reference border hue).
Pure flat colors (never linear/radial gradients or drop shadows; create depth using flat bevel strips and subtle secondary tone plates).
Rounded extremities (ctx.lineCap = "round", ctx.lineJoin = "round").
Characteristic florr.io eye marks (solid sleek marks, never cartoon eyes with pupils, white sclera, or glossy highlights).
Flush non-overlapping borders: When a blade or appendage meets a collar or socket, start the outer path flush at the collar edge rather than overlapping interior strokes.
Minimalist UI & Mandatory High-Craft Mob Rule (Bat buoc)
Ultra-Simple 1-Button UI (Khong trang tri ruom ra, khong chia le bo phan):
Only render the mob on the canvas and provide a minimal toolbar with 1 single button to toggle Full Animation ON/OFF and 1 button to export high-resolution transparent PNG (plus variant selector only if multiple variants are requested).
Do NOT build decorative website headers, branding logos, color swatch bars, multi-column sidebars, unrequested in-game HUD/health bars, or separate toggle buttons for individual body parts unless explicitly requested by the user.
Mandatory High-Craft Mob Rendering (Render mob phai han hoi):
Dedicate 100% of effort to smooth $C^2$ continuous spline/Bezier curves, accurate anatomical proportions, layered flat-vector armor/scute details, and glitch-free procedural animation.
Phase 0: Mandatory Image Research & Strict Clarification Questionnaire (Bat buoc hoi truoc khi lam)
1. Mandatory Image & Reference Analysis
Before writing any code:

If the user provides a reference image, extract the exact hex color palette (primary fill, border/segment stroke, background hues) and measure the anatomical proportions (tail, hip lobes, torso, neck, head).
Research the real-world creature's dorsal anatomy to translate into clean 2D flat vector shapes.
2. Strict 7-Point Pre-Creation Clarification Protocol (Hoi ky de khong lam sai y nguoi dung)
Never guess or assume unstated preferences. Before generating a new mob, ask a concise, structured set of clarifying questions covering these 7 essential points:

Loai, Vai tro & Bieu cam mat (Species, Role & Eye Expression):
Xac nhan ten mob, phan hang (mob thuong, elite, boss) va bieu cam cua 2 vet mat dac:
Mat tuc gian / Du dan (Angry / Hostile): Hai dau mat truoc chuc cheo vao giua song mui (\ o tren, / o duoi) kem go may ep xuong.
Mat binh thuong / Hien (Neutral / Passive): Nam doc tu nhien theo vien hop so.
Kieu dang Dau & Ty le Co / Chan / Dau (Head Style & Proportions):
Phan dau ve theo kieu hop so tach khoi de len co hay lien khoi voi co?
Co muon dieu chinh ty le so voi mau goc khong?
Truc co the goc (Straight Neutral Axis):
Neu anh mau dang chup luc duoi hoac nguoi uon cong, xac nhan dua truc co the goc (tu chop duoi, hong, than, co den dau) ve 1 duong thang ngang doi xung 100% truoc khi ap hieu ung chuyen dong de khong bi lech truc hay loi animation.
Co che Animation tung vung (Rigid Body vs. Moving Appendages):
Xac nhan ro bo phan nao giu tinh 100% (vi du: than chinh, ao choang/cape, mu, mat) va bo phan nao chuyen dong xoay quanh khop (vi du: canh, chan, duoi, tay day leo, vu khi).
Chi tiet Trang tri tren Dau, Lung & Suon (Dorsal & Cranial Details):
Xac nhan cac lop chi tiet bo sung: Vach dot cong, dai sang noi khoi phang, hang gai sung song lung, dom vay hai ben suon, trang phuc/vu khi.
Bang mau & Do tuong phan vien (Color Palette):
Giu dung 100% ma mau goc tu anh mau hay muon lam vien ngoai dam hon mot chut?
Dau ra & Tich hop Engine (Outputs & Engine Files):
Xac nhan xuat kem anh PNG tinh/tach nen, file HTML5 Canvas, va bo file C tich hop vao biggRoff.ioV2 (<Mob>.c, <Mob>.h, Render.h, RenderMobs.c, RenderMob.c).
Anatomical & Geometric Construction Rules
1. Straight Centerline & Normal-Vector Kinematics
Straight Rest Pose (CENTER_Y = 0): The base geometry of the entire creature MUST lie on a single, dead-straight horizontal axis (cy = 0). Never hardcode a curved/slanted tail from a screenshot into the static base coordinates.
Pivot-Centered Appendages: Every moving appendage (wing, leg, claw, vine arm, weapon, tail, head) MUST be authored in its own local coordinate space with its rotation pivot at (0, 0).
2. The Florr Eye Discipline
Strictly Solid Marks: 2 solid elliptical/almond marks without pupils, white sclera, or specular gloss.
Coordinate System for Eye Slant (assuming creature faces right +X, +Y is down, dir = -1 is top eye, dir = +1 is bottom eye):
Angry / Fierce Eyes: Rotate by -dir * 0.32 to -dir * 0.36 rad so the front tips of both eyes slant inward toward the snout midline.
Passive / Neutral Eyes: Rotate slightly along the outer skull curve.
Phase 1: Zero-Lag Multi-Part Spritesheet Architecture (biggRoff.ioV2 Engine & HTML5 Canvas)
Why Live Vector Drawing Drops FPS (Root Cause)
In biggRoff.ioV2 (rrolf-client), Renderer.h queues drawing commands in a WebAssembly instruction buffer (INSTRUCTION_QUEUE_MAX_SIZE = 65536). If a mob sets use_cache = 0 in Client/Renderer/RenderMob.c and calls a live vector function rr_<mob>_draw(renderer, raw_animation_tick) every frame in Client/Assets/RenderMobs.c, the browser must decode dozens of curves/strokes across WASM and tessellate them on the CPU/GPU for every single mob every frame, causing severe lag even when mobs are small.

By contrast, high-FPS mobs (like Quetzalcoatlus, Scorpion, Beetle, Shonisaurus, Soldier Ant) use Multi-Part Spritesheet Caching ("Bake-Once, Transform-Many"):

Bake Once at Startup: Each rigid body part (cloak, body, left_arm, right_arm, wing1, wing2, head, tail) is drawn only ONCE when the game initializes (rr_renderer_mob_cache_init()) into an offscreen spritesheet (mob_sprites[id]). Because baking happens once at load time, 100% of rich vector details (thorns, leaves, straw weaves, bevels) are preserved with zero runtime cost.
Transform & Blit at Runtime: Every frame, rr_renderer_draw_mob() translates to each part's attachment pivot, rotates by animation_tick * amplitude, and calls render_sprite(renderer, id, pos, flags). When use_cache == 1 (flags & 1), render_sprite executes a single render_sprite_from_cache (ctx.drawImage) call.
Synchronized Architecture in HTML5 Canvas Preview
Every HTML5 Canvas file generated by this skill MUST mirror the exact RenderMobs.c multi-part spritesheet architecture so the user can copy-paste the part geometry directly into C:

Define Separate Static Part Functions with (0, 0) Pivot:
Write one pure vector function per part: drawMobPart0(c), drawMobPart1(c), drawMobPart2(c), etc., taking only (c) (no t / raw_time parameter inside part geometry).
Static parts (e.g. cloak, body_and_hat) use (0, 0) as the mob center.
Moving parts (e.g. left_arm, right_arm, wing, leg, tail) use (0, 0) as their joint rotation pivot.
Bake into MOB_SPRITES Offscreen Canvases at Init:
For each part pos, declare its symmetric canvas dimensions (w, h) where: w >= 2 * max(|x_min|, |x_max|) + 16 h >= 2 * max(|y_min|, |y_max|) + 16
Bake each part once onto an offscreen canvas with offCtx.translate(w / 2, h / 2) so local (0, 0) is at the exact center of the sprite, matching rr_renderer_spritesheet_init in RenderMobs.c.
Assemble & Animate via Rigid Transforms:
In the main render loop, compute const animation_tick = state.animate ? Math.sin(raw_animation_tick) : 0; and draw each cached part using only c.save(); c.translate(pivotX, pivotY); c.rotate(animation_tick * amp); renderSprite(c, pos); c.restore();.
Exact 5-File Checklist for D:\Roff.io\biggRoff.ioV2 Integration
Whenever creating or optimizing a mob, provide or update these exact files following the RenderMobs.c / RenderMob.c conventions:

1. Client/Assets/Mob/<MobName>.h
Declare the per-part static draw functions (and optional static/live composite wrappers):

#pragma once
#include <stdint.h>

struct rr_renderer;

void rr_<mob>_part0_draw(struct rr_renderer *renderer);
void rr_<mob>_part1_draw(struct rr_renderer *renderer);
void rr_<mob>_part2_draw(struct rr_renderer *renderer);
void rr_<mob>_part3_draw(struct rr_renderer *renderer);

void rr_<mob>_draw(struct rr_renderer *renderer, float raw_time, uint8_t variant);
void rr_<mob>_static_draw(struct rr_renderer *renderer);
2. Client/Assets/Mob/<MobName>.c
Implement each rr_<mob>_<part>_draw(struct rr_renderer *renderer) function:

Use 0xffRRGGBB color constants.
Never include any debug matrix probes (#ifdef __EMSCRIPTEN__).
Keep all coordinates inside each part function 100% static around local (0, 0).
Implement rr_<mob>_draw and rr_<mob>_static_draw by composing the part functions with rr_renderer_translate and rr_renderer_rotate.

### 4. 2X Supersampling Multi-Part Spritesheet Cache Standard

To achieve maximum visual crispness (matching native live vector drawing) with 60 FPS performance, all new and updated mobs (ID 49–61, T-Rex ID 1, Mummy ID 47, King ID 48) utilize the **2X Supersampling Spritesheet Cache** architecture:

```mermaid
graph LR
    A[Part Draw Function] -->|rr_renderer_scale 2.0f| B[RR_2X_PART Wrapper]
    B -->|Doubled Canvas Dimensions| C[mob_sprites Cache]
    C -->|render_sprite_2x scale 0.5f| D[Crisp Native Screen Render]
```

#### Rule 4.1: The 2X Wrapper Pattern
Every rigid component is wrapped with a 2.0x scale before baking:
```c
#define RR_2X_PART(wrapper, base)                                      \
    static void wrapper(struct rr_renderer *renderer)                  \
    {                                                                  \
        rr_renderer_scale(renderer, 2.0f);                             \
        base(renderer);                                                \
    }
```
At runtime, draw each cached part using:
```c
render_sprite_2x(renderer, id, pos, flags); // Scales down by 0.5f for razor-sharp Retina output
```

#### Rule 4.2: Exact Bounding Box Calculation (Zero-Clipping)
Canvas dimensions in `rr_renderer_spritesheet_init` are centered around local `(0, 0)`:
$$\text{Width} \ge 2 \times \max(|X_{min}|, |X_{max}|) \times \text{bake\_scale} + \text{Safety Margin}$$
$$\text{Height} \ge 2 \times \max(|Y_{min}|, |Y_{max}|) \times \text{bake\_scale} + \text{Safety Margin}$$

> [!CAUTION]
> **NEVER GUESS CANVAS DIMENSIONS (e.g., assuming 200x200 or 280x280 is enough):**
> If an appendage (e.g. Dodo wing) reaches $x = -85$ in local space, baking at $2.0\times$ places the tip at $x = -170$.
> A canvas of width 280 has a half-width of only 140 ($|-170| > 140$), which truncates 30 pixels off the wing tip!
> Always calculate the maximum path coordinate, multiply by bake scale, double it, and add at least $40\text{px}$ safety margin (e.g., $W = 460$).

#### Rule 4.3: Preservation of Procedural Locomotion (Spine/Tail Wave)
- **Rigid Parts**: Bake into 2X spritesheet cache (flippers, claws, legs, wings, static armor).
- **Deforming Spines & Swimming Tails**: For mobs with continuous skeletal deformation (e.g. **Elasmosaurus Mob 49** neck and tail waves, **Mosasaurus Mob 53** tail swish), **DO NOT bake the deforming body into a static $T=0$ sprite**!
- Expose an animated live vector function `rr_<mob>_body_draw_animated(renderer, raw_animation_tick)`. The body is rendered directly with live vector paths at 60 FPS, maintaining 100% fluid swimming/slithering locomotion while flippers/appendages are blitted from 2x cache.

#### Rule 4.4: Interior Cavity & Fine Feature Layering
- Facial and cavity details (such as spider fangs, teeth, tongue, eyes) must be layered correctly:
  - If the body uses a heavy outer border stroke (e.g. $6.0\text{px}$ `#433727`), the stroke must **NOT** cover the interior teeth.
  - Stroke the outer body border **before** drawing the teeth, or extend the teeth tips deep into the cavity ($rTip \le rBase - \text{stroke\_width}$) with high-contrast fill (`#A80C1D`) and stroke (`#66040E`) so they remain prominent and needle-sharp.

---

### 5. Exact 5-File Checklist for Mob Integration & Updates

Whenever creating or updating a mob, modify these exact files:

1. **`Client/Assets/Mob/<MobName>.h`**:
   Declare per-part static functions and animated body functions:
   ```c
   void rr_<mob>_part0_draw(struct rr_renderer *renderer);
   void rr_<mob>_part1_draw(struct rr_renderer *renderer);
   void rr_<mob>_body_draw_animated(struct rr_renderer *renderer, float raw_time);
   ```

2. **`Client/Assets/Mob/<MobName>.c`**:
   Implement vector paths centered around local `(0, 0)` with `0xffRRGGBB` color tokens.

3. **`Client/Assets/RenderMobs.c`**:
   - Define `RR_2X_PART` wrappers for each rigid component.
   - In `rr_renderer_mob_cache_init()`: Allocate doubled canvas dimensions with zero-clipping margins.
   - In `rr_renderer_draw_mob()`: Call `render_sprite_2x(renderer, id, pos, flags)` for cached parts and `rr_<mob>_body_draw_animated` for deforming spines.

4. **`Client/Renderer/RenderMob.c`**:
   - Add `mob->id == rr_mob_id_<mob> ||` to the cache lock list so the 2X cache is preserved during damage animation (preventing FPS drops or resizing glitches).
   - If the mob has continuous motion, exclude it from `fmod(2 * M_PI)` clamping in `physical->animation_timer`.

5. **`Shared/StaticData.h` & `Shared/StaticData.c`**:
   Keep Mob ID, name, tooltip, base stats, and loot tables perfectly synchronized.