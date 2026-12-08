#pragma once

#include <stdint.h>

struct rr_renderer;

// 4 hàm vẽ tĩnh từng bộ phận để bake 1 lần vào mob_sprites[rr_mob_id_jack]
void rr_jack_cloak_draw(struct rr_renderer *renderer);
void rr_jack_left_arm_draw(struct rr_renderer *renderer);
void rr_jack_body_draw(struct rr_renderer *renderer);
void rr_jack_right_arm_draw(struct rr_renderer *renderer);

// Hàm vẽ tổng hợp (dùng cho preview/static hoặc fallback)
void rr_jack_draw(struct rr_renderer *renderer, float raw_time, uint8_t face_variant);
void rr_jack_static_draw(struct rr_renderer *renderer);