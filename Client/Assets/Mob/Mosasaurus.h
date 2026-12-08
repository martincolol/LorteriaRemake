#ifndef RR_ASSETS_MOB_MOSASAURUS_H
#define RR_ASSETS_MOB_MOSASAURUS_H

struct rr_renderer;

void rr_mosasaurus_front_flipper_draw(struct rr_renderer *renderer);
void rr_mosasaurus_rear_flipper_draw(struct rr_renderer *renderer);
void rr_mosasaurus_tail_draw(struct rr_renderer *renderer);
void rr_mosasaurus_body_draw(struct rr_renderer *renderer);
void rr_mosasaurus_body_draw_animated(struct rr_renderer *renderer, float raw_time);

void rr_mosasaurus_draw(struct rr_renderer *renderer, float raw_time);
void rr_mosasaurus_static_draw(struct rr_renderer *renderer);

#endif
