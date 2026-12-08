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

#include <Client/Renderer/Renderer.h>

#define SCORPION_BODY 0xffc69a2d
#define SCORPION_BODY_DARK 0xff9e7b24
#define SCORPION_DARK 0xff333333
#define SCORPION_STINGER_STROKE 0xff222222

/* layout càng — khớp HTML đã chốt */
#define SCORPION_CLAW_SHIFT 28.0f
#define SCORPION_CLAW_GAP 3.0f

static void scorpion_round_stroke(struct rr_renderer *renderer, float width,
                                 uint32_t color)
{
    rr_renderer_set_stroke(renderer, color);
    rr_renderer_set_line_width(renderer, width);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
}

void rr_scorpion_claw1_draw(struct rr_renderer *renderer)
{
    float ox = SCORPION_CLAW_SHIFT;
    float oy = SCORPION_CLAW_GAP;

    rr_renderer_set_fill(renderer, SCORPION_DARK);
    scorpion_round_stroke(renderer, 4.2f, SCORPION_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, ox + 0.00f, oy + 5.40f);
    rr_renderer_quadratic_curve_to(renderer, ox + 12.00f, oy + 10.40f,
                                   ox + 22.00f, oy + 5.40f);
    rr_renderer_quadratic_curve_to(renderer, ox + 12.00f, oy + 7.00f,
                                   ox + 0.00f, oy + 1.80f);
    rr_renderer_line_to(renderer, ox + 0.00f, oy + 5.40f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_scorpion_claw2_draw(struct rr_renderer *renderer)
{
    float ox = SCORPION_CLAW_SHIFT;
    float oy = -SCORPION_CLAW_GAP;

    rr_renderer_set_fill(renderer, SCORPION_DARK);
    scorpion_round_stroke(renderer, 4.2f, SCORPION_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, ox + 0.00f, oy - 5.40f);
    rr_renderer_quadratic_curve_to(renderer, ox + 12.00f, oy - 10.40f,
                                   ox + 22.00f, oy - 5.40f);
    rr_renderer_quadratic_curve_to(renderer, ox + 12.00f, oy - 7.00f,
                                   ox + 0.00f, oy - 1.80f);
    rr_renderer_line_to(renderer, ox + 0.00f, oy - 5.40f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_scorpion_leg_draw(struct rr_renderer *renderer)
{
    scorpion_round_stroke(renderer, 5.0f, SCORPION_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.00f, 0.00f);
    rr_renderer_quadratic_curve_to(renderer, 16.69f, 14.15f, 23.84f, 28.30f);
    rr_renderer_stroke(renderer);
}

void rr_scorpion_body_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, SCORPION_BODY);
    scorpion_round_stroke(renderer, 5.0f, SCORPION_BODY_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.00f, -30.00f);
    rr_renderer_quadratic_curve_to(renderer, 40.00f, -20.00f, 40.00f, 0.00f);
    rr_renderer_quadratic_curve_to(renderer, 40.00f, 20.00f, 0.00f, 30.00f);
    rr_renderer_quadratic_curve_to(renderer, -40.00f, 35.00f, -40.00f, 0.00f);
    rr_renderer_quadratic_curve_to(renderer, -40.00f, -35.00f, 0.00f, -30.00f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    scorpion_round_stroke(renderer, 7.0f, SCORPION_BODY_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 22.00f, -12.00f);
    rr_renderer_quadratic_curve_to(renderer, 26.00f, 0.00f, 22.00f, 12.00f);
    rr_renderer_move_to(renderer, 7.00f, -18.00f);
    rr_renderer_quadratic_curve_to(renderer, 10.50f, 0.00f, 7.00f, 18.00f);
    rr_renderer_move_to(renderer, -7.00f, -18.00f);
    rr_renderer_quadratic_curve_to(renderer, -10.50f, 0.00f, -7.00f, 18.00f);
    rr_renderer_move_to(renderer, -22.00f, -15.00f);
    rr_renderer_quadratic_curve_to(renderer, -27.00f, 0.00f, -22.00f, 15.00f);
    rr_renderer_stroke(renderer);
}

void rr_scorpion_tail_draw(struct rr_renderer *renderer)
{
    rr_renderer_set_fill(renderer, SCORPION_BODY);
    scorpion_round_stroke(renderer, 5.0f, SCORPION_BODY_DARK);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -45.0000f, 0.00f);
    rr_renderer_bezier_curve_to(renderer, -44.9098f, 9.50f, -41.6136f, 14.25f,
                                -32.4196f, 14.20f);
    rr_renderer_bezier_curve_to(renderer, -23.2258f, 14.15f, -12.0197f, 9.00f,
                                -8.2491f, 0.00f);
    rr_renderer_bezier_curve_to(renderer, -12.0197f, -9.00f, -23.2258f, -14.15f,
                                -32.4196f, -14.20f);
    rr_renderer_bezier_curve_to(renderer, -41.6136f, -14.25f, -44.9098f, -9.50f,
                                -45.0000f, 0.00f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -37.00f, -5.00f);
    rr_renderer_quadratic_curve_to(renderer, -36.00f, 0.00f, -37.00f, 5.00f);
    rr_renderer_move_to(renderer, -27.00f, 5.00f);
    rr_renderer_quadratic_curve_to(renderer, -25.00f, 0.00f, -27.00f, -5.00f);
    rr_renderer_stroke(renderer);

    rr_renderer_set_fill(renderer, SCORPION_DARK);
    scorpion_round_stroke(renderer, 5.0f, SCORPION_STINGER_STROKE);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -5.7491f, 0.00f);
    rr_renderer_line_to(renderer, -12.7491f, -7.00f);
    rr_renderer_line_to(renderer, -12.7491f, 7.00f);
    rr_renderer_line_to(renderer, -5.7491f, 0.00f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}