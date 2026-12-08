#ifndef RR_ASSETS_MOB_GHOST_H
#define RR_ASSETS_MOB_GHOST_H

struct rr_renderer;

void rr_ghost_arm_draw(struct rr_renderer *renderer);
void rr_ghost_body_draw(struct rr_renderer *renderer);
void rr_ghost_wisp_draw(struct rr_renderer *renderer);
void rr_ghost_draw(struct rr_renderer *renderer, float raw_time);
void rr_ghost_static_draw(struct rr_renderer *renderer);

#endif
