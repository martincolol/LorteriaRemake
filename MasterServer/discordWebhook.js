// Copyright (C) 2024-2026 Roff.io
// Discord Webhook Dispatcher for BiggRoff.io with Rarity Card Attachments

const path = require("path");
require("dotenv").config({
    quiet: true,
    path: path.join(__dirname, ".env")
});

const { RARITY_INFO, getPetalCardBuffer, getMobCardBuffer } = require("./cardGenerator");

const WEBHOOK_CRAFT = process.env["DISCORD_WEBHOOK_CRAFT"] || "";
const WEBHOOK_MOB = process.env["DISCORD_WEBHOOK_MOB"] || "";
const BOT_NAME = process.env["DISCORD_BOT_NAME"] || "lortera bot logs";

const PETAL_NAMES = [
    "Secret",   "Petal",     "Pellet",    "Fossil", "Stinger",  "Berry",   "Shell",
    "Peas",     "Leaf",      "T-Rex Egg", "Magnet", "Uranium",  "Feather", "Azalea",
    "Bone",     "Web",       "Seed",      "Gravel", "Club",     "Crest",   "Droplet",
    "Beak",     "Lightning", "Third Eye", "Nest",   "Fireball", "Meat",    "Bubble",
    "Meteor",   "Mandible",  "Wax",       "Sand",   "Mint",
    "Hornet Egg", "Honeybee Egg", "Sawblade", "Rock", "Stick", "Mjolnir",
    "Moon", "Cactus", "Cactus Golden", "Fangs", "Sponge", "Cotton",
    "Missle", "Staff", "HellStar", "Crown", "Totem", "Soil", "Shovel",
    "Corn", "Rice", "Chitin", "Beetle Egg", "Crown Pharaoh", "Pincer",
    "Iris", "Ant Egg", "Fire Ant Egg", "CandyH", "Scythe", "Spinosaurus Egg",
    "Mimic", "Lentil", "Soul Splitter", "Snowflake", "Boulder", "Elemental",
    "Ice Dragon Egg", "Fire Dragon Egg", "Lightning Dragon Egg", "Earth Dragon Egg", "Rainbow Dragon Egg",
    "Mosasaurus Egg", "Elasmosaurus Egg", "Shonisaurus Egg", "Tarbosaurus Egg"
];

const MOB_NAMES = [
    "Triceratops","T-Rex","Fern","Tree","Pteranodon","Dakotaraptor",
    "Pachycephalosaurus","Ornithomimus","Ankylosaurus","Meteor",
    "Quetzalcoatlus","Edmontosaurus","Worker Ant","Hornet","Dragonfly",
    "Honeybee","Beehive","Spider","House Centipede","Lanternfly","Sandstorm",
    "Kelp","King Mackarel","Seagull","Sea Snail","Pectinodon","Shonisaurus",
    "Fire Worker Ant","Soldier Ant","Fire Soldier Ant","Baby Ant","Fire Baby Ant",
    "Queen Ant","Fire Queen Ant","Ant Hole","Fire Ant Hole","Ant Egg","Fire Ant Egg",
    "Whirlpool","Beetle","Scorpion","Cactus","Rock","Boulder",
    "Square","Florr Hornet","Florr Bee","Beetle Mummy","Beetle King Egypt",
    "Elasmosaurus","Diplodocus","Pumpkin","Dodo","Mosasaurus","Tarbosaurus",
    "Gravestone","Ghost","Fossil","Jack-o'-Lantern","Pumpkin Candy Bucket",
    "Halloween Bat","Halloween Spider",
    "Spinosaurus","Velociraptor",
    "Ice Dragon","Fire Dragon","Lightning Dragon","Earth Dragon","Rainbow Dragon",
    "Bubble"
];

const BIOME_NAMES = [
    "Hell Creek",
    "Garden",
    "Ocean",
    "Desert",
    "Halloween"
];

// Asynchronous queue to prevent Discord 429 rate limit errors
const dispatchQueue = [];
let isProcessingQueue = false;

async function processQueue() {
    if (isProcessingQueue) return;
    isProcessingQueue = true;

    while (dispatchQueue.length > 0) {
        const item = dispatchQueue.shift();
        try {
            await item();
        } catch (err) {
            console.error("[Discord Webhook Error]:", err.message || err);
        }
        // Small interval between webhook posts (350ms) to respect Discord buckets
        await new Promise(resolve => setTimeout(resolve, 350));
    }

    isProcessingQueue = false;
}

function queueDispatch(fn) {
    dispatchQueue.push(fn);
    processQueue();
}

/**
 * Send an embed with optional card attachment to Discord webhook
 */
async function sendEmbed(webhookUrl, embed, cardBuffer = null) {
    if (!webhookUrl) {
        console.warn("[Discord Webhook] Webhook URL not configured in .env, skipping notification.");
        return;
    }

    let requestBody;
    let requestHeaders = {};

    if (cardBuffer) {
        embed.thumbnail = {
            url: "attachment://card.png"
        };
        const formData = new FormData();
        formData.append("payload_json", JSON.stringify({
            username: BOT_NAME,
            embeds: [embed]
        }));
        formData.append("files[0]", new Blob([cardBuffer], { type: "image/png" }), "card.png");
        requestBody = formData;
    } else {
        requestHeaders["Content-Type"] = "application/json";
        requestBody = JSON.stringify({
            username: BOT_NAME,
            embeds: [embed]
        });
    }

    try {
        let response = await fetch(webhookUrl, {
            method: "POST",
            headers: requestHeaders,
            body: requestBody
        });

        if (response.status === 429) {
            const data = await response.json().catch(() => ({}));
            const retryAfter = (data.retry_after || 1) * 1000;
            console.warn(`[Discord Webhook] Rate limited. Retrying after ${retryAfter}ms...`);
            await new Promise(resolve => setTimeout(resolve, retryAfter));
            response = await fetch(webhookUrl, {
                method: "POST",
                headers: requestHeaders,
                body: requestBody
            });
        }

        if (!response.ok) {
            const txt = await response.text();
            console.error(`[Discord Webhook] Failed with status ${response.status}: ${txt}`);
        }
    } catch (err) {
        console.error("[Discord Webhook Fetch Error]:", err.message || err);
    }
}

/**
 * Resolve player mention string:
 * If user has linked Discord account: <@discord_id>
 * Else: @PlayerName
 */
function resolvePlayerMention(database, uuid, fallbackName) {
    if (database && uuid && database[uuid] && database[uuid].discord_id) {
        return `<@${database[uuid].discord_id}>`;
    }
    const cleanName = (fallbackName || "Adventurer").trim();
    return `@${cleanName}`;
}

/**
 * Handle Petal Crafted or Forged Notification
 */
function onPetalCrafted(database, { uuid, playerName, petalId, rarity, isForge = false }) {
    queueDispatch(async () => {
        const rInfo = RARITY_INFO[rarity] || RARITY_INFO[9];
        const petalName = PETAL_NAMES[petalId] || `Petal #${petalId}`;
        const mention = resolvePlayerMention(database, uuid, playerName);
        const action = isForge ? "forged" : "crafted";
        const title = isForge ? "Petal Forged!" : "Petal Crafted!";
        const article = (rInfo.name === "Omega") ? "An" : "A";
        const description = `${article} **${rInfo.name} ${petalName}** was ${action} by ${mention}!`;

        const embed = {
            title,
            description,
            color: rInfo.dec,
            timestamp: new Date().toISOString()
        };

        const cardBuffer = await getPetalCardBuffer(petalId, rarity);
        await sendEmbed(WEBHOOK_CRAFT, embed, cardBuffer);
        console.log(`[Discord Webhook] Sent Craft Notification: ${title} - ${rInfo.name} ${petalName} by ${playerName}`);
    });
}

/**
 * Handle Omega Mob Spawn Notification
 */
function onMobSpawned({ mobId, rarity, biomeId }) {
    // Only Omega mobs per user rule preference
    if (rarity !== 9) return;

    queueDispatch(async () => {
        const rInfo = RARITY_INFO[rarity] || RARITY_INFO[9];
        const mobName = MOB_NAMES[mobId] || `Mob #${mobId}`;
        const biomeName = BIOME_NAMES[biomeId] || "Unknown Biome";
        const title = "Mob Spawned!";
        const description = `An **${rInfo.name} ${mobName}** has spawned in **${biomeName}**!`;

        const embed = {
            title,
            description,
            color: rInfo.dec,
            timestamp: new Date().toISOString()
        };

        const cardBuffer = await getMobCardBuffer(mobId, rarity, false);
        await sendEmbed(WEBHOOK_MOB, embed, cardBuffer);
        console.log(`[Discord Webhook] Sent Mob Spawn Notification: ${rInfo.name} ${mobName} in ${biomeName}`);
    });
}

/**
 * Handle Omega Mob Defeated Notification
 */
function onMobDefeated(database, { killerUuid, killerName, mobId, rarity, biomeId }) {
    // Only Omega mobs per user rule preference
    if (rarity !== 9) return;

    queueDispatch(async () => {
        const rInfo = RARITY_INFO[rarity] || RARITY_INFO[9];
        const mobName = MOB_NAMES[mobId] || `Mob #${mobId}`;
        const mention = resolvePlayerMention(database, killerUuid, killerName);
        const title = "Mob Defeated!";
        const description = `An **${rInfo.name} ${mobName}** was defeated by ${mention}!`;

        const embed = {
            title,
            description,
            color: rInfo.dec,
            timestamp: new Date().toISOString()
        };

        const cardBuffer = await getMobCardBuffer(mobId, rarity, true);
        await sendEmbed(WEBHOOK_MOB, embed, cardBuffer);
        console.log(`[Discord Webhook] Sent Mob Defeated Notification: ${rInfo.name} ${mobName} killed by ${killerName}`);
    });
}

module.exports = {
    onPetalCrafted,
    onMobSpawned,
    onMobDefeated
};
