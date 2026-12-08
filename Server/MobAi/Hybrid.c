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

#include <Server/MobAi/Ai.h>

#include <math.h>

#include <Server/EntityAllocation.h>
#include <Server/Simulation.h>

void tick_ai_default(EntityIdx entity, struct rr_simulation *simulation,
                     float speed)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (ai->ai_type == rr_ai_type_none)
        return;
    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = 25;
    }

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        // struct rr_vector prediction = predict(delta, physical2->velocity, 4);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(
            physical, rr_angle_lerp(physical->angle, target_angle, 0.4));

        rr_vector_from_polar(&accel, speed, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        ai->ticks_until_next_action = 2;
        break;
    }
    default:
        break;
    }
}

void tick_ai_beetle_king(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (ai->ai_type == rr_ai_type_none)
        return;

    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = 25;
    }

    if (ai->ai_state == rr_ai_state_attacking)
    {
        struct rr_component_mob *mob =
            rr_simulation_get_mob(simulation, entity);

        // Chi summon o rarity celestial (10) / supernova (11): moi dot 4
        // con Beetle Mummy, spawn tung con 1 cach nhau 20 tick, dung yen
        // khi dang summon, nghi 500 tick (20s) giua cac dot.
        if (mob->rarity >= rr_rarity_id_hyper)
        {
            if (mob->spawned_children == 0 && ai->ticks_until_next_action == 0)
            {
                mob->spawned_children = 4;
                ai->ticks_until_next_action = 1;
            }
            if (mob->spawned_children > 0)
            {
                if (ai->ticks_until_next_action == 0)
                {
                    uint8_t mummy_rarity =
                        mob->rarity >= rr_rarity_id_omega
                            ? rr_rarity_id_hyper
                            : rr_rarity_id_ancient;
                    float angle =
                        (4 - mob->spawned_children) * (float)M_PI / 2.0f;
                    struct rr_component_relations *relations =
                        rr_simulation_get_relations(simulation, entity);
                    EntityIdx spawned = rr_simulation_alloc_mob(
                        simulation, physical->arena,
                        physical->x + (physical->radius + 20.0f) * cosf(angle),
                        physical->y + (physical->radius + 20.0f) * sinf(angle),
                        rr_mob_id_beetle_mummy, mummy_rarity, relations->team);
                    struct rr_component_mob *spawned_mob =
                        rr_simulation_get_mob(simulation, spawned);
                    spawned_mob->no_drop = mob->no_drop;
                    spawned_mob->despawn_in_ticks = 20 * 25;
                    if (mob->player_spawned)
                    {
                        rr_component_mob_set_player_spawned(spawned_mob, 1);
                        struct rr_component_relations *relations1 =
                            rr_simulation_get_relations(simulation, spawned);
                        EntityHash owner = rr_simulation_get_entity_hash(
                            simulation, relations->owner);
                        rr_component_relations_set_owner(relations1, owner);
                        rr_component_relations_update_root_owner(simulation,
                                                                 relations1);
                    }
                    --mob->spawned_children;
                    ai->ticks_until_next_action =
                        mob->spawned_children == 0 ? 500 : 20;
                }
                return;
            }
        }

        struct rr_vector accel;
        struct rr_component_physical *target =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {target->x, target->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(
            physical, rr_angle_lerp(physical->angle, target_angle, 0.4));

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        return;
    }
    if (ai->ai_state == rr_ai_state_idle)
        tick_idle(entity, simulation);
}

void tick_ai_square(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (ai->ai_type == rr_ai_type_none)
        return;
    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = rand() % 33 + 25;
            ai->ai_state = rr_ai_state_idle_moving;
            physical->bearing_angle = rr_frand() * M_PI * 2;
        }
        break;
    case rr_ai_state_idle_moving:
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 12 + rr_frand() * 37;
            ai->ai_state = rr_ai_state_idle;
        }
        {
            struct rr_vector accel;
            rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 0.15,
                                 physical->bearing_angle);
            rr_vector_add(&physical->acceleration, &accel);
        }
        break;
    default:
        break;
    }
    rr_component_physical_set_angle(physical, physical->angle + 0.03f);
}

void tick_ai_florr_bee(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = 25;
    }
    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 100;
            ai->ai_state = rr_ai_state_idle_moving;
            physical->bearing_angle = rr_frand() * M_PI * 2;
        }
        tick_idle_move_sinusoid(entity, simulation, RR_PLAYER_SPEED * 0.7);
        break;
    case rr_ai_state_idle_moving:
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = rand() % 50 + 50;
            ai->ai_state = rr_ai_state_idle;
        }
        tick_idle_move_sinusoid(entity, simulation, RR_PLAYER_SPEED * 0.9);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);
        struct rr_vector delta = {physical2->x - physical->x,
                                  physical2->y - physical->y};
        physical->bearing_angle = rr_vector_theta(&delta);
        tick_idle_move_sinusoid(entity, simulation, RR_PLAYER_SPEED * 1.3);
        break;
    }
    default:
        break;
    }
}

void tick_ai_triceratops(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_waiting_to_attack;
        ai->ticks_until_next_action = 18;
    }

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_waiting_to_attack:
    {
        if (ai->ticks_until_next_action == 0)
        {
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = rand() % 25 + 63;
            break;
        }

        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        struct rr_vector prediction =
            predict(delta, physical2->velocity, ai->has_prediction * 15);
        rr_component_physical_set_angle(physical, rr_vector_theta(&prediction));
        break;
    }
    case rr_ai_state_attacking:
    {
        if (ai->ticks_until_next_action == 0)
        {
            ai->ai_state = rr_ai_state_waiting_to_attack;
            ai->ticks_until_next_action = rand() % 12 + 12;
            break;
        }

        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        struct rr_vector prediction =
            predict(delta, physical2->velocity, ai->has_prediction * 15);
        float target_angle = rr_vector_theta(&prediction);

        rr_component_physical_set_angle(
            physical, rr_angle_lerp(physical->angle, target_angle, 0.25));

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 1.3, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        break;
    }
    default:
        break;
    }
}

void tick_ai_trex(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = 300;
    }

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        // struct rr_vector prediction = predict(delta, physical2->velocity, 4);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(
            physical, rr_angle_lerp(physical->angle, target_angle, 0.4));

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 1.05, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        if (ai->ticks_until_next_action == 0)
        {
            struct rr_component_mob *mob =
                rr_simulation_get_mob(simulation, entity);
            if (mob->rarity >= rr_rarity_id_hyper &&
                mob->spawned_children < 3)
                ai->ai_state = rr_ai_state_exotic_special;
            ai->ticks_until_next_action = 15;
        }
        break;
    }
    case rr_ai_state_exotic_special:
    {
        if (ai->ticks_until_next_action == 0)
        {
            struct rr_component_mob *mob =
                rr_simulation_get_mob(simulation, entity);
            struct rr_component_relations *relations =
                rr_simulation_get_relations(simulation, entity);
            float angle = rr_frand() * M_PI + M_PI / 2;
            uint8_t to_spawn = 3 - mob->spawned_children;
            if (to_spawn > 2) to_spawn = 2;
            EntityIdx entity1 = rr_simulation_alloc_mob(
                simulation, physical->arena,
                physical->x + physical->radius * cosf(angle),
                physical->y + physical->radius * sinf(angle), rr_mob_id_trex,
                mob->rarity - 2, relations->team);
            struct rr_component_mob *mob1 =
                rr_simulation_get_mob(simulation, entity1);
            mob1->no_drop = mob->no_drop;
            if (mob->player_spawned)
            {
                rr_component_mob_set_player_spawned(mob1, 1);
                struct rr_component_relations *relations1 =
                    rr_simulation_get_relations(simulation, entity1);
                EntityHash owner =
                    rr_simulation_get_entity_hash(simulation, relations->owner);
                rr_component_relations_set_owner(relations1, owner);
                rr_component_relations_update_root_owner(simulation, relations1);
            }
            ++mob->spawned_children;
            if (to_spawn > 1)
            {
                EntityIdx entity2 = rr_simulation_alloc_mob(
                    simulation, physical->arena,
                    physical->x + physical->radius * cosf(2 * M_PI - angle),
                    physical->y + physical->radius * sinf(2 * M_PI - angle),
                    rr_mob_id_trex, mob->rarity - 2, relations->team);
                struct rr_component_mob *mob2 =
                    rr_simulation_get_mob(simulation, entity2);
                mob2->no_drop = mob->no_drop;
                if (mob->player_spawned)
                {
                    rr_component_mob_set_player_spawned(mob2, 1);
                    struct rr_component_relations *relations2 =
                        rr_simulation_get_relations(simulation, entity2);
                    EntityHash owner =
                        rr_simulation_get_entity_hash(simulation, relations->owner);
                    rr_component_relations_set_owner(relations2, owner);
                    rr_component_relations_update_root_owner(simulation, relations2);
                }
                ++mob->spawned_children;
            }
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = 300;
        }
        break;
    }
    default:
        break;
    }
}

void tick_ai_tarbosaurus(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = 300;
    }

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(
            physical, rr_angle_lerp(physical->angle, target_angle, 0.44f));

        // 10% faster than T-Rex (1.05 * 1.10 = 1.155)
        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 1.155f, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        if (ai->ticks_until_next_action == 0)
        {
            struct rr_component_mob *mob =
                rr_simulation_get_mob(simulation, entity);
            if (mob->rarity >= rr_rarity_id_hyper &&
                mob->spawned_children < 3)
                ai->ai_state = rr_ai_state_exotic_special;
            ai->ticks_until_next_action = 15;
        }
        break;
    }
    case rr_ai_state_exotic_special:
    {
        if (ai->ticks_until_next_action == 0)
        {
            struct rr_component_mob *mob =
                rr_simulation_get_mob(simulation, entity);
            struct rr_component_relations *relations =
                rr_simulation_get_relations(simulation, entity);
            float angle = rr_frand() * M_PI + M_PI / 2;
            uint8_t to_spawn = 3 - mob->spawned_children;
            if (to_spawn > 2) to_spawn = 2;
            EntityIdx entity1 = rr_simulation_alloc_mob(
                simulation, physical->arena,
                physical->x + physical->radius * cosf(angle),
                physical->y + physical->radius * sinf(angle), rr_mob_id_tarbosaurus,
                mob->rarity - 2, relations->team);
            struct rr_component_mob *mob1 =
                rr_simulation_get_mob(simulation, entity1);
            mob1->no_drop = mob->no_drop;
            if (mob->player_spawned)
            {
                rr_component_mob_set_player_spawned(mob1, 1);
                struct rr_component_relations *relations1 =
                    rr_simulation_get_relations(simulation, entity1);
                EntityHash owner =
                    rr_simulation_get_entity_hash(simulation, relations->owner);
                rr_component_relations_set_owner(relations1, owner);
                rr_component_relations_update_root_owner(simulation, relations1);
            }
            ++mob->spawned_children;
            if (to_spawn > 1)
            {
                EntityIdx entity2 = rr_simulation_alloc_mob(
                    simulation, physical->arena,
                    physical->x + physical->radius * cosf(2 * M_PI - angle),
                    physical->y + physical->radius * sinf(2 * M_PI - angle),
                    rr_mob_id_tarbosaurus, mob->rarity - 2, relations->team);
                struct rr_component_mob *mob2 =
                    rr_simulation_get_mob(simulation, entity2);
                mob2->no_drop = mob->no_drop;
                if (mob->player_spawned)
                {
                    rr_component_mob_set_player_spawned(mob2, 1);
                    struct rr_component_relations *relations2 =
                        rr_simulation_get_relations(simulation, entity2);
                    EntityHash owner =
                        rr_simulation_get_entity_hash(simulation, relations->owner);
                    rr_component_relations_set_owner(relations2, owner);
                    rr_component_relations_update_root_owner(simulation, relations2);
                }
                ++mob->spawned_children;
            }
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = 300;
        }
        break;
    }
    default:
        break;
    }
}

void tick_ai_pteranodon(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    if (should_aggro(simulation, ai))
        ai->ai_state = rr_ai_state_attacking;

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;
    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        struct rr_vector prediction =
            predict(delta, physical2->velocity,
                    (ai->has_prediction ||
                     rr_simulation_get_mob(simulation, entity)->rarity >=
                         rr_rarity_id_ancient) *
                        20); // make this less op
        rr_component_physical_set_angle(physical, rr_vector_theta(&prediction));
        if (rr_vector_magnitude_cmp(&delta, 500) == 1)
        {
            struct rr_vector accel;
            rr_vector_from_polar(&accel, RR_PLAYER_SPEED, physical->angle);
            rr_vector_add(&physical->acceleration, &accel);
        }
        if (ai->ticks_until_next_action == 0)
        {
            if (rr_simulation_get_mob(simulation, entity)->rarity >=
                    rr_rarity_id_ancient &&
                rr_frand() < 0.2)
            {
                ai->ai_state = rr_ai_state_exotic_special;
                ai->ticks_until_next_action = 75;
                break;
            }
            ai->ticks_until_next_action = 50;

            struct rr_component_mob *mob =
                rr_simulation_get_mob(simulation, entity);
            // spawn a shell
            EntityIdx petal_id = rr_simulation_alloc_petal(
                simulation, physical->arena, physical->x, physical->y,
                rr_petal_id_shell, mob->rarity, mob->parent_id);
            struct rr_component_physical *physical2 =
                rr_simulation_get_physical(simulation, petal_id);
            struct rr_component_health *health =
                rr_simulation_get_health(simulation, petal_id);
            rr_component_physical_set_angle(physical2, physical->angle);
            rr_component_physical_set_radius(
                physical2, 10 * RR_MOB_RARITY_SCALING[mob->rarity].radius);
            physical2->friction = 0.45f;
            physical2->mass = 5.0f;
            physical2->knockback_scale = 2.5f * (mob->rarity + 1);
            physical2->bearing_angle = physical->angle;
            rr_vector_from_polar(&physical2->velocity, 100, physical->angle);
            rr_component_petal_set_detached(
                rr_simulation_get_petal(simulation, petal_id), 1);
            rr_component_health_set_max_health(
                health, 5 * RR_MOB_RARITY_SCALING[mob->rarity].health);
            rr_component_health_set_health(health, health->max_health);
            health->damage = 10 * RR_MOB_RARITY_SCALING[mob->rarity].damage;
            rr_simulation_get_petal(simulation, petal_id)->effect_delay = 50;
            struct rr_vector recoil;
            rr_vector_from_polar(&recoil, -5,
                                 physical->angle); // recoil
            rr_vector_add(&physical->acceleration, &recoil);
        }
        break;
    }
    case rr_ai_state_exotic_special:
    {
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        struct rr_vector prediction =
            predict(delta, physical2->velocity,
                    ai->has_prediction * 20); // make this less op
        rr_component_physical_set_angle(physical, rr_vector_theta(&prediction));
        if (ai->ticks_until_next_action < 50)
        {
            struct rr_vector accel;
            rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 2, physical->angle);
            rr_vector_add(&physical->acceleration, &accel);
        }
        if (ai->ticks_until_next_action == 0)
        {
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = 50;
        }
        break;
    }
    default:
        break;
    }
}

void tick_ai_pachycephalosaurus(EntityIdx entity,
                                struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (should_aggro(simulation, ai))
        ai->ai_state = rr_ai_state_attacking;

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        // struct rr_vector prediction = predict(delta, physical2->velocity, 4);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(physical, target_angle);

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        ai->ticks_until_next_action = 25;
        if (rr_vector_magnitude_cmp(&delta, 350) == -1)
            ai->ai_state = rr_ai_state_charging;
        break;
    }
    case rr_ai_state_charging:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 1.8, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 25;
            ai->ai_state = rr_ai_state_attacking;
        }
        break;
    }
    default:
        break;
    }
}

void tick_ai_ornithomimus(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = -1;
    }

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        if (rr_simulation_get_mob(simulation, entity)->rarity >=
                rr_rarity_id_ancient ||
            rr_simulation_has_petal(simulation, ai->target_entity) ||
            ai->ai_type == rr_ai_type_aggro)
            physical->bearing_angle = rr_vector_theta(&delta);
        else
            physical->bearing_angle = rr_vector_theta(&delta) + M_PI;

        tick_idle_move_sinusoid(entity, simulation, RR_PLAYER_SPEED);
        break;
    }
    default:
        break;
    }
}

void tick_ai_ankylosaurus(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->ticks_until_next_action = 10;
    }
    physical->knockback_scale = 1;

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;

    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        // struct rr_vector prediction = predict(delta, physical2->velocity, 4);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(physical, target_angle);

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 1.1, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        ai->ticks_until_next_action = 10;
        if (rr_vector_magnitude_cmp(&delta, 100 + physical->radius) == -1)
        {
            ai->ai_state = (rr_simulation_get_mob(simulation, entity)->rarity >=
                                rr_rarity_id_ancient &&
                            rr_frand() < 0.2)
                               ? rr_ai_state_exotic_special
                               : rr_ai_state_charging;
            ai->ticks_until_next_action = 25;
        }
        break;
    }
    case rr_ai_state_charging:
    {
        physical->knockback_scale = 25;
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(physical, target_angle);

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 1.8, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 10;
            ai->ai_state = rr_ai_state_attacking;
        }
        break;
    }
    case rr_ai_state_exotic_special:
    {
        physical->knockback_scale = 125;
        struct rr_vector accel;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        float target_angle = rr_vector_theta(&delta);

        rr_component_physical_set_angle(physical, target_angle + M_PI);

        rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 3.0, physical->angle);
        rr_vector_add(&physical->acceleration, &accel);
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 10;
            ai->ai_state = rr_ai_state_attacking;
        }
        break;
    }
    default:
        break;
    }
}

void tick_ai_meteor(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        physical->bearing_angle = rr_frand() * M_PI * 2;
        ai->ai_state = rr_ai_state_idle_moving;
        break;
    case rr_ai_state_idle_moving:
        ai->ticks_until_next_action = 10;
        struct rr_vector normal = {physical->wall_collision.x,
                                   physical->wall_collision.y};
        if (rr_vector_get_magnitude(&normal) != 0)
        {
            float angle = rr_vector_theta(&normal);
            physical->bearing_angle =
                (2 * angle - (M_PI + physical->bearing_angle));
        }

        rr_vector_from_polar(&physical->acceleration, RR_PLAYER_SPEED * 0.15,
                             physical->bearing_angle);
        rr_component_physical_set_angle(physical, physical->angle + 0.1);
        break;
    default:
        break;
    }
}

void tick_ai_quetzalcoaltus(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    if (should_aggro(simulation, ai))
        ai->ai_state = rr_ai_state_attacking;
    physical->knockback_scale = 1;

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;
    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        physical->knockback_scale = 10;
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        rr_component_physical_set_angle(physical, rr_vector_theta(&delta));
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 20;

            rr_vector_from_polar(&delta, RR_PLAYER_SPEED * 18, physical->angle);
            rr_vector_add(&physical->acceleration, &delta);
        }
        break;
    }
    default:
        break;
    }
}

static void hornet_fire_missile(struct rr_simulation *simulation,
                                EntityIdx entity, float angle, float speed,
                                uint8_t origin)
{
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    EntityIdx petal_id = rr_simulation_alloc_petal(
        simulation, physical->arena, physical->x, physical->y,
        rr_petal_id_missle, mob->rarity, mob->parent_id);
    if (petal_id == RR_NULL_ENTITY)
        return;
    struct rr_component_physical *physical2 =
        rr_simulation_get_physical(simulation, petal_id);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, petal_id);
    struct rr_component_petal *petal =
        rr_simulation_get_petal(simulation, petal_id);
    rr_component_physical_set_angle(physical2, angle);
    float size = origin == rr_mob_id_hornet ? 0.56f : 0.8f;
    rr_component_physical_set_radius(
        physical2, 13 * RR_MOB_RARITY_SCALING[mob->rarity].radius * size);
    physical2->friction = 0.5f;
    physical2->mass = 5.0f;
    physical2->knockback_scale = 2.5f * (mob->rarity + 1);
    physical2->bearing_angle = angle;
    rr_vector_from_polar(&physical2->velocity, speed, angle);
    rr_component_petal_set_detached(petal, 1);
    rr_component_petal_set_origin(petal, origin);
    rr_component_health_set_max_health(
        health, 5 * RR_MOB_RARITY_SCALING[mob->rarity].health);
    rr_component_health_set_health(health, health->max_health);
    health->damage = RR_PETAL_DATA[rr_petal_id_missle].damage *
                     RR_MOB_RARITY_SCALING[mob->rarity].damage;
    petal->effect_delay = 50;
    struct rr_vector recoil;
    rr_vector_from_polar(&recoil, -5, angle);
    rr_vector_add(&physical->acceleration, &recoil);
}

void tick_ai_hornet(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    if (should_aggro(simulation, ai))
        ai->ai_state = rr_ai_state_attacking;

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;
    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        struct rr_vector prediction =
            predict(delta, physical2->velocity,
                    (ai->has_prediction ||
                     rr_simulation_get_mob(simulation, entity)->rarity >=
                         rr_rarity_id_ancient) *
                        20);
        rr_component_physical_set_angle(physical, rr_vector_theta(&prediction));
        if (rr_vector_magnitude_cmp(&delta, 500) == 1)
        {
            struct rr_vector accel;
            rr_vector_from_polar(&accel, RR_PLAYER_SPEED, physical->angle);
            rr_vector_add(&physical->acceleration, &accel);
        }
        if (ai->ticks_until_next_action == 0)
        {
            ai->ticks_until_next_action = 50;
            hornet_fire_missile(simulation, entity, physical->angle, 120,
                                rr_mob_id_hornet);
        }
        break;
    }
    default:
        break;
    }
}

static void florr_hornet_summon(struct rr_simulation *simulation,
                                EntityIdx entity)
{
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);
    uint8_t child_rarity = mob->rarity == rr_rarity_id_omega
                               ? rr_rarity_id_hyper
                               : rr_rarity_id_ancient;
    float base_angle = rr_frand() * 2 * M_PI;
    for (uint8_t i = 0; i < 5; ++i)
    {
        float a = base_angle + i * 2 * M_PI / 5;
        EntityIdx spawned = rr_simulation_alloc_mob(
            simulation, physical->arena, physical->x + 50 * cosf(a),
            physical->y + 50 * sinf(a), rr_mob_id_florr_hornet, child_rarity,
            relations->team);
        if (spawned == RR_NULL_ENTITY)
            continue;
        struct rr_component_ai *sai =
            rr_simulation_get_ai(simulation, spawned);
        sai->ai_type = rr_ai_type_aggro;
        if (mob->player_spawned)
        {
            struct rr_component_mob *smob =
                rr_simulation_get_mob(simulation, spawned);
            struct rr_component_relations *srel =
                rr_simulation_get_relations(simulation, spawned);
            rr_component_mob_set_player_spawned(smob, 1);
            EntityHash owner =
                rr_simulation_get_entity_hash(simulation, relations->owner);
            rr_component_relations_set_owner(srel, owner);
            rr_component_relations_update_root_owner(simulation, srel);
        }
    }
}

static uint8_t florr_hornet_sting_sway(uint32_t ticks_left)
{
    return (uint8_t)(128.0f + 100.0f * sinf((float)ticks_left * 0.4f));
}

static void florr_hornet_circle_move(struct rr_simulation *simulation,
                                     EntityIdx entity)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    if (ai->target_entity == RR_NULL_ENTITY)
        return;
    struct rr_component_physical *physical2 =
        rr_simulation_get_physical(simulation, ai->target_entity);
    struct rr_vector delta = {physical2->x - physical->x,
                              physical2->y - physical->y};
    float dist = sqrtf(delta.x * delta.x + delta.y * delta.y);
    float to_player = rr_vector_theta(&delta);
    struct rr_vector accel;
    rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 2.4f, physical->angle);
    if (dist < 350 || dist > 500)
    {
        struct rr_vector radial;
        rr_vector_from_polar(
            &radial, (dist < 350 ? 1.0f : -1.0f) * RR_PLAYER_SPEED * 0.4f,
            to_player);
        rr_vector_add(&accel, &radial);
    }
    rr_vector_add(&physical->acceleration, &accel);
}

void tick_ai_florr_hornet(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);

    if (should_aggro(simulation, ai))
    {
        ai->ai_state = rr_ai_state_attacking;
        ai->shots_fired = 0;
    }

    switch (ai->ai_state)
    {
    case rr_ai_state_idle:
        tick_idle(entity, simulation);
        break;
    case rr_ai_state_idle_moving:
        tick_idle_move_default(entity, simulation);
        break;
    case rr_ai_state_attacking:
    {
        struct rr_component_physical *physical2 =
            rr_simulation_get_physical(simulation, ai->target_entity);

        struct rr_vector delta = {physical2->x, physical2->y};
        struct rr_vector target_pos = {physical->x, physical->y};
        rr_vector_sub(&delta, &target_pos);
        struct rr_vector prediction =
            predict(delta, physical2->velocity,
                    (ai->has_prediction || mob->rarity >= rr_rarity_id_ancient) *
                        20);
        float target_angle = rr_vector_theta(&prediction);
        rr_component_physical_set_angle(
            physical, rr_angle_lerp(physical->angle, target_angle, 0.15f));
        if (rr_vector_magnitude_cmp(&delta, 500) == 1)
        {
            struct rr_vector accel;
            rr_vector_from_polar(&accel, RR_PLAYER_SPEED, target_angle);
            rr_vector_add(&physical->acceleration, &accel);
        }
        if (ai->ticks_until_next_action == 0)
        {
            physical->bearing_angle = target_angle;
            ai->ai_state = rr_ai_state_turning;
            ai->ticks_until_next_action = 9;
        }
        break;
    }
    case rr_ai_state_turning:
    {
        rr_component_physical_set_angle(
            physical,
            rr_angle_lerp(physical->angle, physical->bearing_angle + M_PI,
                          0.3f));
        if (ai->ticks_until_next_action == 0)
        {
            hornet_fire_missile(simulation, entity, physical->angle + M_PI, 120,
                                0);
            if (mob->rarity >= rr_rarity_id_hyper)
            {
                ++ai->shots_fired;
                if (ai->shots_fired == 3)
                {
                    ai->ai_state = rr_ai_state_shake;
                    ai->ticks_until_next_action = 75;
                    break;
                }
                if (ai->shots_fired == 7)
                {
                    ai->ai_state = rr_ai_state_circle;
                    ai->ticks_until_next_action = 75;
                    break;
                }
            }
            ai->ai_state = rr_ai_state_retracting;
            ai->ticks_until_next_action = 25;
            rr_component_mob_set_sting_state(mob, 255);
        }
        break;
    }
    case rr_ai_state_retracting:
    {
        rr_component_physical_set_angle(
            physical,
            rr_angle_lerp(physical->angle, physical->bearing_angle, 0.2f));
        if (ai->ticks_until_next_action < 22 &&
            ai->target_entity != RR_NULL_ENTITY)
        {
            struct rr_component_physical *physical2 =
                rr_simulation_get_physical(simulation, ai->target_entity);
            struct rr_vector delta = {physical2->x - physical->x,
                                      physical2->y - physical->y};
            struct rr_vector accel;
            rr_vector_from_polar(&accel, RR_PLAYER_SPEED * 0.7,
                                 rr_vector_theta(&delta));
            rr_vector_add(&physical->acceleration, &accel);
        }
        if (mob->sting_state >= 11)
            rr_component_mob_set_sting_state(mob, mob->sting_state - 11);
        else
            rr_component_mob_set_sting_state(mob, 0);
        if (ai->ticks_until_next_action == 0)
        {
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = 40;
        }
        break;
    }
    case rr_ai_state_shake:
    {
        rr_component_mob_set_sting_state(mob, 0);
        rr_component_mob_set_sting_sway(
            mob, florr_hornet_sting_sway(ai->ticks_until_next_action));
        if (ai->ticks_until_next_action == 0)
        {
            rr_component_mob_set_sting_state(mob, 0);
            rr_component_mob_set_sting_sway(mob, 128);
            florr_hornet_summon(simulation, entity);
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = 40;
        }
        break;
    }
    case rr_ai_state_circle:
    {
        rr_component_mob_set_sting_state(mob, 0);
        rr_component_mob_set_sting_sway(
            mob, florr_hornet_sting_sway(ai->ticks_until_next_action));
        if (ai->ticks_until_next_action == 0)
        {
            rr_component_mob_set_sting_sway(mob, 128);
            ai->ai_state = rr_ai_state_circle_fire;
            ai->ticks_until_next_action = 175;
        }
        break;
    }
    case rr_ai_state_circle_fire:
    {
        florr_hornet_circle_move(simulation, entity);
        rr_component_physical_set_angle(physical, physical->angle + 0.075f);
        rr_component_mob_set_sting_state(mob, 255);
        if (ai->ticks_until_next_action % 2 == 0)
            hornet_fire_missile(simulation, entity, physical->angle + M_PI, 120,
                                0);
        if (ai->ticks_until_next_action == 0)
        {
            rr_component_mob_set_sting_state(mob, 0);
            ai->shots_fired = 0;
            ai->ai_state = rr_ai_state_attacking;
            ai->ticks_until_next_action = 40;
        }
        break;
    }
    default:
        break;
    }
}

void tick_ai_beehive(EntityIdx entity, struct rr_simulation *simulation)
{
    if (!rr_simulation_has_health(simulation, entity))
        return;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);

    if (ai->ticks_until_next_action > 0)
        return;

    float pct = health->health / health->max_health;
    uint8_t done = mob->spawned_children;
    uint8_t entered = 0;

    static const float thresholds[7] = {
        6.0f / 7, 5.0f / 7, 4.0f / 7, 3.0f / 7, 2.0f / 7, 1.0f / 7, 0.05f};

    for (uint8_t i = 0; i < 7; ++i)
    {
        if (pct <= thresholds[i] && !(done & (1 << i)))
            entered |= (1 << i);
        if (pct > thresholds[i])
            break;
    }

    if (!entered)
    {
        ai->ticks_until_next_action = 10;
        return;
    }

    mob->spawned_children = done | entered;
    ai->ticks_until_next_action = 20;

    float base_angle = rr_frand() * 2 * M_PI;
    float radius = physical->radius + 25;

    for (uint8_t i = 0; i < 7; ++i)
    {
        if (!(entered & (1 << i)))
            continue;
        uint8_t hn = i == 6 ? 2 : 1;
        uint8_t be = i == 6 ? 3 : 2;
        uint8_t count = hn + be;
        float step = 2 * M_PI / count;
        for (uint8_t j = 0; j < count; ++j)
        {
            float a = base_angle + j * step + i;
            EntityIdx spawned = rr_simulation_alloc_mob(
                simulation, physical->arena,
                physical->x + radius * cosf(a),
                physical->y + radius * sinf(a),
                j < hn ? rr_mob_id_hornet : rr_mob_id_honeybee,
                mob->rarity, relations->team);
            if (spawned != RR_NULL_ENTITY)
            {
                struct rr_component_ai *sai =
                    rr_simulation_get_ai(simulation, spawned);
                sai->ai_type = rr_ai_type_aggro;
                if (mob->player_spawned)
                {
                    struct rr_component_mob *smob =
                        rr_simulation_get_mob(simulation, spawned);
                    struct rr_component_relations *srel =
                        rr_simulation_get_relations(simulation, spawned);
                    rr_component_mob_set_player_spawned(smob, 1);
                    EntityHash owner = rr_simulation_get_entity_hash(
                        simulation, relations->owner);
                    rr_component_relations_set_owner(srel, owner);
                    rr_component_relations_update_root_owner(simulation, srel);
                }
            }
        }
    }
}

static uint8_t ant_fire_variant(uint8_t normal_id, uint8_t fire_id,
                                struct rr_component_mob const *mob)
{
    return mob->id == rr_mob_id_ant_fire_hole ||
                   mob->id == rr_mob_id_ant_fire_egg ||
                   mob->id == rr_mob_id_queen_fire_ant
               ? fire_id
               : normal_id;
}

static EntityIdx ant_spawn(struct rr_simulation *simulation, EntityIdx parent,
                           uint8_t normal_id, uint8_t fire_id, float radius,
                           float angle)
{
    struct rr_component_mob *parent_mob =
        rr_simulation_get_mob(simulation, parent);
    struct rr_component_physical *parent_physical =
        rr_simulation_get_physical(simulation, parent);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, parent);
    uint8_t egg_rarity =
        normal_id == rr_mob_id_ant_egg &&
                (parent_mob->id == rr_mob_id_queen_ant ||
                 parent_mob->id == rr_mob_id_queen_fire_ant)
            ? (parent_mob->rarity > 0 ? parent_mob->rarity - 1 : 0)
            : parent_mob->rarity;
    EntityIdx spawned = rr_simulation_alloc_mob(
        simulation, parent_physical->arena,
        parent_physical->x + radius * cosf(angle),
        parent_physical->y + radius * sinf(angle),
        (enum rr_mob_id)ant_fire_variant(normal_id, fire_id, parent_mob),
        egg_rarity, relations->team);
    if (spawned == RR_NULL_ENTITY)
        return RR_NULL_ENTITY;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, spawned);
    mob->parent_id = parent;
    if (mob->id == rr_mob_id_baby_ant ||
        mob->id == rr_mob_id_baby_fire_ant)
        rr_simulation_get_health(simulation, spawned)->damage_paused = 0;
    if (normal_id == rr_mob_id_ant_egg)
        rr_simulation_get_ai(simulation, spawned)->ticks_until_next_action =
            parent_mob->id == rr_mob_id_queen_ant ||
                    parent_mob->id == rr_mob_id_queen_fire_ant
                ? 88
                : 3000;
    else if (normal_id == rr_mob_id_queen_ant)
        mob->spawned_children = 75;
    return spawned;
}

struct ant_wave_pack
{
    uint8_t id;
    uint8_t count;
};

static const struct ant_wave_pack ANT_WAVE_PACKS[7][8] = {
    {{rr_mob_id_soldier_ant, 3}, {rr_mob_id_ant_egg, 2},
     {rr_mob_id_worker_ant, 2}, {0, 0}},
    {{rr_mob_id_worker_ant, 3}, {rr_mob_id_baby_ant, 1},
     {rr_mob_id_soldier_ant, 2}, {0, 0}},
    {{rr_mob_id_soldier_ant, 4}, {rr_mob_id_ant_egg, 2},
     {rr_mob_id_worker_ant, 2}, {0, 0}},
    {{rr_mob_id_baby_ant, 3}, {rr_mob_id_soldier_ant, 2},
     {rr_mob_id_worker_ant, 1}, {0, 0}},
    {{rr_mob_id_soldier_ant, 3}, {rr_mob_id_worker_ant, 2}, {0, 0}},
    {{rr_mob_id_worker_ant, 2}, {rr_mob_id_baby_ant, 2},
     {rr_mob_id_soldier_ant, 1}, {0, 0}},
    {{rr_mob_id_queen_ant, 1}, {rr_mob_id_soldier_ant, 5},
     {rr_mob_id_ant_egg, 2}, {rr_mob_id_worker_ant, 1}, {0, 0}},
};

static uint8_t ant_fire_pack_variant(uint8_t id)
{
    switch (id)
    {
    case rr_mob_id_worker_ant:
        return rr_mob_id_worker_fire_ant;
    case rr_mob_id_soldier_ant:
        return rr_mob_id_soldier_fire_ant;
    case rr_mob_id_baby_ant:
        return rr_mob_id_baby_fire_ant;
    case rr_mob_id_ant_egg:
        return rr_mob_id_ant_fire_egg;
    case rr_mob_id_queen_ant:
        return rr_mob_id_queen_fire_ant;
    default:
        return id;
    }
}

void rr_ant_hole_spawn_pending(EntityIdx entity,
                               struct rr_simulation *simulation)
{
    if (!rr_simulation_has_mob(simulation, entity))
        return;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    if (mob->id != rr_mob_id_ant_hole &&
        mob->id != rr_mob_id_ant_fire_hole)
        return;
    uint8_t done = mob->spawned_children;
    if (done == 0x7f)
        return;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    float radius = physical->radius + 25;
    for (uint8_t i = 0; i < 7; ++i)
    {
        if (done & (1 << i))
            continue;
        for (uint8_t j = 0; ANT_WAVE_PACKS[i][j].count; ++j)
            for (uint8_t k = 0; k < ANT_WAVE_PACKS[i][j].count; ++k)
                ant_spawn(simulation, entity, ANT_WAVE_PACKS[i][j].id,
                          ant_fire_pack_variant(ANT_WAVE_PACKS[i][j].id),
                          radius, rr_frand() * 2 * M_PI);
    }
    mob->spawned_children = 0x7f;
}

void tick_ai_ant_hole(EntityIdx entity, struct rr_simulation *simulation)
{
    if (!rr_simulation_has_health(simulation, entity))
        return;
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    float pct = health->health / health->max_health;
    uint8_t done = mob->spawned_children;
    uint8_t entered = 0;

    static const float thresholds[7] = {1.0f, 1.0f, 0.8f,
                                        0.6f, 0.4f, 0.2f, 0.05f};

    for (uint8_t i = 0; i < 7; ++i)
    {
        if (pct <= thresholds[i] && !(done & (1 << i)))
            entered |= (1 << i);
        if (pct > thresholds[i])
            break;
    }

    if (entered)
    {
        mob->spawned_children = done | entered;
        float radius = physical->radius + 25;
        for (uint8_t i = 0; i < 7; ++i)
        {
            if (!(entered & (1 << i)))
                continue;
            for (uint8_t j = 0; ANT_WAVE_PACKS[i][j].count; ++j)
                for (uint8_t k = 0; k < ANT_WAVE_PACKS[i][j].count; ++k)
                    ant_spawn(simulation, entity, ANT_WAVE_PACKS[i][j].id,
                              ant_fire_pack_variant(ANT_WAVE_PACKS[i][j].id),
                              radius, rr_frand() * 2 * M_PI);
        }
    }
    ai->ticks_until_next_action = entered ? 20 : 10;
}

struct queen_egg_count_captures
{
    struct rr_simulation *simulation;
    EntityIdx queen;
    uint16_t count;
};

static void count_queen_eggs(EntityIdx entity, void *_captures)
{
    struct queen_egg_count_captures *captures = _captures;
    if (!rr_simulation_has_mob(captures->simulation, entity))
        return;
    struct rr_component_mob *mob =
        rr_simulation_get_mob(captures->simulation, entity);
    if ((mob->id == rr_mob_id_ant_egg || mob->id == rr_mob_id_ant_fire_egg) &&
        mob->parent_id == captures->queen)
        ++captures->count;
}

struct queen_arena_count_captures
{
    struct rr_simulation *simulation;
    EntityIdx arena;
    uint16_t count;
};

static void count_arena_mobs(EntityIdx entity, void *_captures)
{
    struct queen_arena_count_captures *captures = _captures;
    if (!rr_simulation_has_mob(captures->simulation, entity))
        return;
    struct rr_component_mob *mob =
        rr_simulation_get_mob(captures->simulation, entity);
    if (mob->player_spawned)
        return;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(captures->simulation, entity);
    if (physical->arena != captures->arena)
        return;
    ++captures->count;
}

void tick_ai_ant_queen(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);

    tick_ai_default(entity, simulation, RR_PLAYER_SPEED * 0.49);

    if (mob->spawned_children > 0)
    {
        --mob->spawned_children;
        return;
    }

    struct queen_egg_count_captures captures = {simulation, entity, 0};
    rr_simulation_for_each_mob(simulation, &captures, count_queen_eggs);
    if (captures.count < 12)
    {
        struct queen_arena_count_captures arena_captures = {
            simulation, physical->arena, 0};
        rr_simulation_for_each_mob(simulation, &arena_captures,
                                   count_arena_mobs);
        if (arena_captures.count < 700)
            ant_spawn(simulation, entity, rr_mob_id_ant_egg,
                      rr_mob_id_ant_fire_egg, physical->radius + 20,
                      physical->angle + M_PI);
    }
    mob->spawned_children = 50;
}

static uint8_t ant_hatch_fire_variant(uint8_t id)
{
    switch (id)
    {
    case rr_mob_id_worker_ant:
        return rr_mob_id_worker_fire_ant;
    case rr_mob_id_soldier_ant:
        return rr_mob_id_soldier_fire_ant;
    default:
        return rr_mob_id_baby_fire_ant;
    }
}

void tick_ai_ant_egg(EntityIdx entity, struct rr_simulation *simulation)
{
    struct rr_component_ai *ai = rr_simulation_get_ai(simulation, entity);
    if (ai->ticks_until_next_action > 0)
        return;

    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);

    uint8_t hatch = rr_mob_id_worker_ant;
    if (mob->parent_id != RR_NULL_ENTITY &&
        rr_simulation_entity_alive(
            simulation,
            rr_simulation_get_entity_hash(simulation, mob->parent_id)) &&
        rr_simulation_has_mob(simulation, mob->parent_id))
    {
        struct rr_component_mob *parent =
            rr_simulation_get_mob(simulation, mob->parent_id);
        if (parent->id == rr_mob_id_queen_ant ||
            parent->id == rr_mob_id_queen_fire_ant)
            hatch = rr_mob_id_soldier_ant;
    }
    else
    {
        float r = rr_frand();
        hatch = r < 1.0f / 3 ? rr_mob_id_worker_ant
                            : r < 2.0f / 3 ? rr_mob_id_soldier_ant
                                           : rr_mob_id_baby_ant;
    }
    if (mob->id == rr_mob_id_ant_fire_egg)
        hatch = ant_hatch_fire_variant(hatch);

    rr_simulation_alloc_mob(simulation, physical->arena, physical->x,
                            physical->y, (enum rr_mob_id)hatch, mob->rarity,
                            relations->team);
    rr_simulation_request_entity_deletion(simulation, entity);
}

void tick_ai_gravestone(EntityIdx entity, struct rr_simulation *simulation)
{
    if (!rr_simulation_has_health(simulation, entity))
        return;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_health *health =
        rr_simulation_get_health(simulation, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);

    // Không di chuyển: triệt tiêu gia tốc/vận tốc
    rr_vector_set(&physical->acceleration, 0, 0);
    rr_vector_set(&physical->velocity, 0, 0);

    float pct = health->health / health->max_health;
    // Mỗi 10% máu mất đi kích hoạt 1 nấc (từ 90% xuống 10% = 9 nấc)
    int steps_target = (int)((1.0f - pct + 0.001f) * 10.0f);
    if (steps_target > 9)
        steps_target = 9;

    if (steps_target > mob->spawned_children)
    {
        int diff = steps_target - mob->spawned_children;
        for (int k = 0; k < diff * 2; ++k)
        {
            float angle = rr_frand() * 2.0f * (float)M_PI;
            float radius = physical->radius + 15.0f + rr_frand() * 25.0f;
            EntityIdx ghost = rr_simulation_alloc_mob(
                simulation, physical->arena,
                physical->x + radius * cosf(angle),
                physical->y + radius * sinf(angle),
                rr_mob_id_ghost, mob->rarity, relations->team);
            if (ghost != RR_NULL_ENTITY)
            {
                struct rr_component_physical *gp =
                    rr_simulation_get_physical(simulation, ghost);
                if (gp)
                    rr_vector_from_polar(&gp->velocity, 3.5f, angle);
            }
        }
        mob->spawned_children = (uint8_t)steps_target;
    }
}

void rr_gravestone_spawn_pending(EntityIdx entity,
                                struct rr_simulation *simulation)
{
    if (!rr_simulation_has_mob(simulation, entity))
        return;
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    if (mob->id != rr_mob_id_gravestone)
        return;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, entity);

    // 1. Nếu người chơi tiêu diệt quá nhanh, spawm bù đủ các mốc 10% còn lại
    int remaining_threshold_ghosts = 0;
    if (mob->spawned_children < 9)
    {
        remaining_threshold_ghosts = (9 - (int)mob->spawned_children) * 2;
        mob->spawned_children = 9;
    }

    // 2. Khi chết spawm thêm 4 mob ghost
    int total_to_spawn = remaining_threshold_ghosts + 4;
    for (int k = 0; k < total_to_spawn; ++k)
    {
        float angle = rr_frand() * 2.0f * (float)M_PI;
        float radius = physical->radius + 10.0f + rr_frand() * 35.0f;
        EntityIdx ghost = rr_simulation_alloc_mob(
            simulation, physical->arena,
            physical->x + radius * cosf(angle),
            physical->y + radius * sinf(angle),
            rr_mob_id_ghost, mob->rarity, relations->team);
        if (ghost != RR_NULL_ENTITY)
        {
            struct rr_component_physical *gp =
                rr_simulation_get_physical(simulation, ghost);
            if (gp)
                rr_vector_from_polar(&gp->velocity, 4.0f, angle);
        }
    }
}
