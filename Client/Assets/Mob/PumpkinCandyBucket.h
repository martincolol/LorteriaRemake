#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_pumpkin_candy_bucket_draw(struct rr_renderer *renderer, float raw_time, uint8_t variant);
void rr_pumpkin_candy_bucket_static_draw(struct rr_renderer *renderer);
