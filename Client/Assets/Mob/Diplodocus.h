#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_diplodocus_foot_draw(struct rr_renderer *renderer);
void rr_diplodocus_body_draw(struct rr_renderer *renderer);
void rr_diplodocus_head_draw(struct rr_renderer *renderer);

void rr_diplodocus_draw(struct rr_renderer *renderer, float raw_time);
void rr_diplodocus_static_draw(struct rr_renderer *renderer);
