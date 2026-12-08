#ifndef RR_ASSETS_MOB_TARBOSAURUS_H
#define RR_ASSETS_MOB_TARBOSAURUS_H

struct rr_renderer;

void rr_tarbosaurus_tail_draw(struct rr_renderer *renderer);
void rr_tarbosaurus_leg_draw(struct rr_renderer *renderer);
void rr_tarbosaurus_arm_draw(struct rr_renderer *renderer);
void rr_tarbosaurus_body_draw(struct rr_renderer *renderer);
void rr_tarbosaurus_head_draw(struct rr_renderer *renderer);
void rr_tarbosaurus_draw(struct rr_renderer *renderer, float raw_time);
void rr_tarbosaurus_static_draw(struct rr_renderer *renderer);

#endif
