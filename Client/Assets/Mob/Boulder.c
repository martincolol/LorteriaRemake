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
#include <stdint.h>

#include <Client/Renderer/Renderer.h>

/* gardn Mob.cc :: MobID::kRock / kBoulder
 *   fill   = 0xff777777
 *   stroke = HSV(fill, 0.8) = 0xff5f5f5f
 *   seed   = floor(radius) * 1957264 + 295726
 *   sides  = 4 + floor(radius / 10)
 *   meo    = binext() * radius * 0.1
 */
#define ROCK_RADIUS 20.0f
#define BOULDER_RADIUS 50.0f
#define ROCK_FILL 0xff777777
#define ROCK_STROKE 0xff5f5f5f

/* Helpers/Math.hh SeedGenerator */
static float rock_seed_next(uint32_t *seed)
{
    *seed = (*seed * 196314165u) + 907633515u;
    return (float)(*seed) / 4294967295.0f;
}

static float rock_seed_binext(uint32_t *seed)
{
    return rock_seed_next(seed) * 2.0f - 1.0f;
}

static void rr_rock_shape_draw(struct rr_renderer *renderer, float radius)
{
    uint32_t seed = (uint32_t)radius * 1957264u + 295726u;
    float deflection = radius * 0.1f;
    uint32_t sides = 4 + (uint32_t)(radius / 10.0f);
    float x0;
    float y0;
    uint32_t i;

    rr_renderer_set_fill(renderer, ROCK_FILL);
    rr_renderer_set_stroke(renderer, ROCK_STROKE);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);

    x0 = radius + rock_seed_binext(&seed) * deflection;
    y0 = rock_seed_binext(&seed) * deflection;
    rr_renderer_move_to(renderer, x0, y0);
    for (i = 1; i < sides; ++i)
    {
        float angle = 2.0f * (float)M_PI * (float)i / (float)sides;
        rr_renderer_line_to(renderer,
                            cosf(angle) * radius +
                                rock_seed_binext(&seed) * deflection,
                            sinf(angle) * radius +
                                rock_seed_binext(&seed) * deflection);
    }
    rr_renderer_line_to(renderer, x0, y0);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_rock_draw_radius(struct rr_renderer *renderer, float radius)
{
    rr_rock_shape_draw(renderer, radius);
}

void rr_boulder_draw_radius(struct rr_renderer *renderer, float radius)
{
    rr_rock_shape_draw(renderer, radius);
}

void rr_rock_draw(struct rr_renderer *renderer)
{
    rr_rock_draw_radius(renderer, ROCK_RADIUS);
}

void rr_boulder_draw(struct rr_renderer *renderer)
{
    rr_boulder_draw_radius(renderer, BOULDER_RADIUS);
}
