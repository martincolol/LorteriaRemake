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

#include <string.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Shared/StaticData.h>

void rr_component_health_render(EntityIdx entity, struct rr_game *game,
                                struct rr_simulation *simulation)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    if (health->flags & 1 || rr_simulation_has_petal(simulation, entity))
        return;
    rr_renderer_set_global_alpha(renderer, 1 - physical->deletion_animation);
    rr_renderer_scale(renderer, 1 + physical->deletion_animation * 0.5);
    /*if (rr_simulation_has_flower(simulation, entity))
    {
        struct rr_component_relations *relations =
            rr_simulation_get_relations(simulation, entity);

        if ((EntityIdx)relations->owner == game->player_info->parent_id)
            if (health->lerp_health / health->max_health > 0.99)
                return;
    }*/

    float length = 40;

    if (rr_simulation_has_mob(simulation, entity))
    {
        struct rr_component_mob *mob =
            rr_simulation_get_mob(simulation, entity);
        if (!rr_simulation_has_centipede(simulation, entity) ||
            rr_simulation_get_centipede(simulation, entity)->is_head)
        {
            length += mob->rarity * 5;
            // mob rarity
            rr_renderer_translate(renderer, length, 7);
            rr_renderer_draw_rarity_name(renderer, mob->rarity, 14, -1, 1);

            // mob name
            rr_renderer_translate(renderer, -2 * length, -14);
            rr_renderer_draw_mob_name(renderer, mob->id, 12, 1, -1);
            rr_renderer_translate(renderer, length, 7);
        }
    }
    else if (rr_simulation_has_flower(simulation, entity) &&
             physical->deletion_animation == 0)
    {
        struct rr_component_flower *flower =
            rr_simulation_get_flower(simulation, entity);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_set_stroke(renderer, 0xff000000);
        rr_renderer_set_text_size(renderer, 12);
        rr_renderer_set_text_align(renderer, 0);
        rr_renderer_set_text_baseline(renderer, 0);
        rr_renderer_stroke_text(renderer, flower->nickname, -length, -18);
        rr_renderer_fill_text(renderer, flower->nickname, -length, -18);
        for (uint8_t i = 0; i < CHAT_MAX_BUBBLES; ++i)
        {
            struct rr_game_chat_bubble *bubble = &game->chat_bubbles[i];
            if (bubble->message[0] == 0 || bubble->elapsed >= 10)
                continue;
            if (strcmp(bubble->sender_name, flower->nickname) != 0)
                continue;
            struct rr_renderer_context_state bubble_state;
            rr_renderer_context_state_init(renderer, &bubble_state);
            float bubble_alpha = 1;
            if (bubble->elapsed > 9)
                bubble_alpha = 10 - bubble->elapsed;
            rr_renderer_set_global_alpha(renderer,
                                         bubble_alpha * bubble_state.global_alpha);
            float bubble_width = rr_renderer_get_text_size(bubble->message) * 9;
            float bubble_y = -2 * physical->radius - 70 -
                             20 * bubble->elapsed / 10;
            rr_renderer_set_fill(renderer, 0x80fff8dc);
            rr_renderer_set_stroke(renderer, 0xff666666);
            rr_renderer_set_line_width(renderer, 2);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_begin_path(renderer);
            rr_renderer_round_rect(renderer, -bubble_width - 9, bubble_y - 6,
                                   bubble_width * 2 + 18, 30, 8);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_set_text_size(renderer, 18);
            rr_renderer_set_text_align(renderer, 0);
            rr_renderer_set_text_baseline(renderer, 0);
            rr_renderer_fill_text(renderer, bubble->message, -bubble_width,
                                  bubble_y);
            rr_renderer_context_state_free(renderer, &bubble_state);
            break;
        }
        rr_renderer_set_text_align(renderer, 2);
        rr_renderer_set_text_baseline(renderer, 2);
        char out[16];
        sprintf(out, "Lvl %d", flower->level);
        rr_renderer_stroke_text(renderer, out, length, 18);
        rr_renderer_fill_text(renderer, out, length, 18);
    }
    else if (rr_simulation_has_nest(simulation, entity))
        length = 75;
    // the health bar
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_line_width(renderer, 10);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -length, 0);
    rr_renderer_line_to(renderer, length, 0);
    rr_renderer_stroke(renderer);

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_global_alpha(
        renderer,
        rr_fclamp(10 * health->lerp_prev_health / health->max_health, 0, 1) *
            state.global_alpha);
    rr_renderer_set_stroke(renderer, 0xffdd3434);
    rr_renderer_set_line_width(renderer, 5);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -length, 0);
    rr_renderer_line_to(
        renderer,
        -length + 2 * length * health->lerp_prev_health / health->max_health, 0);
    rr_renderer_stroke(renderer);

    rr_renderer_set_global_alpha(
        renderer,
        rr_fclamp(10 * health->lerp_health / health->max_health, 0, 1) *
            state.global_alpha);
    rr_renderer_set_stroke(renderer, 0xff75dd34);
    rr_renderer_set_line_width(renderer, 7);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -length, 0);
    rr_renderer_line_to(
        renderer,
        -length + 2 * length * health->lerp_health / health->max_health, 0);
    rr_renderer_stroke(renderer);

    if (rr_simulation_has_flower(simulation, entity) &&
        health->lerp_phantom_health > 0.5)
    {
        rr_renderer_set_global_alpha(
            renderer,
            rr_fclamp(10 * health->lerp_phantom_health / health->max_health,
                      0, 1) *
                state.global_alpha);
        rr_renderer_set_stroke(renderer, 0xffe4c795);
        rr_renderer_set_line_width(renderer, 7);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, -length, 0);
        rr_renderer_line_to(
            renderer,
            -length +
                2 * length * health->lerp_phantom_health / health->max_health,
            0);
        rr_renderer_stroke(renderer);
    }
    rr_renderer_context_state_free(renderer, &state);
}
