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

/* gardn Mob.cc :: MobID::kBee
 *   body   = 0xffffe763
 *   stroke = HSV(body, 0.8) = 0xffccb94f
 *   sting / râu / bi = 0xff333333 / 0xff292929
 */
#define BEE_BODY 0xffffe763
#define BEE_BODY_DARK 0xffccb94f
#define BEE_DARK 0xff333333
#define BEE_DARKER 0xff292929

static void ellipse_path(struct rr_renderer *renderer, float rx, float ry)
{
    float kx = rx * 0.55228475f;
    float ky = ry * 0.55228475f;

    rr_renderer_move_to(renderer, rx, 0.0f);
    rr_renderer_bezier_curve_to(renderer, rx, ky, kx, ry, 0.0f, ry);
    rr_renderer_bezier_curve_to(renderer, -kx, ry, -rx, ky, -rx, 0.0f);
    rr_renderer_bezier_curve_to(renderer, -rx, -ky, -kx, -ry, 0.0f, -ry);
    rr_renderer_bezier_curve_to(renderer, kx, -ry, rx, -ky, rx, 0.0f);
}

static void circle_path(struct rr_renderer *renderer, float cx, float cy,
                        float r)
{
    float k = r * 0.55228475f;

    rr_renderer_move_to(renderer, cx + r, cy);
    rr_renderer_bezier_curve_to(renderer, cx + r, cy + k, cx + k, cy + r, cx,
                                cy + r);
    rr_renderer_bezier_curve_to(renderer, cx - k, cy + r, cx - r, cy + k,
                                cx - r, cy);
    rr_renderer_bezier_curve_to(renderer, cx - r, cy - k, cx - k, cy - r, cx,
                                cy - r);
    rr_renderer_bezier_curve_to(renderer, cx + k, cy - r, cx + r, cy - k,
                                cx + r, cy);
}

static void fill_rect_path(struct rr_renderer *renderer, float x, float y,
                           float w, float h)
{
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, x, y);
    rr_renderer_line_to(renderer, x + w, y);
    rr_renderer_line_to(renderer, x + w, y + h);
    rr_renderer_line_to(renderer, x, y + h);
    rr_renderer_line_to(renderer, x, y);
    rr_renderer_fill(renderer);
}

void rr_bee_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;

    rr_renderer_scale(renderer, 4.0f);
    /* ngòi sau */
    rr_renderer_set_fill(renderer, BEE_DARK);
    rr_renderer_set_stroke(renderer, BEE_DARKER);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -25.0f, 9.0f);
    rr_renderer_line_to(renderer, -37.0f, 0.0f);
    rr_renderer_line_to(renderer, -25.0f, -9.0f);
    rr_renderer_line_to(renderer, -25.0f, 9.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    /* thân */
    rr_renderer_set_fill(renderer, BEE_BODY);
    rr_renderer_begin_path(renderer);
    ellipse_path(renderer, 30.0f, 20.0f);
    rr_renderer_fill(renderer);

    /* 3 sọc */
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_begin_path(renderer);
    ellipse_path(renderer, 30.0f, 20.0f);
    rr_renderer_clip(renderer);
    rr_renderer_set_fill(renderer, BEE_DARK);
    fill_rect_path(renderer, -30.0f, -20.0f, 10.0f, 40.0f);
    fill_rect_path(renderer, -10.0f, -20.0f, 10.0f, 40.0f);
    fill_rect_path(renderer, 10.0f, -20.0f, 10.0f, 40.0f);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_set_stroke(renderer, BEE_BODY_DARK);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_begin_path(renderer);
    ellipse_path(renderer, 30.0f, 20.0f);
    rr_renderer_stroke(renderer);

    /* râu trên */
    rr_renderer_set_stroke(renderer, BEE_DARK);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 25.0f, -5.0f);
    rr_renderer_quadratic_curve_to(renderer, 35.0f, -5.0f, 40.0f, -15.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_fill(renderer, BEE_DARK);
    rr_renderer_begin_path(renderer);
    circle_path(renderer, 40.0f, -15.0f, 5.0f);
    rr_renderer_fill(renderer);

    /* râu dưới */
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 25.0f, 5.0f);
    rr_renderer_quadratic_curve_to(renderer, 35.0f, 5.0f, 40.0f, 15.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_begin_path(renderer);
    circle_path(renderer, 40.0f, 15.0f, 5.0f);
    rr_renderer_fill(renderer);
}
