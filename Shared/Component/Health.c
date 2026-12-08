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

#include <Shared/Component/Health.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef RR_SERVER
#include <Server/Client.h>
#include <Server/Server.h>
#endif

#include <Shared/Entity.h>
#include <Shared/SimulationCommon.h>
#include <Shared/pb.h>

#define FOR_EACH_PUBLIC_FIELD                                                  \
    X(health, float32)                                                         \
    X(flags, uint8)                                                            \
    X(max_health, float32)                                                     \
    X(phantom_health, float32)

enum
{
    state_flags_max_health = 0b001,
    state_flags_flags = 0b010,
    state_flags_health = 0b100,
    state_flags_phantom_health = 0b1000,
    state_flags_all = 0b1111
};

void rr_component_health_init(struct rr_component_health *this,
                              struct rr_simulation *simulation)
{
    memset(this, 0, sizeof *this);
    this->health = 1;
    this->max_health = 1;
}

void rr_component_health_free(struct rr_component_health *this,
                              struct rr_simulation *simulation)
{
}

#ifdef RR_SERVER
#include <Server/Client.h>
#include <Server/Simulation.h>

#include <Shared/StaticData.h>

void rr_component_health_write(struct rr_component_health *this,
                               struct proto_bug *encoder, int is_creation,
                               struct rr_component_player_info *client)
{
    uint64_t state = this->protocol_state | (state_flags_all * is_creation);
    proto_bug_write_varuint(encoder, state, "health component state");
    float tmp_health = this->health;
    float tmp_max = this->max_health;
    if (this->flags & 1)
    {
        this->health = this->max_health = 0;
    }
#define X(NAME, TYPE) RR_ENCODE_PUBLIC_FIELD(NAME, TYPE);
    FOR_EACH_PUBLIC_FIELD
#undef X
    this->health = tmp_health;
    this->max_health = tmp_max;
}

void rr_component_health_do_damage(struct rr_simulation *simulation,
                                   struct rr_component_health *this,
                                   EntityIdx from, float v, uint8_t color_type)
{
    uint8_t no_reduction = this->flags & 4;
    this->flags &= ~4;
    if (dev_cheat_enabled(simulation, this->parent_id, invulnerable))
        return;
    if (this->flags & RR_HEALTH_FLAG_INVULNERABLE)
        return;
    if (this->health == 0)
        return;
    if (v == 0)
        return;
    /*if (rr_simulation_has_mob(simulation, from))
    {
        struct rr_component_mob *from_mob = rr_simulation_get_mob(simulation, from);
        if (from_mob->id == rr_mob_id_edmontosaurus)
            no_reduction = 1; // blame Lans ST
        if (rr_simulation_has_mob(simulation, this->parent_id))
        {
            struct rr_component_mob *mob = rr_simulation_get_mob(simulation, this->parent_id);
            if (mob->id == rr_mob_id_edmontosaurus && from_mob->player_spawned &&
                (from_mob->rarity < mob->rarity || from_mob->rarity - mob->rarity < 2))
                return; // blame Lans ST
        }
    }*/
    if (!no_reduction)
    {
        v *= 1 - this->damage_reduction_ratio;
        v -= this->damage_reduction;
    }
    if (v < 0)
        v = 0;
    v = this->health - v;
    if (v < 0)
        v = 0;
    float damage = this->health - v;
    rr_component_health_set_health(this, v);
    if (v == 0 && rr_simulation_has_mob(simulation, this->parent_id))
    {
        struct rr_component_mob *killed_mob =
            rr_simulation_get_mob(simulation, this->parent_id);
        if (!killed_mob->player_spawned)
        {
            EntityHash killer_id =
                rr_simulation_get_relations(simulation, from)->root_owner;
            if (rr_simulation_entity_alive(simulation, killer_id) &&
                rr_simulation_has_player_info(simulation, killer_id))
            {
                struct rr_component_player_info *killer =
                    rr_simulation_get_player_info(simulation, killer_id);
                for (uint8_t pos = 0; pos < RR_MAX_SLOT_COUNT; ++pos)
                {
                    if (killer->slots[pos].id != rr_petal_id_totem)
                        continue;
                    if (killer->totem_stacks[pos] >= RR_TOTEM_MAX_STACKS)
                        continue;
                    for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
                    {
                        if (killer->totem_stack_ticks[pos][i] == 0)
                        {
                            killer->totem_stack_ticks[pos][i] =
                                RR_TOTEM_TICKS_PER_STACK;
                            break;
                        }
                    }
                    ++killer->totem_stacks[pos];
                    rr_component_player_info_set_slot_stack(
                        killer, pos, killer->totem_stacks[pos]);
                }
            }
        }
    }
    EntityHash p_info_id =
        rr_simulation_get_relations(simulation, from)->root_owner;
    if (!rr_simulation_entity_alive(simulation, p_info_id))
        return;
    if (!rr_simulation_has_player_info(simulation, p_info_id))
        return;
    if (!rr_simulation_has_mob(simulation, this->parent_id) &&
        !rr_simulation_has_flower(simulation, this->parent_id))
        return;
    if (rr_simulation_has_mob(simulation, this->parent_id) &&
        rr_simulation_get_mob(simulation, this->parent_id)->player_spawned)
        return;
    if (is_same_team(
            rr_simulation_get_relations(simulation, this->parent_id)->team,
            rr_simulation_get_relations(simulation, from)->team))
        return;
    struct rr_component_player_info *player_info =
        rr_simulation_get_player_info(simulation, p_info_id);
    this->squad_damage_counter[player_info->squad] += damage;
#ifdef RR_SERVER
    if (v == 0 && rr_simulation_has_mob(simulation, this->parent_id) &&
        player_info->client != NULL)
    {
        struct rr_component_mob *dead_mob =
            rr_simulation_get_mob(simulation, this->parent_id);
        if (dead_mob->rarity == rr_rarity_id_omega && simulation->server != NULL)
        {
            uint8_t biome = 0;
            struct rr_component_arena *arena = rr_simulation_get_arena(simulation, 1);
            if (arena != NULL)
                biome = arena->biome;
            rr_server_send_discord_webhook_mob_defeated(
                simulation->server,
                player_info->client->rivet_account.name,
                player_info->client->rivet_account.uuid,
                dead_mob->id,
                dead_mob->rarity,
                biome
            );
        }
        // chi mob hoang da (khong phai player_spawned da return o tren) moi cho xp
        static double const KILL_XP_BY_RARITY[rr_rarity_id_max] = {
            10,      // Common
            20,      // Unusual
            40,      // Rare
            120,     // Epic
            6000,    // Legendary
            16000,   // Mythic
            32000,   // Exotic
            38400,   // Ancient
            192000,  // Hyper
            1000000  // Omega
        };
        uint8_t r = dead_mob->rarity;
        double kill_xp = (r < rr_rarity_id_max) ? KILL_XP_BY_RARITY[r] : 0;
        if (kill_xp > 0)
        {
            struct rr_squad *squad =
                &player_info->client->server->squads[player_info->client->squad];
            for (uint8_t mi = 0; mi < squad->member_count; ++mi)
                rr_server_client_add_experience(squad->members[mi].client,
                                                player_info->client->server, kill_xp);
        }
    }
#endif
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, this->parent_id);
    struct rr_simulation_animation *animation =
        &simulation->animations[simulation->animation_length++];
    animation->type = rr_animation_type_damagenumber;
    animation->owner = p_info_id;
    animation->x = physical->x;
    animation->y = physical->y;
    animation->damage = ceilf(damage);
    animation->squad = player_info->squad;
    animation->color_type = color_type;
}

void rr_component_health_set_health(struct rr_component_health *this, float v)
{
    if (this->health == 0)
        return;
    if (v > this->max_health)
        v = this->max_health;
    else if (v < 0)
        v = 0;
    if (v < this->health)
        rr_component_health_set_flags(this, this->flags | 2);
    this->protocol_state |= (v != this->health) * state_flags_health;
    this->health = v;
}

void rr_component_health_set_phantom_health(struct rr_component_health *this,
                                            float v)
{
    if (v < 0)
        v = 0;
    if (v > this->max_health)
        v = this->max_health;
    this->protocol_state |= (v != this->phantom_health) * state_flags_phantom_health;
    this->phantom_health = v;
}

RR_DEFINE_PUBLIC_FIELD(health, float, max_health)
RR_DEFINE_PUBLIC_FIELD(health, uint8_t, flags)

#endif

#ifdef RR_CLIENT
void rr_component_health_read(struct rr_component_health *this,
                              struct proto_bug *encoder)
{
    uint64_t state = proto_bug_read_varuint(encoder, "health component state");
#define X(NAME, TYPE) RR_DECODE_PUBLIC_FIELD(NAME, TYPE);
    FOR_EACH_PUBLIC_FIELD
#undef X
}
#endif
