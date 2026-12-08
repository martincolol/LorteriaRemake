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

#include <assert.h>
#include <math.h>
#include <stdlib.h>

#include <Server/Client.h>
#include <Server/EntityAllocation.h>
#include <Server/EntityDetection.h>
#include <Server/MobAi/Ai.h>
#include <Server/Simulation.h>
#include <Shared/Entity.h>
#include <Shared/Vector.h>

static void system_for_each(EntityIdx entity, void *simulation)
{
    struct rr_simulation *this = simulation;

    if (rr_simulation_has_centipede(this, entity) &&
        rr_simulation_get_centipede(this, entity)->parent_node !=
            RR_NULL_ENTITY)
        return;
    if (rr_simulation_has_arena(this, entity))
        return;

    struct rr_component_ai *ai = rr_simulation_get_ai(this, entity);
    struct rr_component_mob *mob = rr_simulation_get_mob(this, entity);
    struct rr_component_physical *physical =
        rr_simulation_get_physical(this, entity);
    if (mob->despawn_in_ticks > 0 && --mob->despawn_in_ticks == 0)
    {
        mob->no_drop = 1;
        rr_simulation_request_entity_deletion(this, entity);
        return;
    }
    if (ai->target_entity != RR_NULL_ENTITY &&
        (!rr_simulation_entity_alive(simulation, ai->target_entity) ||
         is_dead_flower(simulation, ai->target_entity) ||
         dev_cheat_enabled(this, ai->target_entity, no_aggro)))
    {
        ai->target_entity = RR_NULL_ENTITY;
        ai->ai_state = rr_ai_state_idle;
        ai->ticks_until_next_action = 25;
    }
    struct rr_component_relations *relations =
        rr_simulation_get_relations(this, entity);
    if (ai->target_entity != RR_NULL_ENTITY)
    {
        struct rr_component_physical *t_physical =
            rr_simulation_get_physical(this, ai->target_entity);
        struct rr_vector diff = {physical->x - t_physical->x,
                                 physical->y - t_physical->y};
        if (rr_vector_magnitude_cmp(&diff, ai->aggro_range + 200) == 1)
        {
            ai->target_entity = RR_NULL_ENTITY;
            ai->ai_state = rr_ai_state_idle;
            ai->ticks_until_next_action = 25;
        }
    }
    if (mob->player_spawned)
    {
        if (tick_summon_return_to_owner(entity, this))
            return;
    }
    else
    {
        tick_return_to_higher_zone(entity, this);
        if (ai->ai_state == rr_ai_state_returning_to_higher_zone)
            return;
    }
    if (physical->stun_ticks > 0)
    {
        physical->knockback_scale = 1;
        if (ai->ticks_until_next_action > 0)
            --ai->ticks_until_next_action;
        return;
    }

    switch (mob->id)
    {
    case rr_mob_id_triceratops:
        tick_ai_triceratops(entity, this);
        break;
    case rr_mob_id_trex:
    case rr_mob_id_ice_dragon:
    case rr_mob_id_fire_dragon:
    case rr_mob_id_lightning_dragon:
    case rr_mob_id_earth_dragon:
    case rr_mob_id_rainbow_dragon:
        tick_ai_trex(entity, this);
        break;
    case rr_mob_id_meteor:
        tick_ai_meteor(entity, this);
        break;
    case rr_mob_id_pteranodon:
        tick_ai_pteranodon(entity, this);
        break;
    case rr_mob_id_dakotaraptor:
        tick_ai_default(entity, this, RR_PLAYER_SPEED *
                                      (1.5 - mob->rarity * 0.05));
        break;
    case rr_mob_id_pachycephalosaurus:
        tick_ai_pachycephalosaurus(entity, this);
        break;
    case rr_mob_id_ornithomimus:
        tick_ai_ornithomimus(entity, this);
        break;
    case rr_mob_id_ankylosaurus:
        tick_ai_ankylosaurus(entity, this);
        break;
    case rr_mob_id_quetzalcoatlus:
        tick_ai_quetzalcoaltus(entity, this);
        break;
    case rr_mob_id_worker_ant:
    case rr_mob_id_worker_fire_ant:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.9);
        break;
    case rr_mob_id_honeybee:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.95);
        break;
    case rr_mob_id_dragonfly:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 1.6);
        break;
    case rr_mob_id_spider:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 1.5);
        break;
    case rr_mob_id_hornet:
        tick_ai_hornet(entity, this);
        break;
    case rr_mob_id_florr_hornet:
        tick_ai_florr_hornet(entity, this);
        break;
    case rr_mob_id_beehive:
        tick_ai_beehive(entity, this);
        break;
    case rr_mob_id_soldier_ant:
    case rr_mob_id_soldier_fire_ant:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.9);
        break;
    case rr_mob_id_baby_ant:
    case rr_mob_id_baby_fire_ant:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.9);
        break;
    case rr_mob_id_square:
        tick_ai_square(entity, this);
        break;
    case rr_mob_id_florr_bee:
        tick_ai_florr_bee(entity, this);
        break;
    case rr_mob_id_queen_ant:
    case rr_mob_id_queen_fire_ant:
        tick_ai_ant_queen(entity, this);
        break;
    case rr_mob_id_ant_hole:
    case rr_mob_id_ant_fire_hole:
        tick_ai_ant_hole(entity, this);
        break;
    case rr_mob_id_ant_egg:
    case rr_mob_id_ant_fire_egg:
        tick_ai_ant_egg(entity, this);
        break;
    case rr_mob_id_shonisaurus:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.8);
        break;
    case rr_mob_id_beetle_king:
        tick_ai_beetle_king(entity, this);
        break;
    case rr_mob_id_elasmosaurus:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.945f);
        break;
    case rr_mob_id_diplodocus:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.6825f);
        break;
    case rr_mob_id_pumpkin:
        // Stands still like tree
        break;
    case rr_mob_id_dodo:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.9f);
        break;
    case rr_mob_id_mosasaurus:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.8505f);
        break;
    case rr_mob_id_tarbosaurus:
        tick_ai_tarbosaurus(entity, this);
        break;
    case rr_mob_id_gravestone:
        tick_ai_gravestone(entity, this);
        break;
    case rr_mob_id_ghost:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.85f);
        break;
    case rr_mob_id_fossil:
    case rr_mob_id_pumpkin_candy_bucket:
        rr_vector_set(&physical->acceleration, 0, 0);
        rr_vector_set(&physical->velocity, 0, 0);
        break;
    case rr_mob_id_jack:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 0.85f);
        break;
    case rr_mob_id_halloween_bat:
    case rr_mob_id_halloween_spider:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 1.155f);
        break;
    case rr_mob_id_spinosaurus:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 1.05f);
        break;
    case rr_mob_id_velociraptor:
        tick_ai_default(entity, this, RR_PLAYER_SPEED * 1.26f);
        break;
    case rr_mob_id_fern:
    case rr_mob_id_tree:
    case rr_mob_id_edmontosaurus:
    default:
        tick_ai_default(entity, this, RR_PLAYER_SPEED);
        break;
    }
    --ai->ticks_until_next_action;
}

void rr_system_ai_tick(struct rr_simulation *simulation)
{
    rr_simulation_for_each_ai(simulation, simulation, system_for_each);
}
