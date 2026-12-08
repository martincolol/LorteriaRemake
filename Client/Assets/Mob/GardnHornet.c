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

/* gardn Mob.cc :: MobID::kHornet  (scale radius/30, bake tại 30)
 *   body   = 0xffffd363
 *   stroke = HSV(body, 0.8) = 0xffcca94f
 *   sting / kìm stroke = 0xff333333 / 0xff292929
 */
#define HORNET_BODY 0xffffd363
#define HORNET_BODY_DARK 0xffcca94f
#define HORNET_DARK 0xff333333
#define HORNET_DARKER 0xff292929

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

void rr_hornet_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;

    rr_renderer_scale(renderer, 4.0f);
    /* thân */
    rr_renderer_set_fill(renderer, HORNET_BODY);
    rr_renderer_begin_path(renderer);
    ellipse_path(renderer, 30.0f, 20.0f);
    rr_renderer_fill(renderer);

    /* 3 sọc — clip trong ellipse */
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_begin_path(renderer);
    ellipse_path(renderer, 30.0f, 20.0f);
    rr_renderer_clip(renderer);
    rr_renderer_set_fill(renderer, HORNET_DARK);
    fill_rect_path(renderer, -30.0f, -20.0f, 10.0f, 40.0f);
    fill_rect_path(renderer, -10.0f, -20.0f, 10.0f, 40.0f);
    fill_rect_path(renderer, 10.0f, -20.0f, 10.0f, 40.0f);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_set_stroke(renderer, HORNET_BODY_DARK);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_begin_path(renderer);
    ellipse_path(renderer, 30.0f, 20.0f);
    rr_renderer_stroke(renderer);

    /* 2 kìm vàng phía đầu */
    rr_renderer_set_fill(renderer, HORNET_BODY);
    rr_renderer_set_stroke(renderer, HORNET_DARK);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 25.0f, 5.0f);
    rr_renderer_quadratic_curve_to(renderer, 40.0f, 10.0f, 50.0f, 15.0f);
    rr_renderer_quadratic_curve_to(renderer, 40.0f, 5.0f, 25.0f, 5.0f);
    rr_renderer_move_to(renderer, 25.0f, -5.0f);
    rr_renderer_quadratic_curve_to(renderer, 40.0f, -10.0f, 50.0f, -15.0f);
    rr_renderer_quadratic_curve_to(renderer, 40.0f, -5.0f, 25.0f, -5.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}
