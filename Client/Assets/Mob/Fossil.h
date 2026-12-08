#ifndef RR_ASSETS_MOB_FOSSIL_H
#define RR_ASSETS_MOB_FOSSIL_H

#include <stdint.h>

struct rr_renderer;

void rr_fossil_var0_draw(struct rr_renderer *renderer);
void rr_fossil_var1_draw(struct rr_renderer *renderer);
void rr_fossil_draw(struct rr_renderer *renderer, float raw_time, uint32_t seed);
void rr_fossil_static_draw(struct rr_renderer *renderer);

#endif
