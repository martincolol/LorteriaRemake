#ifndef RR_ASSETS_MOB_REX_H
#define RR_ASSETS_MOB_REX_H

struct rr_renderer;

void rr_trex_tail_draw(struct rr_renderer *renderer);
void rr_trex_leg_draw(struct rr_renderer *renderer);
void rr_trex_arm_draw(struct rr_renderer *renderer);
void rr_trex_body_draw(struct rr_renderer *renderer);
void rr_trex_head_draw(struct rr_renderer *renderer);
void rr_trex_draw(struct rr_renderer *renderer, float raw_time);
void rr_trex_static_draw(struct rr_renderer *renderer);

#endif

