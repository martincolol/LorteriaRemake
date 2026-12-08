#ifndef RR_ASSETS_MOB_GRAVESTONE_H
#define RR_ASSETS_MOB_GRAVESTONE_H

#include <stdint.h>

struct rr_renderer;

void rr_gravestone_draw(struct rr_renderer *renderer, float raw_time, uint32_t seed);
void rr_gravestone_static_draw(struct rr_renderer *renderer);

#endif
