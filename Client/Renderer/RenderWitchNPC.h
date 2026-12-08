#ifndef RR_RENDER_WITCH_NPC_H
#define RR_RENDER_WITCH_NPC_H

#include <stdint.h>
#include <stdbool.h>
#include <Client/Renderer/Renderer.h>

struct rr_game;

#define RR_WITCH_NPC_CELL_X 40
#define RR_WITCH_NPC_CELL_Y 72
#define RR_WITCH_NPC_WORLD_X (2 * 20 * 1024 + 1024)
#define RR_WITCH_NPC_WORLD_Y (2 * 36 * 1024 + 1024)
#define RR_WITCH_INTERACT_RADIUS 260.0f

enum rr_potion_type
{
    RR_POTION_NONE = 0,
    RR_POTION_SWIFTNESS = 1,
    RR_POTION_STRENGTH = 2,
    RR_POTION_QUICK_PETAL = 3,
    RR_POTION_VITALITY = 4,
    RR_POTION_FORTUNE = 5,
    RR_POTION_SHIELD = 6,
    RR_POTION_MAX = 7
};

// Render full Witch zone (Trees, Cottage, Courtyard, Props, Sky the Witch, Cauldron)
void render_witch_npc_zone(struct rr_renderer *r, float world_x, float world_y,
                           float time_sec, struct rr_game *game);

// Render standalone potion bottle icon
void render_potion_bottle(struct rr_renderer *r, uint8_t potion_type,
                          uint8_t rarity, float scale);

// Draw full avatar portrait of Sky the Witch using NPC vector rendering
void rr_witch_npc_draw_avatar(struct rr_renderer *r, float cx, float cy, float radius, float t);

// Check if local player is within interaction distance of Sky the Witch
uint8_t rr_witch_npc_is_near_player(struct rr_game *game, float *out_dist);

#endif // RR_RENDER_WITCH_NPC_H
