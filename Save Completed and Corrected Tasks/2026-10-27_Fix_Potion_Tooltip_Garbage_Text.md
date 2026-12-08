# Fix Potion Tooltip Garbage Text (dangling stack strings)

Date: 2026-10-27
Scope: Client only (1 file: `Client/Ui/TitleScreen/Inventory.c`). No server, shared, asset, `Client/CMakeLists.txt` or `Client/public/` changes.
Status: Implemented and built successfully. Runtime game testing was not performed (per project rule 2).

## 1. Reported problem

Hovering a potion in the Title Screen inventory showed a corrupted description
line, for example for the Fortune Potion:

```
Fortune Potion  x5557
Rare
<garbage: diamonds with question marks, "w?yB w">
Click to drink potion
```

The title, the rarity name and the "Click to drink potion" hint rendered
correctly; the bonus line (and the duration line, which came out blank) did not.

## 2. Root cause

`rr_ui_text_init()` **stores the pointer** it is given. It never copies the
string:

```c
// Client/Ui/Text.c:72-85
struct rr_ui_element *rr_ui_text_init(char const *text, float size,
                                      uint32_t fill)
{
    ...
    data->text = text;          // <-- pointer stored, no copy
    this->on_render = text_on_render;
    return this;
}
```

`text_on_render()` then reads that pointer on every frame:

```c
// Client/Ui/Text.c:36-37
data->cached_width = rr_renderer_get_text_size(data->text);
```

`potion_tooltip_init()` built the bonus and duration strings in **stack
buffers** and passed those buffers straight to the UI:

```c
// Client/Ui/TitleScreen/Inventory.c (before)
char pdesc[64];
char dur_str[32];
snprintf(pdesc, sizeof(pdesc), "+%d%% Rare Drop Luck", buff_pct);
snprintf(dur_str, sizeof(dur_str), "Duration: %dm", base_dur / 60);
...
rr_ui_text_init(pdesc, 14, 0xff81c784)
rr_ui_text_init(dur_str, 13, 0xffb0bec5)
```

The tooltip is cached for the entire session:

```c
// Client/Ui/TitleScreen/Inventory.c:597-603
if (!s_potion_tooltips[data->id][data->rarity])
    s_potion_tooltips[data->id][data->rarity] = potion_tooltip_init(...);
```

So the moment `potion_tooltip_init()` returns, both pointers dangle. Any later
function that reuses that stack region overwrites the bytes, and the tooltip
renders whatever is there - random memory decoded as UTF-8, which is exactly the
diamond-with-question-mark glyphs in the report. This is also why the bug is
non-deterministic and different per potion and per session.

The other tooltip families were already correct:

- `Client/Ui/Tooltip/Petal.c` allocates `hp`, `dmg` and every `extra` string
  with `malloc` (lines 151, 163, 239, ...).
- `Client/Ui/Tooltip/Mob.c` uses `strdup` for every formatted fragment
  (lines 67, 84, 102, ...).
- `Client/Ui/Tooltip/Squad.c` and `Client/Ui/InGame/Chat.c` pass persistent
  struct fields or heap buffers.

The potion tooltip was the only one of this class still passing stack memory.

## 3. Reproduction (native, no game runtime needed)

`C:\Users\admin\AppData\Local\Temp\opencode\test_dangling_text.c` mirrors the
exact pattern: a `text_init()` that stores the pointer, and a tooltip factory
that formats into stack arrays. Two tooltips are created in sequence, then both
are read back.

```
$ gcc -O0 -Wall -Wextra -o test_dangling_text test_dangling_text.c && ./test_dangling_text
Fortune tooltip created first:
  inside init Rare Drop Luck pdesc=[+20% Rare Drop Luck]
Strength tooltip created second (same stack slots):
  inside init Petal & Body Damage pdesc=[+20% Petal & Body Damage]

Both tooltips rendered later:
  fortune  text = [\xef\xbf\xbd5\xef\xbf\xbdz:}]
  strength text = [\xef\xbf\xbd5\xef\xbf\xbdz:}]

Expected:
  fortune  = [+20% Rare Drop Luck]
  strength = [+20% Petal & Body Damage]
```

`\xef\xbf\xbd` is U+FFFD REPLACEMENT CHARACTER, the same glyph family visible
in the reported screenshot. This confirms the mechanism.

## 4. Fix

Keep the formatting buffers (so all `snprintf` calls and their sizes stay
untouched) and hand the UI heap copies that live as long as the cached tooltip:

```c
// Client/Ui/TitleScreen/Inventory.c (after, lines 554-560)
// rr_ui_text_init() stores the pointer instead of copying the string, and
// these tooltips are cached for the whole session (see s_potion_tooltips),
// so the text must outlive this function. Passing the stack buffers
// directly made the description and duration render as garbage once the
// stack was reused. Petal.c and Mob.c also hand the UI heap strings.
char *pdesc_text = strdup(pdesc);
char *dur_text = strdup(dur_str);
```

and pass `pdesc_text` / `dur_text` instead of `pdesc` / `dur_str`.

This follows the existing pattern in `Petal.c` and `Mob.c`. The tooltips are
created at most once per `(potion, rarity)` pair and cached forever, so the
allocations are bounded: at most `7 * 10 = 70` tooltips, each with 64 + 32
bytes, roughly 6.7 KB total, allocated once and never re-allocated.

Diff (13 added lines, 2 changed lines, nothing else touched):

```diff
@@ -551,6 +551,14 @@
     else
         snprintf(dur_str, sizeof(dur_str), "Duration: %dm %02ds", base_dur / 60, base_dur % 60);

+    // rr_ui_text_init() stores the pointer instead of copying the string, and
+    // these tooltips are cached for the whole session (see s_potion_tooltips),
+    // so the text must outlive this function. Passing the stack buffers
+    // directly made the description and duration render as garbage once the
+    // stack was reused. Petal.c and Mob.c also hand the UI heap strings.
+    char *pdesc_text = strdup(pdesc);
+    char *dur_text = strdup(dur_str);
+
     struct rr_ui_element *this = rr_ui_set_background(
@@ -565,8 +573,9 @@
             rr_ui_static_space_init(6),
-            rr_ui_set_justify(rr_ui_text_init(pdesc, 14, 0xff81c784), -1, 0),
-            rr_ui_set_justify(rr_ui_text_init(dur_str, 13, 0xffb0bec5), -1, 0),
+            rr_ui_set_justify(rr_ui_text_init(pdesc_text, 14, 0xff81c784), -1,
+                              0),
+            rr_ui_set_justify(rr_ui_text_init(dur_text, 13, 0xffb0bec5), -1, 0),
```

## 5. Verification

### 5.1 Fix simulation

`C:\Users\admin\AppData\Local\Temp\opencode\test_fixed_text.c` applies the same
`strdup` fix to the same mock:

```
fortune  text = [+20% Rare Drop Luck]
strength text = [+20% Petal & Body Damage]
RESULT: TEXT PERSISTS CORRECTLY
```

### 5.2 Static audit of `potion_tooltip_init`

`C:\Users\admin\AppData\Local\Temp\opencode\check_potion_tooltip.py` parses the
real function body, finds the stack arrays, the heap copies, and every
`rr_ui_text_init()` call:

```
potion_tooltip_init starts at line 502, 85 lines
stack buffers : ['dur_str', 'pdesc']
heap buffers  : ['dur_text', 'pdesc_text']

rr_ui_text_init calls in potion_tooltip_init: 6
  PASS:                      (literal/static)
  PASS: pname                (persistent pointer)
  PASS: RR_RARITY_NAMES[rarity] (static table)
  PASS: pdesc_text           (heap copy (persistent))
  PASS: dur_text             (heap copy (persistent))
  PASS: "Click to drink potion" (string literal)

RESULT: ALL CHECKS PASSED
```

The checker also fails if `rr_ui_text_init(pdesc, ...)` or
`rr_ui_text_init(dur_str, ...)` ever comes back. It does not.

### 5.3 No other tooltip of this class is broken

Every `rr_ui_text_init()` call in `Client/` was scanned for a non-literal first
argument. The remaining ones pass persistent memory: `malloc`/`strdup` results,
`game->*` fields, `struct rr_squad_member` fields, `RR_*` static tables, or
function parameters whose call sites are all literals.

### 5.4 Build

Toolchain: emsdk 6.0.5 (`/root/emsdk/emsdk_env.sh`).

```
[  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/TitleScreen/Inventory.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

Artifact checks:

```
node --check rrolf-client.js      -> JS_SYNTAX_OK
WebAssembly.validate(wasm)        -> true
rrolf-client.wasm                 -> 2,384,248 bytes   (was 2,384,238, +10)
rrolf-client.js                   -> 19,320 bytes      (unchanged)
SHA-256 wasm 819E4CB1D95F72F04221181D9EACFB1C44740E739E049729606B55475B3F2D24
SHA-256 js   A4AEABDEA984F18D524356F6A946BD3A5177A7AC919C82A708651126D6F1018E
```

No compiler warnings were emitted for the changed file.

### 5.5 Nothing was deployed

```
D:\Roff.io\biggRoff.ioV2\Client\public\rrolf-client.wasm   2,628,266   10/27/2026 11:35:40 AM
D:\Roff.io\biggRoff.ioV2\Client\public\rrolf-client.js        19,423   10/27/2026 11:35:40 AM
D:\Roff.io\biggRoff.ioV2\public\rrolf-client.wasm           2,628,266   10/27/2026 11:35:41 AM
D:\Roff.io\biggRoff.ioV2\public\rrolf-client.js                19,423   10/27/2026 11:35:41 AM
```

Both `public` folders still hold the older 11:35 build, untouched.

## 6. Expected visible result after deploying

All seven potion ids across every rarity now show stable text, for example:

```
Fortune Potion  x5557
Rare
+6% Rare Drop Luck
Duration: 5m
Click to drink potion
```

The bonus percentage is `2 + 2 * rarity_index` and the duration is
`300 + 30 * rarity_index` seconds, unchanged from the previous logic.

## 7. Related risk noted but not changed

`rr_ui_text_init()` not copying its input is a footgun that has now bitten once.
Making it always copy would require adding an ownership flag plus a free in the
element destructor, touching every UI element in the game. That is a larger
refactor with no visual benefit, so it was deliberately left alone; the local
fix matches how every other tooltip already behaves. If more tooltips start
showing garbage, the same audit script can be re-run.

## 8. Backup and rollback

```
C:\Users\admin\Downloads\backupfile\PotionTooltip_2026-10-27\Client\Ui\TitleScreen\Inventory.c
```

SHA-256 before:

```
5BCE82559C20D9DAB626AB8CBAA0D82AB8909FF511A4F9CC1BFCF32900E7ECA4  Client/Ui/TitleScreen/Inventory.c
```

SHA-256 after:

```
eae7f02b2595544f826b1267f7b38524ba4581e20bd0f3078bbeb36f4bf7e55c  Client/Ui/TitleScreen/Inventory.c
```

Rollback:

```
copy "C:\Users\admin\Downloads\backupfile\PotionTooltip_2026-10-27\Client\Ui\TitleScreen\Inventory.c" ^
     "D:\Roff.io\biggRoff.ioV2\Client\Ui\TitleScreen\Inventory.c"
```

Then rebuild with emsdk 6.0.5 using
`C:\Users\admin\AppData\Local\Temp\opencode\build_phaseb.sh`.
