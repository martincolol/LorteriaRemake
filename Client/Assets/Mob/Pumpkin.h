#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_pumpkin_draw(struct rr_renderer *renderer, float raw_time, uint8_t face_variant);
void rr_pumpkin_static_draw(struct rr_renderer *renderer);
