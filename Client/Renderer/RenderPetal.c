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
#include <stdlib.h>

#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>

#include <Client/Assets/RenderFunctions.h>

void rr_component_petal_render(EntityIdx entity, struct rr_game *game,
                               struct rr_simulation *simulation)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_petal *petal =
        rr_simulation_get_petal(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    rr_renderer_set_global_alpha(renderer, 1 - physical->deletion_animation);
    rr_renderer_scale(renderer, 1 + physical->deletion_animation * 0.5);
    if (petal->id == rr_petal_id_uranium && physical->on_title_screen &&
        !game->cache.hide_particles)
    {
        rr_renderer_set_fill(renderer, 0x2063bf2e);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0,
                        (25 + 10 * (petal->rarity > 1 ? petal->rarity - 1 : 1) *
                            (1 + sinf(physical->animation_timer * 3))) *
                            physical->radius / 15);
        rr_renderer_fill(renderer);
    }
    if (petal->rarity >= rr_rarity_id_max && !game->cache.hide_particles &&
        rr_frand() < 0.3)
    {
        struct rr_particle_manager *particle_manager =
            petal->id != rr_petal_id_meteor
                ? &game->default_particle_manager
                : &game->foreground_particle_manager;
        float exotic_coeff = 0.5;
        float size_coeff =
            physical->on_title_screen ? physical->radius / 20 : 1;
        float colorful_coeff = petal->id == rr_petal_id_fireball ||
                               petal->id == rr_petal_id_meteor ? 2 : 1;
        float pos_offset = 0;
        if (physical->on_title_screen)
        {
            if (petal->id == rr_petal_id_magnet ||
                petal->id == rr_petal_id_crest ||
                petal->id == rr_petal_id_bubble ||
                petal->id == rr_petal_id_meteor)
                pos_offset = physical->radius * rr_frand();
        }
        struct rr_simulation_animation *particle =
            rr_particle_alloc(particle_manager, rr_animation_type_default);
        if (particle != NULL)
        {
            particle->x = physical->lerp_x;
            particle->y = physical->lerp_y;
            if (pos_offset > 0)
            {
                struct rr_vector vector;
                rr_vector_from_polar(&vector, pos_offset, 2 * M_PI * rr_frand());
                particle->x += vector.x;
                particle->y += vector.y;
            }
            rr_vector_from_polar(&particle->velocity,
                                 (3 + 2 * rr_frand()) * exotic_coeff *
                                     size_coeff,
                                 2 * M_PI * rr_frand());
            particle->friction = 0.9;
            particle->size =
                (3 + 2 * rr_frand()) * exotic_coeff * size_coeff;
            particle->opacity =
                (0.3 + 0.2 * rr_frand()) * exotic_coeff * colorful_coeff;
            particle->disappearance = physical->on_title_screen ? 4 : 6;
            particle->color = 0xffffffff;
            if (petal->id == rr_petal_id_fireball)
            {
                switch (rand() % 3)
                {
                case 0:
                    particle->color = 0xffbc0303;
                    break;
                case 1:
                    particle->color = 0xffce5d0b;
                    break;
                case 2:
                    particle->color = 0xffd4cc08;
                    break;
                }
            }
            else if (petal->id == rr_petal_id_meteor)
                particle->color = 0xffab3423;
        }
    }
    if (game->cache.tint_petals)
        rr_renderer_add_color_filter(renderer, RR_RARITY_COLORS[petal->rarity],
                                     0.4);
if (!game->cache.hide_damage)
        rr_renderer_add_color_filter(renderer, 0xffff0000,
                                         0.25 * health->damage_animation);
    if (petal->id == rr_petal_id_scythe)
    {
        // Petal scythe không xoay render khi quay hướng
    }
    else if (petal->id == rr_petal_id_missle)
        rr_renderer_rotate(renderer, physical->lerp_angle + M_PI / 3.0f);
    else
        rr_renderer_rotate(renderer, physical->lerp_angle);

    rr_renderer_scale(renderer, physical->radius / 10);
    uint8_t use_cache =
        ((health->damage_animation < 0.1) & 1) &
        (1 - game->cache.tint_petals) &
        (petal->id != rr_petal_id_beetle_egg);
    if (petal->id == rr_petal_id_candy_h)
        g_candy_h_variant = (uint8_t)(entity % 3);
    if (petal->id == rr_petal_id_crown)
    {
        if (petal->detached == 1)
        {
            struct rr_component_relations *relations =
                rr_simulation_get_relations(simulation, entity);
            rr_renderer_draw_crown_petal(
                renderer, relations->team >= rr_simulation_team_id_hell);
        }
    }
    else if (petal->id == rr_petal_id_crown_pharaoh)
    {
        if (petal->detached == 1)
            rr_renderer_draw_petal(renderer, petal->id, 0, petal->rarity);
    }
    else if (petal->id != rr_petal_id_peas || petal->detached == 1)
    {
        if (petal->id == rr_petal_id_missle &&
            petal->origin == rr_mob_id_hornet)
            rr_renderer_add_color_filter(renderer, 0xffd1b30b, 1.0f);
        rr_renderer_draw_petal(renderer, petal->id, use_cache, petal->rarity);
    }
    else
        rr_renderer_draw_static_petal(renderer, petal->id, petal->rarity,
                                      use_cache);
}