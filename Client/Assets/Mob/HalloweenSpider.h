#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_halloween_spider_body_draw(struct rr_renderer *renderer);
void rr_halloween_spider_leg_pos_draw(struct rr_renderer *renderer);
void rr_halloween_spider_leg_neg_draw(struct rr_renderer *renderer);
void rr_halloween_spider_draw(struct rr_renderer *renderer, float raw_time);
void rr_halloween_spider_static_draw(struct rr_renderer *renderer);
