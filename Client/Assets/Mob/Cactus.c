// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see https://www.gnu.org/licenses/.

#include <Client/Assets/Render.h>

#include <math.h>

#include <Client/Renderer/Renderer.h>

/* gardn Mob.cc :: MobID::kCactus
 *   fill   = 0xff32a852
 *   stroke = HSV(fill, 0.8) = 0xff288642
 *   gai    = 0xff222222
 *   vertices = floor(radius / 10) + 5
 */
#define CACTUS_RADIUS 30.0f
#define CACTUS_BODY 0xff32a852
#define CACTUS_BODY_DARK 0xff288642
#define CACTUS_SPIKE 0xff222222

void rr_cactus_draw_radius(struct rr_renderer *renderer, float radius)
{
    uint32_t vertices = (uint32_t)(radius / 10.0f + 5.0f);
    float step = 2.0f * (float)M_PI / (float)vertices;
    struct rr_renderer_context_state state;
    uint32_t i;

    /* gai den — tam giac, xoay deu */
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_fill(renderer, CACTUS_SPIKE);
    rr_renderer_begin_path(renderer);
    for (i = 0; i < vertices; ++i)
    {
        rr_renderer_move_to(renderer, 10.0f + radius, 0.0f);
        rr_renderer_line_to(renderer, 0.5f + radius, 3.0f);
        rr_renderer_line_to(renderer, 0.5f + radius, -3.0f);
        rr_renderer_line_to(renderer, 10.0f + radius, 0.0f);
        rr_renderer_rotate(renderer, step);
    }
    rr_renderer_fill(renderer);
    rr_renderer_context_state_free(renderer, &state);

    /* than xanh — quadratic giua cac dinh */
    rr_renderer_set_fill(renderer, CACTUS_BODY);
    rr_renderer_set_stroke(renderer, CACTUS_BODY_DARK);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, radius, 0.0f);
    for (i = 0; i < vertices; ++i)
    {
        float base = step * (float)i;
        float mid = base + (float)M_PI / (float)vertices;
        float next = base + step;
        rr_renderer_quadratic_curve_to(renderer, radius * 0.9f * cosf(mid),
                                       radius * 0.9f * sinf(mid),
                                       radius * cosf(next),
                                       radius * sinf(next));
    }
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_cactus_draw(struct rr_renderer *renderer)
{
    rr_cactus_draw_radius(renderer, CACTUS_RADIUS);
}
