#ifndef RR_ASSETS_MOB_DODO_H
#define RR_ASSETS_MOB_DODO_H

struct rr_renderer;

void rr_dodo_body_draw(struct rr_renderer *renderer);
void rr_dodo_wing_draw(struct rr_renderer *renderer);
void rr_dodo_head_draw(struct rr_renderer *renderer);
void rr_dodo_draw(struct rr_renderer *renderer, float raw_time);
void rr_dodo_static_draw(struct rr_renderer *renderer);

#endif
