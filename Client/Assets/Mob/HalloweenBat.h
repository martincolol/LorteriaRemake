#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_halloween_bat_wing_draw(struct rr_renderer *renderer);
void rr_halloween_bat_body_draw(struct rr_renderer *renderer);
void rr_halloween_bat_draw(struct rr_renderer *renderer, float raw_time);
void rr_halloween_bat_static_draw(struct rr_renderer *renderer);
