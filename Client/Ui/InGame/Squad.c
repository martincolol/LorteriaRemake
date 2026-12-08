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

#include <Client/Ui/Ui.h>

#include <stdlib.h>

#include <Client/Game.h>
#include <Client/Renderer/ComponentRender.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Client/Ui/Engine.h>

#include <Client/InputData.h>
#include <Shared/Vector.h>
#include <Shared/StaticData.h>
#include <Shared/Utilities.h>
#include <Shared/Component/Flower.h>

struct player_hud_metadata
{
    uint8_t pos;
};

static uint8_t player_hud_should_show(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    struct player_hud_metadata *data = this->data;
    return game->player_infos[data->pos] != RR_NULL_ENTITY;
}

static void render_player_bar_piece(struct rr_ui_element *this,
                                    struct rr_game *game,
                                    struct rr_renderer *renderer,
                                    struct rr_component_player_info *player_info,
                                    EntityHash body_id,
                                    const char *display_name,
                                    float y_offset,
                                    uint8_t is_local,
                                    uint8_t is_active_control,
                                    uint8_t show_exp_bar)
{
    float bar_h = (is_local ? 60.0f : 50.0f);
    float length = (this->abs_width) / 2.0f;

    struct rr_renderer_context_state state1;
    rr_renderer_context_state_init(renderer, &state1);
    rr_renderer_translate(renderer, 0.0f, y_offset);

    if (player_info->arena != game->player_info->arena ||
        body_id == RR_NULL_ENTITY ||
        !rr_simulation_has_flower(game->simulation, body_id) ||
        is_dead_flower(game->simulation, body_id))
    {
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_line_width(renderer, 25);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -length, 0);
        rr_renderer_line_to(renderer, length, 0);
        rr_renderer_stroke(renderer);

        rr_renderer_translate(renderer, -length, 0);
        rr_renderer_scale(renderer, bar_h / 50.0f);
        rr_renderer_set_fill(renderer, 0xff000000);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0, 25);
        rr_renderer_fill(renderer);
    }
    else
    {
        struct rr_component_physical *physical = rr_simulation_get_physical(
            game->simulation, body_id);
        struct rr_component_health *health = rr_simulation_get_health(
            game->simulation, body_id);

        // Background pill
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_line_width(renderer, 25);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -length, 0);
        rr_renderer_line_to(renderer, length, 0);
        rr_renderer_stroke(renderer);

        struct rr_renderer_context_state state2;
        rr_renderer_context_state_init(renderer, &state2);
        rr_renderer_set_global_alpha(
            renderer,
            rr_fclamp(10 * health->lerp_prev_health / health->max_health,
                      0, 1) * state2.global_alpha);
        rr_renderer_set_stroke(renderer, 0xffdd3434);
        rr_renderer_set_line_width(renderer, 16);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -length / 2, 0);
        rr_renderer_line_to(renderer,
                            -length / 2 + 1.5 * length *
                                              health->lerp_prev_health /
                                              health->max_health,
                            0);
        rr_renderer_stroke(renderer);

        rr_renderer_set_global_alpha(
            renderer,
            rr_fclamp(10 * health->lerp_health / health->max_health, 0, 1) *
                state2.global_alpha);
        rr_renderer_set_stroke(renderer, 0xff75dd34);
        rr_renderer_set_line_width(renderer, 20);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -length / 2, 0);
        rr_renderer_line_to(renderer,
                            -length / 2 + 1.5 * length *
                                              health->lerp_health /
                                              health->max_health,
                            0);
        rr_renderer_stroke(renderer);

        if (health->lerp_phantom_health > 0.5)
        {
            rr_renderer_set_global_alpha(
                renderer,
                rr_fclamp(10 * health->lerp_phantom_health /
                              health->max_health,
                          0, 1) *
                    state2.global_alpha);
            rr_renderer_set_stroke(renderer, 0xffe4c795);
            rr_renderer_set_line_width(renderer, 20);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -length / 2, 0);
            rr_renderer_line_to(
                renderer,
                -length / 2 + 1.5 * length *
                                  health->lerp_phantom_health /
                                  health->max_health,
                0);
            rr_renderer_stroke(renderer);
        }
        rr_renderer_context_state_free(renderer, &state2);

        // Face circle
        rr_renderer_translate(renderer, -length, 0);
        rr_renderer_scale(renderer, bar_h / 50.0f);
        rr_renderer_context_state_init(renderer, &state2);
        rr_renderer_scale(renderer, 25 / (physical ? physical->radius : 25.0f));
        if (is_local && game->dev_cheats.invisible && game->is_dev)
            rr_renderer_set_global_alpha(renderer, 0.5 * state2.global_alpha);
        rr_component_flower_render(body_id, game, game->simulation);
        rr_renderer_context_state_free(renderer, &state2);

        // Highlight ring around face circle if active body during Soul Split
        if (is_local && player_info->soul_splitter_active && is_active_control)
        {
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_stroke(renderer, 0xff4effd0);
            rr_renderer_set_line_width(renderer, 3.2f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, 0, 0, 27.5f);
            rr_renderer_stroke(renderer);
        }

        if (!is_local || game->flower_dead)
        {
            if (game->player_info->spectate_target != body_id)
            {
                struct rr_vector vector = {
                    physical->lerp_x - game->player_info->lerp_camera_x,
                    physical->lerp_y - game->player_info->lerp_camera_y};
                rr_renderer_rotate(renderer, rr_vector_theta(&vector));
                rr_renderer_translate(renderer, 25 + 4, 0);
            }
            else
            {
                rr_renderer_scale(renderer, 50 / bar_h);
                rr_renderer_translate(renderer, -55, 0);
                rr_renderer_scale(renderer, bar_h / 50);
            }
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_set_line_width(renderer, 3);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0, -8);
            rr_renderer_line_to(renderer, 10, 0);
            rr_renderer_line_to(renderer, 0, 8);
            rr_renderer_line_to(renderer, 0, -8);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
        }
    }
    rr_renderer_context_state_free(renderer, &state1);

    // Draw Nickname
    rr_renderer_context_state_init(renderer, &state1);
    rr_renderer_translate(renderer, 0.0f, y_offset);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_align(renderer, 0);
    rr_renderer_set_fill(renderer, (is_local && is_active_control && player_info->soul_splitter_active) ? 0xff4effd0 : 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, 18);
    rr_renderer_set_line_width(renderer, 18 * 0.12);
    rr_renderer_stroke_text(renderer, display_name, -length + 45, 0);
    rr_renderer_fill_text(renderer, display_name, -length + 45, 0);

    if (show_exp_bar)
    {
        uint32_t cur_level = 1;
        double remaining_xp = game->cache.experience;
        while (cur_level < 500 && remaining_xp >= xp_to_reach_level(cur_level + 1))
        {
            remaining_xp -= xp_to_reach_level(++cur_level);
        }
        double needed_xp = xp_to_reach_level(cur_level + 1);
        float xp_ratio = needed_xp > 0 ? rr_fclamp((float)(remaining_xp / needed_xp), 0.0f, 1.0f) : 0.0f;

        float exp_center_x = 18.0f;
        float exp_bar_y = 21.0f;
        float exp_half_w = 55.0f;
        float exp_cap_r = 6.5f;

        // Hover check
        float screen_cx = this->abs_x + exp_center_x * renderer->scale;
        float screen_cy = this->abs_y + (y_offset + exp_bar_y) * renderer->scale;
        float screen_hw = exp_half_w * renderer->scale;
        float screen_hh = 8.0f * renderer->scale;
        uint8_t is_hovered = (fabsf(game->input_data->mouse_x - screen_cx) <= screen_hw) &&
                             (fabsf(game->input_data->mouse_y - screen_cy) <= screen_hh);

        float x_left = exp_center_x - exp_half_w + exp_cap_r;
        float x_right = exp_center_x + exp_half_w - exp_cap_r;

        // Dark background pill
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_line_width(renderer, 13.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, x_left, exp_bar_y);
        rr_renderer_line_to(renderer, x_right, exp_bar_y);
        rr_renderer_stroke(renderer);

        // Yellow progress fill
        if (xp_ratio > 0.005f)
        {
            float fill_len = (x_right - x_left) * xp_ratio;
            rr_renderer_set_stroke(renderer, 0xffdfb735);
            rr_renderer_set_line_width(renderer, 9.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, x_left, exp_bar_y);
            rr_renderer_line_to(renderer, x_left + fill_len, exp_bar_y);
            rr_renderer_stroke(renderer);
        }

        // EXP / Level text
        char exp_text[32];
        if (is_hovered)
        {
            if (remaining_xp < 10000.0 && needed_xp < 10000.0)
            {
                snprintf(exp_text, sizeof exp_text, "%.0f/%.0f", remaining_xp, needed_xp);
            }
            else
            {
                char c_buf[16], n_buf[16];
                rr_sprintf(c_buf, remaining_xp);
                rr_sprintf(n_buf, needed_xp);
                snprintf(exp_text, sizeof exp_text, "%s/%s", c_buf, n_buf);
            }
        }
        else
        {
            snprintf(exp_text, sizeof exp_text, "Lvl %u", cur_level);
        }

        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_text_size(renderer, 10.5f);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_stroke_text(renderer, exp_text, exp_center_x, exp_bar_y);
        rr_renderer_fill_text(renderer, exp_text, exp_center_x, exp_bar_y);
    }
    else
    {
        uint32_t mem_lvl = game->squad.squad_members[player_info->squad_pos].level;
        if (mem_lvl == 0 && body_id != RR_NULL_ENTITY &&
            rr_simulation_has_flower(game->simulation, body_id))
        {
            mem_lvl = rr_simulation_get_flower(game->simulation, body_id)->level;
        }
        if (mem_lvl == 0)
            mem_lvl = 1;
        char lvl_buf[24];
        snprintf(lvl_buf, sizeof lvl_buf, "Lvl %u", mem_lvl);

        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_text_align(renderer, 2);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_text_size(renderer, 13.0f);
        rr_renderer_set_line_width(renderer, 2.2f);
        rr_renderer_stroke_text(renderer, lvl_buf, length, 20.0f);
        rr_renderer_fill_text(renderer, lvl_buf, length, 20.0f);
    }
    rr_renderer_context_state_free(renderer, &state1);
}

static void player_hud_on_render(struct rr_ui_element *this,
                                 struct rr_game *game)
{
    if (!game->simulation_ready)
        return;
    struct player_hud_metadata *data = this->data;
    if (data->pos >= game->simulation->player_info_count)
        return;
    struct rr_renderer *renderer = game->renderer;
    rr_renderer_scale(renderer, renderer->scale);
    struct rr_component_player_info *player_info =
        rr_simulation_get_player_info(game->simulation,
                                      game->player_infos[data->pos]);

    if (data->pos == 0)
    {
        uint8_t main_alive = (player_info->flower_id != RR_NULL_ENTITY &&
                              rr_simulation_has_flower(game->simulation, player_info->flower_id) &&
                              !is_dead_flower(game->simulation, player_info->flower_id));
        uint8_t sub_alive = (player_info->soul_splitter_active &&
                             player_info->sub_flower_id != RR_NULL_ENTITY &&
                             rr_simulation_has_flower(game->simulation, player_info->sub_flower_id) &&
                             !is_dead_flower(game->simulation, player_info->sub_flower_id));

        if (main_alive && sub_alive)
        {
            // Both bodies alive: display 2 bars stacked vertically!
            this->abs_height = this->height = 118.0f;
            char name1[48], name2[48];
            const char *base_nick = game->squad.squad_members[player_info->squad_pos].nickname;
            snprintf(name1, sizeof(name1), "%s [P1]", base_nick);
            snprintf(name2, sizeof(name2), "%s [P2]", base_nick);

            // Bar 1 (Body 1)
            render_player_bar_piece(this, game, renderer, player_info,
                                    player_info->flower_id, name1, -26.0f,
                                    1, player_info->active_split_index == 0, 1);

            // Bar 2 (Body 2)
            render_player_bar_piece(this, game, renderer, player_info,
                                    player_info->sub_flower_id, name2, 28.0f,
                                    1, player_info->active_split_index == 1, 0);
            return;
        }
        else
        {
            // Only 1 body is alive (or recombined): automatically restore back to 1 player bar!
            this->abs_height = this->height = 60.0f;
            if (!main_alive && sub_alive)
            {
                // Only Body 2 is alive: show Body 2!
                char name2[48];
                const char *base_nick = game->squad.squad_members[player_info->squad_pos].nickname;
                snprintf(name2, sizeof(name2), "%s [P2]", base_nick);
                render_player_bar_piece(this, game, renderer, player_info,
                                        player_info->sub_flower_id, name2, 0.0f,
                                        1, 1, 1);
                return;
            }
            // Else normal 1 bar showing flower_id
            const char *base_nick = game->squad.squad_members[player_info->squad_pos].nickname;
            render_player_bar_piece(this, game, renderer, player_info,
                                    player_info->flower_id, base_nick, 0.0f,
                                    1, 1, 1);
            return;
        }
    }
    else
    {
        // Squad member (pos > 0)
        this->abs_height = this->height = 50.0f;
        const char *base_nick = game->squad.squad_members[player_info->squad_pos].nickname;
        render_player_bar_piece(this, game, renderer, player_info,
                                player_info->flower_id, base_nick, 0.0f,
                                0, 0, 0);
    }
}

struct rr_ui_element *rr_ui_in_game_player_hud_init(uint8_t pos)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct player_hud_metadata *data = malloc(sizeof *data);
    data->pos = pos;
    this->data = data;
    this->should_show = player_hud_should_show;
    this->on_render = player_hud_on_render;
    this->abs_height = this->height = pos ? 50 : 60;
    this->abs_width = this->width = pos ? 150 : 180;
    return rr_ui_set_justify(this, -1, -1);
}