// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <Client/Renderer/ComponentRender.h>

#include <math.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Assets/Render.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>

void rr_component_flower_render(EntityIdx entity, struct rr_game *game,
                                struct rr_simulation *simulation)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_flower *flower =
        rr_simulation_get_flower(simulation, entity);
    struct rr_renderer_context_state state;
    uint8_t is_hell =
        rr_simulation_get_relations(simulation, entity)->team >=
        rr_simulation_team_id_hell;
    if (!game->cache.hide_damage)
    {
        float dmg = rr_simulation_get_health(simulation, entity)->damage_animation;
        if (dmg > 0 && !is_hell)
            rr_renderer_add_color_filter(renderer, 0xffff0000, 0.5f * dmg);
    }
    rr_renderer_set_global_alpha(renderer, (1 - physical->deletion_animation) *
                                               renderer->state.global_alpha);
    rr_renderer_scale(renderer, 1 + physical->deletion_animation * 0.5);
    rr_renderer_scale(renderer, physical->radius / 25);
    rr_renderer_rotate(renderer, physical->lerp_angle);
    uint32_t body_fill = is_hell ? 0xffAD1617 : 0xffffe763;
    uint32_t body_stroke = is_hell ? 0xff8B1312 : 0xffcfbb50;
    rr_renderer_set_stroke(renderer, body_stroke);
    rr_renderer_set_fill(renderer, body_fill);
    rr_renderer_set_line_width(renderer, 3);
    uint8_t split_part = 0; // 0 = full, 1 = Part 1 (Left piece), 2 = Part 2 (Right piece)
    if (flower->face_flags & 0x04)
        split_part = 1;
    else if (flower->face_flags & 0x08)
        split_part = 2;
    else if (game->player_info && game->player_info->soul_splitter_active)
    {
        if (entity == (EntityIdx)game->player_info->flower_id)
            split_part = 1;
        else if (entity == (EntityIdx)game->player_info->sub_flower_id)
            split_part = 2;
    }

    if (split_part == 1)
    {
        // Part 1: Left piece (Left eye + mouth)
        float R = 25.0f;
        float angTop = -M_PI * 0.5f;
        float angBot = 1.37f;
        float v1x = -3.8f, v1y = -9.8f;
        float v2x = 9.8f, v2y = 12.1f;

        rr_renderer_begin_path(renderer);
        rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angBot, angTop, 0);
        rr_renderer_line_to(renderer, v1x, v1y);
        rr_renderer_line_to(renderer, v2x, v2y);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_line_width(renderer, 1.5);
        rr_renderer_set_line_cap(renderer, 1);

        if (flower->dead)
        {
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -10, -8);
            rr_renderer_line_to(renderer, -4, -2);
            rr_renderer_move_to(renderer, -4, -8);
            rr_renderer_line_to(renderer, -10, -2);
            rr_renderer_stroke(renderer);
        }
        else
        {
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_set_fill(renderer, 0xff222222);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, -7, -5, 3.25, 6.5);
            rr_renderer_fill(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, -7, -5, 3, 6);
            rr_renderer_clip(renderer);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -7 + flower->lerp_eye_x, -5 + flower->lerp_eye_y, 3);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }

        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -6, 10);
        rr_renderer_quadratic_curve_to(renderer, 0, flower->lerp_mouth, 6, 10);
        rr_renderer_stroke(renderer);

        if (flower->lerp_mouth <= 8 && !flower->dead &&
            renderer->state.global_alpha > 0.5)
        {
            rr_renderer_context_state_init(renderer, &state);
            // Clip to Part 1 body so no wedge pixel can ever extend beyond cut edge
            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angBot, angTop, 0);
            rr_renderer_line_to(renderer, v1x, v1y);
            rr_renderer_line_to(renderer, v2x, v2y);
            rr_renderer_close_path(renderer);
            rr_renderer_clip(renderer);

            rr_renderer_translate(renderer, 0, -flower->lerp_mouth - 7.8);
            rr_renderer_set_fill(renderer, body_fill);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -12, 0);
            rr_renderer_line_to(renderer, 0, 0);
            rr_renderer_line_to(renderer, 0, 6);
            rr_renderer_line_to(renderer, -12, 0);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }
    }
    else if (split_part == 2)
    {
        // Part 2: Right piece (Right eye only, NO mouth)
        float R = 25.0f;
        float angTop = -M_PI * 0.5f;
        float angBot = 1.37f;
        float v1x = -3.8f, v1y = -9.8f;
        float v2x = 9.8f, v2y = 12.1f;

        rr_renderer_begin_path(renderer);
        rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angTop, angBot, 0);
        rr_renderer_line_to(renderer, v2x, v2y);
        rr_renderer_line_to(renderer, v1x, v1y);
        rr_renderer_close_path(renderer);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_line_width(renderer, 1.5);
        rr_renderer_set_line_cap(renderer, 1);

        if (flower->dead)
        {
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 10, -8);
            rr_renderer_line_to(renderer, 4, -2);
            rr_renderer_move_to(renderer, 4, -8);
            rr_renderer_line_to(renderer, 10, -2);
            rr_renderer_stroke(renderer);
        }
        else
        {
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_set_fill(renderer, 0xff222222);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 7, -5, 3.25, 6.5);
            rr_renderer_fill(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 7, -5, 3, 6);
            rr_renderer_clip(renderer);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 7 + flower->lerp_eye_x, -5 + flower->lerp_eye_y, 3);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }

        // Part 2 has NO mouth

        if (flower->lerp_mouth <= 8 && !flower->dead &&
            renderer->state.global_alpha > 0.5)
        {
            rr_renderer_context_state_init(renderer, &state);
            // Clip to Part 2 body so no wedge pixel can ever extend beyond cut edge
            rr_renderer_begin_path(renderer);
            rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R, angTop, angBot, 0);
            rr_renderer_line_to(renderer, v2x, v2y);
            rr_renderer_line_to(renderer, v1x, v1y);
            rr_renderer_close_path(renderer);
            rr_renderer_clip(renderer);

            rr_renderer_translate(renderer, 0, -flower->lerp_mouth - 7.8);
            rr_renderer_set_fill(renderer, body_fill);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0, 0);
            rr_renderer_line_to(renderer, 12, 0);
            rr_renderer_line_to(renderer, 0, 6);
            rr_renderer_line_to(renderer, 0, 0);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }
    }
    else
    {
        // Full normal flower
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0, 25);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_line_width(renderer, 1.5);
        rr_renderer_set_line_cap(renderer, 1);
        if (flower->dead)
        {
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -10, -8);
            rr_renderer_line_to(renderer, -4, -2);
            rr_renderer_move_to(renderer, -4, -8);
            rr_renderer_line_to(renderer, -10, -2);
            rr_renderer_move_to(renderer, 10, -8);
            rr_renderer_line_to(renderer, 4, -2);
            rr_renderer_move_to(renderer, 4, -8);
            rr_renderer_line_to(renderer, 10, -2);
            rr_renderer_stroke(renderer);
        }
        else
        {
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_set_fill(renderer, 0xff222222);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, -7, -5, 3.25, 6.5);
            rr_renderer_fill(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, 7, -5, 3.25, 6.5);
            rr_renderer_fill(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_ellipse(renderer, -7, -5, 3, 6);
            rr_renderer_ellipse(renderer, 7, -5, 3, 6);
            rr_renderer_clip(renderer);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, -7 + flower->lerp_eye_x, -5 + flower->lerp_eye_y,
                            3);
            rr_renderer_fill(renderer);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 7 + flower->lerp_eye_x, -5 + flower->lerp_eye_y,
                            3);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -6, 10);
        rr_renderer_quadratic_curve_to(renderer, 0, flower->lerp_mouth, 6, 10);
        rr_renderer_stroke(renderer);
        if (flower->lerp_mouth <= 8 && !flower->dead &&
            renderer->state.global_alpha > 0.5)
        {
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 0, -flower->lerp_mouth - 7.8);
            rr_renderer_set_fill(renderer, body_fill);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -12, 0);
            rr_renderer_line_to(renderer, 12, 0);
            rr_renderer_line_to(renderer, 0, 6);
            rr_renderer_line_to(renderer, -12, 0);
            rr_renderer_fill(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }
    }
    if (flower->crest_count)
    {
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 0, -21.75);
        rr_renderer_scale2(renderer, 1, flower->crest_count);
        rr_renderer_translate(renderer, 0, -14.25);
        rr_renderer_draw_petal(renderer, rr_petal_id_crest, 0, 0);
        rr_renderer_context_state_free(renderer, &state);
    }
    if (flower->third_eye_count)
    {
        float start = ((flower->third_eye_count - 1) / 2 * 2 + (flower->third_eye_count - 1) % 2) / (2 * (float)RR_MAX_SLOT_COUNT);
        struct rr_vector vector;
        for (uint8_t i = 0; i < flower->third_eye_count; ++i)
        {
            rr_vector_from_polar(&vector, 1, 2 * M_PI * (-0.25 - start + i / (float)RR_MAX_SLOT_COUNT));
            rr_vector_scale(&vector, 15 + 4 * fabsf(vector.x) + 3 * fmaxf(vector.y, 0));
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, vector.x, vector.y);
            if (flower->dead)
            {
                rr_renderer_begin_path(renderer);
                rr_renderer_move_to(renderer, 2, -2);
                rr_renderer_line_to(renderer, -2, 2);
                rr_renderer_move_to(renderer, -2, -2);
                rr_renderer_line_to(renderer, 2, 2);
                rr_renderer_stroke(renderer);
            }
            else
            {
                rr_renderer_scale(renderer, 0.375);
                rr_renderer_draw_third_eye(
                    renderer, flower->lerp_eye_x, flower->lerp_eye_y);
            }
            rr_renderer_context_state_free(renderer, &state);
        }
    }
    if (flower->crown_count)
    {
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 0, -36);
        rr_renderer_scale2(renderer, 1, flower->crown_count);
        rr_renderer_translate(renderer, 0, 10);
        rr_renderer_scale(renderer, 0.9);
        rr_renderer_draw_crown_petal(renderer, is_hell);
        rr_renderer_context_state_free(renderer, &state);
    }
    if (flower->crown_pharaoh_count)
    {
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 0, -36);
        rr_renderer_scale2(renderer, 1, flower->crown_pharaoh_count);
        rr_renderer_translate(renderer, 0, 10);
        rr_renderer_rotate(renderer, 90.0f * (float)M_PI / 180.0f);
        rr_renderer_scale(renderer, 1.0);
        rr_beetle_king_crown_draw(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }
}
