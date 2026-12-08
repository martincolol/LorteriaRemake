# Potion Tooltip Text Fix - Root Cause, Second Cause, and Deployment

Date: 2026-10-28
Scope: Client only. Two source files plus the deployed web build.
Status: Implemented, built, deployed and verified. Runtime game testing was not performed (per project rule 2).
Follows: `Save Completed and Corrected Tasks/2026-10-27_Fix_Potion_Tooltip_Garbage_Text.md`

## 1. Why the previous fix looked like it did nothing

The first report fixed the real code bug (stack pointers stored by
`rr_ui_text_init`). The user still saw the same garbage. Three separate reasons
were found.

### 1.1 The fix was never deployed

`start-all.sh` serves the game from:

```sh
WEB_DIR="/mnt/d/Roff.io/biggRoff.ioV2/Client/public"
python3 -m http.server 8080 --bind 0.0.0.0
```

`build_client.sh` is the only script that copies build output there. It was
never run after the fix, so the folder still contained the 11:35 build:

```
Client/public/rrolf-client.wasm   2,628,266 bytes   10/27/2026 11:35:40 AM   <- old
Client/build/rrolf-client.wasm    2,384,238 bytes   10/27/2026 22:43        <- new, unused
```

The browser therefore kept running the pre-fix client no matter how many times
the page was reloaded.

### 1.2 The cache-buster could never change

`update-all.sh` bumps the version with:

```sh
TS=$(date +%Y%m%d%H%M%S)
sed -i -E "s/v=[0-9]+/v=${TS}/g" Client/public/index.html
```

but `index.html` contained a **non-numeric** token:

```html
<script src="rrolf-client.js?v=ocean_hell_eggs_20261027_01" ...></script>
...
return path + "?v=ocean_hell_eggs_20261027_01";
```

`v=[0-9]+` cannot match `v=ocean_...`, so the sed silently did nothing. Even a
correct rebuild would have left the browser on the cached JavaScript and the
cached wasm (the wasm URL is cache-busted through `Module.locateFile`, which
reads the same token).

### 1.3 A leftover emoji in the potion flow

`Client/Ui/InGame/PotionBuffDisplay.c:491` rendered:

```c
rr_renderer_fill_text(r, "⚠️ This potion type is already active!", ...);
```

The renderer draws with `"<size>px Ubuntu"` and no emoji fallback family, so
U+26A0 + U+FE0F can render as tofu or as an unrelated glyph. It also violates
project rule 5 (English text, no emoji icons).

## 2. Changes

### 2.1 `Client/Ui/TitleScreen/Inventory.c` (already applied yesterday)

`potion_tooltip_init()` formatted the bonus and duration strings into stack
arrays and handed those pointers to `rr_ui_text_init()`, which stores the
pointer without copying (`Client/Ui/Text.c:82`). The tooltip is cached forever
in `s_potion_tooltips[7][rr_rarity_id_max]`, so both strings dangled.

Fixed by handing the UI heap copies:

```c
char *pdesc_text = strdup(pdesc);
char *dur_text = strdup(dur_str);
```

### 2.2 `Client/Ui/InGame/PotionBuffDisplay.c`

```diff
-        rr_renderer_fill_text(r, "⚠️ This potion type is already active!", 0, -half_h + 58.0f);
+        rr_renderer_fill_text(r, "This potion type is already active!", 0, -half_h + 58.0f);
```

### 2.3 Deployment

`C:\Users\admin\AppData\Local\Temp\opencode\deploy_client.sh`:

```sh
for DIR in "$ROOT/Client/public" "$ROOT/public"; do
    cp -f "$BUILD/rrolf-client.js" "$BUILD/rrolf-client.wasm" "$DIR/"
    sed -i -E "s/\?v=[A-Za-z0-9_]+/?v=${VERSION}/g" "$DIR/index.html"
done
```

The version token is now numeric (`v=20261028100824`), which is exactly what
`update-all.sh` expects, so future `update-all.sh` runs will correctly bust the
cache.

## 3. Verification

### 3.1 Build

```
[  0%] Building C object CMakeFiles/rrolf-client.dir/Ui/InGame/PotionBuffDisplay.c.obj
[  1%] Linking C executable rrolf-client.js
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

```
node --check rrolf-client.js   -> JS_SYNTAX_OK
WebAssembly.validate(wasm)     -> true
rrolf-client.wasm              -> 2,384,235 bytes
rrolf-client.js                -> 19,320 bytes
SHA-256 wasm 28a7f035fa569fc6cd7c90e402f06586c1ca66ce9f3c9b47216f785f7e5a0fbc
SHA-256 js   edbae818c57e12cfb8b254bbda88a355dc587a2879aecf9f7fb039a9618a278e
```

### 3.2 The deployed binary really contains both fixes

```
deployed wasm bytes: 2384235
has fix string "This potion type is already active!": 1
has emoji bytes (E2 9A A0): 0
has tooltip hint "Click to drink potion": 1
```

### 3.3 Deployed files are identical to the build output

```
28a7f035fa569fc6cd7c90e402f06586c1ca66ce9f3c9b47216f785f7e5a0fbc  Client/public/rrolf-client.wasm
28a7f035fa569fc6cd7c90e402f06586c1ca66ce9f3c9b47216f785f7e5a0fbc  public/rrolf-client.wasm
28a7f035fa569fc6cd7c90e402f06586c1ca66ce9f3c9b47216f785f7e5a0fbc  Client/build/rrolf-client.wasm

edbae818c57e12cfb8b254bbda88a355dc587a2879aecf9f7fb039a9618a278e  Client/public/rrolf-client.js
edbae818c57e12cfb8b254bbda88a355dc587a2879aecf9f7fb039a9618a278e  public/rrolf-client.js
edbae818c57e12cfb8b254bbda88a355dc587a2879aecf9f7fb039a9618a278e  Client/build/rrolf-client.js
```

```
Client/public/index.html   2,755 bytes   10/28/2026 10:08:25 AM
Client/public/rrolf-client.js     19,320   10/28/2026 10:08:24 AM
Client/public/rrolf-client.wasm 2,384,235   10/28/2026 10:08:24 AM
public/index.html          3,032 bytes   10/28/2026 10:08:25 AM
public/rrolf-client.js            19,320   10/28/2026 10:08:25 AM
public/rrolf-client.wasm       2,384,235   10/28/2026 10:08:25 AM
```

Both `index.html` files now carry `?v=20261028100824` in the script tag and in
`Module.locateFile`, so the JavaScript and the wasm are fetched fresh together.

### 3.4 Static checks

Potion tooltip audit:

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

Non-ASCII scan of the potion UI files:

```
Client/Ui/InGame/PotionBuffDisplay.c
  no non-ASCII inside string literals
```

Compile check with implicit-declaration treated as an error (to prove `strdup`
is properly declared under this project's flags):

```
emcc ... -Wall -Wextra -Werror=implicit-function-declaration -fsyntax-only Client/Ui/TitleScreen/Inventory.c
  -> only a pre-existing "unused parameter" warning, EXIT=0

emcc ... -fsyntax-only Client/Ui/InGame/PotionBuffDisplay.c
  -> 4 pre-existing warnings (unused variables), EXIT=0
```

No file besides the two touched ones changed:

```
10/28/2026 10:06:31 AM   26,260   Client/Ui/InGame/PotionBuffDisplay.c
```

(`Inventory.c` was changed on 2026-10-27 at 22:56.)

## 4. What the user has to do

The web server was not running when this was verified
(`http://localhost:8080/rrolf-client.wasm` refused the connection). After
starting the game normally (`BAT_GAME.bat`), the browser must load the new
version token once. A normal reload is enough, because the URL changed; `Ctrl+F5`
also works.

## 5. Backups

```
C:\Users\admin\Downloads\backupfile\PotionTooltip_2026-10-27\Client\Ui\TitleScreen\Inventory.c
C:\Users\admin\Downloads\backupfile\PotionTooltip_2026-10-27\Client\Ui\InGame\PotionBuffDisplay.c
```

SHA-256 before:

```
5BCE82559C20D9DAB626AB8CBAA0D82AB8909FF511A4F9CC1BFCF32900E7ECA4  Client/Ui/TitleScreen/Inventory.c
446F5FD2C4AACF3120990AC21489084C43AB5EDF5CEA6F34D2CB8209A847D309  Client/Ui/InGame/PotionBuffDisplay.c
```

SHA-256 after:

```
eae7f02b2595544f826b1267f7b38524ba4581e20bd0f3078bbeb36f4bf7e55c  Client/Ui/TitleScreen/Inventory.c
```

Rollback: copy the two backup files back, rebuild with
`C:\Users\admin\AppData\Local\Temp\opencode\build_phaseb.sh`, then run
`C:\Users\admin\AppData\Local\Temp\opencode\deploy_client.sh`.

## 6. Note about what else this deploy contains

The deployed wasm is the current `Client/build` output, so it also carries the
three RAM phases that were built earlier and never shipped:

- Phase A: per-frame Canvas save-state leak fix.
- Phase B: petal cache 256 -> 128, four unused prop sheets removed, device pixel
  ratio capped at 2.0.
- Phase C: spritesheet shelf packing.

All three were built and statically verified, but none of them has been tested
in the running game yet.

## 7. Remaining emoji in the potion/witch UI (not changed)

Still present, left alone because they belong to other screens and changing them
would alter that layout:

```
Client/Ui/TitleScreen/Inventory.c:782,783   "🧪 >"
Client/Ui/TitleScreen/Inventory.c:810,811   "< 🌸"
Client/Ui/InGame/WitchDialogue.c:222,401,707,892,895,939,1158
Client/Ui/InGame/WitchCrafting.c:135,175,250,372
```

If any of these render as tofu on the user's machine, the same treatment
(replace with plain English text) can be applied on request.
