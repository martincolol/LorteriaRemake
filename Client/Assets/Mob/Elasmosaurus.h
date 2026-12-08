#pragma once

#include <stdint.h>

struct rr_renderer;

void rr_elasmosaurus_front_flipper_draw(struct rr_renderer *renderer);
void rr_elasmosaurus_rear_flipper_draw(struct rr_renderer *renderer);
void rr_elasmosaurus_tail_draw(struct rr_renderer *renderer);
void rr_elasmosaurus_body_draw(struct rr_renderer *renderer);
void rr_elasmosaurus_neck_draw(struct rr_renderer *renderer);
void rr_elasmosaurus_body_draw_animated(struct rr_renderer *renderer, float raw_time);

void rr_elasmosaurus_draw(struct rr_renderer *renderer, float raw_time);
void rr_elasmosaurus_static_draw(struct rr_renderer *renderer);
