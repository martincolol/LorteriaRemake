// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// BiggRoff.io MasterServer - Discord-only account backend.
// Protocol (BiggRoff fork): RR_API_SUCCESS=45, record_wave x4, loadout 24 slots.
// Game servers connect via ws://<host>:55554/api/<RR_API_SECRET>.

const fs = require("fs");
const path = require("path");

require("dotenv").config({
    quiet: true,
    path: path.join(__dirname, ".env")
});
const http = require("http");
const crypto = require("crypto");
const WSS = require("ws");
const protocol = require("./protocol");
const GameServer = require("./gameserver");
const GameClient = require("./client");
const discordWebhook = require("./discordWebhook");

const port = 55554;
const namespace = "/api";
const SERVER_SECRET =
    "ad904nf3adrgnariwpanyf3qap8unri4t9b384wna3g34ytgdr4bwtvd4y";
const CLIENT_ID = process.env["CLIENT_ID"] || "1536989427178672158";
const CLIENT_SECRET = process.env["CLIENT_SECRET"] || "";
const REDIRECT_URIS = (process.env["REDIRECT_URIS"] || "")
    .split(",")
    .map(s => s.trim())
    .filter(s => s);
const BOT_TOKEN = process.env["BOT_TOKEN"] || "";
const GUILD_ID = process.env["GUILD_ID"] || "";
const ACCOUNT_SALT = process.env["ACCOUNT_SALT"] || "";
const BIOME_COUNT = 5; // hell_creek, garden, ocean, desert, halloween

if (!CLIENT_SECRET || !REDIRECT_URIS.length || !ACCOUNT_SALT)
    console.warn("missing .env: CLIENT_SECRET / REDIRECT_URIS / ACCOUNT_SALT");
if (BOT_TOKEN && !GUILD_ID)
    console.warn("BOT_TOKEN set but GUILD_ID missing - guild join disabled");
// Show which redirect URIs the token exchange will try, so a mismatch with
// the Discord Developer Portal is visible in the log at startup.
console.log("[oauth2] redirect_uris:", JSON.stringify(REDIRECT_URIS));

let database = { accounts: [], links: {} };
let changed = false;
const databaseFilePath = path.join(__dirname, "database.json");

if (fs.existsSync(databaseFilePath))
{
    try
    {
        database = JSON.parse(fs.readFileSync(databaseFilePath, "utf8"));
        if (Array.isArray(database)) database = { accounts: [], links: {} };
        if (Array.isArray(database.links)) database.links = {};
    }
    catch (e)
    {
        database = { accounts: [], links: {} };
    }
}

const hash = s => crypto.createHash("sha512").update(s, "utf8").digest("hex");

function is_valid_uuid(uuid)
{
    return uuid.length === 36 && uuid.match(/[0-9a-z]{8}-([0-9a-z]{4}-){3}[0-9a-z]{12}/) !== null;
}

function log(type, args, color = 31)
{
    console.log(`\u001b[${color}[${new Date().toJSON()}::[${type}]:\t${args.join("\t")}\u001b[0m`);
}

function new_account(uuid)
{
    return {
        uuid,
        token: hash(uuid + ACCOUNT_SALT),
        xp: 0,
        petals: { "1:0": 5 },
        failed_crafts: {},
        mob_gallery: {},
        code_redeemed: 0,
        checkpoint: 0,
        record_wave: new Array(BIOME_COUNT).fill(0),
        discord_id: "",
        discord_name: "",
        // Unix timestamp tao account + tong so giay da choi (tich luy)
        created_at: Math.floor(Date.now() / 1000),
        play_seconds: 0,
        daily_streak: 0,
        max_daily_streak: 0,
        daily_stars: 0,
        daily_last_claim: 0,
        daily_last_claim_str: "",
        daily_last_claim_detail: null,
        drop_buff_mult: 1,
        drop_buff_expire: 0,
    };
}

function apply_missing_defaults(account)
{
    const defaults = new_account(account.uuid || "");
    for (let prop in defaults)
    {
        if (!account.hasOwnProperty(prop))
            account[prop] = defaults[prop];
    }
    if (!Array.isArray(account.record_wave))
    {
        account.record_wave = new Array(BIOME_COUNT).fill(0);
    }
    else
    {
        while (account.record_wave.length < BIOME_COUNT)
            account.record_wave.push(0);
        if (account.record_wave.length > BIOME_COUNT)
            account.record_wave = account.record_wave.slice(0, BIOME_COUNT);
    }
    if (typeof account.daily_streak !== 'number' || account.daily_streak < 0)
        account.daily_streak = 0;
    if (typeof account.max_daily_streak !== 'number' || account.max_daily_streak < account.daily_streak)
        account.max_daily_streak = account.daily_streak;
    if (typeof account.daily_stars !== 'number' || account.daily_stars < 0)
        account.daily_stars = 0;
    if (typeof account.daily_last_claim !== 'number' || account.daily_last_claim < 0)
        account.daily_last_claim = 0;
    if (typeof account.drop_buff_mult !== 'number' || account.drop_buff_mult < 1)
        account.drop_buff_mult = 1;
    if (typeof account.drop_buff_expire !== 'number' || account.drop_buff_expire < 0)
        account.drop_buff_expire = 0;
    return account;
}

function write_db_entry(uuid, data)
{
    if (!database.accounts.includes(uuid))
        database.accounts.push(uuid);
    changed = true;
    database[uuid] = data;
}

function db_read_user(uuid)
{
    if (!database.accounts.includes(uuid))
        return null;
    const user = database[uuid];
    if (!user)
        return null;
    apply_missing_defaults(user);
    // Tu dong reset ve ngay 1 neu qua 1 ngay nua (tong cong > 48h) ma khong nhan x drop
    const nowSec = Math.floor(Date.now() / 1000);
    if (user.daily_last_claim > 0 && (nowSec - user.daily_last_claim) > 172800)
    {
        user.daily_streak = 0;
    }
    return user;
}

function db_read_or_create_user(uuid)
{
    const existing = db_read_user(uuid);
    if (existing)
        return existing;
    log("account create", [uuid]);
    const user = new_account(uuid);
    write_db_entry(uuid, user);
    return user;
}

async function discord_oauth2(rawCode)
{
    let code = rawCode;
    let preferredRedirect = "";
    const sepIdx = rawCode.indexOf("|");
    if (sepIdx !== -1)
    {
        code = rawCode.slice(0, sepIdx);
        preferredRedirect = rawCode.slice(sepIdx + 1).trim();
    }
    const urisToTry = [];
    if (preferredRedirect && REDIRECT_URIS.includes(preferredRedirect))
        urisToTry.push(preferredRedirect);
    for (const uri of REDIRECT_URIS)
    {
        if (!urisToTry.includes(uri))
            urisToTry.push(uri);
    }
    console.log("[oauth2 server debug] starting token exchange for code:", code, "preferred:", preferredRedirect || "(none)", "urisToTry:", JSON.stringify(urisToTry));
    let token;
    for (const redirect_uri of urisToTry)
    {
        console.log("[oauth2 server debug] trying redirect_uri:", redirect_uri);
        let res = await fetch("https://discord.com/api/oauth2/token", {
            method: "POST",
            headers: { "Content-Type": "application/x-www-form-urlencoded" },
            body: new URLSearchParams({
                "grant_type": "authorization_code",
                "code": code,
                "redirect_uri": redirect_uri,
                "client_id": CLIENT_ID,
                "client_secret": CLIENT_SECRET
            })
        });
        if (!res.ok)
        {
            const bodyText = await res.text();
            console.error("[oauth2 server debug] exchange FAILED for redirect_uri",
                          redirect_uri, res.status, bodyText);
            continue;
        }
        token = (await res.json())["access_token"];
        console.log("[oauth2 server debug] token exchange SUCCEEDED for redirect_uri:", redirect_uri);
        break;
    }
    if (!token)
        throw new Error("oauth2 exchange failed for all redirect uris");
    console.log("[oauth2 server debug] fetching user info @me...");
    const res = await fetch("https://discord.com/api/v10/users/@me", {
        headers: { "Authorization": "Bearer " + token }
    });
    if (!res.ok)
        throw new Error([res.url, res.status, res.statusText, await res.text()].join(" "));
    const me = await res.json();
    const name = me.global_name || me.username || "";
    console.log("[oauth2 server debug] retrieved Discord user - id:", me.id, "username:", me.username, "global_name:", me.global_name);
    if (BOT_TOKEN && GUILD_ID)
    {
        try
        {
            const j = await fetch(
                "https://discord.com/api/v10/guilds/" + GUILD_ID + "/members/" + me.id,
                {
                    method: "PUT",
                    headers: {
                        "Authorization": "Bot " + BOT_TOKEN,
                        "Content-Type": "application/json"
                    },
                    body: JSON.stringify({ "access_token": token })
                });
            if (!j.ok)
                throw new Error([j.url, j.status, j.statusText, await j.text()].join(" "));
        }
        catch (e)
        {
            console.error(e);
        }
    }
    return { id: me.id, name };
}

async function save_client_and_detach(uuid, game_server, pos)
{
    if (typeof pos === 'number' && pos >= 0 && pos < game_server.clients.length)
    {
        if (game_server.clients[pos] === uuid)
            game_server.clients[pos] = 0;
    }
    else
    {
        const p = game_server.clients.indexOf(uuid);
        if (p !== -1)
            game_server.clients[p] = 0;
    }
    const client = connected_clients[uuid];
    if (client && client.server === game_server.alias)
    {
        write_db_entry(client.user.uuid, client.user);
        saveDatabaseToFile();
        if (!game_server.clients.includes(uuid))
        {
            delete connected_clients[uuid];
        }
    }
}

const app = (req, res) =>
{
    res.writeHead(404, { "X-Powered-By": "custom rrolf http server written in c" });
    res.end("404 Not Found\n");
};

const server = http.createServer(app);
server.listen(port, () =>
{
    console.log(`Server running at http://localhost:${port}`);
});

const wss = new WSS.Server({ server });
const game_servers = {};
const connected_clients = {};

wss.on("connection", (ws, req) =>
{
    if (req.url !== `${namespace}/${SERVER_SECRET}`)
        return ws.close();
    const game_server = new GameServer();
    ws.on('message', async (message) =>
    {
        const data = new Uint8Array(message);
        const decoder = new protocol.BinaryReader(data);
        switch (decoder.ReadUint8())
        {
            case 0: // verify (oauth2 code / reconnect)
            {
                const uuid = decoder.ReadStringNT();
                const token = decoder.ReadStringNT();
                const code = decoder.ReadStringNT();
                const nonce = decoder.ReadVarUint();
                const pos = decoder.ReadUint8();
                log("attempt init", [uuid, code]);
                try
                {
                    let user = null;
                    if (is_valid_uuid(uuid))
                        user = db_read_user(uuid);
                    // FIX (guest persistence): guest (token rong) duoc phep
                    // dung chinh uuid cua minh lam account key va duy tri
                    // account — truoc day uuid ""/invalid tao account random
                    // MOI moi lan reload. Chi tao account moi khi: khong co
                    // user, hoac token khong khop VA (client gui token that
                    // hoac account da lien ket Discord — tranh guest cuop
                    // account discord).
                    if (!user ||
                        (!code && token !== user.token &&
                         (token || user.discord_id)))
                        user = db_read_or_create_user(
                            is_valid_uuid(uuid) ? uuid : crypto.randomUUID());
                    let discord;
                    if (code)
                    {
                        try
                        {
                            console.log("[oauth2 server debug] verifying discord code for uuid:", uuid);
                            discord = await discord_oauth2(code);
                            console.log("[oauth2 server debug] discord_oauth2 success:", discord);
                        }
                        catch (e)
                        {
                            console.error("[oauth2 server debug] discord_oauth2 error:", e.message || e);
                        }
                    }
                    if (discord)
                    {
                        console.log("[oauth2 server debug] checking database link - discord.id:", discord.id, "existing link:", database.links[discord.id] || "none", "current user.uuid:", user.uuid, "user.discord_id:", user.discord_id || "none");
                        if (!user.discord_id && !database.links[discord.id])
                        {
                            user.discord_id = discord.id;
                            user.discord_name = discord.name;
                            database.links[discord.id] = user.uuid;
                            log("discord link", [user.uuid, discord.id]);
                            console.log("[oauth2 server debug] linked new discord account to uuid:", user.uuid);
                        }
                        else if (database.links[discord.id] &&
                                 database.links[discord.id] !== user.uuid)
                        {
                            console.log("[oauth2 server debug] switching user uuid from", user.uuid, "to existing linked uuid:", database.links[discord.id]);
                            user = db_read_or_create_user(database.links[discord.id]);
                        }
                        else
                        {
                            console.log("[oauth2 server debug] link unchanged or already matched.");
                        }
                        // FIX (oauth2 link sync): neu database.links[discord.id] khong co hoac tro dung ve user.uuid thi LUON dong bo user.discord_id va user.discord_name!
                        if (!database.links[discord.id] || database.links[discord.id] === user.uuid)
                        {
                            user.discord_id = discord.id;
                            user.discord_name = discord.name;
                            database.links[discord.id] = user.uuid;
                        }
                        console.log("[oauth2 server debug] final login state - uuid:", user.uuid, "discord_id:", user.discord_id, "discord_name:", user.discord_name);
                    }
                    else if (code)
                    {
                        console.warn("[oauth2 server debug] discord login FAILED (discord is undefined after exchange), falling back to guest/unverified login for uuid:", user.uuid);
                    }
                    user.token = hash(user.uuid + ACCOUNT_SALT);
                    write_db_entry(user.uuid, user);
                    connected_clients[user.uuid] =
                        new GameClient(user, game_server.alias, nonce,
                                      user.discord_name || "");
                    game_server.clients[pos] = user.uuid;
                    const encoder = new protocol.BinaryWriter();
                    encoder.WriteUint8(1);
                    encoder.WriteUint8(pos);
                    connected_clients[user.uuid].write(encoder);
                    ws.send(encoder.data.subarray(0, encoder.at));
                    log("account login", [user.uuid, user.discord_id]);
                }
                catch (e)
                {
                    console.log(e);
                }
                break;
            }
            case 1: // client disconnect
            {
                const uuid = decoder.ReadStringNT();
                let pos = -1;
                try { pos = decoder.ReadUint8(); } catch (e) {}
                await save_client_and_detach(uuid, game_server, pos);
                log("client delete", [uuid, pos]);
                break;
            }
            case 2: // save account data
            {
                const uuid = decoder.ReadStringNT();
                let user = (connected_clients[uuid] && connected_clients[uuid].server === game_server.alias) ?
                    connected_clients[uuid].user : database[uuid];
                if (!user)
                    break;
                user.xp = decoder.ReadFloat64();
                user.checkpoint = decoder.ReadUint8();
                for (let b = 0; b < BIOME_COUNT; ++b)
                    user.record_wave[b] = decoder.ReadVarUint();
                user.petals = {};
                let id = decoder.ReadUint8();
                while (id)
                {
                    const rarity = decoder.ReadUint8();
                    const count = decoder.ReadVarUint();
                    user.petals[id + ':' + rarity] = count;
                    id = decoder.ReadUint8();
                }
                user.failed_crafts = {};
                id = decoder.ReadUint8();
                while (id)
                {
                    const rarity = decoder.ReadUint8();
                    const count = decoder.ReadVarUint();
                    user.failed_crafts[id + ':' + rarity] = count;
                    id = decoder.ReadUint8();
                }
                user.mob_gallery = {};
                id = decoder.ReadUint8();
                while (id)
                {
                    const rarity = decoder.ReadUint8();
                    const count = decoder.ReadVarUint();
                    user.mob_gallery[(id - 1) + ':' + rarity] = count;
                    id = decoder.ReadUint8();
                }
                user.code_redeemed = decoder.ReadUint8();
                user.play_seconds = decoder.ReadVarUint() || 0;
                user.daily_streak = decoder.ReadVarUint() || 0;
                user.max_daily_streak = decoder.ReadVarUint() || 0;
                if (user.daily_streak > user.max_daily_streak)
                    user.max_daily_streak = user.daily_streak;
                user.daily_stars = decoder.ReadVarUint() || 0;
                user.daily_last_claim = decoder.ReadVarUint() || 0;
                if (user.daily_last_claim > 0)
                {
                    const d = new Date(user.daily_last_claim * 1000);
                    const pad = (n) => String(n).padStart(2, '0');
                    // Format: DD/MM/YYYY HH:mm:ss
                    const str = `${pad(d.getDate())}/${pad(d.getMonth() + 1)}/${d.getFullYear()} ${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
                    user.daily_last_claim_str = str;
                    user.daily_last_claim_detail = {
                        day: d.getDate(),
                        month: d.getMonth() + 1,
                        year: d.getFullYear(),
                        hour: d.getHours(),
                        minute: d.getMinutes(),
                        second: d.getSeconds(),
                        iso: d.toISOString(),
                        formatted: str
                    };
                }
                user.drop_buff_mult = decoder.ReadUint8() || 1;
                user.drop_buff_expire = decoder.ReadVarUint() || 0;
                write_db_entry(uuid, user);
                saveDatabaseToFile();
                log("account save", [uuid, `streak:${user.daily_streak}`, `claim:${user.daily_last_claim}`]);
                break;
            }
            case 10: // logout
            {
                const uuid = decoder.ReadStringNT();
                await save_client_and_detach(uuid, game_server);
                log("client logout", [uuid]);
                break;
            }
            case 20: // discord webhook event
            {
                const eventType = decoder.ReadUint8();
                if (eventType === 1) // Petal Craft / Forge
                {
                    const isForge = decoder.ReadUint8();
                    const rarity = decoder.ReadUint8();
                    const petalId = decoder.ReadUint8();
                    const playerName = decoder.ReadStringNT();
                    const uuid = decoder.ReadStringNT();
                    discordWebhook.onPetalCrafted(database, {
                        uuid,
                        playerName,
                        petalId,
                        rarity,
                        isForge: !!isForge
                    });
                }
                else if (eventType === 2) // Mob Spawn
                {
                    const rarity = decoder.ReadUint8();
                    const mobId = decoder.ReadUint8();
                    const biomeId = decoder.ReadUint8();
                    discordWebhook.onMobSpawned({
                        mobId,
                        rarity,
                        biomeId
                    });
                }
                else if (eventType === 3) // Mob Defeated
                {
                    const rarity = decoder.ReadUint8();
                    const mobId = decoder.ReadUint8();
                    const biomeId = decoder.ReadUint8();
                    const killerName = decoder.ReadStringNT();
                    const killerUuid = decoder.ReadStringNT();
                    discordWebhook.onMobDefeated(database, {
                        killerUuid,
                        killerName,
                        mobId,
                        rarity,
                        biomeId
                    });
                }
                break;
            }
            case 101: // hello (lobby id)
            {
                game_server.rivet_server_id = decoder.ReadStringNT();
                log("server id recv", [game_server.rivet_server_id]);
                break;
            }
        }
    });
    log("game connect", [game_server.alias]);
    game_servers[game_server.alias] = game_server;
    const encoder = new protocol.BinaryWriter();
    encoder.WriteUint8(0);
    encoder.WriteStringNT(game_server.alias);
    ws.send(encoder.data.subarray(0, encoder.at));
    ws.on('close', async () =>
    {
        log("game disconnect", [game_server.alias]);
        for (const uuid of game_server.clients)
        {
            if (connected_clients[uuid] &&
                connected_clients[uuid].server === game_server.alias)
                await save_client_and_detach(uuid, game_server);
        }
        delete game_servers[game_server.alias];
    });
});

const saveDatabaseToFile = () =>
{
    if (changed)
    {
        changed = false;
        console.log("saving database to file:", databaseFilePath);
        fs.writeFileSync(databaseFilePath, JSON.stringify(database), "utf8");
    }
};

let quit = false;
const try_save_exit = () =>
{
    if (!quit)
    {
        quit = true;
        saveDatabaseToFile();
    }
    process.exit();
};

for (const error of ["beforeExit", "exit", "SIGTERM", "SIGINT"])
    process.on(error, args => { console.log(error, args); try_save_exit(); });

process.on("uncaughtException", err => {
    console.error("[MasterServer uncaughtException]:", err);
});
process.on("unhandledRejection", reason => {
    console.error("[MasterServer unhandledRejection]:", reason);
});

setInterval(saveDatabaseToFile, 10000);
