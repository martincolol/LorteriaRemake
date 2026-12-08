#ifndef RR_RENDER_FORGE_NPC_H
#define RR_RENDER_FORGE_NPC_H

#include <stdint.h>
#include <stdbool.h>
#include <Client/Renderer/Renderer.h>

struct rr_game;

#define RR_FORGE_NPC_WORLD_X 48128.0f
#define RR_FORGE_NPC_WORLD_Y 51900.0f
#define RR_FORGE_INTERACT_RADIUS 260.0f

// Render full Forge zone (North Hearth Arch, Runic Pillars, Anvil with 5 Petal slots, Trough, Ore, Vines, Forger NPC, Mjolnir)
void render_forge_npc_zone(struct rr_renderer *r, float world_x, float world_y,
                           float time_sec, struct rr_game *game);

// Check if local player is within interaction distance of Forger NPC
uint8_t rr_forge_npc_is_near_player(struct rr_game *game, float *out_dist);

// Draw florr.io rounded petal slot background
void draw_florr_petal_slot_bg(struct rr_renderer *r, float x, float y, float slot_size, uint8_t rarity);

// Draw avatar portrait of Forger NPC
void rr_forge_npc_draw_avatar(struct rr_renderer *r, float cx, float cy, float radius, float t);

#endif // RR_RENDER_FORGE_NPC_H
