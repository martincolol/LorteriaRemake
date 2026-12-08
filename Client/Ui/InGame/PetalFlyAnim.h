#pragma once

#include <stdint.h>

#define RR_MAX_PETAL_FLY_ANIMS 32

enum rr_petal_fly_type
{
    RR_FLY_EQUIP,
    RR_FLY_UNEQUIP,
    RR_FLY_CUSTOM,
};

struct rr_game;
struct rr_ui_element;

struct rr_petal_fly_item
{
    uint8_t active;
    uint8_t type;            // RR_FLY_EQUIP, RR_FLY_UNEQUIP, or RR_FLY_CUSTOM
    uint8_t id;
    uint8_t rarity;
    uint8_t target_slot;     // for RR_FLY_EQUIP: slot index 0..23
    uint8_t fade_end;        // 1 = fade out near end
    float start_x, start_y;
    float target_x, target_y;
    float start_size;
    float target_size;
    float start_tilt;
    float arc_height;
    float elapsed;
    float duration;
};

void rr_petal_fly_anim_init(void);

void rr_petal_fly_anim_start_equip(struct rr_game *game,
                                   uint8_t id, uint8_t rarity,
                                   uint8_t target_slot,
                                   float from_x, float from_y);

void rr_petal_fly_anim_start_glide(struct rr_game *game,
                                   uint8_t id, uint8_t rarity,
                                   uint8_t target_slot,
                                   float from_x, float from_y,
                                   float start_size, float start_tilt,
                                   float duration);

void rr_petal_fly_anim_start_unequip(struct rr_game *game,
                                     uint8_t id, uint8_t rarity,
                                     float from_x, float from_y);

void rr_petal_fly_anim_start_custom(struct rr_game *game,
                                    uint8_t id, uint8_t rarity,
                                    float from_x, float from_y,
                                    float to_x, float to_y,
                                    float start_size, float target_size,
                                    float start_tilt, float duration,
                                    float arc_height, uint8_t fade_end);

uint8_t rr_petal_fly_anim_is_slot_incoming(uint8_t slot);

struct rr_ui_element *rr_ui_petal_fly_layer_init(void);
