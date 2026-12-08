// Copyright (C) 2024-2026 Roff.io
// Card Generator with Rarity Backgrounds and Icon Compositing for Discord Webhook

const fs = require("fs");
const path = require("path");
const sharp = require("sharp");

const ICONS_PETALS_DIR = path.join(__dirname, "assets/icons/petals");
const ICONS_MOBS_DIR = path.join(__dirname, "assets/icons/mobs");

const RARITY_INFO = {
    0: { name: "Common",    color: "#7eef6d", borderColor: "#64be57", dec: 0x7eef6d },
    1: { name: "Unusual",   color: "#ffe65d", borderColor: "#ccb84a", dec: 0xffe65d },
    2: { name: "Rare",      color: "#4d52e3", borderColor: "#3e42b6", dec: 0x4d52e3 },
    3: { name: "Epic",      color: "#861fde", borderColor: "#6b19b2", dec: 0x861fde },
    4: { name: "Legendary", color: "#de1f1f", borderColor: "#b21919", dec: 0xde1f1f },
    5: { name: "Mythic",    color: "#1fdbde", borderColor: "#19afb2", dec: 0x1fdbde },
    6: { name: "Exotic",    color: "#ff2b75", borderColor: "#cc225e", dec: 0xff2b75 },
    7: { name: "Ancient",   color: "#2bffa3", borderColor: "#22cc82", dec: 0x2bffa3 },
    8: { name: "Hyper",     color: "#5c74b0", borderColor: "#4e6396", dec: 0x5c74b0 },
    9: { name: "Omega",     color: "#f329d9", borderColor: "#c221ae", dec: 0xf329d9 }
};

const PETAL_ENUM_KEYS = [
    "none", // 0
    "basic", "pellet", "fossil", "stinger", "berry", "shell", "peas", "leaf", "egg",
    "magnet", "uranium", "feather", "azalea", "bone", "web", "seed", "gravel", "club",
    "crest", "droplet", "beak", "lightning", "third_eye", "nest", "fireball", "meat",
    "bubble", "meteor", "mandible", "wax", "sand", "mint", "hornet_egg", "honeybee_egg",
    "sawblade", "rock", "stick", "mjolnir", "moon", "cactus", "cactus_golden", "fangs",
    "sponge", "cotton", "missle", "staff", "hell_star", "crown", "totem", "soil",
    "shovel", "corn", "rice", "chitin", "beetle_egg", "crown_pharaoh", "pincer", "iris",
    "ant_egg", "antfire_egg", "candy_h", "scythe", "spinosaurus_egg", "mimic", "lentil",
    "soul_splitter", "snowflake", "boulder", "elemental", "ice_dragon_egg", "fire_dragon_egg",
    "lightning_dragon_egg", "earth_dragon_egg", "rainbow_dragon_egg", "mosasaurus_egg",
    "elasmosaurus_egg", "shonisaurus_egg", "tarbosaurus_egg"
];

const MOB_ENUM_KEYS = [
    "triceratops", "trex", "fern", "tree", "pteranodon", "dakotaraptor",
    "pachycephalosaurus", "ornithomimus", "ankylosaurus", "meteor", "quetzalcoatlus",
    "edmontosaurus", "worker_ant", "hornet", "dragonfly", "honeybee", "beehive",
    "spider", "house_centipede", "lanternfly", "sandstorm", "kelp", "king_mackarel",
    "seagull", "sea_snail", "pectinodon", "shonisaurus", "worker_fire_ant",
    "soldier_ant", "soldier_fire_ant", "baby_ant", "baby_fire_ant", "queen_ant",
    "queen_fire_ant", "ant_hole", "ant_fire_hole", "ant_egg", "ant_fire_egg",
    "whirlpool", "beetle", "scorpion", "cactus", "rock", "boulder", "square",
    "florr_hornet", "florr_bee", "beetle_mummy", "beetle_king", "elasmosaurus",
    "diplodocus", "pumpkin", "dodo", "mosasaurus", "tarbosaurus", "gravestone",
    "ghost", "fossil", "jack", "pumpkin_candy_bucket", "halloween_bat",
    "halloween_spider", "spinosaurus", "velociraptor", "ice_dragon", "fire_dragon",
    "lightning_dragon", "earth_dragon", "rainbow_dragon", "bubble"
];

const cardCache = new Map();

/**
 * Generate a rarity card with icon compositing
 */
async function createCardBuffer({ iconPath, rarity = 0, isDefeated = false }) {
    const size = 200;
    const rInfo = RARITY_INFO[rarity] || RARITY_INFO[9];
    const borderWidth = 9;
    const rxOuter = 26;
    const rxInner = 18;

    const bgSvg = Buffer.from(`
    <svg width="${size}" height="${size}">
        <rect x="0" y="0" width="${size}" height="${size}" rx="${rxOuter}" fill="${rInfo.borderColor}"/>
        <rect x="${borderWidth}" y="${borderWidth}" width="${size - borderWidth * 2}" height="${size - borderWidth * 2}" rx="${rxInner}" fill="${rInfo.color}"/>
    </svg>
    `);

    const composites = [];

    if (iconPath && fs.existsSync(iconPath)) {
        const iconSize = 166;
        const iconOffset = Math.round((size - iconSize) / 2);
        const iconResized = await sharp(iconPath)
            .resize(iconSize, iconSize, { fit: "contain" })
            .toBuffer();
        composites.push({ input: iconResized, left: iconOffset, top: iconOffset });
    }

    if (isDefeated) {
        const xSvg = Buffer.from(`
        <svg width="${size}" height="${size}">
            <line x1="28" y1="28" x2="${size - 28}" y2="${size - 28}" stroke="#111111" stroke-width="16" stroke-linecap="round"/>
            <line x1="${size - 28}" y1="28" x2="28" y2="${size - 28}" stroke="#111111" stroke-width="16" stroke-linecap="round"/>
            <line x1="28" y1="28" x2="${size - 28}" y2="${size - 28}" stroke="#E02020" stroke-width="11" stroke-linecap="round"/>
            <line x1="${size - 28}" y1="28" x2="28" y2="${size - 28}" stroke="#E02020" stroke-width="11" stroke-linecap="round"/>
        </svg>
        `);
        composites.push({ input: xSvg, left: 0, top: 0 });
    }

    return await sharp(bgSvg)
        .composite(composites)
        .png()
        .toBuffer();
}

/**
 * Get card buffer for a Petal
 */
async function getPetalCardBuffer(petalId, rarity) {
    const key = PETAL_ENUM_KEYS[petalId] || "basic";
    const cacheKey = `p_${key}_${rarity}`;
    if (cardCache.has(cacheKey)) {
        return cardCache.get(cacheKey);
    }

    const iconPath = path.join(ICONS_PETALS_DIR, `petal_${key}.png`);
    try {
        const buffer = await createCardBuffer({ iconPath, rarity, isDefeated: false });
        cardCache.set(cacheKey, buffer);
        return buffer;
    } catch (err) {
        console.error(`[CardGenerator] Failed to generate petal card for ${key}:`, err);
        return null;
    }
}

/**
 * Get card buffer for a Mob
 */
async function getMobCardBuffer(mobId, rarity, isDefeated = false) {
    const key = MOB_ENUM_KEYS[mobId] || "trex";
    const cacheKey = `m_${key}_${rarity}_${isDefeated ? 1 : 0}`;
    if (cardCache.has(cacheKey)) {
        return cardCache.get(cacheKey);
    }

    let iconPath = path.join(ICONS_MOBS_DIR, `mob_${key}.png`);
    if (key === "bubble" || !fs.existsSync(iconPath)) {
        const petalFallback = path.join(ICONS_PETALS_DIR, `petal_${key}.png`);
        if (fs.existsSync(petalFallback)) {
            iconPath = petalFallback;
        }
    }
    try {
        const buffer = await createCardBuffer({ iconPath, rarity, isDefeated });
        cardCache.set(cacheKey, buffer);
        return buffer;
    } catch (err) {
        console.error(`[CardGenerator] Failed to generate mob card for ${key}:`, err);
        return null;
    }
}

module.exports = {
    RARITY_INFO,
    getPetalCardBuffer,
    getMobCardBuffer
};
