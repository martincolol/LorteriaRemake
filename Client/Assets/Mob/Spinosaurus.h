#ifndef RR_ASSETS_MOB_SPINOSAURUS_H
#define RR_ASSETS_MOB_SPINOSAURUS_H

struct rr_renderer;

void rr_spinosaurus_tail_draw(struct rr_renderer *renderer);
void rr_spinosaurus_leg_draw(struct rr_renderer *renderer);
void rr_spinosaurus_arm_draw(struct rr_renderer *renderer);
void rr_spinosaurus_body_draw(struct rr_renderer *renderer);
void rr_spinosaurus_head_draw(struct rr_renderer *renderer);

void rr_spinosaurus_draw(struct rr_renderer *renderer, float raw_time);
void rr_spinosaurus_static_draw(struct rr_renderer *renderer);

#endif
