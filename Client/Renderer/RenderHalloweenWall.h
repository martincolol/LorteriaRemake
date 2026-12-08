#ifndef RR_RENDER_HALLOWEEN_WALL_H
#define RR_RENDER_HALLOWEEN_WALL_H

#include <Client/Renderer/Renderer.h>
#include <Shared/StaticData.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// =========================================================================
// HALLOWEEN SPOOKY CRYPT & GRAVEYARD COLOR PALETTE (Tone-sur-Tone Vector)
// =========================================================================

// Wall Palette (Ancient Cursed Obsidian Slate & Crypt Masonry)
#define COLOR_HW_WALL_FILL             0xff2c1e40 // Deep ancient obsidian slate #2C1E40
#define COLOR_HW_WALL_BORDER           0xff160e22 // Harmonic outer border #160E22 (tone-sur-tone ~45% darker)
#define COLOR_HW_WALL_SHADOW           0x550d0716 // Deep ambient drop shadow onto floor
#define COLOR_HW_WALL_PLATE_FILL       0xff382752 // Weathered crypt slab fill #382752
#define COLOR_HW_WALL_PLATE_BORDER     0xff231734 // Slab contour border #231734
#define COLOR_HW_WALL_PLATE_SHADOW     0x400b0612 // Cast shadow beneath slab
#define COLOR_HW_WALL_HIGHLIGHT        0xff543d78 // Crystal rune fracture highlight #543D78

// Geological Strata Layers (Multi-colored contrast across the wall cells)
#define COLOR_HW_WALL_STRATA_RUNIC     0xff4a3468 // Ancient runic slate seam #4A3468
#define COLOR_HW_WALL_STRATA_MORTAR    0xff634a87 // Weathered calcified tomb mortar #634A87
#define COLOR_HW_WALL_STRATA_ABYSS     0xff191024 // Deep abyssal cleavage #191024
#define COLOR_HW_WALL_CRACK            0x65130b1c // Vertical jagged rock joint crack

// Supernatural Glows & Accents
#define COLOR_HW_GLOW_ORANGE           0xfffa8136 // Jack-o'-Lantern glowing light #FA8136
#define COLOR_HW_GLOW_ORANGE_DARK      0xffba5c21 // Pumpkin shadow contour #BA5C21
#define COLOR_HW_GLOW_YELLOW           0xffffe14a // Supernatural yellow flame #FFE14A
#define COLOR_HW_STEM_GREEN            0xff4e7a2b // Gnarly vine stem green #4E7A2B
#define COLOR_HW_STEM_BORDER           0xff304d19 // Stem border #304D19
#define COLOR_HW_RUNE_CYAN             0xff38d9a9 // Spectral soul flame rune #38D9A9
#define COLOR_HW_RUNE_PURPLE           0xffc054e0 // Arcane mystic purple rune #C054E0

// Ground / Background Palette (Misty Cursed Mire & Crypt Earth)
#define COLOR_HW_GROUND_BASE           0xff181124 // Deep spooky dark loam #181124 (Always drawn first!)
#define COLOR_HW_GROUND_MUD            0xff120c1c // Abyss silt hollows #120C1C
#define COLOR_HW_GROUND_PEAT           0xff221733 // Decayed peat & soil ridge #221733
#define COLOR_HW_GROUND_MIST           0x2a442861 // Eerie low-lying mist ribbon
#define COLOR_HW_GROUND_CAUSTIC        0x1638d9a9 // Ghostly wisp radiance (spectral cyan)
#define COLOR_HW_GROUND_MOONLIGHT      0x168a68e8 // Eerie moonlight beam (ethereal violet)

// Clifftop & Scatter Props Palette
#define COLOR_HW_TOMB_FILL             0xff413952 // Weathered crypt tombstone #413952
#define COLOR_HW_TOMB_BORDER           0xff251f30 // Tombstone contour #251F30
#define COLOR_HW_BONE_FILL             0xffd4cbbf // Ancient skeletal bone #D4CBBF
#define COLOR_HW_BONE_POCKET           0x450d0716 // Soil excavation pocket
#define COLOR_HW_LEAF_RED              0xff9e2e18 // Decayed autumn maple red #9E2E18
#define COLOR_HW_LEAF_AMBER            0xffd35400 // Decayed autumn amber #D35400
#define COLOR_HW_MUSHROOM_CAP          0xff20c997 // Bioluminescent mushroom teal #20C997
#define COLOR_HW_MUSHROOM_GLOW         0x2520c997 // Bioluminescent soft aura
#define COLOR_HW_VINE_WOOD             0xff261b14 // Twisted briar vine wood #261B14
#define COLOR_HW_VINE_BORDER           0xff18110c // Briar vine border #18110C
#define COLOR_HW_COBWEB                0x30d8d0e8 // Translucent cobweb in cliff corners

// Neon Candy Witchcraft & Bucket Pumpkin Palette
#define COLOR_HW_NEON_MAGENTA          0xffff2b75 // Vibrant electric candy magenta
#define COLOR_HW_NEON_VIOLET           0xffc054e0 // Arcane mystic neon violet
#define COLOR_HW_NEON_CYAN             0xff38d9a9 // Spectral glow cyan
#define COLOR_HW_NEON_LIME             0xff52ff68 // Electric candy lime green
#define COLOR_HW_CANDY_PINK            0xffff73b5 // Sweet cotton candy pink
#define COLOR_HW_CANDY_YELLOW          0xffffe14a // Bright lemon candy yellow
#define COLOR_HW_CANDY_ORANGE          0xfffa8136 // Tangerine pumpkin candy orange
#define COLOR_HW_CANDY_WHITE           0xfffffdf7 // Sugar glaze white
#define COLOR_HW_CANDY_BLUE            0xff47d1ff // Bubblegum candy blue
#define COLOR_HW_BUCKET_HANDLE         0xff4a2e1b // Woven bucket handle wood
#define COLOR_HW_BUCKET_HANDLE_BORDER  0xff2a180d // Handle contour border
#define COLOR_HW_BUCKET_CAVITY         0xff2d1408 // Deep bucket interior hollow

// Render Spooky Graveyard & Crypt walls using rough organic 4-pass architecture
void render_halloween_rough_map(struct rr_renderer *r,
                                struct rr_maze_grid *grid,
                                uint32_t maze_dim,
                                float grid_size,
                                double leftX, double topY,
                                double rightX, double bottomY,
                                uint8_t detail_level,
                                uint8_t hide_decor);

// Render Spooky Graveyard & Mire background
void render_halloween_spooky_background(struct rr_renderer *r,
                                        double leftX, double topY,
                                        double rightX, double bottomY,
                                        uint8_t detail_level,
                                        uint8_t hide_decor,
                                        uint8_t hide_background);

#ifdef __cplusplus
}
#endif

#endif // RR_RENDER_HALLOWEEN_WALL_H
