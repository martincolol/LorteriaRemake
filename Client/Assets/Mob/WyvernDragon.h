#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_wyvern_dragon_draw(struct rr_renderer *renderer, uint8_t element_id, float raw_time);

void rr_ice_dragon_static_draw(struct rr_renderer *renderer);
void rr_fire_dragon_static_draw(struct rr_renderer *renderer);
void rr_lightning_dragon_static_draw(struct rr_renderer *renderer);
void rr_earth_dragon_static_draw(struct rr_renderer *renderer);
void rr_rainbow_dragon_static_draw(struct rr_renderer *renderer);
