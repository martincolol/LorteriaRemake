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

#include <Server/System/System.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Server/Client.h>
#include <Server/EntityAllocation.h>
#include <Server/EntityDetection.h>
#include <Server/Simulation.h>
#include <Server/SpatialHash.h>

#include <Shared/Entity.h>
#include <Shared/Squad.h>
#include <Shared/StaticData.h>
#include <Shared/Utilities.h>
#include <Shared/Vector.h>

#define RR_PLAYER_PETAL_SUB_SLOT_MAX 7

struct area_captures
{
    struct rr_simulation *simulation;
    EntityIdx petal_id;
};

static void system_flower_damage_with_cotton_phantom(
    struct rr_simulation *simulation, struct rr_component_health *health,
    EntityIdx from, float v, uint8_t color_type)
{
    if (health->cotton_active && v > 0)
    {
        if (health->cotton_hash != RR_NULL_ENTITY)
        {
            struct rr_component_health *ch =
                rr_simulation_get_health(simulation, health->cotton_hash);
            if (ch && ch->health > 0)
            {
                float absorb = v < ch->health ? v : ch->health;
                rr_component_health_do_damage(
                    simulation, ch, from, absorb, rr_animation_color_type_damage);
                v -= absorb;
                if (ch->health <= 0)
                {
                    health->cotton_hash = RR_NULL_ENTITY;
                    health->cotton_absorb_pool = 0;
                }
            }
            else
            {
                health->cotton_hash = RR_NULL_ENTITY;
                health->cotton_absorb_pool = 0;
            }
        }
        if (health->cotton_hash == RR_NULL_ENTITY && v > 0 &&
            health->cotton_absorb_pool > 0)
        {
            float absorb = v < health->cotton_absorb_pool
                               ? v
                               : health->cotton_absorb_pool;
            health->cotton_absorb_pool -= absorb;
            v -= absorb;
        }
    }
    if (v > 0 && health->phantom_health > 0)
    {
        float absorb = v < health->phantom_health ? v : health->phantom_health;
        rr_component_health_set_phantom_health(health,
                                               health->phantom_health - absorb);
        v -= absorb;
    }
    if (v > 0)
        rr_component_health_do_damage(simulation, health, from, v, color_type);
}

static void uranium_damage(EntityIdx target, void *_captures)
{
    struct area_captures *captures = _captures;
    struct rr_simulation *simulation = captures->simulation;
    if (!rr_simulation_has_mob(simulation, target) &&
        !rr_simulation_has_flower(simulation, target))
        return;
    if (is_dead_flower(simulation, target))
        return;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, captures->petal_id);
    if (rr_relations_friendly(simulation, captures->petal_id, target) &&
        relations->owner != rr_simulation_get_entity_hash(simulation, target))
        return;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, captures->petal_id);
    struct rr_component_physical *target_physical =
        rr_simulation_get_physical(simulation, target);
    struct rr_component_petal *petal =
        rr_simulation_get_petal(simulation, captures->petal_id);
    struct rr_vector delta = {physical->x - target_physical->x,
                              physical->y - target_physical->y};
    float radius = 400 * (petal->rarity + 1);
    if (rr_vector_magnitude_cmp(&delta, radius + target_physical->radius) == 1)
        return;
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, captures->petal_id);
    struct rr_component_health *target_health =
        rr_simulation_get_health(simulation, target);
    float damage = health->damage;
    if (relations->owner == rr_simulation_get_entity_hash(simulation, target))
    {
        damage *= 3;
        target_health->flags |= 4;
        system_flower_damage_with_cotton_phantom(
            simulation, target_health, relations->owner, damage,
            rr_animation_color_type_uranium);
        return;
    }
    target_health->flags |= 4;
    rr_component_health_do_damage(
        simulation, target_health, relations->owner, damage,
        rr_animation_color_type_uranium);
    if (!rr_simulation_has_ai(simulation, target))
        return;
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, target);
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, target);
    if (mob->player_spawned == 0 && mob->id != rr_mob_id_fern &&
        mob->id != rr_mob_id_tree && mob->id != rr_mob_id_meteor &&
        mob->id != rr_mob_id_kelp && mob->id != rr_mob_id_cactus &&
        mob->id != rr_mob_id_pumpkin &&
        mob->id != rr_mob_id_pumpkin_candy_bucket &&
        mob->id != rr_mob_id_fossil)
    {
        ai->ai_type = rr_ai_type_aggro;
        if (ai->aggro_range < radius + target_physical->radius)
            ai->aggro_range = radius + target_physical->radius;
    }
    if ((ai->target_entity == RR_NULL_ENTITY ||
         rr_frand() < powf(0.3, mob->rarity / (petal->rarity / 3.0 + 1))) &&
        !dev_cheat_enabled(simulation, relations->owner, no_aggro))
        ai->target_entity = relations->owner;
}

static void uranium_petal_system(struct rr_simulation *simulation,
                                 struct rr_component_petal *petal)
{
    if (petal->effect_delay > 0)
        return;
    petal->effect_delay = RR_PETAL_DATA[petal->id].secondary_cooldown;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, petal->parent_id);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(simulation, physical->arena);
    float radius = 400 * (petal->rarity + 1);
    struct area_captures captures = {simulation, petal->parent_id};
    rr_spatial_hash_query(&arena->spatial_hash, physical->x, physical->y,
                          radius, radius, &captures, uranium_damage);
    struct rr_simulation_animation *animation =
        &simulation->animations[simulation->animation_length++];
    animation->type = rr_animation_type_area_damage;
    animation->owner = petal->parent_id;
    animation->x = physical->x;
    animation->y = physical->y;
    animation->size = radius;
    animation->color_type = rr_animation_color_type_uranium;
}

static void meat_aggro(EntityIdx target, void *_captures)
{
    // if (rr_frand() >= 0.015)
    //     return;
    struct area_captures *captures = _captures;
    struct rr_simulation *simulation = captures->simulation;
    if (!rr_simulation_has_mob(simulation, target))
        return;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, target);
    struct rr_component_petal *petal =
        rr_simulation_get_petal(simulation, captures->petal_id);
    if (mob->rarity > petal->rarity)
        return;
    if (petal->aggro_count >= 10 + petal->rarity)
        return;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, captures->petal_id);
    if (rr_relations_friendly(simulation, captures->petal_id, target))
        return;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, captures->petal_id);
    struct rr_component_physical *target_physical =
        rr_simulation_get_physical(simulation, target);
    struct rr_vector delta = {physical->x - target_physical->x,
                              physical->y - target_physical->y};
    float radius = 300 + 100 * petal->rarity;
    if (rr_vector_magnitude_cmp(&delta, radius + target_physical->radius) == 1)
        return;
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, target);
    if (ai->target_entity != RR_NULL_ENTITY &&
        rr_simulation_has_petal(simulation, ai->target_entity) &&
        rr_simulation_get_petal(simulation,
                                ai->target_entity)->id == rr_petal_id_meat)
        return;
    if (dev_cheat_enabled(simulation, captures->petal_id, no_aggro))
        return;
    ai->target_entity =
        rr_simulation_get_entity_hash(simulation, captures->petal_id);
    ++petal->aggro_count;
}

static void meat_petal_system(struct rr_simulation *simulation,
                              struct rr_component_petal *petal)
{
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, petal->parent_id);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(simulation, physical->arena);
    float radius = 300 + 100 * petal->rarity;
    struct area_captures captures = {simulation, petal->parent_id};
    rr_spatial_hash_query(&arena->spatial_hash, physical->x, physical->y,
                          radius, radius, &captures, meat_aggro);
}

static void system_petal_detach(struct rr_simulation *simulation,
                                struct rr_component_petal *petal,
                                struct rr_component_player_info *player_info,
                                uint32_t outer_pos, uint32_t inner_pos,
                                struct rr_petal_data const *petal_data)
{
    rr_component_petal_set_detached(petal, 1);
    struct rr_component_player_info_petal *ppetal = petal->p_petal;
    if (!ppetal)
        ppetal = &player_info->slots[outer_pos].petals[inner_pos];
    ppetal->entity_hash = RR_NULL_ENTITY;
    ppetal->cooldown_ticks = petal_data->cooldown;
}

static uint8_t is_close_enough_to_parent(struct rr_simulation *simulation,
                                         EntityIdx seeker, EntityIdx target,
                                         void *captures)
{
    struct rr_component_physical *parent_physical = captures;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, target);
    return ((physical->x - parent_physical->x) *
                    (physical->x - parent_physical->x) +
                (physical->y - parent_physical->y) *
                    (physical->y - parent_physical->y) <
            250 * 250);
}

struct lentil_search_captures
{
    struct rr_simulation *simulation;
    EntityIdx seeker_petal;
    struct rr_component_physical *flower_phys;
    struct rr_component_physical *petal_phys;
    float max_reach_dist;
    EntityIdx best_target;
    float best_surface_dist;
};

static void lentil_spatial_hash_cb(EntityIdx potential, void *_captures)
{
    struct lentil_search_captures *caps = _captures;
    struct rr_simulation *simulation = caps->simulation;
    if (potential == RR_NULL_ENTITY || potential >= RR_MAX_ENTITY_COUNT)
        return;
    if (!simulation->entity_tracker[potential])
        return;
    if (rr_simulation_has_arena(simulation, potential))
        return;
    if (!rr_simulation_has_physical(simulation, potential) ||
        !rr_simulation_has_health(simulation, potential) ||
        !rr_simulation_has_relations(simulation, potential))
        return;

    uint8_t allow =
        rr_simulation_has_mob(simulation, potential) ||
        rr_simulation_has_flower(simulation, potential) ||
        (rr_simulation_has_petal(simulation, potential) &&
         (rr_simulation_get_petal(simulation, potential)->id == rr_petal_id_seed ||
          rr_simulation_get_petal(simulation, potential)->id == rr_petal_id_nest) &&
         rr_simulation_get_petal(simulation, potential)->detached);
    if (!allow)
        return;

    if (dev_cheat_enabled(simulation, potential, no_aggro))
        return;
    if (rr_relations_friendly(simulation, caps->flower_phys->parent_id, potential))
        return;
    if (rr_simulation_get_health(simulation, potential)->health == 0)
        return;

    struct rr_component_physical *t_phys =
        rr_simulation_get_physical(simulation, potential);

    float dx = t_phys->x - caps->flower_phys->x;
    float dy = t_phys->y - caps->flower_phys->y;
    float center_dist = sqrtf(dx * dx + dy * dy);

    // Surface-to-surface distance between flower outer edge and target hitbox
    float surface_dist = center_dist - t_phys->radius - caps->flower_phys->radius;
    if (surface_dist < 0.0f)
        surface_dist = 0.0f;

    if (surface_dist > caps->max_reach_dist)
        return;

    if (surface_dist < caps->best_surface_dist)
    {
        caps->best_surface_dist = surface_dist;
        caps->best_target = potential;
    }
}

static uint8_t is_mob_and_damaged(struct rr_simulation *simulation,
                                  EntityIdx seeker, EntityIdx target,
                                  void *captures)
{
    if (!rr_simulation_has_mob(simulation, target))
        return 0;
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, target);
    return health->max_health > health->health;
}

static uint8_t is_close_enough_and_angle(struct rr_simulation *simulation,
                                         EntityIdx seeker, EntityIdx target,
                                         void *captures)
{
    struct rr_component_physical *seeker_physical =
        rr_simulation_get_physical(simulation, seeker);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, target);
    if (physical->shell_ignore_ticks > 0)
        return 0;
    struct rr_vector delta = {physical->x - seeker_physical->x,
                              physical->y - seeker_physical->y};
    return rr_angle_within(rr_vector_theta(&delta),
                           seeker_physical->bearing_angle, 1);
}

static void system_flower_petal_movement_logic(
    struct rr_simulation *simulation, EntityIdx id,
    struct rr_component_player_info *player_info, uint32_t rotation_pos,
    uint32_t total_rot_count,
    uint32_t outer_pos, uint32_t inner_pos,
    struct rr_petal_data const *petal_data,
    uint8_t is_sub)
{
    if (total_rot_count == 0)
        return;
    struct rr_component_petal *petal = rr_simulation_get_petal(simulation, id);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, id);

    EntityHash owner_hash;
    struct rr_component_physical *flower_physical = NULL;
    uint8_t effective_input;
    float base_rot;

    if (is_sub)
    {
        owner_hash = player_info->sub_flower_id;
        if (player_info->sub_flower_id != RR_NULL_ENTITY &&
            rr_simulation_has_physical(simulation, (EntityIdx)player_info->sub_flower_id))
        {
            flower_physical =
                rr_simulation_get_physical(simulation, (EntityIdx)player_info->sub_flower_id);
        }
        effective_input = player_info->sub_input;
        base_rot = player_info->sub_global_rotation;
    }
    else
    {
        owner_hash = player_info->flower_id;
        if (player_info->flower_id != RR_NULL_ENTITY &&
            rr_simulation_has_physical(simulation, (EntityIdx)player_info->flower_id))
        {
            flower_physical =
                rr_simulation_get_physical(simulation, (EntityIdx)player_info->flower_id);
        }
        effective_input = player_info->input;
        base_rot = player_info->global_rotation;
    }

    if (!flower_physical)
        return;

    if (petal->id == rr_petal_id_crown ||
        petal->id == rr_petal_id_crown_pharaoh)
    {
        struct rr_vector head_point;
        head_point.x = flower_physical->x - physical->x;
        head_point.y = flower_physical->y - 30.0f - physical->y;
        rr_vector_scale(&head_point, 0.5f);
        rr_vector_add(&physical->acceleration, &head_point);
        return;
    }
    struct rr_component_physical *center_physical = flower_physical;
    if (!is_sub && owner_hash == player_info->flower_id &&
        player_info->moon_nest != RR_NULL_ENTITY &&
        petal->id != rr_petal_id_moon &&
        rr_simulation_entity_alive(simulation, player_info->moon_nest))
        center_physical =
            rr_simulation_get_physical(simulation, player_info->moon_nest);
    struct rr_vector position_vector = {physical->x, physical->y};
    struct rr_vector flower_vector = {flower_physical->x, flower_physical->y};
    struct rr_vector center_vector = {center_physical->x, center_physical->y};
    float curr_angle = base_rot +
                       rotation_pos * 2 * M_PI / total_rot_count;

    if (petal->effect_delay == 0)
    {
        switch (petal->id)
        {
        case rr_petal_id_shell:
        {
            if ((effective_input & 1) == 0)
                break;
            system_petal_detach(simulation, petal, player_info, outer_pos,
                                inner_pos, petal_data);
            petal->effect_delay = 75;
            physical->friction = 0.5;
            physical->bearing_angle = curr_angle;
            EntityIdx target = rr_simulation_find_nearest_enemy(
                simulation, id, 2190, NULL, is_close_enough_and_angle);
            if (target != RR_NULL_ENTITY)
            {
                struct rr_component_physical *t_physical =
                    rr_simulation_get_physical(simulation, target);
                struct rr_vector delta = {t_physical->x - physical->x,
                                          t_physical->y - physical->y};
                physical->bearing_angle = rr_vector_theta(&delta);
            }
            break;
        }
        case rr_petal_id_missle:
        {
            if ((effective_input & 1) == 0)
                break;
            system_petal_detach(simulation, petal, player_info, outer_pos,
                                inner_pos, petal_data);
            petal->effect_delay = 75;
            physical->friction = 0.5;
            physical->bearing_angle = curr_angle;
            EntityIdx target = rr_simulation_find_nearest_enemy(
                simulation, id, 2190, NULL, is_close_enough_and_angle);
            if (target != RR_NULL_ENTITY)
            {
                struct rr_component_physical *t_physical =
                    rr_simulation_get_physical(simulation, target);
                struct rr_vector delta = {t_physical->x - physical->x,
                                          t_physical->y - physical->y};
                physical->bearing_angle = rr_vector_theta(&delta);
            }
            break;
        }
        case rr_petal_id_peas:
        {
            if ((effective_input & 1) == 0)
                break;
            system_petal_detach(simulation, petal, player_info, outer_pos,
                                inner_pos, petal_data);
            rr_vector_from_polar(&physical->acceleration, 4.0f,
                                 physical->angle);
            rr_vector_from_polar(&physical->velocity, 50.0f, physical->angle);
            petal->effect_delay = 38;
            uint32_t count = petal_data->count[petal->rarity];
            for (uint32_t i = 1; i < count; ++i)
            {
                EntityIdx new_petal = rr_simulation_alloc_petal(
                    simulation, physical->arena, physical->x, physical->y,
                    petal->id, petal->rarity, flower_physical->parent_id);
                struct rr_component_physical *new_physical =
                    rr_simulation_get_physical(simulation, new_petal);
                rr_component_physical_set_angle(
                    new_physical, physical->angle + i * 2 * M_PI / count);
                rr_vector_from_polar(&new_physical->acceleration, 4.0f,
                                     new_physical->angle);
                rr_vector_from_polar(&new_physical->velocity, 50.0f,
                                     new_physical->angle);
                rr_component_petal_set_detached(
                    rr_simulation_get_petal(simulation, new_petal), 1);
                rr_simulation_get_petal(simulation, new_petal)->effect_delay =
                    38;
            }
            break;
        }
        case rr_petal_id_azalea:
        {
            struct rr_component_health *flower_health =
                rr_simulation_get_health(simulation, owner_hash);
            float heal = 9 * RR_PETAL_RARITY_SCALE[petal->rarity].heal /
                             petal_data->count[petal->rarity];
            if (flower_health->health < flower_health->max_health)
            {
                struct rr_vector delta = {
                    (flower_vector.x - position_vector.x),
                    (flower_vector.y - position_vector.y)};
                if (rr_vector_magnitude_cmp(&delta, flower_physical->radius +
                                                        physical->radius) == -1)
                {
                    float max_heal =
                        flower_health->max_health - flower_health->health;
                    rr_component_health_set_health(
                        flower_health, flower_health->health + heal);
                    rr_simulation_request_entity_deletion(simulation, id);
                    struct rr_simulation_animation *animation =
                        &simulation->animations[simulation->animation_length++];
                    animation->type = rr_animation_type_damagenumber;
                    animation->owner = owner_hash;
                    animation->x = flower_physical->x;
                    animation->y = flower_physical->y;
                    if (max_heal < heal)
                        heal = max_heal;
                    animation->damage = ceilf(heal);
                    animation->color_type = rr_animation_color_type_heal;
                    return;
                }
                else
                {
                    rr_vector_scale(&delta, 0.4);
                    rr_vector_add(&physical->acceleration, &delta);
                    return;
                }
            }
            else
            {
                for (uint32_t i = 0; i < simulation->flower_count; ++i)
                {
                    EntityIdx potential = simulation->flower_vector[i];
                    if (is_dead_flower(simulation, potential))
                        continue;
                    if (!rr_relations_friendly(simulation, id, potential))
                        continue;
                    struct rr_component_physical *target_physical =
                        rr_simulation_get_physical(simulation, potential);
                    struct rr_vector delta = {
                        (target_physical->x - position_vector.x),
                        (target_physical->y - position_vector.y)};
                    if (rr_vector_magnitude_cmp(&delta, 200) == 1)
                        continue;
                    flower_health =
                        rr_simulation_get_health(simulation, potential);
                    if (flower_health->health == flower_health->max_health)
                        continue;
                    if (rr_vector_magnitude_cmp(&delta,
                                                target_physical->radius +
                                                    physical->radius) == -1)
                    {
                        float max_heal =
                            flower_health->max_health - flower_health->health;
                        rr_component_health_set_health(
                            flower_health, flower_health->health + heal);
                        rr_simulation_request_entity_deletion(simulation, id);
                        struct rr_simulation_animation *animation =
                            &simulation->animations
                                 [simulation->animation_length++];
                        animation->type = rr_animation_type_damagenumber;
                        animation->owner = owner_hash;
                        animation->x = target_physical->x;
                        animation->y = target_physical->y;
                        if (max_heal < heal)
                            heal = max_heal;
                        animation->damage = ceilf(heal);
                        animation->color_type = rr_animation_color_type_heal;
                        return;
                    }
                    else
                    {
                        rr_vector_scale(&delta, 0.4);
                        rr_vector_add(&physical->acceleration, &delta);
                        return;
                    }
                }
            }
            break;
        }
        case rr_petal_id_chitin:
        {
            struct rr_component_health *flower_health =
                rr_simulation_get_health(simulation, owner_hash);
            float heal = 9 * RR_PETAL_RARITY_SCALE[petal->rarity].heal /
                             petal_data->count[petal->rarity];
            if (flower_health->health < flower_health->max_health ||
                flower_health->phantom_health < flower_health->max_health)
            {
                struct rr_vector delta = {
                    (flower_vector.x - position_vector.x),
                    (flower_vector.y - position_vector.y)};
                if (rr_vector_magnitude_cmp(&delta, flower_physical->radius +
                                                        physical->radius) == -1)
                {
                    rr_component_health_set_health(
                        flower_health, flower_health->health + heal);
                    rr_component_health_set_phantom_health(
                        flower_health,
                        flower_health->phantom_health + heal);
                    rr_simulation_request_entity_deletion(simulation, id);
                    struct rr_simulation_animation *animation =
                        &simulation->animations[simulation->animation_length++];
                    animation->type = rr_animation_type_damagenumber;
                    animation->owner = owner_hash;
                    animation->x = flower_physical->x;
                    animation->y = flower_physical->y;
                    animation->damage = ceilf(heal);
                    animation->color_type = rr_animation_color_type_heal;
                    return;
                }
                else
                {
                    rr_vector_scale(&delta, 0.4);
                    rr_vector_add(&physical->acceleration, &delta);
                    return;
                }
            }
            else
            {
                for (uint32_t i = 0; i < simulation->flower_count; ++i)
                {
                    EntityIdx potential = simulation->flower_vector[i];
                    if (is_dead_flower(simulation, potential))
                        continue;
                    if (!rr_relations_friendly(simulation, id, potential))
                        continue;
                    struct rr_component_physical *target_physical =
                        rr_simulation_get_physical(simulation, potential);
                    struct rr_vector delta = {
                        (target_physical->x - position_vector.x),
                        (target_physical->y - position_vector.y)};
                    if (rr_vector_magnitude_cmp(&delta, 200) == 1)
                        continue;
                    flower_health =
                        rr_simulation_get_health(simulation, potential);
                    if (flower_health->health == flower_health->max_health &&
                        flower_health->phantom_health >=
                            flower_health->max_health)
                        continue;
if (rr_vector_magnitude_cmp(&delta,
                                                target_physical->radius +
                                                    physical->radius) == -1)
                    {
                        rr_component_health_set_health(
                            flower_health, flower_health->health + heal);
                        rr_component_health_set_phantom_health(
                            flower_health,
                            flower_health->phantom_health + heal);
                        rr_simulation_request_entity_deletion(simulation, id);
                        struct rr_simulation_animation *animation =
                            &simulation->animations
                                 [simulation->animation_length++];
                        animation->type = rr_animation_type_damagenumber;
                        animation->owner = owner_hash;
                        animation->x = target_physical->x;
                        animation->y = target_physical->y;
                        animation->damage = ceilf(heal);
                        animation->color_type = rr_animation_color_type_heal;
                        return;
                    }
                    else
                    {
                        rr_vector_scale(&delta, 0.4);
                        rr_vector_add(&physical->acceleration, &delta);
                        return;
                    }
                }
            }
            break;
        }
        case rr_petal_id_web:
        {
            if ((effective_input & 3) == 0)
                break;
            system_petal_detach(simulation, petal, player_info, outer_pos,
                                inner_pos, petal_data);
            if (effective_input & 1)
            {
                rr_vector_from_polar(&physical->acceleration, 7.5f, curr_angle);
                rr_vector_from_polar(&physical->velocity, 50.0f, curr_angle);
            }
            petal->effect_delay = 20;
            break;
        }
        case rr_petal_id_meat:
        {
            if ((effective_input & 3) == 0)
                break;
            rr_component_petal_set_detached(petal, 1);
            if (effective_input & 1)
            {
                rr_vector_from_polar(&physical->acceleration, 7.5f, curr_angle);
                rr_vector_from_polar(&physical->velocity, 50.0f, curr_angle);
            }
            petal->effect_delay = 500;
            break;
        }
        case rr_petal_id_nest:
        {
            if ((effective_input & 2) == 0)
                break;
            petal->effect_delay = 5 * 25;
            rr_component_petal_set_detached(petal, 1);
            break;
        }
        case rr_petal_id_seed:
        {
            EntityIdx closest_target = RR_NULL_ENTITY;
            float closest_dist = 200;
            for (uint32_t i = 0; i < simulation->flower_count; ++i)
            {
                EntityIdx target = simulation->flower_vector[i];
                if (!is_dead_flower(simulation, target))
                    continue;
                if (!rr_relations_friendly(simulation, id, target))
                    continue;
                struct rr_component_physical *target_physical =
                    rr_simulation_get_physical(simulation, target);
                if (target_physical->bubbling_to_death)
                    continue;
                struct rr_vector delta = {target_physical->x - physical->x,
                                          target_physical->y - physical->y};
                if (rr_vector_magnitude_cmp(
                        &delta, closest_dist + target_physical->radius) == 1)
                    continue;
                closest_target = target;
                closest_dist =
                    rr_vector_get_magnitude(&delta) - target_physical->radius;
            }
            if (closest_target != RR_NULL_ENTITY)
            {
                struct rr_component_physical *target_physical =
                    rr_simulation_get_physical(simulation, closest_target);
                petal->bind_target =
                    rr_simulation_get_entity_hash(simulation, closest_target);
                rr_vector_from_polar(
                    &petal->bind_pos,
                    (target_physical->radius - physical->radius) * rr_frand(),
                    2 * M_PI * rr_frand());
                petal->effect_delay =
                    25 * RR_PETAL_RARITY_SCALE[petal->rarity].seed_cooldown;
                rr_component_petal_set_detached(petal, 1);
            }
            break;
        }
        case rr_petal_id_gravel:
        {
            if ((effective_input & 3) == 0)
                break;
            system_petal_detach(simulation, petal, player_info, outer_pos,
                                inner_pos, petal_data);
            petal->effect_delay = 65;
            physical->friction = 0.4;
            break;
        }
        case rr_petal_id_mint:
        {
            EntityIdx mob_to_heal = rr_simulation_find_nearest_friend(
                simulation, id, 150, NULL, is_mob_and_damaged);
            if (mob_to_heal == RR_NULL_ENTITY)
                break;
            struct rr_component_physical *target_physical =
                rr_simulation_get_physical(simulation, mob_to_heal);
            struct rr_vector delta = {target_physical->x - physical->x,
                                      target_physical->y - physical->y};
            if (rr_vector_magnitude_cmp(&delta, target_physical->radius +
                                                    physical->radius) == -1)
            {
                struct rr_component_health *mob_health =
                    rr_simulation_get_health(simulation, mob_to_heal);
                float heal = 15 * RR_PETAL_RARITY_SCALE[petal->rarity].heal;
                float max_heal = mob_health->max_health - mob_health->health;
                rr_component_health_set_health(mob_health,
                                               mob_health->health + heal);
                rr_simulation_request_entity_deletion(simulation, id);
                struct rr_simulation_animation *animation =
                    &simulation->animations[simulation->animation_length++];
                animation->type = rr_animation_type_damagenumber;
                animation->owner = owner_hash;
                animation->x = target_physical->x;
                animation->y = target_physical->y;
                if (max_heal < heal)
                    heal = max_heal;
                animation->damage = ceilf(heal);
                animation->color_type = rr_animation_color_type_heal;
                return;
            }
            else
            {
                rr_vector_scale(&delta, 0.4);
                rr_vector_add(&physical->acceleration, &delta);
                return;
            }
            break;
        }
        case rr_petal_id_bubble:
        {
            if ((effective_input & 2) == 0)
                break;
            struct rr_vector accel = {player_info->client->player_accel_x,
                                      player_info->client->player_accel_y};
            if (accel.x || accel.y)
            {
                rr_simulation_request_entity_deletion(simulation, id);
                flower_physical->bubbling = 1;
                rr_vector_set_magnitude(&accel, 12.5f * (petal->rarity + 1));
                rr_vector_add(&flower_physical->acceleration, &accel);
            }
            break;
        }
        case rr_petal_id_shovel:
        {
            if ((effective_input & 2) == 0)
                break;
            player_info->modifiers.shovel_ticks =
                (uint16_t)(RR_SHOVEL_DURATION[petal->rarity] * 25.0f);
            rr_simulation_request_entity_deletion(simulation, id);
            break;
        }
        default:
            break;
        }
    }
    else if (!petal->detached)
        --petal->effect_delay;
    else
        return;

    float holdingRadius = 50 + center_physical->radius;
    uint8_t should_extend = (effective_input & 1) &&
                            (!petal->no_rotation || petal_data->id == rr_petal_id_scythe) &&
                            petal_data->id != rr_petal_id_uranium &&
                            petal_data->id != rr_petal_id_magnet &&
                            petal_data->id != rr_petal_id_bone &&
                            petal_data->id != rr_petal_id_sponge &&
                            petal_data->id != rr_petal_id_cotton;
    if (petal->id == rr_petal_id_gravel && petal->detached)
        should_extend = effective_input & 1;
    if (should_extend)
        holdingRadius = 125 + center_physical->radius +
                            player_info->modifiers.petal_extension;
    else if (effective_input & 2)
        holdingRadius = 20 + center_physical->radius;
    struct rr_vector chase_vector;
    rr_vector_from_polar(&chase_vector, holdingRadius, curr_angle);
    rr_vector_add(&chase_vector, &center_vector);
    // Lentil Petal Attraction
    if (player_info->petal_attract_range > 0.0f)
    {
        float reach = (holdingRadius - center_physical->radius) + player_info->petal_attract_range;
        struct lentil_search_captures caps;
        caps.simulation = simulation;
        caps.seeker_petal = id;
        caps.flower_phys = center_physical;
        caps.petal_phys = physical;
        caps.max_reach_dist = reach;
        caps.best_target = RR_NULL_ENTITY;
        caps.best_surface_dist = reach + 1.0f;

        // Query spatial hash with large margin (+500.0f) so that Omega mobs whose centers
        // are far away from their outer hitboxes are reliably captured!
        float query_span = reach + 500.0f;
        struct rr_spatial_hash *shg =
            &rr_simulation_get_arena(simulation, center_physical->arena)->spatial_hash;
        rr_spatial_hash_query(shg, center_physical->x, center_physical->y,
                              query_span, query_span, &caps, lentil_spatial_hash_cb);

        if (caps.best_target != RR_NULL_ENTITY)
        {
            struct rr_component_physical *t_phys =
                rr_simulation_get_physical(simulation, caps.best_target);

            // Calculate closest point on enemy's hitbox to the petal
            float to_petal_x = physical->x - t_phys->x;
            float to_petal_y = physical->y - t_phys->y;
            float p_dist = sqrtf(to_petal_x * to_petal_x + to_petal_y * to_petal_y);

            float target_hit_x = t_phys->x;
            float target_hit_y = t_phys->y;
            if (p_dist > 0.001f)
            {
                // Target slightly inside the hitbox (-5.0f) so the petal makes solid collision!
                float r = (t_phys->radius > 5.0f) ? (t_phys->radius - 5.0f) : t_phys->radius;
                target_hit_x = t_phys->x + (to_petal_x / p_dist) * r;
                target_hit_y = t_phys->y + (to_petal_y / p_dist) * r;
            }

            chase_vector.x += (target_hit_x - chase_vector.x) * 0.85f;
            chase_vector.y += (target_hit_y - chase_vector.y) * 0.85f;
        }
    }
    rr_vector_sub(&chase_vector, &position_vector);
    if (petal_data->clump_radius != 0.0f &&
        petal_data->count[petal->rarity] != 1)
    {
        curr_angle = 1.333 * curr_angle +
                     2 * M_PI * inner_pos / petal_data->count[petal->rarity];
        struct rr_vector clump_vector;
        rr_vector_from_polar(&clump_vector, petal_data->clump_radius,
                             curr_angle);
        rr_vector_add(&chase_vector, &clump_vector);
    }
    if (petal->id == rr_petal_id_berry)
    {
        struct rr_vector random_vector;
        rr_vector_from_polar(&random_vector, 10.0f, rr_frand() * M_PI * 2);
        rr_vector_add(&chase_vector, &random_vector);
    }
    float accel_scale = petal->id == rr_petal_id_moon ? 0.15f : 0.5f;
    physical->acceleration.x += accel_scale * chase_vector.x;
    physical->acceleration.y += accel_scale * chase_vector.y;
    if (petal->id == rr_petal_id_missle)
        rr_component_physical_set_angle(
            physical, curr_angle - 1.009204f);
    else if (petal->id == rr_petal_id_fireball &&
        rr_vector_magnitude_cmp(&physical->acceleration, 1.0f) == 1)
        rr_component_physical_set_angle(
            physical, rr_vector_theta(&physical->acceleration));
    else
        rr_component_physical_set_angle(
            physical, physical->angle + 0.04f * petal->spin_ccw *
                                        (1 - petal->no_rotation));
}

static void petal_modifiers(struct rr_simulation *simulation,
                            struct rr_component_player_info *player_info)
{
    EntityHash body_hash = (player_info->flower_id != RR_NULL_ENTITY &&
                            rr_simulation_entity_alive(simulation, player_info->flower_id) &&
                            !is_dead_flower(simulation, player_info->flower_id))
                               ? player_info->flower_id
                               : player_info->sub_flower_id;
    if (body_hash == RR_NULL_ENTITY || !rr_simulation_entity_alive(simulation, body_hash))
        return;
    EntityIdx body = (EntityIdx)body_hash;
    struct rr_component_flower *flower =
        rr_simulation_get_flower(simulation, body);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, body);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, body);
    if (!flower || !physical || !health)
        return;
    uint8_t body_face_input = (body_hash == player_info->sub_flower_id) ? player_info->sub_input : player_info->input;
    uint8_t body_face_split_flag = player_info->soul_splitter_active ? ((body_hash == player_info->sub_flower_id) ? 0x08 : 0x04) : 0;
    rr_component_flower_set_face_flags(
        flower, (body_face_input & 3) | body_face_split_flag);
    // reset
    physical->acceleration_scale = 1;
    player_info->modifiers.drop_pickup_radius = 25;
    player_info->modifiers.magnet_count = 0;
    player_info->modifiers.petal_extension = 0;
    player_info->modifiers.reload_speed = 1;
    float base_max_health = 200.0f * pow(1.0256, (double)(player_info->level - 1));
    player_info->modifiers.max_health_bonus = 0;
    player_info->modifiers.radius_bonus = 0;
    player_info->modifiers.staff_damage_mult = 1;
    player_info->modifiers.staff_speed_mult = 1;

    physical->aggro_range_multiplier = 1;
    health->damage_reduction = 0;
    health->damage_reduction_ratio = 0;
    uint8_t rot_count = 0;
    float bone_diminish_factor = 1;
    float feather_diminish_factor = 1;
    float magnet_diminish_factor = 1;
    float third_eye_diminish_factor = 1;
    float crest_diminish_factor = 1;
    float to_rotate = 0.1;
    float fov_bonus = 0;
    uint8_t crest_count = 0;
    uint8_t third_eye_count = 0;
    uint8_t crown_count = 0;
    uint8_t crown_rarity = 0;
    uint8_t crown_pharaoh_count = 0;
    uint8_t sponge_found = 0;
    uint16_t max_sponge_ticks = 0;
    uint8_t max_sponge_rarity = 0;
    uint64_t active_sponge_slot_idx = 0;
    for (uint64_t scan = 0; scan < player_info->slot_count; ++scan)
        if (player_info->slots[scan].id == rr_petal_id_sponge &&
            (!sponge_found || player_info->slots[scan].rarity > max_sponge_rarity))
        {
            sponge_found = 1;
            max_sponge_rarity = player_info->slots[scan].rarity;
            active_sponge_slot_idx = scan;
        }
    uint64_t active_staff_slot_idx = UINT64_MAX;
    for (uint64_t scan = 0; scan < player_info->slot_count; ++scan)
        if (player_info->slots[scan].id == rr_petal_id_staff &&
            (active_staff_slot_idx == UINT64_MAX ||
             player_info->slots[scan].rarity > player_info->slots[active_staff_slot_idx].rarity))
        {
            active_staff_slot_idx = scan;
        }
    health->cotton_hash = RR_NULL_ENTITY;
    health->cotton_active = 0;
    for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
    {
        struct rr_component_player_info_petal_slot *slot =
            &player_info->slots[outer];
        struct rr_petal_data const *data = &RR_PETAL_DATA[slot->id];
        if (data->id == rr_petal_id_leaf || data->id == rr_petal_id_elemental)
        {
            float heal = 0.075 * RR_PETAL_RARITY_SCALE[slot->rarity].heal;
            if (health->sponge_damage_pool > 0)
            {
                float reduce = heal < health->sponge_damage_pool ? heal : health->sponge_damage_pool;
                health->sponge_damage_pool -= reduce;
                heal -= reduce;
            }
            float max_heal = health->max_health - health->health;
            rr_component_health_set_health(health, health->health + heal);
            if (max_heal < heal)
                heal = max_heal;
            health->gradually_healed += heal;
            if (data->id == rr_petal_id_elemental)
            {
                physical->acceleration_scale += (0.05 + 0.025 * slot->rarity);
            }
        }
        else if (data->id == rr_petal_id_berry)
        {
            to_rotate += (0.02 + 0.0084f * slot->rarity);
            player_info->modifiers.reload_speed += 0.02727f * (slot->rarity + 1);
        }
        else if (data->id == rr_petal_id_mimic)
        {
            uint8_t effective_id = 0;
            uint8_t effective_rarity = slot->rarity;
            for (int64_t l = (int64_t)outer - 1; l >= 0; --l)
            {
                if (player_info->slots[l].id != 0 && player_info->slots[l].id != rr_petal_id_mimic)
                {
                    effective_id = player_info->slots[l].id;
                    if (player_info->slots[l].rarity < effective_rarity)
                        effective_rarity = player_info->slots[l].rarity;
                    break;
                }
            }
            if (effective_id == rr_petal_id_berry)
            {
                to_rotate += (0.02f + 0.0084f * effective_rarity);
                player_info->modifiers.reload_speed += 0.02727f * (effective_rarity + 1);
            }
            else if (effective_id == rr_petal_id_droplet)
            {
                ++rot_count;
            }
        }
        else if (data->id == rr_petal_id_feather)
        {
            physical->acceleration_scale +=
                (0.05 + 0.025 * slot->rarity) * feather_diminish_factor;
            feather_diminish_factor *= 0.5;
        }
        else if (data->id == rr_petal_id_crest)
        {
            ++crest_count;
            float raw_bonus;
            if (slot->rarity <= 6)
                raw_bonus = (1 / (1 - 0.1 * slot->rarity) - 1);
            else
                raw_bonus = 2.333333f + (slot->rarity - 7) * 0.5f;
            fov_bonus += raw_bonus * crest_diminish_factor;
            crest_diminish_factor *= 0.5;
        }
        else if (data->id == rr_petal_id_droplet)
            ++rot_count;
        else if (data->id == rr_petal_id_third_eye)
        {
            ++third_eye_count;
            player_info->modifiers.petal_extension +=
                45 * (slot->rarity - rr_rarity_id_epic) *
                    third_eye_diminish_factor;
            third_eye_diminish_factor *= 0.5;
        }
        else if (data->id == rr_petal_id_crown)
        {
            ++crown_count;
            if (slot->rarity > crown_rarity)
                crown_rarity = slot->rarity;
        }
        else if (data->id == rr_petal_id_crown_pharaoh)
            ++crown_pharaoh_count;
        else if (data->id == rr_petal_id_bone)
        {
            health->damage_reduction_ratio += 0.04 * (slot->rarity + 1) *
                                                  bone_diminish_factor;
            bone_diminish_factor *= 0.5;
        }
        else if (data->id == rr_petal_id_cactus)
        {
            player_info->modifiers.max_health_bonus += 2000.0f * (slot->rarity + 1);
        }
        else if (data->id == rr_petal_id_cactus_golden)
        {
            player_info->modifiers.max_health_bonus += 10000.0f * (slot->rarity + 1);
        }
        else if (data->id == rr_petal_id_soil)
        {
            player_info->modifiers.max_health_bonus += 3000.0f * (slot->rarity + 1);
        }
        else if (data->id == rr_petal_id_sponge)
        {
            if (outer == active_sponge_slot_idx)
            {
                static const uint16_t sponge_pt[] = {75, 150, 225, 300, 375, 450, 525, 600, 675, 750};
                max_sponge_ticks = slot->rarity < rr_rarity_id_max ? sponge_pt[slot->rarity] : 750;
                sponge_found = 1;
            }
        }
        else if (data->id == rr_petal_id_cotton)
        {
            health->cotton_active = 1;
            for (uint32_t inner = 0; inner < slot->count; ++inner)
                if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
                {
                    health->cotton_hash = slot->petals[inner].entity_hash;
                    health->cotton_has_spawned = 1;
                    break;
                }
            if (health->cotton_hash == RR_NULL_ENTITY && 
                health->cotton_absorb_pool <= 0 &&
                !health->cotton_has_spawned)
            {
                float scale = RR_PETAL_RARITY_SCALE[slot->rarity].heal;
                health->cotton_absorb_pool = data->health * scale;
            }
        }
        else if (data->id == rr_petal_id_staff)
        {
            if (active_staff_slot_idx != UINT64_MAX &&
                outer == active_staff_slot_idx)
            {
                float raw_speed = 0.05f + 0.03f * slot->rarity;
                float raw_dmg = 0.05f + 0.045f * slot->rarity;
                player_info->modifiers.staff_speed_mult += raw_speed > 0.35f ? 0.35f : raw_speed;
                player_info->modifiers.staff_damage_mult += raw_dmg > 0.50f ? 0.50f : raw_dmg;
            }
        }
        else
        {
            for (uint32_t inner = 0; inner < slot->count; ++inner)
            {
                if (slot->petals[inner].entity_hash == RR_NULL_ENTITY)
                    continue;
                if (data->id == rr_petal_id_magnet)
                {
                    ++player_info->modifiers.magnet_count;
                    player_info->modifiers.drop_pickup_radius +=
                        (25 + 180 * slot->rarity) * magnet_diminish_factor;
                    magnet_diminish_factor *= 0.5;
                }
            }
        }
    }
    if (sponge_found)
    {
        uint8_t sponge_entity_alive = 0;
        for (uint64_t scan = 0; scan < player_info->slot_count && !sponge_entity_alive; ++scan)
            if (player_info->slots[scan].id == rr_petal_id_sponge)
                for (uint32_t inner = 0; inner < player_info->slots[scan].count; ++inner)
                    if (player_info->slots[scan].petals[inner].entity_hash != RR_NULL_ENTITY &&
                        rr_simulation_entity_alive(simulation, player_info->slots[scan].petals[inner].entity_hash))
                        { sponge_entity_alive = 1; break; }
        if (sponge_entity_alive)
        {
            health->sponge_max_ticks = max_sponge_ticks;
            if (health->sponge_damage_pool > 1000000.0f)
                health->sponge_damage_pool = 1000000.0f;
        }
        else
        {
            if (health->sponge_damage_pool > 0)
                system_flower_damage_with_cotton_phantom(
                    simulation, health, player_info->flower_id,
                    health->sponge_damage_pool, rr_animation_color_type_damage);
            health->sponge_damage_pool = 0;
            health->sponge_remaining_ticks = 0;
            health->sponge_drain_rate = 0;
            health->sponge_max_ticks = 0;
        }
    }
    else if (health->sponge_damage_pool > 0)
    {
        system_flower_damage_with_cotton_phantom(
            simulation, health, player_info->flower_id,
            health->sponge_damage_pool, rr_animation_color_type_damage);
        health->sponge_damage_pool = 0;
        health->sponge_remaining_ticks = 0;
        health->sponge_drain_rate = 0;
        health->sponge_max_ticks = 0;
    }
    struct rr_server_client *client = player_info->client;
    if (client)
    {
        // 1. Swiftness (Movement Speed)
        if (client->potion_buffs[1].seconds_left > 0.0f)
            physical->acceleration_scale *= client->potion_buffs[1].mult;

        // 2. Strength (Damage)
        if (client->potion_buffs[2].seconds_left > 0.0f)
            player_info->modifiers.staff_damage_mult *= client->potion_buffs[2].mult;

        // 3. Quick Petal (Reload Speed)
        if (client->potion_buffs[3].seconds_left > 0.0f)
            player_info->modifiers.reload_speed *= client->potion_buffs[3].mult;

        // 4. Vitality (Max Health Bonus)
        if (client->potion_buffs[4].seconds_left > 0.0f)
            player_info->modifiers.max_health_bonus += base_max_health * (client->potion_buffs[4].mult - 1.0f);

        // 6. Iron Skin (Damage Taken Reduction)
        if (client->potion_buffs[6].seconds_left > 0.0f)
            health->damage_reduction_ratio += (client->potion_buffs[6].mult - 1.0f);
    }
    float new_max = base_max_health + player_info->modifiers.max_health_bonus;
    rr_component_health_set_max_health(health, new_max);
    if (health->health > new_max)
        rr_component_health_set_health(health, new_max);
    if (health->phantom_health > new_max)
        rr_component_health_set_phantom_health(health, new_max);
    rr_component_physical_set_radius(physical,
        25.0f + player_info->modifiers.radius_bonus);

    uint8_t shovel_buff = player_info->modifiers.shovel_ticks > 0;
    if (shovel_buff && !player_info->modifiers.shovel_active)
    {
        player_info->modifiers.shovel_active = 1;
        player_info->modifiers.saved_invisible = client->dev_cheats.invisible;
        player_info->modifiers.saved_no_aggro = client->dev_cheats.no_aggro;
        player_info->modifiers.saved_no_collision = client->dev_cheats.no_collision;
        client->dev_cheats.invisible = 1;
        client->dev_cheats.no_aggro = 1;
        client->dev_cheats.no_collision = 1;
        rr_server_client_write_cheat_flags(client);
    }
    else if (!shovel_buff && player_info->modifiers.shovel_active)
    {
        client->dev_cheats.invisible = player_info->modifiers.saved_invisible;
        client->dev_cheats.no_aggro = player_info->modifiers.saved_no_aggro;
        client->dev_cheats.no_collision = player_info->modifiers.saved_no_collision;
        player_info->modifiers.shovel_active = 0;
        rr_server_client_write_cheat_flags(client);
    }
    rr_component_flower_set_crest_count(flower, crest_count);
    rr_component_flower_set_third_eye_count(flower, third_eye_count);
    rr_component_flower_set_crown_count(
        flower, player_info->crown_wear_cd == 0 ? crown_count : 0);
    rr_component_flower_set_crown_rarity(
        flower, player_info->crown_wear_cd == 0 ? crown_rarity : 0);
    rr_component_flower_set_crown_pharaoh_count(flower, crown_pharaoh_count);
    float spd_mult = 1.0f;
    if (player_info->client && player_info->client->rotation_speed_mult_set)
        spd_mult = player_info->client->rotation_speed_mult;
    player_info->global_rotation +=
        to_rotate * spd_mult * ((rot_count % 3) ? (rot_count % 3 == 2) ? 0 : -1 : 1);

    // Calculate Lentil Attract Range and Soul Splitter state
    float total_attract_range = 0.0f;
    uint8_t has_soul_splitter = 0;
    for (uint64_t scan = 0; scan < player_info->slot_count; ++scan)
    {
        if (player_info->slots[scan].id == rr_petal_id_lentil)
        {
            uint8_t rar = player_info->slots[scan].rarity;
            if (rar >= rr_rarity_id_max)
                rar = rr_rarity_id_max - 1;
            total_attract_range += RR_LENTIL_RANGE[rar];
        }
        if (player_info->slots[scan].id == rr_petal_id_soul_splitter)
            has_soul_splitter = 1;
    }
    if (player_info->petal_attract_range != total_attract_range)
    {
        rr_component_player_info_set_petal_attract_range(player_info, total_attract_range);
    }
    if (has_soul_splitter && !player_info->soul_splitter_active)
    {
        rr_component_player_info_set_soul_splitter_active(player_info, 1);
    }

    if (player_info->soul_splitter_active)
    {
        float sub_to_rotate = 0.1f;
        uint32_t sub_rot_count = 0;
        for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
        {
            struct rr_component_player_info_petal_slot *slot =
                &player_info->sub_slots[outer];
            if (slot->id == 0 || slot->id == rr_petal_id_soul_splitter)
                continue;
            uint8_t effective_id = slot->id;
            uint8_t effective_rarity = slot->rarity;
            if (slot->id == rr_petal_id_mimic)
            {
                for (int64_t l = (int64_t)outer - 1; l >= 0; --l)
                {
                    if (player_info->sub_slots[l].id != 0 && player_info->sub_slots[l].id != rr_petal_id_mimic)
                    {
                        effective_id = player_info->sub_slots[l].id;
                        if (player_info->sub_slots[l].rarity < effective_rarity)
                            effective_rarity = player_info->sub_slots[l].rarity;
                        break;
                    }
                }
            }
            if (effective_id == rr_petal_id_berry)
            {
                sub_to_rotate += (0.02f + 0.0084f * effective_rarity);
            }
            else if (effective_id == rr_petal_id_droplet)
            {
                ++sub_rot_count;
            }
        }
        float sub_spd_mult = 1.0f;
        if (player_info->client && player_info->client->sub_rotation_speed_mult_set)
            sub_spd_mult = player_info->client->sub_rotation_speed_mult;
        player_info->sub_global_rotation +=
            sub_to_rotate * sub_spd_mult * ((sub_rot_count % 3) ? (sub_rot_count % 3 == 2) ? 0 : -1 : 1);
    }
    rr_component_player_info_set_camera_fov(
        player_info, RR_BASE_FOV /
                     (player_info->client->dev_cheats.fov_percent + fov_bonus));

    // Check if Soul Splitter was placed in secondary slots (ô phụ).
    // If so, refund it to inventory and clear it so it cannot stay in secondary slots.
    for (uint32_t s = 0; s < RR_MAX_SLOT_COUNT; ++s)
    {
        if (player_info->secondary_slots[s].id == rr_petal_id_soul_splitter)
        {
            uint8_t srar = player_info->secondary_slots[s].rarity;
            if (player_info->client && srar < rr_rarity_id_max)
            {
                player_info->client->inventory[rr_petal_id_soul_splitter][srar]++;
                rr_server_client_write_account(player_info->client);
                rr_server_client_write_to_api(player_info->client);
            }
            rr_component_player_info_clear_slot(
                player_info, simulation, s + RR_MAX_SLOT_COUNT);
            if (player_info->squad_member)
            {
                player_info->squad_member->loadout[s + RR_MAX_SLOT_COUNT].id = 0;
                player_info->squad_member->loadout[s + RR_MAX_SLOT_COUNT].rarity = 0;
            }
        }
    }

    uint8_t main_alive = (player_info->flower_id != RR_NULL_ENTITY &&
                          rr_simulation_entity_alive(simulation, player_info->flower_id) &&
                          !is_dead_flower(simulation, player_info->flower_id));
    uint8_t sub_alive = (player_info->sub_flower_id != RR_NULL_ENTITY &&
                         rr_simulation_entity_alive(simulation, player_info->sub_flower_id) &&
                         !is_dead_flower(simulation, player_info->sub_flower_id));

    if (has_soul_splitter)
    {
        if (!player_info->soul_splitter_active)
        {
            rr_component_player_info_set_soul_splitter_active(player_info, 1);
        }
        if (player_info->sub_flower_id == RR_NULL_ENTITY ||
            !rr_simulation_entity_alive(simulation, player_info->sub_flower_id))
        {
            EntityIdx sub_id = rr_simulation_alloc_entity(simulation);
            struct rr_component_physical *sub_phys =
                rr_simulation_add_physical(simulation, sub_id);
            struct rr_component_health *sub_health =
                rr_simulation_add_health(simulation, sub_id);
            struct rr_component_relations *sub_rel =
                rr_simulation_add_relations(simulation, sub_id);
            struct rr_component_flower *sub_flw =
                rr_simulation_add_flower(simulation, sub_id);

            rr_component_physical_set_x(sub_phys, physical->x + 40.0f);
            rr_component_physical_set_y(sub_phys, physical->y);
            rr_component_physical_set_radius(sub_phys, 25.0f);
            sub_phys->mass = 10;
            sub_phys->arena = physical->arena;
            sub_phys->friction = 0.75f;
            sub_phys->angle = physical->angle;

            snprintf(sub_flw->nickname, sizeof(sub_flw->nickname), "%s", flower->nickname);
            rr_component_flower_set_level(sub_flw, flower->level);
            rr_component_flower_set_face_flags(sub_flw, (player_info->sub_input & 3) | 0x08);

            rr_component_health_set_max_health(sub_health, health->max_health);
            rr_component_health_set_health(sub_health, health->health);
            sub_health->damage = health->damage;

            struct rr_component_relations *main_rel =
                (player_info->flower_id != RR_NULL_ENTITY &&
                 rr_simulation_has_relations(simulation, (EntityIdx)player_info->flower_id))
                    ? rr_simulation_get_relations(simulation, (EntityIdx)player_info->flower_id)
                    : NULL;
            if (main_rel)
            {
                rr_component_relations_set_team(sub_rel, main_rel->team);
                rr_component_relations_set_owner(sub_rel, main_rel->owner);
                rr_component_relations_update_root_owner(simulation, sub_rel);
            }

            rr_component_player_info_set_sub_flower_id(
                player_info, rr_simulation_get_entity_hash(simulation, sub_id));
            player_info->sub_global_rotation = player_info->global_rotation;
            sub_alive = 1;
        }
        else if (sub_alive)
        {
            struct rr_component_flower *sub_flw =
                rr_simulation_get_flower(simulation, (EntityIdx)player_info->sub_flower_id);
            struct rr_component_relations *sub_rel =
                rr_simulation_get_relations(simulation, (EntityIdx)player_info->sub_flower_id);
            struct rr_component_relations *main_rel =
                (player_info->flower_id != RR_NULL_ENTITY &&
                 rr_simulation_has_relations(simulation, (EntityIdx)player_info->flower_id))
                    ? rr_simulation_get_relations(simulation, (EntityIdx)player_info->flower_id)
                    : NULL;
            rr_component_flower_set_face_flags(sub_flw, (player_info->sub_input & 3) | 0x08);
            if (main_rel && sub_rel)
                rr_component_relations_set_team(sub_rel, main_rel->team);
            struct rr_component_physical *sub_phys =
                rr_simulation_get_physical(simulation, (EntityIdx)player_info->sub_flower_id);
            if (sub_phys && sub_phys->acceleration.x == 0.0f && sub_phys->acceleration.y == 0.0f &&
                player_info->flower_id != RR_NULL_ENTITY &&
                rr_simulation_has_flower(simulation, (EntityIdx)player_info->flower_id))
            {
                struct rr_component_flower *main_flw =
                    rr_simulation_get_flower(simulation, (EntityIdx)player_info->flower_id);
                rr_component_flower_set_eye_angle(sub_flw, main_flw->eye_angle);
            }
        }

        // Auto switch to surviving half if current half dies!
        if (!main_alive && sub_alive && player_info->active_split_index == 0)
        {
            rr_component_player_info_set_active_split_index(player_info, 1);
            rr_component_player_info_set_spectate_target(player_info, player_info->sub_flower_id);
            struct rr_component_physical *sub_phys =
                rr_simulation_get_physical(simulation, (EntityIdx)player_info->sub_flower_id);
            if (sub_phys)
            {
                rr_component_player_info_set_camera_x(player_info, sub_phys->x);
                rr_component_player_info_set_camera_y(player_info, sub_phys->y);
                rr_component_player_info_set_arena(player_info, sub_phys->arena);
            }
        }
        else if (main_alive && !sub_alive && player_info->active_split_index == 1)
        {
            rr_component_player_info_set_active_split_index(player_info, 0);
            rr_component_player_info_set_spectate_target(player_info, player_info->flower_id);
            struct rr_component_physical *main_phys =
                rr_simulation_get_physical(simulation, (EntityIdx)player_info->flower_id);
            if (main_phys)
            {
                rr_component_player_info_set_camera_x(player_info, main_phys->x);
                rr_component_player_info_set_camera_y(player_info, main_phys->y);
                rr_component_player_info_set_arena(player_info, main_phys->arena);
            }
        }
    }
    else if (player_info->soul_splitter_active)
    {
        // Unequipped Soul Splitter or moved to secondary slots / inventory:
        // Combine the two pieces back into one single flower!
        rr_component_player_info_set_soul_splitter_active(player_info, 0);
        rr_component_player_info_set_active_split_index(player_info, 0);

        // Refund all sub_slots and sub_secondary_slots back to client inventory
        if (player_info->client)
        {
            player_info->client->sub_rotation_speed_mult = 1.0f;
            player_info->client->sub_rotation_speed_mult_set = 1;
            for (uint32_t s = 0; s < RR_MAX_SLOT_COUNT; ++s)
            {
                uint8_t sid = player_info->sub_slots[s].id;
                uint8_t srar = player_info->sub_slots[s].rarity;
                if (sid > 0 && sid < rr_petal_id_max && srar < rr_rarity_id_max)
                {
                    player_info->client->inventory[sid][srar]++;
                }
                rr_component_player_info_clear_slot(
                    player_info, simulation, s + RR_MAX_SLOT_COUNT * 2);

                sid = player_info->sub_secondary_slots[s].id;
                srar = player_info->sub_secondary_slots[s].rarity;
                if (sid > 0 && sid < rr_petal_id_max && srar < rr_rarity_id_max)
                {
                    player_info->client->inventory[sid][srar]++;
                }
                rr_component_player_info_clear_slot(
                    player_info, simulation, s + RR_MAX_SLOT_COUNT * 3);
            }
            rr_server_client_write_account(player_info->client);
            rr_server_client_write_to_api(player_info->client);
        }

        uint8_t main_alive = (player_info->flower_id != RR_NULL_ENTITY &&
                              rr_simulation_entity_alive(simulation, player_info->flower_id) &&
                              !is_dead_flower(simulation, player_info->flower_id));
        uint8_t sub_alive = (player_info->sub_flower_id != RR_NULL_ENTITY &&
                             rr_simulation_entity_alive(simulation, player_info->sub_flower_id) &&
                             !is_dead_flower(simulation, player_info->sub_flower_id));

        if (!main_alive && sub_alive)
        {
            // Main flower died, promote sub_flower_id to be flower_id so player continues seamlessly!
            rr_component_player_info_set_flower_id(player_info, player_info->sub_flower_id);
            rr_component_player_info_set_sub_flower_id(player_info, RR_NULL_ENTITY);
            rr_component_player_info_set_spectate_target(player_info, player_info->flower_id);
            struct rr_component_physical *surviving_phys =
                rr_simulation_get_physical(simulation, (EntityIdx)player_info->flower_id);
            if (surviving_phys)
            {
                rr_component_player_info_set_camera_x(player_info, surviving_phys->x);
                rr_component_player_info_set_camera_y(player_info, surviving_phys->y);
                rr_component_player_info_set_arena(player_info, surviving_phys->arena);
            }
        }
        else
        {
            // Main flower is alive (or both dead): cleanly delete sub_flower_id
            if (player_info->sub_flower_id != RR_NULL_ENTITY &&
                rr_simulation_entity_alive(simulation, player_info->sub_flower_id))
            {
                rr_simulation_request_entity_deletion(simulation, (EntityIdx)player_info->sub_flower_id);
            }
            rr_component_player_info_set_sub_flower_id(player_info, RR_NULL_ENTITY);

            if (main_alive)
            {
                rr_component_player_info_set_spectate_target(player_info, player_info->flower_id);
                struct rr_component_physical *main_phys =
                    rr_simulation_get_physical(simulation, (EntityIdx)player_info->flower_id);
                if (main_phys)
                {
                    rr_component_player_info_set_camera_x(player_info, main_phys->x);
                    rr_component_player_info_set_camera_y(player_info, main_phys->y);
                    rr_component_player_info_set_arena(player_info, main_phys->arena);
                }
            }
        }
    }
}

static void
system_egg_hatching_logic(struct rr_simulation *simulation,
                          struct rr_component_player_info *player_info,
                          struct rr_component_player_info_petal *p_petal)
{
    struct rr_component_petal *petal =
        rr_simulation_get_petal(simulation, p_petal->entity_hash);
    if (petal->effect_delay > 0)
        return;

    uint8_t petal_id = petal->id;
    uint8_t petal_rarity = petal->rarity;

    rr_simulation_request_entity_deletion(simulation, p_petal->entity_hash);

    uint8_t m_id, m_rar;
    if (petal_id == rr_petal_id_egg)
    {
        m_id = rr_mob_id_trex;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_hornet_egg)
    {
        m_id = rr_mob_id_hornet;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_honeybee_egg)
    {
        m_id = rr_mob_id_honeybee;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_beetle_egg)
    {
        m_id = rr_mob_id_beetle;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_ant_egg)
    {
        m_id = rr_mob_id_soldier_ant;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_antfire_egg)
    {
        m_id = rr_mob_id_soldier_fire_ant;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_spinosaurus_egg)
    {
        m_id = rr_mob_id_spinosaurus;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_ice_dragon_egg)
    {
        m_id = rr_mob_id_ice_dragon;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_fire_dragon_egg)
    {
        m_id = rr_mob_id_fire_dragon;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_lightning_dragon_egg)
    {
        m_id = rr_mob_id_lightning_dragon;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_earth_dragon_egg)
    {
        m_id = rr_mob_id_earth_dragon;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_rainbow_dragon_egg)
    {
        m_id = rr_mob_id_rainbow_dragon;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_mosasaurus_egg)
    {
        m_id = rr_mob_id_mosasaurus;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_elasmosaurus_egg)
    {
        m_id = rr_mob_id_elasmosaurus;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_shonisaurus_egg)
    {
        m_id = rr_mob_id_shonisaurus;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_tarbosaurus_egg)
    {
        m_id = rr_mob_id_tarbosaurus;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_meteor)
    {
        m_id = rr_mob_id_meteor;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }
    else if (petal_id == rr_petal_id_stick)
    {
        m_id = rr_mob_id_sandstorm;
        m_rar = petal_rarity >= 1 ? petal_rarity - 1 : 0;
    }

    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, p_petal->entity_hash);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, p_petal->entity_hash);

    uint8_t phys_arena = physical->arena;
    float phys_x = physical->x;
    float phys_y = physical->y;
    uint8_t relations_team = relations->team;
    EntityHash relations_nest = relations->nest;

    EntityIdx mob_id = rr_simulation_alloc_mob(
        simulation, phys_arena, phys_x, phys_y, m_id, m_rar,
        relations_team);
    p_petal->entity_hash = rr_simulation_get_entity_hash(simulation, mob_id);
    struct rr_component_relations *mob_relations =
        rr_simulation_get_relations(simulation, mob_id);
    rr_component_relations_set_team(mob_relations, relations_team);
    rr_component_relations_set_owner(mob_relations, player_info->flower_id);
    rr_component_relations_update_root_owner(simulation, mob_relations);
    if (m_id == rr_mob_id_trex || m_id == rr_mob_id_hornet ||
        m_id == rr_mob_id_honeybee || m_id == rr_mob_id_sandstorm ||
        (m_id >= rr_mob_id_ice_dragon && m_id <= rr_mob_id_rainbow_dragon))
    {
        mob_relations->nest = relations_nest;
        rr_simulation_get_ai(simulation, mob_id)->ai_type = rr_ai_type_aggro;
    }
    rr_component_mob_set_player_spawned(
        rr_simulation_get_mob(simulation, mob_id), 1);

    if (player_info->modifiers.staff_damage_mult > 1)
    {
        struct rr_component_health *mob_health =
            rr_simulation_get_health(simulation, mob_id);
        struct rr_component_physical *mob_physical =
            rr_simulation_get_physical(simulation, mob_id);
        float base_damage = RR_MOB_DATA[m_id].damage *
                            RR_MOB_RARITY_SCALING[m_rar].damage / 2;
        mob_health->damage = base_damage * player_info->modifiers.staff_damage_mult;
        mob_physical->acceleration_scale = player_info->modifiers.staff_speed_mult;
    }

    if (player_info->hell_form)
    {
        struct rr_component_health *mob_health =
            rr_simulation_get_health(simulation, mob_id);
        mob_health->max_health *= 1.1f;
        mob_health->health *= 1.1f;
        mob_health->damage *= 1.1f;
    }

}

static void
system_nest_egg_choosing_logic(struct rr_simulation *simulation,
                               struct rr_component_player_info *player_info,
                               EntityHash id)
{
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, id);
    struct rr_component_physical *flower_physical =
        rr_simulation_get_physical(simulation, player_info->flower_id);
    if (relations->nest != RR_NULL_ENTITY &&
        !rr_simulation_entity_alive(simulation, relations->nest))
        relations->nest = RR_NULL_ENTITY;
    if (relations->nest != RR_NULL_ENTITY)
    {
        struct rr_component_physical *nest_physical =
            rr_simulation_get_physical(simulation, relations->nest);
        struct rr_vector delta = {nest_physical->x - flower_physical->x,
                                  nest_physical->y - flower_physical->y};
        if (rr_vector_magnitude_cmp(&delta, 5000) == 1)
            relations->nest = RR_NULL_ENTITY;
    }
    if (relations->nest != RR_NULL_ENTITY)
        return;
    struct rr_component_relations *flower_relations =
        rr_simulation_get_relations(simulation, player_info->flower_id);
    if (flower_relations->nest != RR_NULL_ENTITY &&
        rr_simulation_entity_alive(simulation, flower_relations->nest))
    {
        relations->nest = flower_relations->nest;
        if (rr_frand() < 0.5)
            return;
    }
    EntityIdx nest_vector[RR_SQUAD_MEMBER_COUNT - 1];
    uint8_t nest_count = 0;
    for (uint32_t i = 0; i < simulation->nest_count; ++i)
    {
        EntityIdx nest_id = simulation->nest_vector[i];
        struct rr_component_relations *nest_relations =
            rr_simulation_get_relations(simulation, nest_id);
        if (nest_relations->owner == player_info->flower_id)
            continue;
        struct rr_component_player_info *p_info =
            rr_simulation_get_player_info(simulation, nest_relations->root_owner);
        if (p_info->squad != player_info->squad)
            continue;
        struct rr_component_physical *nest_physical =
            rr_simulation_get_physical(simulation, nest_id);
        struct rr_vector delta = {nest_physical->x - flower_physical->x,
                                  nest_physical->y - flower_physical->y};
        if (rr_vector_magnitude_cmp(&delta, 5000) == 1)
            continue;
        nest_vector[nest_count++] = nest_id;
    }
    if (nest_count > 0)
        relations->nest =
            rr_simulation_get_entity_hash(simulation,
                                          nest_vector[rand() % nest_count]);
}

static void system_nest_egg_movement_logic(struct rr_simulation *simulation,
                                           EntityHash id)
{
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, id);
    struct rr_component_nest *nest =
        rr_simulation_get_nest(simulation, relations->nest);
    nest->rotation_pos++;
    if (nest->rotation_count == 0)
        return;
    struct rr_component_petal *petal =
        rr_simulation_get_petal(simulation, id);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, id);
    struct rr_component_physical *nest_physical =
        rr_simulation_get_physical(simulation, relations->nest);
    petal->effect_delay -= 2;
    if (petal->effect_delay < 0)
        petal->effect_delay = 0;
    struct rr_vector position_vector = {physical->x, physical->y};
    struct rr_vector nest_vector = {nest_physical->x, nest_physical->y};
    struct rr_vector chase_vector;
    float angle = 2 * M_PI * (nest->rotation_pos - 1) / nest->rotation_count +
                      nest->global_rotation;
    float radius = 100;
    rr_vector_from_polar(&chase_vector, radius, angle);
    rr_vector_add(&chase_vector, &nest_vector);
    rr_vector_sub(&chase_vector, &position_vector);
    rr_vector_scale(&chase_vector, 0.25);
    rr_vector_add(&physical->acceleration, &chase_vector);
}
struct hell_transform_captures
{
    struct rr_simulation *simulation;
    EntityHash player_hash;
    uint8_t hell_team;
};

static void hell_transform_entity(EntityIdx entity, void *_captures)
{
    struct hell_transform_captures *captures = _captures;
    struct rr_simulation *simulation = captures->simulation;
    if (!rr_simulation_has_relations(simulation, entity))
        return;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);
    if (relations->root_owner != captures->player_hash)
        return;
    rr_component_relations_set_team(relations, captures->hell_team);
    if (rr_simulation_has_mob(simulation, entity) &&
        rr_simulation_get_mob(simulation, entity)->player_spawned)
    {
        struct rr_component_health *health =
            rr_simulation_get_health(simulation, entity);
        health->max_health *= 1.1f;
        health->health *= 1.1f;
        health->damage *= 1.1f;
    }
}

static void system_hell_transform(struct rr_simulation *simulation,
                                  struct rr_component_player_info *player_info)
{
    player_info->hell_form = 1;
    player_info->hell_ticks = 0;
    struct rr_component_relations *flower_relations =
        rr_simulation_get_relations(simulation, player_info->flower_id);
    rr_component_relations_set_team(
        flower_relations,
        rr_simulation_team_id_hell + player_info->squad);
    struct hell_transform_captures captures = {
        simulation,
        rr_simulation_get_entity_hash(simulation, player_info->parent_id),
        (uint8_t)(rr_simulation_team_id_hell + player_info->squad),
    };
    rr_simulation_for_each_entity(simulation, &captures,
                                  hell_transform_entity);
}

static float rr_totem_regen_rate(uint8_t rarity)
{
    if (rarity >= rr_rarity_id_max)
        rarity = rr_rarity_id_max - 1;
    return RR_TOTEM_REGEN_RATES[rarity];
}

static void
system_crown_aura(struct rr_simulation *simulation,
                  struct rr_component_player_info *target)
{
    struct rr_component_physical *target_physical =
        rr_simulation_get_physical(simulation, target->flower_id);
    EntityIdx crown_holders[RR_MAX_SLOT_COUNT];
    uint8_t crown_rarities[RR_MAX_SLOT_COUNT];
    uint8_t crown_count = 0;
    uint8_t best_rarity = 0;
    for (uint64_t i = 0; i < simulation->player_info_count; ++i)
    {
        EntityIdx pid = simulation->player_info_vector[i];
        struct rr_component_player_info *holder =
            rr_simulation_get_player_info(simulation, pid);
        if (!rr_simulation_entity_alive(simulation, holder->flower_id) ||
            is_dead_flower(simulation, holder->flower_id))
            continue;
        uint8_t holder_crown = 0;
        for (uint64_t s = 0; s < holder->slot_count; ++s)
            if (holder->slots[s].id == rr_petal_id_crown &&
                holder->slots[s].rarity > holder_crown)
                holder_crown = holder->slots[s].rarity;
        if (holder_crown == 0)
            continue;
        if (holder->hell_form)
        {
            if (holder->squad != target->squad)
                continue;
        }
        else if (target->hell_form)
            continue;
        struct rr_component_physical *holder_physical =
            rr_simulation_get_physical(simulation, holder->flower_id);
        struct rr_vector delta;
        delta.x = holder_physical->x - target_physical->x;
        delta.y = holder_physical->y - target_physical->y;
        float range = 225.0f + 50.0f * (float)holder_crown;
        if (rr_vector_magnitude_cmp(&delta, range) == 1)
            continue;
        if (crown_count < RR_MAX_SLOT_COUNT)
        {
            crown_holders[crown_count] = holder->flower_id;
            crown_rarities[crown_count] = holder_crown;
            ++crown_count;
        }
        if (holder_crown > best_rarity)
            best_rarity = holder_crown;
    }
    float crown_reload_speed = 0;
    if (best_rarity > 0)
    {
        float reload_bonus = 0.04f * (float)(best_rarity + 1);
        if (reload_bonus > 0.5f)
            reload_bonus = 0.5f;
        crown_reload_speed = reload_bonus;
        target->modifiers.reload_speed += reload_bonus;
        target_physical->acceleration_scale +=
            0.03f + 0.015f * (float)best_rarity;
    }
    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT; ++i)
    {
        struct rr_crown_bonus_slot *slot = &target->crown_bonus[i];
        uint8_t want_rarity = i < crown_count && crown_rarities[i] > 0
                                  ? (uint8_t)(crown_rarities[i] - 1)
                                  : 0;
        struct rr_petal_data const *data = &RR_PETAL_DATA[rr_petal_id_basic];
        if (i < crown_count)
        {
            if (slot->entity != RR_NULL_ENTITY &&
                rr_simulation_entity_alive(simulation, slot->entity))
            {
                struct rr_component_petal *petal =
                    rr_simulation_get_petal(simulation, slot->entity);
                if (petal->rarity != want_rarity || petal->id != slot->id)
                {
                    rr_simulation_request_entity_deletion(simulation,
                                                          slot->entity);
                    slot->entity = RR_NULL_ENTITY;
                }
            }
            else if (slot->entity != RR_NULL_ENTITY)
            {
                slot->entity = RR_NULL_ENTITY;
                slot->cooldown = 100;
            }
            else if (slot->cooldown > 0)
                --slot->cooldown;
            else
            {
                EntityIdx entity = rr_simulation_alloc_petal(
                    simulation, target->arena, target_physical->x,
                    target_physical->y, data->id, want_rarity,
                    (EntityIdx)crown_holders[i]);
                slot->entity = rr_simulation_get_entity_hash(simulation,
                                                             entity);
                slot->source = rr_simulation_get_entity_hash(
                    simulation, (EntityIdx)crown_holders[i]);
                slot->id = data->id;
                slot->rarity = want_rarity;
                struct rr_component_petal *petal =
                    rr_simulation_get_petal(simulation, entity);
                petal->bind_target = target->flower_id;
                petal->bind_pos.x =
                    rr_frand() * M_PI * 2.0f + (float)(i % 3) * 2.094395f;
                petal->bind_pos.y = 60.0f;
                petal->spin_ccw = 1;
            }
        }
        else if (slot->entity != RR_NULL_ENTITY)
        {
            if (rr_simulation_entity_alive(simulation, slot->entity))
                rr_simulation_request_entity_deletion(simulation,
                                                      slot->entity);
            slot->entity = RR_NULL_ENTITY;
            slot->cooldown = 0;
        }
    }
    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT; ++i)
    {
        struct rr_crown_bonus_slot *slot = &target->crown_bonus[i];
        if (slot->entity == RR_NULL_ENTITY ||
            !rr_simulation_entity_alive(simulation, slot->entity))
            continue;
        struct rr_component_petal *petal =
            rr_simulation_get_petal(simulation, slot->entity);
        struct rr_component_physical *physical =
            rr_simulation_get_physical(simulation, slot->entity);
        float curr_angle = target->global_rotation + petal->bind_pos.x;
        float holding_radius = 50 + target_physical->radius;
        if (target->input & 1 && !petal->no_rotation)
            holding_radius = 125 + target_physical->radius +
                             target->modifiers.petal_extension;
        else if (target->input & 2)
            holding_radius = 20 + target_physical->radius;
        struct rr_vector orbit;
        rr_vector_from_polar(&orbit, holding_radius, curr_angle);
        struct rr_vector point;
        point.x = target_physical->x + orbit.x - physical->x;
        point.y = target_physical->y + orbit.y - physical->y;
        rr_vector_scale(&point, 0.5f);
        rr_vector_add(&physical->acceleration, &point);
    }
    rr_component_player_info_set_crown_reload_speed(target, crown_reload_speed);
}

static void
system_crown_pharaoh_summon(struct rr_simulation *simulation,
                            struct rr_component_player_info *player_info)
{
    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT; ++i)
    {
        struct rr_pharaoh_mummy_slot *slot =
            &player_info->crown_pharaoh_mummies[i];
        if (slot->entity == RR_NULL_ENTITY)
            continue;
        if (!rr_simulation_entity_alive(simulation, slot->entity))
            slot->entity = RR_NULL_ENTITY;
        else if (--slot->ticks == 0)
        {
            rr_simulation_request_entity_deletion(simulation, slot->entity);
            slot->entity = RR_NULL_ENTITY;
        }
    }
    uint8_t best = 0;
    for (uint64_t s = 0; s < player_info->slot_count; ++s)
        if (player_info->slots[s].id == rr_petal_id_crown_pharaoh &&
            player_info->slots[s].rarity > best)
            best = player_info->slots[s].rarity;
    if (best < rr_rarity_id_ancient)
        return;
    if (player_info->crown_pharaoh_cd > 0)
    {
        --player_info->crown_pharaoh_cd;
        return;
    }
    player_info->crown_pharaoh_cd = 3 * 25;
    if (!rr_simulation_entity_alive(simulation, player_info->flower_id) ||
        is_dead_flower(simulation, player_info->flower_id))
        return;
    uint8_t free_slot = RR_MAX_SLOT_COUNT;
    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT; ++i)
        if (player_info->crown_pharaoh_mummies[i].entity == RR_NULL_ENTITY)
        {
            free_slot = i;
            break;
        }
    if (free_slot == RR_MAX_SLOT_COUNT)
        return;
    struct rr_component_physical *flower_physical =
        rr_simulation_get_physical(simulation, player_info->flower_id);
    struct rr_component_relations *flower_relations =
        rr_simulation_get_relations(simulation, player_info->flower_id);
    EntityIdx mob_id = rr_simulation_alloc_mob(
        simulation, flower_physical->arena, flower_physical->x,
        flower_physical->y, rr_mob_id_beetle_mummy, (uint8_t)(best - 2),
        rr_simulation_team_id_players);
    struct rr_component_relations *mob_relations =
        rr_simulation_get_relations(simulation, mob_id);
    rr_component_relations_set_team(mob_relations, flower_relations->team);
    rr_component_relations_set_owner(mob_relations, player_info->flower_id);
    rr_component_relations_update_root_owner(simulation, mob_relations);
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, mob_id);
    rr_component_mob_set_player_spawned(mob, 1);
    rr_simulation_get_health(simulation, mob_id)->flags |=
        RR_HEALTH_FLAG_INVULNERABLE;
    player_info->crown_pharaoh_mummies[free_slot].entity =
        rr_simulation_get_entity_hash(simulation, mob_id);
    player_info->crown_pharaoh_mummies[free_slot].ticks = 15 * 25;
}

static void system_totem_regen(struct rr_simulation *simulation,
                               struct rr_component_player_info *player_info)
{
    if (!rr_simulation_entity_alive(simulation, player_info->flower_id) ||
        is_dead_flower(simulation, player_info->flower_id))
        return;
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, player_info->flower_id);
    float regen = 0;
    for (uint8_t pos = 0; pos < player_info->slot_count &&
                        pos < RR_MAX_SLOT_COUNT; ++pos)
    {
        if (player_info->slots[pos].id != rr_petal_id_totem)
            continue;
        uint8_t active = 0;
        for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
        {
            if (player_info->totem_stack_ticks[pos][i] > 0)
            {
                --player_info->totem_stack_ticks[pos][i];
                if (player_info->totem_stack_ticks[pos][i] > 0)
                    ++active;
            }
        }
        if (active != player_info->totem_stacks[pos])
        {
            player_info->totem_stacks[pos] = active;
            rr_component_player_info_set_slot_stack(player_info, pos, active);
        }
        if (active > 0)
            regen += active * rr_totem_regen_rate(player_info->slots[pos].rarity);
    }
    if (regen > 0)
    {
        float tick_heal = regen / 25.0f;
        if (health->health < health->max_health)
        {
            float max_heal = health->max_health - health->health;
            if (tick_heal > max_heal)
                tick_heal = max_heal;
            rr_component_health_set_health(health, health->health + tick_heal);
            health->gradually_healed += tick_heal;
            health->gradually_healed_ticks = 1;
        }
    }
}

static uint32_t calculate_slots_rotation_count(
    struct rr_component_player_info_petal_slot const *slots,
    uint8_t slot_count)
{
    uint32_t rot_count = 0;
    uint8_t has_shovel = 0;
    for (uint64_t outer = 0; outer < slot_count; ++outer)
    {
        struct rr_component_player_info_petal_slot const *slot = &slots[outer];
        if (slot->id == 0 || slot->id == rr_petal_id_soul_splitter)
            continue;
        uint8_t effective_id = slot->id;
        uint8_t effective_rarity = slot->rarity;
        if (slot->id == rr_petal_id_mimic)
        {
            int64_t left_idx = -1;
            for (int64_t l = (int64_t)outer - 1; l >= 0; --l)
            {
                if (slots[l].id != 0 && slots[l].id != rr_petal_id_mimic)
                {
                    left_idx = l;
                    break;
                }
            }
            if (left_idx >= 0)
            {
                effective_id = slots[left_idx].id;
                uint8_t left_rar = slots[left_idx].rarity;
                effective_rarity = (left_rar > slot->rarity) ? slot->rarity : left_rar;
            }
        }
        if (effective_id == 0 || effective_id == rr_petal_id_soul_splitter)
            continue;
        struct rr_petal_data const *data = &RR_PETAL_DATA[effective_id];
        uint8_t count = (effective_id == rr_petal_id_peas) ? 1 : data->count[effective_rarity];
        if (count == 0)
            continue;
        if (effective_id == rr_petal_id_sponge)
        {
            uint8_t is_highest = 1;
            for (uint64_t r = 0; r < slot_count; ++r)
            {
                if (r != outer && slots[r].id == rr_petal_id_sponge &&
                    (slots[r].rarity > slot->rarity || (slots[r].rarity == slot->rarity && r < outer)))
                {
                    is_highest = 0;
                    break;
                }
            }
            if (!is_highest)
                continue;
        }
        if (effective_id == rr_petal_id_shovel)
        {
            if (has_shovel)
                continue;
            has_shovel = 1;
        }
        if (data->id == rr_petal_id_meteor)
            continue;

        if (data->clump_radius == 0.0f)
            rot_count += count;
        else
            rot_count += 1;
    }
    return rot_count;
}

static void
rr_system_petal_reload_foreach_function(EntityIdx id,
                                                     void *simulation)
{
    struct rr_component_player_info *player_info =
        rr_simulation_get_player_info(simulation, id);
    rr_component_player_info_set_camera_fov(
        player_info, RR_BASE_FOV / player_info->client->dev_cheats.fov_percent);
    uint8_t main_alive = (player_info->flower_id != RR_NULL_ENTITY &&
                          rr_simulation_entity_alive(simulation, player_info->flower_id) &&
                          !is_dead_flower(simulation, player_info->flower_id));
    uint8_t sub_alive = (player_info->soul_splitter_active &&
                         player_info->sub_flower_id != RR_NULL_ENTITY &&
                         rr_simulation_entity_alive(simulation, player_info->sub_flower_id) &&
                         !is_dead_flower(simulation, player_info->sub_flower_id));
    if (!main_alive && !sub_alive)
    {
        for (uint8_t clear_i = 0; clear_i < RR_MAX_SLOT_COUNT * 3; ++clear_i)
        {
            struct rr_crown_bonus_slot *clear_slot =
                &player_info->crown_bonus[clear_i];
            if (clear_slot->entity != RR_NULL_ENTITY &&
                rr_simulation_entity_alive(simulation, clear_slot->entity))
                rr_simulation_request_entity_deletion(simulation,
                                                      clear_slot->entity);
            clear_slot->entity = RR_NULL_ENTITY;
            clear_slot->cooldown = 0;
        }
        player_info->rotation_count = 0;
        player_info->sub_rotation_count = 0;
        return;
    }
    player_info->rotation_count = main_alive
        ? calculate_slots_rotation_count(player_info->slots, player_info->slot_count)
        : 0;
    player_info->sub_rotation_count = sub_alive
        ? calculate_slots_rotation_count(player_info->sub_slots, player_info->slot_count)
        : 0;
    if (!player_info->hell_form && main_alive)
    {
        uint8_t has_hell_star = 0;
        uint8_t hell_star_rarity = 0;
        for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
        {
            if (player_info->slots[outer].id == rr_petal_id_hell_star)
            {
                has_hell_star = 1;
                hell_star_rarity = player_info->slots[outer].rarity;
                break;
            }
        }
        if (has_hell_star)
        {
            if (player_info->hell_ticks == 0)
                player_info->hell_ticks =
                    (uint16_t)(375.0f * powf(0.85f,
                        hell_star_rarity - rr_rarity_id_legendary));
            else
            {
                --player_info->hell_ticks;
                if (player_info->hell_ticks == 0)
                    system_hell_transform(simulation, player_info);
            }
        }
        else
            player_info->hell_ticks = 0;
    }
    EntityIdx active_body = main_alive ? player_info->flower_id : player_info->sub_flower_id;
    struct rr_component_physical *flower_physical =
        rr_simulation_get_physical(simulation, active_body);
    if (player_info->crown_wear_cd > 0)
        --player_info->crown_wear_cd;
    if (player_info->modifiers.shovel_ticks > 0)
        --player_info->modifiers.shovel_ticks;
    struct rr_component_health *system_flower_health =
        rr_simulation_get_health(simulation, active_body);
    if (system_flower_health && system_flower_health->phantom_health > 0)
        rr_component_health_set_phantom_health(
            system_flower_health,
            system_flower_health->phantom_health -
                system_flower_health->max_health * 0.005f / 25.0f);
    petal_modifiers(simulation, player_info);
    if (main_alive)
    {
        system_crown_aura(simulation, player_info);
        system_crown_pharaoh_summon(simulation, player_info);
        system_totem_regen(simulation, player_info);
    }
    uint32_t rotation_pos = 0;
    uint8_t has_shovel = 0;

    // Track moon petal hash for orbit center redirection
    player_info->moon_nest = RR_NULL_ENTITY;
    for (uint64_t outer_m = 0; outer_m < player_info->slot_count; ++outer_m)
    {
        struct rr_component_player_info_petal_slot *slot_m =
            &player_info->slots[outer_m];
        if (slot_m->id != rr_petal_id_moon)
            continue;
        for (uint64_t inner_m = 0; inner_m < slot_m->count; ++inner_m)
        {
            struct rr_component_player_info_petal *p_petal_m =
                &slot_m->petals[inner_m];
            if (p_petal_m->entity_hash != RR_NULL_ENTITY &&
                rr_simulation_entity_alive(simulation, p_petal_m->entity_hash) &&
                rr_simulation_has_petal(simulation, p_petal_m->entity_hash))
            {
                player_info->moon_nest = p_petal_m->entity_hash;
                break;
            }
        }
        if (player_info->moon_nest != RR_NULL_ENTITY)
            break;
    }

    if (!main_alive)
    {
        for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
        {
            struct rr_component_player_info_petal_slot *slot =
                &player_info->slots[outer];
            for (uint64_t inner = 0; inner < RR_PLAYER_PETAL_SUB_SLOT_MAX; ++inner)
            {
                if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
                {
                    if (rr_simulation_entity_alive(simulation, slot->petals[inner].entity_hash))
                        rr_simulation_request_entity_deletion(simulation, slot->petals[inner].entity_hash);
                    slot->petals[inner].entity_hash = RR_NULL_ENTITY;
                    slot->petals[inner].cooldown_ticks = 0;
                }
            }
            rr_component_player_info_set_slot_hp(player_info, outer, 0);
            rr_component_player_info_set_slot_cd(player_info, outer, 0);
        }
    }
    else
    {
    for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
    {
        struct rr_component_player_info_petal_slot *slot =
            &player_info->slots[outer];
        if (slot->id == rr_petal_id_soul_splitter)
        {
            for (uint64_t inner = 0; inner < RR_PLAYER_PETAL_SUB_SLOT_MAX; ++inner)
            {
                if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
                {
                    if (rr_simulation_entity_alive(simulation, slot->petals[inner].entity_hash))
                        rr_simulation_request_entity_deletion(simulation, (EntityIdx)slot->petals[inner].entity_hash);
                    slot->petals[inner].entity_hash = RR_NULL_ENTITY;
                    slot->petals[inner].cooldown_ticks = 0;
                }
            }
            rr_component_player_info_set_slot_hp(player_info, outer, 255);
            rr_component_player_info_set_slot_cd(player_info, outer, 0);
            continue;
        }
        uint8_t effective_id = slot->id;
        uint8_t effective_rarity = slot->rarity;
        if (slot->id == rr_petal_id_mimic)
        {
            int64_t left_idx = -1;
            for (int64_t l = (int64_t)outer - 1; l >= 0; --l)
            {
                if (player_info->slots[l].id != 0 && player_info->slots[l].id != rr_petal_id_mimic)
                {
                    left_idx = l;
                    break;
                }
            }
            if (left_idx >= 0)
            {
                effective_id = player_info->slots[left_idx].id;
                uint8_t left_rar = player_info->slots[left_idx].rarity;
                // Capped rarity: min(mimic.rarity, target.rarity)
                effective_rarity = (left_rar > slot->rarity) ? slot->rarity : left_rar;
            }
        }
        struct rr_petal_data const *data = &RR_PETAL_DATA[effective_id];
        float slot_cd = effective_id == rr_petal_id_shovel
                            ? RR_SHOVEL_COOLDOWN[effective_rarity] * 25.0f
                            : (float)data->cooldown;
        uint8_t max_cd = 0;
        uint8_t min_hp = 255;
        slot->count = effective_id == rr_petal_id_peas
                          ? 1
                          : RR_PETAL_DATA[effective_id].count[effective_rarity];
        uint8_t clump_count = data->clump_radius == 0 ? 1 : slot->count;

        // Clean up any extra petals if count decreased
        for (uint64_t extra = slot->count; extra < RR_PLAYER_PETAL_SUB_SLOT_MAX; ++extra)
        {
            if (slot->petals[extra].entity_hash != RR_NULL_ENTITY)
            {
                if (rr_simulation_entity_alive(simulation, slot->petals[extra].entity_hash))
                    rr_simulation_request_entity_deletion(simulation, (EntityIdx)slot->petals[extra].entity_hash);
                slot->petals[extra].entity_hash = RR_NULL_ENTITY;
                slot->petals[extra].cooldown_ticks = 0;
            }
        }

        for (uint64_t inner = 0; inner < slot->count; ++inner)
        {
            if (slot->id == rr_petal_id_sponge)
            {
                uint8_t is_highest = 1;
                for (uint64_t r = 0; r < player_info->slot_count; ++r)
                    if (r != outer && player_info->slots[r].id == rr_petal_id_sponge &&
                        (player_info->slots[r].rarity > slot->rarity ||
                         (player_info->slots[r].rarity == slot->rarity && r < outer)))
                        { is_highest = 0; break; }
                if (!is_highest)
                {
                    if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
                    {
                        if (rr_simulation_entity_alive(
                                simulation, slot->petals[inner].entity_hash))
                            rr_simulation_request_entity_deletion(
                                simulation, (EntityIdx)slot->petals[inner].entity_hash);
                        slot->petals[inner].entity_hash = RR_NULL_ENTITY;
                    }
                    slot->petals[inner].cooldown_ticks = slot_cd;
                    continue;
                }
            }
            if (inner == 0 || data->clump_radius == 0)
                ++rotation_pos; // clump rotpos ++
            struct rr_component_player_info_petal *p_petal =
                &slot->petals[inner];
            if (p_petal->entity_hash != RR_NULL_ENTITY)
            {
                if (!rr_simulation_entity_alive(simulation, p_petal->entity_hash))
                {
                    p_petal->entity_hash = RR_NULL_ENTITY;
                    p_petal->cooldown_ticks = slot_cd;
                }
                else if (rr_simulation_has_petal(simulation, (EntityIdx)p_petal->entity_hash))
                {
                    struct rr_component_petal *cur_p =
                        rr_simulation_get_petal(simulation, (EntityIdx)p_petal->entity_hash);
                    if (cur_p && (cur_p->id != effective_id || cur_p->rarity != effective_rarity))
                    {
                        rr_simulation_request_entity_deletion(simulation, (EntityIdx)p_petal->entity_hash);
                        p_petal->entity_hash = RR_NULL_ENTITY;
                        p_petal->cooldown_ticks = 0;
                    }
                }
            }
            if (p_petal->entity_hash == RR_NULL_ENTITY)
            {
                if (slot->id == rr_petal_id_shovel && has_shovel)
                {
                    p_petal->cooldown_ticks = slot_cd;
                    if (--clump_count == 0)
                        --rotation_pos;
                }
                float cd = rr_fclamp(
                    255.0f * p_petal->cooldown_ticks / slot_cd, 0, 255);
                if (cd > max_cd)
                    max_cd = cd;
                p_petal->cooldown_ticks -= player_info->modifiers.reload_speed;
                if (p_petal->cooldown_ticks <= 0)
                {
                    EntityIdx new_p_id = rr_simulation_alloc_petal(
                        simulation, player_info->arena, flower_physical->x,
                        flower_physical->y, effective_id, effective_rarity,
                        (EntityIdx)player_info->flower_id);
                    p_petal->entity_hash = rr_simulation_get_entity_hash(
                        simulation, new_p_id);
                    struct rr_component_petal *petal =
                        rr_simulation_get_petal(simulation, new_p_id);
                    petal->slot = slot;
                    petal->p_petal = p_petal;
                    if (data->id == rr_petal_id_meteor)
                        system_egg_hatching_logic(simulation, player_info,
                                                  p_petal);
                }
                if (data->id == rr_petal_id_meteor)
                {
                    if (--clump_count == 0)
                        --rotation_pos;
                }
            }
            else
            {
                struct rr_component_health *health = rr_simulation_get_health(
                    simulation, (EntityIdx)p_petal->entity_hash);
                float hp = rr_fclamp(
                    255.0f * health->health / health->max_health, 0, 255);
                if (hp < min_hp)
                    min_hp = hp;
                if (rr_simulation_get_physical(simulation, (EntityIdx)p_petal->entity_hash)
                        ->arena != player_info->arena ||
                    (slot->id == rr_petal_id_shovel && has_shovel))
                {
                    rr_simulation_request_entity_deletion(simulation,
                                                          (EntityIdx)p_petal->entity_hash);
                    continue;
                }
                if (data->id == rr_petal_id_egg ||
                    data->id == rr_petal_id_hornet_egg ||
                    data->id == rr_petal_id_honeybee_egg ||
                    data->id == rr_petal_id_beetle_egg ||
                    data->id == rr_petal_id_ant_egg ||
                    data->id == rr_petal_id_antfire_egg ||
                    data->id == rr_petal_id_spinosaurus_egg ||
                    data->id == rr_petal_id_ice_dragon_egg ||
                    data->id == rr_petal_id_fire_dragon_egg ||
                    data->id == rr_petal_id_lightning_dragon_egg ||
                    data->id == rr_petal_id_earth_dragon_egg ||
                    data->id == rr_petal_id_rainbow_dragon_egg ||
                    data->id == rr_petal_id_mosasaurus_egg ||
                    data->id == rr_petal_id_elasmosaurus_egg ||
                    data->id == rr_petal_id_shonisaurus_egg ||
                    data->id == rr_petal_id_tarbosaurus_egg)
                {
                    system_nest_egg_choosing_logic(simulation, player_info,
                                                   p_petal->entity_hash);
                    if (rr_simulation_has_petal(simulation, p_petal->entity_hash))
                    {
                        if (rr_simulation_get_relations(simulation,
                                p_petal->entity_hash)->nest != RR_NULL_ENTITY)
                            system_nest_egg_movement_logic(simulation,
                                                           p_petal->entity_hash);
                        system_egg_hatching_logic(simulation, player_info, p_petal);
                    }
                }
                else if (data->id == rr_petal_id_stick)
                {
                    if (rr_simulation_has_petal(simulation, p_petal->entity_hash))
                        system_egg_hatching_logic(simulation, player_info, p_petal);
                }
                if (!rr_simulation_has_petal(simulation, p_petal->entity_hash) ||
                    rr_simulation_get_relations(simulation,
                        p_petal->entity_hash)->nest != RR_NULL_ENTITY)
                {
                    if (--clump_count == 0)
                        --rotation_pos;
                    continue;
                }
                system_flower_petal_movement_logic(
                    simulation, p_petal->entity_hash, player_info,
                    rotation_pos - 1, player_info->rotation_count,
                    outer, inner, data, 0);
            }
        }
        if (slot->id == rr_petal_id_shovel)
            has_shovel = 1;
        if (slot->id == rr_petal_id_sponge)
        {
            uint8_t is_highest = 1;
            for (uint64_t r = 0; r < player_info->slot_count; ++r)
                if (r != outer && player_info->slots[r].id == rr_petal_id_sponge &&
                    (player_info->slots[r].rarity > slot->rarity ||
                     (player_info->slots[r].rarity == slot->rarity && r < outer)))
                    { is_highest = 0; break; }
            if (is_highest)
            {
                struct rr_component_health *fh = rr_simulation_get_health(
                    simulation, player_info->flower_id);
                if (fh && fh->sponge_damage_pool > 0.0f)
                {
                    uint16_t enc = rr_sponge_encode_damage(fh->sponge_damage_pool);
                    rr_component_player_info_set_slot_hp(player_info, outer, (uint8_t)(enc >> 8));
                    rr_component_player_info_set_slot_stack(player_info, outer, (uint8_t)(enc & 0xff));
                }
                else
                {
                    rr_component_player_info_set_slot_hp(player_info, outer, 0);
                    rr_component_player_info_set_slot_stack(player_info, outer, 0);
                }
            }
            else
            {
                rr_component_player_info_set_slot_hp(player_info, outer, 0);
                rr_component_player_info_set_slot_stack(player_info, outer, 0);
            }
        }
        else
            rr_component_player_info_set_slot_hp(player_info, outer, min_hp);
        rr_component_player_info_set_slot_cd(player_info, outer, max_cd);
    }
    }
    if (player_info->flower_id != RR_NULL_ENTITY)
    {
        struct rr_component_health *h = rr_simulation_get_health(simulation, player_info->flower_id);
        if (!h->cotton_active)
        {
            h->cotton_absorb_pool = 0;
            h->cotton_has_spawned = 0;
        }
    }
    player_info->rotation_count = rotation_pos;

    // Simulate sub_slots around sub_flower_id (Soul Splitter Part 2)
    if (!sub_alive)
    {
        for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
        {
            struct rr_component_player_info_petal_slot *slot =
                &player_info->sub_slots[outer];
            for (uint64_t inner = 0; inner < RR_PLAYER_PETAL_SUB_SLOT_MAX; ++inner)
            {
                if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
                {
                    if (rr_simulation_entity_alive(simulation, slot->petals[inner].entity_hash))
                        rr_simulation_request_entity_deletion(simulation, (EntityIdx)slot->petals[inner].entity_hash);
                    slot->petals[inner].entity_hash = RR_NULL_ENTITY;
                    slot->petals[inner].cooldown_ticks = 0;
                }
            }
            rr_component_player_info_set_slot_hp(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
            rr_component_player_info_set_slot_cd(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
        }
        player_info->sub_rotation_count = 0;
    }
    else
    {
        struct rr_component_physical *sub_phys =
            rr_simulation_get_physical(simulation, (EntityIdx)player_info->sub_flower_id);
        uint32_t sub_rotation_pos = 0;
        for (uint64_t outer = 0; outer < player_info->slot_count; ++outer)
        {
            struct rr_component_player_info_petal_slot *slot =
                &player_info->sub_slots[outer];
            if (slot->id == 0 || slot->id == rr_petal_id_soul_splitter)
            {
                for (uint64_t inner = 0; inner < RR_PLAYER_PETAL_SUB_SLOT_MAX; ++inner)
                {
                    if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
                    {
                        if (rr_simulation_entity_alive(simulation, slot->petals[inner].entity_hash))
                            rr_simulation_request_entity_deletion(simulation, (EntityIdx)slot->petals[inner].entity_hash);
                        slot->petals[inner].entity_hash = RR_NULL_ENTITY;
                        slot->petals[inner].cooldown_ticks = 0;
                    }
                }
                rr_component_player_info_set_slot_hp(player_info, outer + RR_MAX_SLOT_COUNT * 2, slot->id == 0 ? 0 : 255);
                rr_component_player_info_set_slot_cd(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
                continue;
            }
            uint8_t effective_id = slot->id;
            uint8_t effective_rarity = slot->rarity;
            if (slot->id == rr_petal_id_mimic)
            {
                int64_t left_idx = -1;
                for (int64_t l = (int64_t)outer - 1; l >= 0; --l)
                {
                    if (player_info->sub_slots[l].id != 0 && player_info->sub_slots[l].id != rr_petal_id_mimic)
                    {
                        left_idx = l;
                        break;
                    }
                }
                if (left_idx >= 0)
                {
                    effective_id = player_info->sub_slots[left_idx].id;
                    uint8_t left_rar = player_info->sub_slots[left_idx].rarity;
                    effective_rarity = (left_rar > slot->rarity) ? slot->rarity : left_rar;
                }
            }
            struct rr_petal_data const *data = &RR_PETAL_DATA[effective_id];
            slot->count = effective_id == rr_petal_id_peas ? 1 : data->count[effective_rarity];
            float slot_cd = effective_id == rr_petal_id_shovel
                                ? RR_SHOVEL_COOLDOWN[effective_rarity] * 25.0f
                                : (float)data->cooldown;
            uint8_t max_cd = 0;
            uint8_t min_hp = 255;

            // Clean up extra petals if count decreased
            for (uint64_t extra = slot->count; extra < RR_PLAYER_PETAL_SUB_SLOT_MAX; ++extra)
            {
                if (slot->petals[extra].entity_hash != RR_NULL_ENTITY)
                {
                    if (rr_simulation_entity_alive(simulation, slot->petals[extra].entity_hash))
                        rr_simulation_request_entity_deletion(simulation, (EntityIdx)slot->petals[extra].entity_hash);
                    slot->petals[extra].entity_hash = RR_NULL_ENTITY;
                    slot->petals[extra].cooldown_ticks = 0;
                }
            }

            for (uint64_t inner = 0; inner < slot->count; ++inner)
            {
                if (inner == 0 || data->clump_radius == 0)
                    ++sub_rotation_pos;
                struct rr_component_player_info_petal *p_petal =
                    &slot->petals[inner];
                if (p_petal->entity_hash != RR_NULL_ENTITY)
                {
                    if (!rr_simulation_entity_alive(simulation, p_petal->entity_hash))
                    {
                        p_petal->entity_hash = RR_NULL_ENTITY;
                        p_petal->cooldown_ticks = slot_cd;
                    }
                    else if (rr_simulation_has_petal(simulation, (EntityIdx)p_petal->entity_hash))
                    {
                        struct rr_component_petal *cur_p =
                            rr_simulation_get_petal(simulation, (EntityIdx)p_petal->entity_hash);
                        if (cur_p && (cur_p->id != effective_id || cur_p->rarity != effective_rarity))
                        {
                            rr_simulation_request_entity_deletion(simulation, (EntityIdx)p_petal->entity_hash);
                            p_petal->entity_hash = RR_NULL_ENTITY;
                            p_petal->cooldown_ticks = 0;
                        }
                    }
                }
                if (p_petal->entity_hash == RR_NULL_ENTITY)
                {
                    float cd = rr_fclamp(
                        255.0f * p_petal->cooldown_ticks / slot_cd, 0, 255);
                    if (cd > max_cd)
                        max_cd = cd;
                    p_petal->cooldown_ticks -= player_info->modifiers.reload_speed;
                    if (p_petal->cooldown_ticks <= 0)
                    {
                        EntityIdx new_p_id = rr_simulation_alloc_petal(
                            simulation, player_info->arena, sub_phys->x,
                            sub_phys->y, effective_id, effective_rarity,
                            (EntityIdx)player_info->sub_flower_id);
                        p_petal->entity_hash = rr_simulation_get_entity_hash(
                            simulation, new_p_id);
                        struct rr_component_petal *petal =
                            rr_simulation_get_petal(simulation, new_p_id);
                        petal->slot = slot;
                        petal->p_petal = p_petal;
                    }
                }
                else
                {
                    if (rr_simulation_has_health(simulation, (EntityIdx)p_petal->entity_hash))
                    {
                        struct rr_component_health *health = rr_simulation_get_health(
                            simulation, (EntityIdx)p_petal->entity_hash);
                        float hp = rr_fclamp(
                            255.0f * health->health / health->max_health, 0, 255);
                        if (hp < min_hp)
                            min_hp = hp;
                    }
                    system_flower_petal_movement_logic(
                        simulation, p_petal->entity_hash, player_info,
                        sub_rotation_pos - 1, player_info->sub_rotation_count,
                        outer, inner, data, 1);
                }
            }
            if (slot->id == rr_petal_id_sponge)
            {
                uint8_t is_highest = 1;
                for (uint64_t r = 0; r < player_info->slot_count; ++r)
                    if (r != outer && player_info->sub_slots[r].id == rr_petal_id_sponge &&
                        (player_info->sub_slots[r].rarity > slot->rarity ||
                         (player_info->sub_slots[r].rarity == slot->rarity && r < outer)))
                        { is_highest = 0; break; }
                if (is_highest)
                {
                    struct rr_component_health *fh = rr_simulation_get_health(
                        simulation, player_info->sub_flower_id);
                    if (fh && fh->sponge_damage_pool > 0.0f)
                    {
                        uint16_t enc = rr_sponge_encode_damage(fh->sponge_damage_pool);
                        rr_component_player_info_set_slot_hp(player_info, outer + RR_MAX_SLOT_COUNT * 2, (uint8_t)(enc >> 8));
                        rr_component_player_info_set_slot_stack(player_info, outer + RR_MAX_SLOT_COUNT * 2, (uint8_t)(enc & 0xff));
                    }
                    else
                    {
                        rr_component_player_info_set_slot_hp(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
                        rr_component_player_info_set_slot_stack(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
                    }
                }
                else
                {
                    rr_component_player_info_set_slot_hp(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
                    rr_component_player_info_set_slot_stack(player_info, outer + RR_MAX_SLOT_COUNT * 2, 0);
                }
            }
            else
                rr_component_player_info_set_slot_hp(player_info, outer + RR_MAX_SLOT_COUNT * 2, min_hp);
            rr_component_player_info_set_slot_cd(player_info, outer + RR_MAX_SLOT_COUNT * 2, max_cd);
        }
        player_info->sub_rotation_count = sub_rotation_pos;
    }
}

static void system_petal_misc_logic(EntityIdx id, void *_simulation)
{
    struct rr_simulation *simulation = _simulation;
    struct rr_component_petal *petal = rr_simulation_get_petal(simulation, id);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, id);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, id);
    if (!rr_simulation_entity_alive(simulation, relations->owner) ||
        is_dead_flower(simulation, relations->owner))
    {
        rr_simulation_request_entity_deletion(simulation, id);
        return;
    }
    if (petal->detached == 0) // it's mob owned if this is true
    {
        if (petal->id == rr_petal_id_uranium)
            uranium_petal_system(simulation, petal);
        if (!rr_simulation_has_mob(simulation, relations->owner))
            return;
        if (--petal->effect_delay == 0)
            rr_simulation_request_entity_deletion(simulation, id);
        // check if owner is a mob
        return; // no logic yet
    }
    else
    {
        if (petal->id == rr_petal_id_shell)
        {
            rr_component_physical_set_angle(
                physical, physical->angle + 0.12f * (float)petal->spin_ccw);
            rr_vector_from_polar(&physical->acceleration, 15.0f,
                                 physical->bearing_angle);
        }
        else if (petal->id == rr_petal_id_missle)
        {
            rr_component_physical_set_angle(
                physical, physical->bearing_angle - 1.009204f);
            rr_vector_from_polar(&physical->acceleration, 15.0f,
                                 physical->bearing_angle);
        }
        else if (petal->id == rr_petal_id_peas)
            rr_vector_from_polar(&physical->acceleration, 7.5f,
                                 physical->angle);
        else if (petal->id == rr_petal_id_seed)
        {
            if (!rr_simulation_entity_alive(simulation, petal->bind_target) ||
                !is_dead_flower(simulation, petal->bind_target))
            {
                rr_simulation_request_entity_deletion(simulation, id);
                return;
            }
            struct rr_component_physical *target_physical =
                rr_simulation_get_physical(simulation, petal->bind_target);
            struct rr_vector delta = {target_physical->x - physical->x,
                                      target_physical->y - physical->y};
            rr_vector_add(&delta, &petal->bind_pos);
            rr_vector_scale(&delta, 0.4);
            rr_vector_add(&physical->acceleration, &delta);
            struct rr_component_relations *target_relations =
                rr_simulation_get_relations(simulation, petal->bind_target);
            struct rr_component_player_info *target_player_info =
                rr_simulation_get_player_info(simulation,
                                              target_relations->owner);
            rr_component_player_info_set_spectate_target(
                target_player_info, petal->bind_target);
            target_player_info->spectate_ticks = 62;
            target_player_info->spectating_single_target = 0;
        }
        else if (petal->id == rr_petal_id_meat)
            meat_petal_system(simulation, petal);
        if (--petal->effect_delay <= 0)
        {
            rr_simulation_request_entity_deletion(simulation, id);
            if (petal->id == rr_petal_id_seed)
            {
                struct rr_component_flower *target_flower =
                    rr_simulation_get_flower(simulation, petal->bind_target);
                rr_component_flower_set_dead(target_flower, simulation, 0);
            }
            else if (petal->id == rr_petal_id_nest)
            {
                struct rr_component_relations *flower_relations =
                    rr_simulation_get_relations(simulation, relations->owner);
                if (flower_relations->nest != RR_NULL_ENTITY &&
                    rr_simulation_entity_alive(simulation, flower_relations->nest))
                {
                    struct rr_component_nest *old_nest =
                        rr_simulation_get_nest(simulation, flower_relations->nest);
                    if (old_nest->rarity < petal->rarity)
                        rr_simulation_request_entity_deletion(
                            simulation, flower_relations->nest);
                    else
                        return;
                }
                EntityIdx nest_id = rr_simulation_alloc_entity(simulation);
                petal->p_petal->entity_hash = flower_relations->nest =
                    rr_simulation_get_entity_hash(simulation, nest_id);
                struct rr_component_nest *nest =
                    rr_simulation_add_nest(simulation, nest_id);
                nest->rarity = petal->rarity;
                struct rr_component_physical *nest_physical =
                    rr_simulation_add_physical(simulation, nest_id);
                rr_component_physical_set_x(nest_physical, physical->x);
                rr_component_physical_set_y(nest_physical, physical->y);
                rr_component_physical_set_radius(nest_physical, 250);
                rr_component_physical_set_angle(nest_physical, rr_frand() * 2 * M_PI);
                nest_physical->friction = 0.75;
                nest_physical->arena = physical->arena;
                struct rr_component_relations *nest_relations =
                    rr_simulation_add_relations(simulation, nest_id);
                rr_component_relations_set_team(nest_relations, relations->team);
                rr_component_relations_set_owner(nest_relations, relations->owner);
                rr_component_relations_update_root_owner(simulation, nest_relations);
                struct rr_component_health *nest_health =
                    rr_simulation_add_health(simulation, nest_id);
                uint8_t stats_rarity = nest->rarity > 0 ? nest->rarity - 1 : 0;
                rr_component_health_set_max_health(
                    nest_health, 150 * RR_MOB_RARITY_SCALING[stats_rarity].health);
                rr_component_health_set_health(nest_health, nest_health->max_health);
                nest_health->damage = 0;
                nest_health->damage_reduction =
                    5 * RR_MOB_RARITY_SCALING[stats_rarity].damage;
            }
        }
    }
}

static void system_staff_apply(EntityIdx id, void *_simulation)
{
    struct rr_simulation *simulation = _simulation;
    if (!rr_simulation_has_mob(simulation, id))
        return;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, id);
    if (!mob->player_spawned)
        return;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, id);
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, id);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, id);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, id);
    if (!rr_simulation_has_player_info(simulation,
                                       (EntityIdx)relations->root_owner))
    {
        float base = RR_MOB_DATA[mob->id].damage *
                     RR_MOB_RARITY_SCALING[mob->rarity].damage;
        health->damage = base;
        physical->acceleration_scale = 1;
        return;
    }
    struct rr_component_player_info *player_info =
        rr_simulation_get_player_info(simulation, relations->root_owner);
    float staff_damage_mult = player_info->modifiers.staff_damage_mult;
    float staff_speed_mult = player_info->modifiers.staff_speed_mult;
    float base_damage = RR_MOB_DATA[mob->id].damage *
                        RR_MOB_RARITY_SCALING[mob->rarity].damage;
    health->damage = base_damage * staff_damage_mult;
    physical->acceleration_scale = staff_speed_mult;
    if (player_info->input & 2 && staff_damage_mult > 1)
        ai->ai_state = rr_ai_state_returning_to_owner;
}

static void system_nest_logic(EntityIdx id, void *_simulation)
{
    struct rr_simulation *simulation = _simulation;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, id);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, id);
    struct rr_component_nest *nest = rr_simulation_get_nest(simulation, id);
    nest->global_rotation += 0.1;
    nest->rotation_count = nest->rotation_pos;
    nest->rotation_pos = 0;
    if (!rr_simulation_entity_alive(simulation, relations->owner) ||
        is_dead_flower(simulation, relations->owner))
        rr_simulation_request_entity_deletion(simulation, id);
    else
    {
        struct rr_component_physical *flower_physical =
            rr_simulation_get_physical(simulation, relations->owner);
        struct rr_vector delta = {physical->x - flower_physical->x,
                                  physical->y - flower_physical->y};
        if (rr_vector_magnitude_cmp(&delta, 5000) == 1)
            rr_simulation_request_entity_deletion(simulation, id);
    }
}

void rr_system_petal_behavior_tick(struct rr_simulation *simulation)
{
    rr_simulation_for_each_player_info(simulation, simulation,
                                       rr_system_petal_reload_foreach_function);
    rr_simulation_for_each_ai(simulation, simulation,
                              system_staff_apply);
    rr_simulation_for_each_petal(simulation, simulation,
                                 system_petal_misc_logic);
    rr_simulation_for_each_nest(simulation, simulation,
                                system_nest_logic);
}
