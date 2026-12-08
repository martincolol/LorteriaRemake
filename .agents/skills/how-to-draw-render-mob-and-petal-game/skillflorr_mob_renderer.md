---
name: florr-mob-renderer
description: |
  Design, construct, and render 2D top-down flat vector mobs, bosses, creatures, obstacles, and petals in the exact florr.io visual style using HTML5 Canvas 2D API and biggRoff.ioV2 C/WebAssembly spritesheet cache architecture. Includes mandatory image research, a 7-point pre-creation clarification questionnaire, complete HTML5/CSS/JS checkerboard & transparent PNG export boilerplate, master hex color palettes, mathematical spline/normal-vector/crescent/double-stroke construction formulas, 5 master mob/petal archetypes, and zero-lag multi-part spritesheet baking across HTML5 Canvas and C engine files (Render.h, RenderMobs.c, RenderMob.c).
---
# Florr Mob & Petal Renderer — Complete HTML5 Canvas Visual Style & C Engine Spritesheet Guide

A comprehensive technical specification for designing, mathematically constructing, coloring, animating, and exporting 2D flat-vector mobs, bosses, obstacles (`Fossil`, `Gravestone`), and petals in **HTML5 Canvas 2D** adhering strictly to the `florr.io` visual identity and the **Multi-Part Spritesheet Cache (Zero-Lag 60 FPS)** architecture of the `biggRoff.ioV2` C/WebAssembly engine.

---

## 1. Core `florr.io` Visual Philosophy

Every HTML5 Canvas renderer for a mob, boss, obstacle, or petal MUST strictly follow these 7 visual laws:

1. **Strict 2D Top-Down or `-45°` Iconic Perspective**:
   - **Directional Vertebrates (`T-Rex`, `Tarbosaurus`, `Diplodocus`, `Mosasaurus`, `Elasmosaurus`, `Dodo`)**: Rendered from a direct dorsal bird's-eye view (`top-down`). The rest pose lies dead-straight along the horizontal axis `Y = 0`, facing right (`+X`), with 100% bilateral symmetry across the horizontal centerline before procedural animation is applied.
   - **Frontal Bosses & Floating Mobs (`Jack-o'-Lantern`, `Witch`, `Ghost`, `Pumpkin Candy Bucket`)**: Rendered in a centered, upright frontal/dorsal view symmetric across the vertical axis `X = 0`.
   - **Arthropods, Bats, Fossils, Gravestones & Slot Petals (`Hel Spider`, `Vampire Bat`, `Fossil`, `Gravestone`, `Scythe`)**: Rotated diagonally at `-45°` (`c.rotate(-Math.PI * 0.25)`) or `-0.48` to `-0.62` rad to maximize silhouette presence across the diagonal of a `200x200` slot.

2. **100% Pure Flat Vector Colors (Zero Gradients, Zero Blur)**:
   - **NEVER** use `ctx.createLinearGradient()`, `ctx.createRadialGradient()`, `ctx.shadowBlur`, `ctx.shadowColor`, or CSS/Canvas blur filters.
   - All 3D volume, surface curvature, and magical glow effects (such as `Witch` spell orbs or `Jack-o'-Lantern` carved faces) **must** be constructed using stacked flat geometric layers (`flat bevel strips`, `secondary tone plates`, or 2–3 concentric flat circles).

3. **3-to-4-Tone Flat Material Depth System**:
   Every material (dinosaur hide, pumpkin rind, weathered stone, fabric cloak, steel blade, fossilized bone) is defined by a harmonic 3-to-4 Hex color set:
   - **`Fill` (Primary Base Hue)**: The dominant surface color of the part.
   - **`Bevel / Highlight` (Interior Flat Bevel)**: 8%–15% lighter than `Fill`, drawn inside the body contour (offset toward the dorsal ridge or crown) to create flat-shaded volume.
   - **`Shade / Midtone` (Bottom Rim Shade / Dorsal Stripes)**: 10%–15% darker than `Fill` (used for lower pumpkin shading, dinosaur `crescents` stripes, recessed stone faces, or secondary background vines).
   - **`Stroke / Border` (Heavy Tinted Outline)**: 25%–35% darker than `Fill` in the same warm/cool color family. **Never use pitch black `#000000` for borders.**

4. **Rounded Extremities Everywhere**:
   - Always set round caps and joins at the start of every drawing function:
     ```javascript
     c.lineCap = 'round';
     c.lineJoin = 'round';
     ```
   - In C (`biggRoff.ioV2`): `rr_renderer_set_line_cap(renderer, 1); rr_renderer_set_line_join(renderer, 1);`.

5. **Double-Stroke Tubular Technique (For Vines, Limbs, Ribs, Shafts, Handles & Sticks)**:
   - When rendering cylindrical or tubular elements such as **vine arms (`Jack`)**, **forelimbs (`T-Rex`/`Tarbosaurus`)**, **skeletal ribs (`Fossil`)**, **weapon shafts (`Scythe`, `Witch` broom/staff)**, **bucket handles (`Candy Bucket`)**, or **lollipop sticks (`CandyH`)**:
   - Trace **one single `beginPath()`**, then call `c.stroke()` **twice in succession**:
     ```javascript
     c.beginPath();
     c.moveTo(x0, y0);
     c.bezierCurveTo(cp1x, cp1y, cp2x, cp2y, x1, y1);
     // Pass 1: Outer heavy border stroke
     c.lineWidth = 14.0;
     c.strokeStyle = PALETTE.stemStroke;
     c.stroke();
     // Pass 2: Inner core fill stroke (~48%–55% of outer width)
     c.lineWidth = 7.0;
     c.strokeStyle = PALETTE.stemFill;
     c.stroke();
     ```
   - This guarantees perfectly concentric rounded caps at both ends without seam gaps or misaligned outlines.

6. **Outline-Last & Interior Clipping Discipline**:
   - Encapsulate each closed hull contour into a reusable `traceHull(c)` helper:
     1. Call `traceHull(c)` -> `c.fillStyle = PALETTE.fill` -> `c.fill()`.
     2. Render all interior bevels, bottom shade arcs, ribs, stone cracks, or stripes inside the contour (using `c.save(); traceHull(c); c.clip(); ... c.restore()` in HTML5 Canvas when interior shapes intersect the boundary).
     3. Call `traceHull(c)` -> `c.lineWidth = 7.2` -> `c.strokeStyle = PALETTE.stroke` -> `c.stroke()` last so the heavy outer border cleanly seals all interior edges.

7. **Flush Non-Overlapping Seam Discipline**:
   - When a weapon blade (such as a `Scythe` blade) joins a collar/guard (`Hexagonal Collar`), the blade's `beginPath()` must start flush against the outer edge of the collar (or the collar must be rendered on top of the blade root last).
   - Secondary ridge plates (such as the dark steel spine `#D2D2D2` on a scythe blade) must only use `c.fill()` without an extra overlapping `c.stroke()` so no stray border lines cut across the blade.

---

## 2. Phase 0: Mandatory Image Research & 7-Point Clarification Protocol

### 1. Mandatory Reference & Anatomical Analysis
Before writing any code:
- If the user provides a reference image, extract the **exact Hex color palette** (`Fill`, `Bevel`, `Shade`, `Stroke`, `Accent`) and measure the **anatomical proportions** (tail, hips, torso, neck, head, limbs, weapons).
- Research the creature's real-world dorsal anatomy (e.g., *Diplodocus* blunt snout and dermal spines, *Mosasaurus* hydrofoil paddles and crescent fluke, *Tarbosaurus* lacrimal crests and shortened forelimbs) to translate into clean 2D flat vector geometry.

### 2. Strict 7-Point Pre-Creation Clarification Questionnaire
Never guess unstated preferences. When requirements are open, ask a concise set of clarifying questions covering these **7 essential points**:
1. **Species, Role & Eye Expression (`Eye Discipline`)**:
   - Confirm the mob name, tier (normal, elite, boss, obstacle, or petal), and eye style:
     - *Angry / Hostile Eyes*: Two solid marks slanted sharply inward toward the snout midline (`-dir * 0.32` to `-0.36` rad) with angled brow ridges.
     - *Neutral / Passive Eyes*: Aligned naturally along the outer skull contour.
     - *Carved Glowing Eyes*: Triangle/crescent carved eyes filled with `#FFE14A` and rimmed with `#78310E` (for Halloween pumpkin mobs).
     - *Eyeless Predator (`No Eyes`)*: Strictly no eyes on the dorsal carapace; expression comes entirely from a notched anterior mouth cavity revealing `#810512` red fangs (`Hel Spider`, `Vampire Bat`).
2. **Head Style & Proportions**:
   - Is the head a separate sculpted skull block overlapping the neck, or continuous with the torso? Should any proportions be adjusted (e.g., longer neck, less curved scythe blade, larger feet)?
3. **Straight Neutral Axis**:
   - Confirm that the base rest pose of the entire creature (tail tip -> hips -> torso -> neck -> head) lies on a **100% straight horizontal axis (`cy = 0`)** before procedural animation is applied.
4. **Per-Part Animation Mechanics (`Static Parts vs. Moving Appendages`)**:
   - Confirm which parts remain **100% static** (e.g., main torso, purple cloak/cape, carved face, straw hat) and which appendages **rotate or sway around joints** (e.g., vine arms, reaper scythe, wings, legs, tail, magic wand/staff).
5. **Dorsal, Cranial & Weapon Decorations**:
   - Confirm decorative layers: dorsal `crescents` stripes, midline `dermal spines`, flank scutes, vine leaves/thorns, V-notched stone chips & branching `cracks`, or multi-item clusters.
6. **Color Palette & Border Contrast**:
   - Keep 100% of the reference Hex colors or apply a specific theme palette (e.g., `slate`, `basalt`, or `moss` stone)?
7. **Outputs & Minimalist Toolbar Controls**:
   - Confirm delivery of the standalone HTML5 Canvas file (with minimal Animation toggle + Transparent PNG export, plus Variant/Slot toggles if applicable) and whether the 5 `biggRoff.ioV2` C integration files are needed.

---

## 3. Standard HTML5 Canvas Boilerplate, Checkerboard UI & Lossless PNG Export

Every generated `.html` file must be a **self-contained Single-File HTML5 Canvas application** featuring a dark `24px x 24px` checkerboard canvas background, a clean `.toolbar` with keyboard shortcuts (`Space`, `E`, `B`, `0–9`), and a state-preserving transparent `exportPNG()` function:

```html
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Mob Name — Florr.io Mob Renderer</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    background: #16141f;
    color: #f5f3f9;
    font-family: system-ui, -apple-system, sans-serif;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    min-height: 100vh;
    padding: 14px;
    gap: 12px;
  }
  .toolbar {
    display: flex;
    flex-wrap: wrap;
    gap: 8px;
    align-items: center;
    justify-content: center;
    background: #211e2e;
    border: 1px solid #38324c;
    padding: 7px 12px;
    border-radius: 8px;
  }
  button {
    background: #2c283d;
    color: #f5f3f9;
    border: 1px solid #453e5e;
    padding: 6px 12px;
    border-radius: 6px;
    font-size: 13px;
    font-weight: 700;
    cursor: pointer;
  }
  button:hover { border-color: #fa8136; }
  button.active {
    background: #fa8136;
    color: #fff;
    border-color: #ba5c21;
  }
  .divider {
    width: 1px;
    height: 22px;
    background: #38324c;
    margin: 0 2px;
  }
  canvas {
    max-width: 100%;
    height: auto;
    border-radius: 10px;
    border: 1px solid #38324c;
    background-image:
      linear-gradient(45deg, #1d192b 25%, transparent 25%),
      linear-gradient(-45deg, #1d192b 25%, transparent 25%),
      linear-gradient(45deg, transparent 75%, #1d192b 75%),
      linear-gradient(-45deg, transparent 75%, #1d192b 75%);
    background-size: 24px 24px;
    background-position: 0 0, 0 12px, 12px -12px, -12px 0;
  }
</style>
</head>
<body>

<div class="toolbar">
  <!-- Single-Mob Mode: Only 2 buttons (Animation Toggle + Transparent PNG Export) -->
  <button id="btnAnim" class="active" onclick="toggleAnim()">Animation: ON (Space)</button>
  <button id="btnExport" onclick="exportPNG()">Export Transparent PNG (E)</button>
</div>

<canvas id="mobCanvas" width="1280" height="680"></canvas>

<script>
const canvas = document.getElementById('mobCanvas');
const ctx = canvas.getContext('2d');

const state = {
  animate: true,
  time: 0
};

let animFrameId = null;

function render(transparentExport = false) {
  const w = canvas.width;
  const h = canvas.height;
  ctx.clearRect(0, 0, w, h);

  if (!transparentExport) {
    // Optional backdrop or 200x200 slot frame when viewing live
  }

  // Invoke main mob draw function here
}

function loop(ts) {
  if (!state.animate) return;
  state.time = ts * 0.001;
  render(false);
  animFrameId = requestAnimationFrame(loop);
}

function toggleAnim() {
  state.animate = !state.animate;
  const btn = document.getElementById('btnAnim');
  btn.classList.toggle('active', state.animate);
  btn.textContent = state.animate ? 'Animation: ON (Space)' : 'Animation: OFF (Space)';
  if (state.animate) {
    if (animFrameId) cancelAnimationFrame(animFrameId);
    animFrameId = requestAnimationFrame(loop);
  } else {
    if (animFrameId) cancelAnimationFrame(animFrameId);
    state.time = 0;
    render(false);
  }
}

function exportPNG() {
  const prevAnim = state.animate;
  state.animate = false;
  state.time = 0;
  render(true); // Clear backdrop/slot for 100% transparent alpha PNG export

  const a = document.createElement('a');
  a.href = canvas.toDataURL('image/png');
  a.download = 'mob_florr.png';
  a.click();

  state.animate = prevAnim;
  if (state.animate) {
    if (animFrameId) cancelAnimationFrame(animFrameId);
    animFrameId = requestAnimationFrame(loop);
  } else {
    render(false);
  }
}

window.addEventListener('keydown', (e) => {
  if (e.code === 'Space') { e.preventDefault(); toggleAnim(); }
  else if (e.key.toLowerCase() === 'e') exportPNG();
});

animFrameId = requestAnimationFrame(loop);
</script>
</body>
</html>
```

### Standard `200x200` `florr.io` Petal/Mob Slot Frame (`drawPetalSlot`)
When rendering icon-style mobs or Petals inside a `200x200` slot (`Hel Spider`, `Vampire Bat`, `Fossil`, `Gravestone`, `Scythe`, `CandyH`):
```javascript
const SLOT_COLORS = {
  slotBorder: '#65BF57',
  slotBevel:  '#71D762',
  slotFill:   '#7EEF6D'
};

function drawPetalSlot(c) {
  if (!state.showSlot) return;
  c.save();
  c.beginPath();
  c.roundRect(-100, -100, 200, 200, 14);
  c.fillStyle = SLOT_COLORS.slotBorder;
  c.fill();

  c.beginPath();
  c.roundRect(-88, -88, 176, 176, 5);
  c.fillStyle = SLOT_COLORS.slotBevel;
  c.fill();

  c.beginPath();
  c.roundRect(-87, -87, 174, 174, 4);
  c.fillStyle = SLOT_COLORS.slotFill;
  c.fill();
  c.restore();
}
```
> **Safe Margin Rule**: The inner fill of the slot spans `[-87, +87]`. Every part of the mob or petal (including half of the outer `lineWidth`) must stay strictly within **`[-76, +76]`** so it never overlaps the `#65BF57` outer border.

---

## 4. Master Hex Color Palettes Reference

Use these verified `florr.io` Hex color palettes across all renders:

| Mob / Material Family | Primary Fill (`Fill`) | Bevel / Midtone (`Bevel` / `Shade`) | Heavy Border (`Stroke`) | Eye / Accent (`Accent`) |
| :--- | :--- | :--- | :--- | :--- |
| **Common Slot Frame** | `#7EEF6D` | Bevel: `#71D762` | `#65BF57` | — |
| **T-Rex** | `#9A7C55` (`L`) | Crescent Stripes: `#8E724C` (`M`) | `#826948` (`D`) | Eyes & Spines: `#826948` |
| **Tarbosaurus** | `#C4493D` (`L`) | Crescent Stripes: `#B04036` (`M`) | `#9B372E` (`D`) | Eyes & Spines: `#9B372E` |
| **Diplodocus** | `#D89735` | Bevel: `#E3A542` / Bands: `#BB822C` | `#A67021` | Eyes: `#5C3B0E` |
| **Hel Spider** | `#4F412E` | Bevel: `#594A35` / Shade: `#463A29` | `#433727` | Legs: `#323032`, Fangs: `#810512` / `#A60D1E` |
| **Vampire Bat** | Body `#555555`, Wing `#292929` | Body `#626262`, Wing `#333333` / `#52141E` | Body `#454545`, Wing `#222222` | Fangs & Inner Ears: `#810512` / `#A80E1F` |
| **Jack-o'-Lantern & Pumpkin** | `#FA8136` | Bottom Shade: `#E56E24` | `#BA5C21` | Carved Glow: `#FFE14A` rim `#78310E` (Dark: `#2D1408`) |
| **Pumpkin Vine Arms** | `#63B325` | Secondary Vine: `#4F941C` | `#3B6916` | Leaves & Thorns: `#63B325` border `#3B6916` |
| **Purple Reaper Cloak** | `#583082` | Collar Shade: `#452369` | `#2E1647` | Gold Trim Thread: `#FFE14A` |
| **Scarecrow Straw / Broom** | `#E8B849` / `#E0AC46` | Weave Shade: `#CF9E32` / `#C4902F` | `#875E16` / `#8C6218` | Purple Hat Band: `#583082` border `#2E1647` |
| **Reaper Scythe** | Blade: `#ECECEC`, Shaft: `#444444` | Spine: `#D2D2D2`, Collar: `#DCDCDC` | Blade: `#9C9C9C`, Shaft: `#333333` | Collar Emblem: `#9C9C9C` |
| **Witch** | Skin: `#88D46C`, Hat: `#4E3170` | Skin: `#72BA57`, Hat: `#603D8A` | Skin: `#4F8C39`, Hat: `#2E1B45` | Hex Green: `#7EEF6D` (`#439936`), Purple: `#B359FF` (`#61229E`) |
| **Ghost** | `#FFE767` | Fold Shade: `#EED75E` | `#DAC558` | Eyes & Mouth: `#DAC558` |
| **Fossil Bone & Ammonite** | `#CCCCCC` | Eye/Bone Sockets: `#A3A3A3` | `#AAAAAA` | Ammonite Shell: `#D7CEC0` / `#B2A898` / `#A09686` |
| **Gravestone (Slate / Basalt / Moss)** | Face: `#808D9B` (`slate`) | Outer Bevel: `#9CA8B5` | `#5A6572` | Carved Cross / Runes: `#687482` |

---

## 5. Mathematical Construction Formulas & Reusable Helper Primitives

### 1. Hollow Border Rings via `Path2D("evenodd")` & Procedural Dorsal `crescents()` (`T-Rex` / `Tarbosaurus`)
- To construct the exact `florr.io` dinosaur torso, neck, skull, and hind legs, combine an outer contour and an inner contour into a compound `Path2D` and fill with `c.fill(path2d, "evenodd")`:
  - `"L"` (Light Fill): Fills the interior body core.
  - `"D"` (Dark Border Ring): Forms the uniform heavy outer border and midline dorsal bar.
- Procedural **Dorsal Crescent Stripes (`crescents`)** generator along the body axis from `xHi` down to `xLo` using a local half-width function `halfFn(x)`:
  ```javascript
  function crescents(c, xHi, xLo, halfFn, k) {
    c.fillStyle = CUR.M;
    let xc = xHi;
    while (xc > xLo) {
      const A = halfFn(xc) * k - 1.5;
      if (A < 3) break;
      const Bf = A * -0.4, Tk = Math.max(3, A * 0.3), N = 14;
      const pt = (u, inner) => {
        const q = 1 - u * u;
        return [xc + Bf * q - (inner ? Tk * q : 0), u * A];
      };
      c.beginPath();
      for (let i = 0; i <= N; i++) {
        const [x, y] = pt(-1 + 2 * i / N, false);
        if (i) c.lineTo(x, y); else c.moveTo(x, y);
      }
      for (let i = N; i >= 0; i--) {
        const [x, y] = pt(-1 + 2 * i / N, true);
        c.lineTo(x, y);
      }
      c.closePath();
      c.fill();
      xc -= Tk * 2.2 + CUR.gap;
    }
  }
  ```

### 2. Clamped $C^1$ Pivot & Normal-Vector Spine Kinematics (`Diplodocus` / `Mosasaurus` / `Elasmosaurus`)
- **Straight Rest Pose (`CENTER_Y = 0`)**: Never hardcode a curved tail or neck from a screenshot into static coordinates.
- **Clamped $C^1$ Quadratic Envelope**:
  For the tail (`rx < tailPivotX`), compute normalized distance `u = (tailPivotX - rx) / tailLength` and multiply the wave by `env = u * u * (1.35 - 0.35 * u)`. At `u = 0` (where the tail exits the rigid hips), both displacement `cy = 0` and slope `d(cy)/dx = 0`, preventing any kink at the hip joint.
- **Normal-Vector Hull Thickness**:
  Compute local tangent angle `angle = Math.atan2(slope, 1.0)` and unit normal `(nx, ny) = (-Math.sin(angle), Math.cos(angle))`. Offset the upper and lower borders along `(x ∓ nx * hw, cy ∓ ny * hw)` so the tail/neck never thins or shears when bending.

### 3. Reusable Helper Primitives

#### A. Vine Leaf & Vine Thorn (`drawVineLeaf` & `drawVineThorn` — `Jack`)
```javascript
function drawVineLeaf(c, x, y, rot, sc) {
  c.save();
  c.translate(x, y);
  c.rotate(rot);
  c.scale(sc, sc);
  c.beginPath();
  c.moveTo(0, 0);
  c.quadraticCurveTo(12, -11, 24, -3);
  c.quadraticCurveTo(16, 8, 0, 0);
  c.closePath();
  c.fillStyle = PALETTE.stemFill;
  c.fill();
  c.lineWidth = 4.8;
  c.strokeStyle = PALETTE.stemStroke;
  c.stroke();
  c.restore();
}

function drawVineThorn(c, x, y, rot) {
  c.save();
  c.translate(x, y);
  c.rotate(rot);
  c.beginPath();
  c.moveTo(-4.2, 0);
  c.lineTo(0, -10.5);
  c.lineTo(4.2, 0);
  c.closePath();
  c.fillStyle = PALETTE.stemFill;
  c.fill();
  c.lineWidth = 3.5;
  c.strokeStyle = PALETTE.stemStroke;
  c.stroke();
  c.restore();
}
```

#### B. Fossil Tooth & Branching Stone Crack (`drawTooth` & `drawCrack` — `Fossil` / `Gravestone`)
```javascript
function drawTooth(c, x, y, angle, w, h, strokeW = 4.2) {
  c.save();
  c.translate(x, y);
  c.rotate(angle);
  c.beginPath();
  c.moveTo(-w * 0.5, 0);
  c.quadraticCurveTo(0, h * 1.15, w * 0.5, 0);
  c.closePath();
  c.fillStyle = COLORS.boneFill;
  c.fill();
  c.lineWidth = strokeW;
  c.strokeStyle = COLORS.boneStroke;
  c.lineJoin = 'round';
  c.lineCap = 'round';
  c.stroke();
  c.restore();
}

function drawCrack(c, mainPts, branchPts, col, mainW = 4.4, branchW = 3.2) {
  c.save();
  c.strokeStyle = col;
  c.lineCap = 'round';
  c.lineJoin = 'round';
  c.beginPath();
  c.moveTo(mainPts[0][0], mainPts[0][1]);
  for (let i = 1; i < mainPts.length; i++) c.lineTo(mainPts[i][0], mainPts[i][1]);
  c.lineWidth = mainW;
  c.stroke();

  if (branchPts && branchPts.length > 1) {
    c.beginPath();
    c.moveTo(branchPts[0][0], branchPts[0][1]);
    for (let i = 1; i < branchPts.length; i++) c.lineTo(branchPts[i][0], branchPts[i][1]);
    c.lineWidth = branchW;
    c.stroke();
  }
  c.restore();
}
```

#### C. 3-Phase Spell-Cast Swing Kinematics (`getCastKinematics` — `Witch Mob`)
```javascript
function getCastKinematics(t, phaseOffset = 0) {
  if (!state.animate) return { swing: 0, orbPulse: 1, castFlash: 0 };
  const cycle = (t * 0.95 + phaseOffset) % 1.0;
  let swing = 0, castFlash = 0;

  if (cycle < 0.35) {
    // Phase 1: Smoothstep wind-up pullback
    const u = cycle / 0.35;
    swing = -0.38 * (u * u * (3 - 2 * u));
  } else if (cycle < 0.55) {
    // Phase 2: Fast cubic ease-out forward strike + spell orb pulse
    const u = (cycle - 0.35) / 0.20;
    const ease = 1 - Math.pow(1 - u, 3);
    swing = -0.38 + 0.92 * ease;
    castFlash = Math.sin(u * Math.PI);
  } else {
    // Phase 3: Smooth recovery back to rest pose
    const u = (cycle - 0.55) / 0.45;
    swing = 0.54 * (1 - u * u * (3 - 2 * u));
  }

  const orbPulse = 1 + Math.sin(t * 6.0) * 0.12 + castFlash * 0.25;
  return { swing, orbPulse, castFlash };
}
```

---

## 6. The 5 Master Mob & Petal Archetypes

### Archetype 1: Dinosaurs & Vertebrate Beasts (`T-Rex`, `Tarbosaurus`, `Diplodocus`, `Mosasaurus`)
- **Strict 5-Layer Z-Order (Bottom to Top)**:
  1. **Layer 1 — Tail (`TAIL`)**: Anchored at `TAIL_PIVOT = -116`, rotated by `0.18 * Math.sin(w * 0.5 - 1)`, translated `-74`. Renders base tail, `crescents(c, 100, -100, tailHalf, 0.72)`, and midline `drawTailSpines`.
  2. **Layer 2 — Hind Legs (`LEG`)**: Mirrored across the Y-axis via `c.scale(1, d)` (`d = 1, -1`), stepping in opposite phase with `translate(LEG_X + d * 15 * Math.sin(ph), 0)` and `rotate(d * 0.07 * Math.sin(ph))`.
  3. **Layer 3 — Forelimbs (`ARM`)**: Anchored at `(26, d * 29)`, rendered via Double-Stroke with 2 sharp claws at the tip.
  4. **Layer 4 — Rigid Torso & Neck (`BODY`)**: Kept **100% rigid** at the origin. Overlaid with `crescents` stripes and midline elliptical dorsal scutes (`drawDorsalSpines`).
  5. **Layer 5 — Sculpted Head Block (`HEAD`)**: Anchored at `HEAD_PIVOT = 100`, nodding subtly (`0.07 * Math.sin(w * 0.5 + 0.8)`). Rendered symmetrically via `HEAD_HALF` + `c.scale(1, -1)`, decorated with paired nostrils, midline snout ridge, `snoutScutes`, temporal `hornlets`, and `lacrimal crests` (on `Tarbosaurus`).

### Archetype 2: Eyeless Notched-Mouth Predators (`Hel Spider` & `Vampire Bat`)
- **Mandatory Rules**:
  - Rotate the entire mob by `-45°` (`c.rotate(-Math.PI * 0.25)`).
  - **NEVER draw eyes on the carapace**: The predator's identity comes from a **crescent-notched anterior mouth cavity (`+X`)** formed by intersecting two opposite-winding circular arcs:
    ```javascript
    function traceNotchedBody(c) {
      c.beginPath();
      c.arc(0, 0, 31.0, 0.45, Math.PI * 2 - 0.45, false);
      c.arc(39.2, 0, 17.5, Math.PI + 0.84, Math.PI - 0.84, true);
      c.closePath();
    }
    ```
  - Inside the mouth cavity, render a row of **crimson teeth (`#810512` / `#A60D1E`)** and a pair of corner mandibles pulsing with `Math.sin(t * 5.5)`.
  - For **Spider Leg Spines**: Compute the exact point `(jx, jy)` and tangent angle `Math.atan2(ty, tx)` at parameter `u` along each quadratic Bézier leg curve `(x0, y0) -> (cx, cy) -> (x1, y1)`.
  - For **Vampire Bat Wings**: Use a **3-Scallop Curved Wing** contour with 2 finger-bone struts radiating from the elbow joint `(26, dir * 74)` and a crimson thumb claw at the apex.

### Archetype 3: Halloween & Humanoid Bosses (`Jack-o'-Lantern`, `Witch`, `Ghost`, `Pumpkin Candy Bucket`)
- **`Jack-o'-Lantern Scarecrow Reaper`**:
  - Decomposed into **4 independent parts** (`pos 0`: Purple Cloak -> `pos 1`: Left Vine Arm -> `pos 2`: Pumpkin Body + Carved Face + Straw Hat -> `pos 3`: Right Vine Arm + Reaper Scythe).
  - Keep the **Purple Cloak, Pumpkin Body, Carved Glowing Face, and Straw Hat 100% STATIC**. Only rotate the Left Vine Arm around `(-64, 6)` and the Right Vine Arm + Scythe around `(66, 8)`.
- **`Ghost Mob` (`#FFE767` / `#DAC558`)**:
  - Avoid any "Among Us" astronaut resemblance by rendering **2 small spectral wisp arms** on the sides, **4 asymmetric waving bottom shroud tails** (`w1, w2, w3` out of phase), **2 inward-slanted solid eyes (`-dir * 0.28`)**, a **W-shaped wavy mouth**, and **2 floating Soul Wisps**.
- **`Pumpkin Candy Bucket` (3-Layer Depth Sandwich)**:
  - **Layer 1 (Back)**: Arched bucket handle + dark hollowed top rim (`#7A3512` / `#2D1408`) + candy cluster (`Lollipop`, `Candy Corn`, `Wrapped Candy`, `Bone Candy`, `Eyeball Candy`) bobbing inside.
  - **Layer 2 (Middle)**: Front pumpkin wall whose upper rim dips down (`y = -29`) to **overlap the base of the candies**, creating true interior depth.
  - **Layer 3 (Front)**: Carved jack-o'-lantern eyes, nose, and mouth on the front wall.

### Archetype 4: Multi-Variant Fossils & Gravestones (`Fossil 5 Variants` & `Gravestone 3 Variants`)
- **`Fossil` (`#CCCCCC` fill, `#AAAAAA` stroke, `#A3A3A3` sockets)**:
  - Always draw **teeth (`drawTooth`) underneath** before drawing the skull contour on top so tooth roots are cleanly hidden.
  - Use `clip()` on the skull contour to render recessed `#A3A3A3` eye orbits, nasal cavities, and temporal fenestrae.
  - For **Ammonite (Variant 3)**, trace a logarithmic spiral `rOut = 6.2 * Math.exp(0.195 * th)` (`th` from `0` to `3.55 * Math.PI`) with warm limestone hues (`#D7CEC0` / `#B2A898` / `#A09686`) and 12 curved septa chambers.
- **`Gravestone` (Arched Headstone, Runic Obelisk, Stone Sarcophagus)**:
  - Carve V-shaped chips directly into the outer polygon contour and add branching cracks via `drawCrack()`.

### Archetype 5: `200x200` Slot Petals (`Scythe Petal` & `CandyH 3-Candy Cluster`)
- **`Scythe Petal` (Extra-Long Blade)**:
  - Position the top of the shaft in the upper-left quadrant `(-46, -48)` sloping down to `(-14, 66)` so the **crescent blade sweeps across the entire upper-right expanse (`x = -38` to `x = +74`)** while staying 100% inside the `[-76, +76]` safe zone.
- **`CandyH Petal` (1 Petal Containing 3 Candies)**:
  - Arrange 3 candies in a **balanced triangular cluster** around `(0, 0)`: Swirl Lollipop at `(-26, -14)` (`-0.42 rad`), Candy Corn at `(29, -12)` (`+0.36 rad`), and Wrapped Twist Candy horizontally at the base `(2, 29)` (`-0.16 rad`).

---

## 7. Zero-Lag 60 FPS `biggRoff.ioV2` Spritesheet Cache Architecture ("Bake-Once, Transform-Many")

Whenever a mob is designed for or exported to `D:\Roff.io\biggRoff.ioV2`, structure both the HTML5 Canvas preview and the C code around **Multi-Part Spritesheet Baking**:

### 1. Why "Bake-Once, Transform-Many" Eliminates FPS Drops
- In `biggRoff.ioV2`, `Client/Renderer/Renderer.h` streams drawing commands from C/WASM to JS Canvas 2D through a ring buffer (`INSTRUCTION_QUEUE_MAX_SIZE = 65536`).
- Setting `use_cache = 0` in `RenderMob.c` forces the engine to push dozens of Bézier curves and `stroke()` calls per mob every single frame, saturating the WASM queue and dropping FPS when many mobs spawn—even at small sizes.
- Splitting the mob into **static part functions** `void rr_<mob>_<part>_draw(struct rr_renderer *renderer)` (with no `raw_time` parameter) and baking them once at startup via `rr_renderer_spritesheet_init()` in `RenderMobs.c` means runtime rendering (`use_cache = 1`) costs **only 1 `drawImage` (`render_sprite_from_cache`) call per part**!

### 2. Golden Rule for Pivot Placement & Unclipped Spritesheet Dimensions `(W, H)`
1. **Pivot at Local `(0, 0)`**:
   - Every static part (cloak, body) has its center at `(0, 0)`.
   - Every moving appendage (left arm, right arm + weapon, wing, leg, tail) MUST have its **rotation joint placed at local `(0, 0)`**.
2. **Symmetrical Bounding-Box Formula for `(W, H)`**:
   - `rr_renderer_spritesheet_init` places local `(0, 0)` at the exact center `(W / 2, H / 2)` of the sub-canvas.
   - If a part's geometry (including `lineWidth / 2`) spans `[x_min, x_max]` and `[y_min, y_max]` around `(0, 0)`, its spritesheet dimensions `(W, H)` **MUST** satisfy:
     - `W >= 2 * max(|x_min|, |x_max|) + 16` (rounded up to an even integer)
     - `H >= 2 * max(|y_min|, |y_max|) + 16` (rounded up to an even integer)

### 3. Synchronized `MOB_SPRITES` Architecture in HTML5 Canvas
Structure the HTML5 Canvas code to mirror `RenderMobs.c` 1:1:

```javascript
function rr_mob_cloak_draw(c)     { /* Static back layer centered at (0,0) */ }
function rr_mob_left_arm_draw(c)  { /* Left arm with shoulder pivot at (0,0) */ }
function rr_mob_body_draw(c)      { /* Static body + face + hat centered at (0,0) */ }
function rr_mob_right_arm_draw(c) { /* Right arm + weapon with shoulder pivot at (0,0) */ }

const MOB_SPRITES = {
  dpr: 2.0,
  parts: [
    { w: 200, h: 200, render: rr_mob_cloak_draw,     canvas: null },
    { w: 192, h: 144, render: rr_mob_left_arm_draw,  canvas: null },
    { w: 200, h: 240, render: rr_mob_body_draw,      canvas: null },
    { w: 320, h: 280, render: rr_mob_right_arm_draw, canvas: null }
  ]
};

function initMobSpritesheetCache() {
  for (const part of MOB_SPRITES.parts) {
    const cv = document.createElement('canvas');
    cv.width = part.w * MOB_SPRITES.dpr;
    cv.height = part.h * MOB_SPRITES.dpr;
    const offCtx = cv.getContext('2d');
    offCtx.scale(MOB_SPRITES.dpr, MOB_SPRITES.dpr);
    offCtx.translate(part.w * 0.5, part.h * 0.5);
    part.render(offCtx);
    part.canvas = cv;
  }
}

function render_sprite(c, pos) {
  const part = MOB_SPRITES.parts[pos];
  c.drawImage(part.canvas, -part.w * 0.5, -part.h * 0.5, part.w, part.h);
}
```

### 4. The 5 Required C Engine Files in `D:\Roff.io\biggRoff.ioV2`
When exporting a mob to C, always generate or update these 5 files in sync:
1. **`Client/Assets/Mob/<MobName>.h`**: Declare the static part functions `void rr_<mob>_<part>_draw(struct rr_renderer *renderer);` along with `rr_<mob>_draw` and `rr_<mob>_static_draw`.
2. **`Client/Assets/Mob/<MobName>.c`**: Implement each static part function using `rr_renderer_*` calls with `0xffRRGGBB` colors, constant coordinates around `(0, 0)`, and zero debug probes.
3. **`Client/Assets/Render.h`**: Add prototypes for `rr_<mob>_<part>_draw(struct rr_renderer *);`.
4. **`Client/Assets/RenderMobs.c`**:
   - In `rr_renderer_draw_mob()`: Assemble the mob using `render_sprite(renderer, id, pos, flags)` with `rr_renderer_translate` and `rr_renderer_rotate` around each joint.
   - In `rr_renderer_mob_cache_init()`: Register the parts in `rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_<mob>], NULL, W0, H0, fn0, W1, H1, fn1, ..., 0);`.
5. **`Client/Renderer/RenderMob.c`**: Ensure `mob->id == rr_mob_id_<mob>` is **removed** from the `if (...) use_cache = 0;` override list so `use_cache` remains `1` during normal rendering.
