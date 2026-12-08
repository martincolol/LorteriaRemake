#ifndef RR_ASSETS_MOB_VELOCIRAPTOR_H
#define RR_ASSETS_MOB_VELOCIRAPTOR_H

struct rr_renderer;

void rr_velociraptor_tail_draw(struct rr_renderer *renderer);
void rr_velociraptor_leg_draw(struct rr_renderer *renderer);
void rr_velociraptor_arm_draw(struct rr_renderer *renderer);
void rr_velociraptor_body_draw(struct rr_renderer *renderer);
void rr_velociraptor_head_draw(struct rr_renderer *renderer);

void rr_velociraptor_draw(struct rr_renderer *renderer, float raw_time);
void rr_velociraptor_static_draw(struct rr_renderer *renderer);

#endif
