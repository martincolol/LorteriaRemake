// Copyright (C) 2024-2026 Roff.io
// Card PNG Generator for Discord Webhook Embeds using SVG + Sharp

const sharp = require("sharp");

// Exact game colors from Shared/StaticData.c
const RARITY_INFO = {
    8: { // Hyper
        name: "Hyper",
        symbol: "H",
        colorHex: "#5C74B0",
        colorDec: 0x5C74B0,
        bgFill: "#151B29",
        innerGlow: "#728CCB"
    },
    9: { // Omega
        name: "Omega",
        symbol: "Ω",
        colorHex: "#F329D9",
        colorDec: 0xF329D9,
        bgFill: "#260E26",
        innerGlow: "#FF52EB"
    }
};

// Petal custom SVG drawing templates
function getPetalSvgArtwork(petalId, colorHex) {
    // Elegant procedural vector icons matching in-game petals
    return `
      <g transform="translate(80, 68)">
        <!-- Petal body -->
        <circle cx="0" cy="0" r="34" fill="${colorHex}" fill-opacity="0.35" stroke="${colorHex}" stroke-width="4"/>
        <path d="M -16,-18 C -5,-34 5,-34 16,-18 C 30,-2 26,22 0,30 C -26,22 -30,-2 -16,-18 Z"
              fill="${colorHex}" stroke="#ffffff" stroke-width="2.5" opacity="0.95"/>
        <circle cx="0" cy="6" r="8" fill="#ffffff" fill-opacity="0.8"/>
      </g>
    `;
}

// Mob custom SVG drawing templates
function getMobSvgArtwork(mobId, colorHex) {
    return `
      <g transform="translate(80, 68)">
        <!-- Mob outer aura -->
        <circle cx="0" cy="0" r="36" fill="${colorHex}" fill-opacity="0.30" stroke="${colorHex}" stroke-width="3.5"/>
        <!-- Mob inner body silhouette -->
        <path d="M -22,18 C -24,-20 24,-20 22,18 C 16,12 8,24 0,16 C -8,24 -16,12 -22,18 Z"
              fill="${colorHex}" stroke="#ffffff" stroke-width="2.5" opacity="0.95"/>
        <!-- Eyes -->
        <ellipse cx="-8" cy="-2" rx="3.5" ry="5" fill="#ffffff"/>
        <ellipse cx="8" cy="-2" rx="3.5" ry="5" fill="#ffffff"/>
        <circle cx="-8" cy="-2" r="2" fill="#111111"/>
        <circle cx="8" cy="-2" r="2" fill="#111111"/>
      </g>
    `;
}

/**
 * Generate a PNG Buffer for a card (Petal or Mob)
 * @param {Object} options
 * @param {string} options.type 'petal' | 'mob'
 * @param {number} options.id Petal ID or Mob ID
 * @param {string} options.name Name of petal or mob
 * @param {number} options.rarity 8 for Hyper, 9 for Omega
 * @param {boolean} options.isDead Whether to draw the red X overlay (for defeated mobs)
 * @returns {Promise<Buffer>} PNG Buffer
 */
async function generateCardPng({ type, id, name, rarity, isDead = false }) {
    const rInfo = RARITY_INFO[rarity] || RARITY_INFO[9];
    const safeName = (name || (type === "mob" ? "Mob" : "Petal"))
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;");

    const artwork = type === "petal" 
        ? getPetalSvgArtwork(id, rInfo.colorHex) 
        : getMobSvgArtwork(id, rInfo.colorHex);

    // Defeated red X overlay
    const deadOverlay = isDead ? `
      <!-- Red Cross [X] Overlay -->
      <g stroke="#E81E25" stroke-width="12" stroke-linecap="round">
        <line x1="26" y1="26" x2="134" y2="134"/>
        <line x1="134" y1="26" x2="26" y2="134"/>
      </g>
      <g stroke="#FF5C61" stroke-width="5" stroke-linecap="round">
        <line x1="26" y1="26" x2="134" y2="134"/>
        <line x1="134" y1="26" x2="26" y2="134"/>
      </g>
    ` : "";

    const svg = `
    <svg width="160" height="160" viewBox="0 0 160 160" xmlns="http://www.w3.org/2000/svg">
      <defs>
        <radialGradient id="cardBg" cx="50%" cy="40%" r="65%">
          <stop offset="0%" stop-color="${rInfo.innerGlow}" stop-opacity="0.30"/>
          <stop offset="100%" stop-color="${rInfo.bgFill}" stop-opacity="1.0"/>
        </radialGradient>
        <filter id="shadow" x="-10%" y="-10%" width="120%" height="120%">
          <feDropShadow dx="0" dy="2" stdDeviation="2" flood-color="#000000" flood-opacity="0.8"/>
        </filter>
      </defs>

      <!-- Card Base -->
      <rect x="5" y="5" width="150" height="150" rx="16" fill="url(#cardBg)" stroke="${rInfo.colorHex}" stroke-width="5.5"/>
      <rect x="9" y="9" width="142" height="142" rx="12" fill="none" stroke="${rInfo.innerGlow}" stroke-width="1" stroke-opacity="0.5"/>

      <!-- Rarity Symbol in Top-Left Corner -->
      <text x="16" y="24" font-family="Arial, Helvetica, sans-serif" font-size="13" font-weight="bold" fill="${rInfo.colorHex}" opacity="0.85">${rInfo.symbol}</text>

      <!-- Center In-Game Artwork -->
      ${artwork}

      <!-- Bottom Name Banner -->
      <text x="80" y="142" font-family="'Segoe UI', Roboto, Helvetica, Arial, sans-serif" font-size="14" font-weight="bold" text-anchor="middle" fill="#ffffff" filter="url(#shadow)">${safeName}</text>

      <!-- Optional Defeated Red X -->
      ${deadOverlay}
    </svg>
    `.trim();

    return await sharp(Buffer.from(svg)).png({ compressionLevel: 8 }).toBuffer();
}

module.exports = {
    generateCardPng,
    RARITY_INFO
};
