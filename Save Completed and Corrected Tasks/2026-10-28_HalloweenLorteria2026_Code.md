# Gift Code `HalloweenLorteria2026` (Server)

Date: 2026-10-28
Scope: Server only (`Server/Server.c`, `Server/Client.h`).
Status: Implemented, built, deployed to the running game server. Runtime redemption was not performed (project rule 2: no game testing unless requested).

## 1. Request

Replace the old gift code `AllDataComeBackBut` (removed) with `/code HalloweenLorteria2026`.

- Only accounts logged in with Discord may redeem it.
- Each account can redeem it only once.
- Reward: 24 petals, exactly the loadout shown by the user.

## 2. Existing system that was reused

`/code` already existed in `Server/Server.c`:

- `client->logged_in` -> must be logged in.
- `client->rivet_account.id[0]` -> this field is the Discord ID
  (`MasterServer/client.js:38` writes `user.discord_id` into the account packet,
  `Server/Client.c:412` reads it into `rivet_account.id`).
- `client->code_redeemed` -> persisted per account as a `uint8`
  (`Server/Client.c:448` read, `Server/Client.c:533` write,
  `MasterServer/client.js:73` write, `MasterServer/main.js:440` read).

## 3. Changes

### 3.1 `Server/Client.h`

```diff
-    uint8_t code_redeemed : 1;
+    // Bitmask (luu xuong database duoi dang uint8):
+    // bit 0 = code cu AllDataComeBackBut (da xoa, chi con gia tri lich su)
+    // bit 1 = code HalloweenLorteria2026
+    uint8_t code_redeemed : 8;
```

Why a bitmask instead of a plain 0/1 flag: accounts that already redeemed the
old code still have `code_redeemed = 1` in `database.json`. With a single-bit
flag those players would be told "already redeemed" for a code they never used.
Bit 1 (value `2`) keeps them eligible, and the wire format stays a single
`uint8`, so no protocol change and no client rebuild.

### 3.2 `Server/Server.c` (`/code` handler, lines 1903-1935)

```c
else if (strcmp(cmd, "code") == 0)
{
    if (!client->logged_in)
        broadcast_dev_message(this, client, "You must be logged in to use /code.");
    else if (!client->rivet_account.id[0])
        broadcast_dev_message(this, client, "You must log in with Discord to use /code.");
    else if (strcmp(arg1, "HalloweenLorteria2026") != 0)
        broadcast_dev_message(this, client, "Invalid code.");
    else if (client->code_redeemed & 2)
        broadcast_dev_message(this, client, "This code has already been redeemed.");
    else
    {
        client->code_redeemed |= 2;
        client->inventory[rr_petal_id_nest][rr_rarity_id_exotic] += 1;
        client->inventory[rr_petal_id_berry][rr_rarity_id_mythic] += 2;
        client->inventory[rr_petal_id_stinger][rr_rarity_id_mythic] += 2;
        client->inventory[rr_petal_id_fossil][rr_rarity_id_exotic] += 2;
        client->inventory[rr_petal_id_fangs][rr_rarity_id_exotic] += 1;
        client->inventory[rr_petal_id_cactus][rr_rarity_id_exotic] += 1;
        client->inventory[rr_petal_id_magnet][rr_rarity_id_mythic] += 1;
        client->inventory[rr_petal_id_lightning][rr_rarity_id_exotic] += 2;
        client->inventory[rr_petal_id_bubble][rr_rarity_id_mythic] += 4;
        client->inventory[rr_petal_id_feather][rr_rarity_id_exotic] += 3;
        client->inventory[rr_petal_id_cotton][rr_rarity_id_mythic] += 1;
        client->inventory[rr_petal_id_sponge][rr_rarity_id_exotic] += 1;
        client->inventory[rr_petal_id_leaf][rr_rarity_id_exotic] += 1;
        client->inventory[rr_petal_id_crest][rr_rarity_id_exotic] += 1;
        client->inventory[rr_petal_id_bone][rr_rarity_id_mythic] += 1;
        rr_server_client_write_account(client);
        rr_server_client_write_to_api(client);
        broadcast_dev_message(this, client, "Code HalloweenLorteria2026 redeemed! 24 petals added to your inventory.");
    }
}
```

The old `AllDataComeBackBut` branch (level 100 + 3 petals) was deleted entirely.

`rr_server_client_write_account()` pushes the new inventory to the client
immediately (the account packet contains every non-zero inventory entry,
`Server/Client.c:179-188`), and `rr_server_client_write_to_api()` persists it to
`MasterServer/database.json`.

## 4. Reward table (verified against the petal/rarity enums)

| Petal | ID | Rarity | Value | Count |
|---|---|---|---|---|
| Nest | 24 | Exotic | 6 | 1 |
| Berry | 5 | Mythic | 5 | 2 |
| Stinger | 4 | Mythic | 5 | 2 |
| Fossil | 3 | Exotic | 6 | 2 |
| Fangs | 42 | Exotic | 6 | 1 |
| Cactus | 40 | Exotic | 6 | 1 |
| Magnet | 10 | Mythic | 5 | 1 |
| Lightning | 22 | Exotic | 6 | 2 |
| Bubble | 27 | Mythic | 5 | 4 |
| Feather | 12 | Exotic | 6 | 3 |
| Cotton | 44 | Mythic | 5 | 1 |
| Sponge | 43 | Exotic | 6 | 1 |
| Leaf | 8 | Exotic | 6 | 1 |
| Crest | 19 | Exotic | 6 | 1 |
| Bone | 14 | Mythic | 5 | 1 |

Total: 1+2+2+2+1+1+1+2+4+3+1+1+1+1+1 = **24 petals**.

IDs from `Shared/StaticData.h:137-220`, rarities from `Shared/StaticData.h:115-125`.

## 5. Behavior matrix

| Situation | Result |
|---|---|
| Not logged in | `You must be logged in to use /code.` |
| Logged in as guest (no Discord) | `You must log in with Discord to use /code.` |
| Wrong code | `Invalid code.` |
| Correct code, first time | 24 petals granted, flag bit 1 set, saved to DB |
| Correct code, second time | `This code has already been redeemed.` |
| Old code `AllDataComeBackBut` | `Invalid code.` (removed) |
| Account that redeemed the old code (`code_redeemed = 1`) | Still eligible (`1 & 2 == 0`) |

## 6. Build

```
[ 26%] Building C object CMakeFiles/rrolf-server.dir/Server.c.obj
[ 42%] Linking C executable rrolf-server
[100%] Built target rrolf-server
SERVER_BUILD_OK
```

Binary: `Server/build/rrolf-server`, 1,250,760 bytes, 2026-10-28 10:30.

String checks on the built binary:

```
strings rrolf-server | grep -c 'HalloweenLorteria2026'          -> 2   (strcmp + message)
strings rrolf-server | grep -c 'AllDataComeBackBut'             -> 0   (old code gone)
strings rrolf-server | grep -c '24 petals added to your inventory' -> 1
```

## 7. Deployment

The watchdog restarted the game server with the new binary:

```
before: ./rrolf-server pid 654 (started 10:14)
after : ./rrolf-server pid 1184 (started 10:30)
```

```
LISTEN 0 4096 0.0.0.0:1234   (game server)
LISTEN 0 511  *:55554        (master server)
LISTEN 0 5   0.0.0.0:8080    (web server)
```

Server log tail:

```
[2026/10/28 10:30:58] ... lws_client_connect_check ...
connected to api server
tick took 243094 microseconds
```

## 8. Hashes

Before (backups in `C:\Users\admin\Downloads\backupfile\HalloweenCode_2026-10-28\Server\`):

```
Server/Server.c   (backup copy)
Server/Client.h   (backup copy)
```

After:

```
7d3e30c7ec5514c8e60502ed4eb1ca6468ab736892efaf2101891c46b4bdc830  Server/Server.c
abc8315207a5ce93c11d4e197bb0420e9ca2903f267c2a35c4ee579a41e2e62a  Server/Client.h
153b6924b0bb44e1b7d7af9d88344c0fc01af1f3c8d44358f02345cbb9591500  Server/build/rrolf-server
```

Rollback: restore the two backup files, run `./build_server.sh`, restart the game
server (the watchdog picks the new binary up automatically after the old process
exits).

## 9. Not changed

- No client change: `code_redeemed` is never read by the Client.
- No MasterServer change: the field is already read/written as `uint8`
  (`MasterServer/main.js:440`, `MasterServer/client.js:73`).
- No protocol/version bump: version stays 223.
- Old code removed: `AllDataComeBackBut` no longer exists in the binary.
