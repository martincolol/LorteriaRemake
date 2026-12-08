# Daily Streak Rework - Chest Every 7 Days, Growing Cooldown, Dev Commands, Drop Buff HUD

Date: 2026-10-29
Scope: Server, Client (WebAssembly UI), Shared drop logic
Status: Implemented, built, deployed. Gameplay not tested (per project rule).

## 1. Requested behavior

- Every 7 days the streak gives a chest that opens for exactly 100 stars.
- Each streak claim makes the next cooldown 5 minutes longer.
- Dev commands with `/help` entries and chat autocomplete:
  - `/setdaystreak` / `/sdt` `[player|all] <day>`
  - `/Bonus` / `/bonus` `[player|all] <x drop> <hours>`
  - `/removebouns` / `/rmb` `[player|all]`
  - `/star` `[player|all] <amount>`
- Drop bonus gets an in-game HUD icon like the Sponge icon: remaining time on top, multiplier inside.

## 2. Streak cooldown

New shared helper `rr_daily_streak_cooldown_seconds()` in `Server/Client.c`,
declared in `Server/Client.h`, used by both the claim handler and the sync packet:

```c
uint32_t rr_daily_streak_cooldown_seconds(uint32_t streak_count)
{
    if (streak_count > 28)
        streak_count = 28;
    return 86400u + 300u * streak_count;
}
```

| After claiming | Next claim available after |
|---|---|
| Day 1 | 24h 05m |
| Day 7 | 24h 35m |
| Day 14 | 25h 10m |
| Day 21 | 25h 45m |
| Day 28 | 26h 20m |

The 48 hour streak reset is unchanged (kept as requested), so MasterServer
needed no change. When the 28 day cycle restarts, the cooldown returns to
24h 05m because it is derived from the current cycle day count; this can be
changed later without any protocol change.

## 3. Chest reward

`Server/Server.c` claim handler:

```c
uint32_t stars_gain;
if (day_num % 7 == 0)
{
    // Every 7th day the streak gives a chest worth 100 stars.
    stars_gain = 100;
}
else
{
    uint32_t base_stars = week + 1;
    stars_gain = (day_of_week == 5 || day_of_week == 6)
                     ? (base_stars * 2) : base_stars;
}
```

Days 7, 14, 21 and 28 award 100 stars instead of the small star amount.
The existing 2x/3x/4x drop buff reward is still granted on every claim.

Client track (`Client/Ui/TitleScreen/DailyStreak.c`):

- Milestone cards now show `+100` under the spooky chest.
- Compact card button shows `OPEN CHEST - 100 STARS` when the next claim is a
  chest day, otherwise `CLAIM REWARD!`.
- Compact card adds a golden line: `Chest ready: 100 stars` or
  `Chest in N days (100 stars)`.

## 4. Dev commands

All are inside the existing `client->dev` block, so they are dev-only.
All names are matched case-insensitively on the server (`/Bonus`, `/bonus`,
`/SDT` all work). Chat autocomplete lowercases the command too.

### `/setdaystreak` (alias `/sdt`)

```
/sdt <day>                -> yourself
/sdt all <day>            -> every player currently on the server
/sdt <player> <day>       -> that player
```

- `day` is 0-27. `0` resets to "no day claimed yet".
- Sets the day count, updates max streak, clears `daily_last_claim_time`
  (so the next claim is available immediately), syncs and saves.

### `/bonus` (alias `/Bonus`)

```
/bonus <x> <hours>            -> yourself
/bonus all <x> <hours>        -> every player on the server
/bonus <player> <x> <hours>   -> that player
```

- `x` is a whole number 2-10.
- `hours` accepts decimals, 0.1-720.
- Overwrites any existing drop buff and persists it.

### `/removebouns` (aliases `/rmb`, `/removebonus`)

```
/rmb            -> yourself
/rmb all        -> every player on the server
/rmb <player>   -> that player
```

Sets multiplier to 1 and expiry to 0.

### `/star`

```
/star <amount>              -> yourself
/star all <amount>          -> every player on the server
/star <player> <amount>     -> that player
```

- Amount is 1-1,000,000,000 and is added to the player's star balance.
- Saturates at `UINT32_MAX` instead of overflowing.

### Help and autocomplete

- `/help` dev section lists all four commands with examples.
- `Client/Ui/InGame/Chat.c` command list now includes:
  `sdt`, `setdaystreak`, `bonus`, `removebouns`, `rmb`, `star`.
- Argument suggestions: `all` + online names, days `1/7/14/21/28`,
  multipliers `2/3/4/5/10`, hours `1/6/12/24/72/168`, star amounts.

## 5. Drop buff HUD icon

New file `Client/Ui/InGame/DropBuffDisplay.c`:

- Circular badge, radius 18, dark green fill `#2E7D32`, border `#66BB6A`.
- Multiplier text inside the circle (`2x` ... `10x`).
- Remaining time above the circle (`59m`, `1h 59m`, `23h`), same stroke
  style as the Sponge counter.
- Hover tooltip: `Drop Bonus` / `Increases mob drops while active`.
- Hidden automatically when the buff expires.
- Scales with `renderer->scale`, same as the Sponge icon, so it stays
  correct on every screen size including mobile.

Buff row ordering updated to rank 0 (leftmost) in:

- `Client/Ui/InGame/SpongeDisplay.c`
- `Client/Ui/InGame/PotionBuffDisplay.c`
- `Client/Ui/InGame/OasisIndicator.c`

Also fixed an existing inconsistency: two files counted potions 1-5 while
`PotionBuffDisplay` counted 1-6, so Iron Skin did not push the other icons.
All three now count 1-6.

## 6. Drop cap

`Shared/Component/Mob.c`:

- Max drop multiplier raised from 4 to 10.
- Spawn buffers raised from 32 to 64 entries.
- All `count < 32` guards changed to `count < 64`.

## 7. Files changed

| File | Change |
|---|---|
| `Server/Server.c` | Cooldown use, chest stars, 4 commands, `/help` |
| `Server/Client.c` | Shared cooldown helper, sync uses it |
| `Server/Client.h` | Helper declaration |
| `Client/Ui/InGame/DropBuffDisplay.c` | New HUD icon |
| `Client/Ui/InGame/SpongeDisplay.c` | Buff row rank, potion count fix |
| `Client/Ui/InGame/PotionBuffDisplay.c` | Buff row rank |
| `Client/Ui/InGame/OasisIndicator.c` | Buff row rank, potion count fix |
| `Client/Ui/TitleScreen/DailyStreak.c` | 100 star chest, chest status text |
| `Client/Ui/InGame/Chat.c` | Command list, argument suggestions, case-insensitive command |
| `Client/Ui/Ui.h` | New declarations |
| `Client/Game.c` | Register drop HUD element |
| `Client/CMakeLists.txt` | Compile new source |
| `Shared/Component/Mob.c` | Cap 10, buffers 64 |
| `Client/public/index.html` | Cache-bust `v=20261029073800` |
| `public/index.html` | Cache-bust `v=20261029073800` |

No wire protocol change. No MasterServer change.

## 8. Build and deploy evidence

Server build:

```
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

Client build:

```
[100%] Built target rrolf-client
CLIENT_BUILD_OK
```

Binary artifacts:

```
Server/build/rrolf-server        1,264,736 bytes  sha256 84c7cf765deef767a167c3bf3acf9c89556ec8246729285715bf260874156310
Client/public/rrolf-client.wasm  2,391,222 bytes  sha256 78f66d5a0da3a8838004f3facd291ec187abfd8560efcb0e1859546123ad2705
Client/build/rrolf-client.wasm   2,391,222 bytes  sha256 78f66d5a0da3a8838004f3facd291ec187abfd8560efcb0e1859546123ad2705
public/rrolf-client.wasm         2,391,222 bytes  sha256 78f66d5a0da3a8838004f3facd291ec187abfd8560efcb0e1859546123ad2705
```

Compiled symbols verified in the artifacts:

```
$ grep -c 'Drop Bonus' Client/build/rrolf-client.wasm
1
$ grep -c 'OPEN CHEST - 100 STARS' Client/build/rrolf-client.wasm
1
$ strings Server/build/rrolf-server | grep -E 'setdaystreak|removebouns|Gave you %llu stars'
/setdaystreak [player|all] <day 0-27>  (alias /sdt)
/removebouns [player|all]  (alias /rmb)
setdaystreak
removebouns
Gave you %llu stars.
$ strings Server/build/rrolf-server | grep -E 'Gave you x|/bonus \[player'
/bonus [player|all] <2-10> <hours>
Gave you x%ld drops for %g hours.
```

Running processes:

```
963  node main.js
964  bash -c while true; do ./rrolf-server ... watchdog
965  python3 -m http.server 8080 --bind 0.0.0.0
978  ./rrolf-server
```

Listeners:

```
0.0.0.0:1234   game server
*:55554        master server
0.0.0.0:8080   web client
```

Game server log confirms API connection:

```
connected to api server
```

## 9. Backup and rollback

Backup of all 15 touched files, mirroring the project tree:

```
C:\Users\admin\Downloads\backupfile\DailyStreak_2026-10-28\
```

Full unified diff of every change:

```
C:\Users\admin\Downloads\backupfile\DailyStreak_2026-10-28\changes.diff
```

To roll back, copy the backup files back over the project tree and rebuild
with `./build_server.sh` and `./build_client.sh`.

## 10. Notes

- Gameplay was not tested, per project rule 2.
- Persistence already existed end to end (`drop_buff_mult`,
  `drop_buff_expire`, `daily_stars`), so `/bonus`, `/rmb` and `/star`
  survive relog and server restarts without a protocol change.
- `/star` adds to `daily_stars`, the same star balance shown in the streak
  panel.
- The 28 day cycle reset behavior for cooldown is intentionally temporary
  (returns to 24h 05m). It can be changed later server-side only.
