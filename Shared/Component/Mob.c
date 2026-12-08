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

#include <Shared/Component/Mob.h>

#include <string.h>

#include <Shared/Entity.h>
#include <Shared/SimulationCommon.h>
#include <Shared/pb.h>

#ifdef RR_SERVER
#include <math.h>
#include <stdio.h>
#include <time.h>

#include <Server/EntityAllocation.h>
#include <Server/Server.h>
#include <Server/Simulation.h>
#include <Server/SpatialHash.h>

#include <Shared/StaticData.h>
#include <Shared/Utilities.h>
#endif

#define FOR_EACH_PUBLIC_FIELD                                                  \
    X(id, uint8)                                                               \
    X(rarity, uint8)                                                           \
    X(player_spawned, uint8)                                                   \
    X(sting_state, uint8)                                                      \
    X(sting_sway, uint8)

enum
{
    state_flags_rarity = 0b000001,
    state_flags_id = 0b000010,
    state_flags_player_spawned = 0b000100,
    state_flags_sting_state = 0b001000,
    state_flags_sting_sway = 0b010000,
    state_flags_all = 0b011111
};

void rr_component_mob_init(struct rr_component_mob *this,
                           struct rr_simulation *simulation)
{
    memset(this, 0, sizeof *this);
    this->sting_sway = 128;
    RR_SERVER_ONLY(this->ticks_to_despawn = 120 * 25;)
    RR_SERVER_ONLY(this->despawn_in_ticks = 0;)
}

void rr_component_mob_free(struct rr_component_mob *this,
                           struct rr_simulation *simulation, EntityIdx entity)
{
#ifdef RR_SERVER
    uint8_t parent_alive =
        this->parent_id != RR_NULL_ENTITY &&
        rr_simulation_entity_alive(
            simulation,
            rr_simulation_get_entity_hash(simulation, this->parent_id));
    EntityIdx ref = parent_alive ? this->parent_id : entity;
    struct rr_component_relations *relations =
        rr_simulation_get_relations(simulation, ref);
    struct rr_component_physical *entity_physical =
        rr_simulation_get_physical(simulation, entity);
    if (this->player_spawned)
    {
        EntityHash hash =
            rr_simulation_get_entity_hash(simulation, this->parent_id);
        for (uint32_t i = 0; i < simulation->ai_count; ++i)
        {
            struct rr_component_ai *ai =
                rr_simulation_get_ai(simulation, simulation->ai_vector[i]);
            if (ai->target_entity == hash)
                ai->target_entity = relations->owner;
        }
        return;
    }
    this->zone->grid_points -= RR_MOB_DIFFICULTY_COEFFICIENTS[this->id];
    // put it here please
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, ref);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(simulation, physical->arena);
    --arena->mob_count;
    if (this->rarity >= rr_rarity_id_omega)
    {
        struct rr_component_health *k_health =
            rr_simulation_get_health(simulation, entity);
        uint32_t best_squad = 0;
        float best_dmg = 0;
        for (uint32_t squad = 0; squad < RR_SQUAD_COUNT; ++squad)
            if (k_health->squad_damage_counter[squad] > best_dmg)
            {
                best_dmg = k_health->squad_damage_counter[squad];
                best_squad = squad;
            }
        if (best_dmg > 0)
        {
            char msg[512];
            int pos = snprintf(msg, sizeof msg,
                               "%s (%s) was defeated! Top damage: ",
                               RR_MOB_NAMES[this->id],
                               RR_RARITY_NAMES[this->rarity]);
            uint8_t first = 1;
            for (uint8_t m = 0; m < RR_SQUAD_MEMBER_COUNT; ++m)
            {
                struct rr_squad_member *member =
                    &simulation->server->squads[best_squad].members[m];
                if (!member->in_use || member->nickname[0] == 0)
                    continue;
                if (pos < 480)
                    pos += snprintf(msg + pos, sizeof msg - pos,
                                    first ? "%s" : ", %s", member->nickname);
                first = 0;
            }
            msg[511] = 0;
            rr_server_broadcast_global_message(simulation->server, "SYSTEM",
                                               msg, 2 + this->rarity);
        }
    }
    if (this->id == rr_mob_id_ant_egg || this->id == rr_mob_id_ant_fire_egg)
    {
        if (rr_frand() < 0.5)
        {
            uint8_t baby_id = this->id == rr_mob_id_ant_fire_egg
                                  ? rr_mob_id_baby_fire_ant
                                  : rr_mob_id_baby_ant;
            EntityIdx baby = rr_simulation_alloc_mob(
                simulation, entity_physical->arena, entity_physical->x,
                entity_physical->y, (enum rr_mob_id)baby_id, this->rarity,
                relations->team);
            if (baby != RR_NULL_ENTITY)
                rr_simulation_get_health(simulation, baby)->damage_paused = 0;
        }
    }
    if (this->no_drop)
        return;
    struct rr_component_health *own_health =
        rr_simulation_get_health(simulation, entity);
    struct rr_component_arena *mob_arena =
        rr_simulation_get_arena(simulation, entity_physical->arena);
    for (uint32_t squad = 0; squad < RR_SQUAD_COUNT; ++squad)
    {
        if (mob_arena->player_entered)
        {
            if (squad != mob_arena->first_squad_to_enter)
                continue;
        }
        else if (this->id != rr_mob_id_meteor &&
                 own_health->squad_damage_counter[squad] <=
                     own_health->max_health * 0.2)
            continue;

        for (uint8_t pos = 0; pos < RR_SQUAD_MEMBER_COUNT; ++pos)
        {
            struct rr_squad_member *member =
                &simulation->server->squads[squad].members[pos];
            if (member->in_use == 0)
                continue;
            if (member->client->disconnected)
                continue;
            if (member->client->verified == 0)
                continue;
            if (member->client->player_info == NULL)
                continue;
            if (member->client->player_info->flower_id == RR_NULL_ENTITY)
                continue;
            struct rr_component_physical *flower_physical =
                rr_simulation_get_physical(
                    simulation, member->client->player_info->flower_id);
            struct rr_vector delta = {physical->x - flower_physical->x,
                                      physical->y - flower_physical->y};
            if (rr_vector_magnitude_cmp(&delta, 2000) == 1)
                continue;
            ++member->client->mob_gallery[this->id][this->rarity];
            rr_server_client_write_to_api(member->client);
            rr_server_client_write_account(member->client);
        }

        uint8_t any_eligible = 0;
        for (uint8_t pos = 0; pos < RR_SQUAD_MEMBER_COUNT; ++pos)
        {
            struct rr_squad_member *member =
                &simulation->server->squads[squad].members[pos];
            if (member->in_use == 0)
                continue;
            if (member->client->no_loot)
                continue;
            any_eligible = 1;
            break;
        }
        if (!any_eligible)
            continue;

        // Tim drop multiplier cao nhat tu cac thanh vien dang active trong squad
        uint8_t squad_drop_mult = 1;
        time_t now = time(NULL);
        for (uint8_t pos = 0; pos < RR_SQUAD_MEMBER_COUNT; ++pos)
        {
            struct rr_squad_member *member =
                &simulation->server->squads[squad].members[pos];
            if (member->in_use && !member->client->disconnected &&
                member->client->player_info != NULL)
            {
                if (member->client->drop_buff_expire_time > (uint32_t)now &&
                    member->client->drop_buff_multiplier > squad_drop_mult)
                {
                    squad_drop_mult = member->client->drop_buff_multiplier;
                }
            }
        }
        if (squad_drop_mult < 1) squad_drop_mult = 1;
        if (squad_drop_mult > 10) squad_drop_mult = 10;

        uint8_t spawn_ids[64] = {};
        uint8_t spawn_rarities[64] = {};
        uint32_t spawn_quantities[64] = {};
        uint8_t count = 0;

        // x2/x3/x4 drop: roll doc lap tuong ung so lan nhu giet them quai
        for (uint8_t roll = 0; roll < squad_drop_mult; ++roll)
        {
            for (uint64_t i = 0; i < 4; ++i)
            {
                if (RR_MOB_DATA[this->id].loot[i].id == 0)
                    break;
                uint8_t id = RR_MOB_DATA[this->id].loot[i].id;
                float raw_seed = RR_MOB_DATA[this->id].loot[i].seed;
                uint8_t mob_r = this->rarity;

                // Moon (rock/boulder): chi rot tu mob Ancient tro len
                if (id == rr_petal_id_moon && mob_r < rr_rarity_id_ancient)
                    continue;

                // 1. Tinh drop constant n = min(raw_seed, 1.0f)
                float n = raw_seed > 1.0f ? 1.0f : raw_seed;

                // 2. Tinh so luong roi (Quantity) tu seed
                uint32_t rolled_quantity = 1;
                if (raw_seed > 1.0f)
                {
                    rolled_quantity = (uint32_t)raw_seed;
                    float remainder = raw_seed - (float)rolled_quantity;
                    if (remainder > 0.001f && rr_frand() < remainder)
                        rolled_quantity += 1;
                }

                // Mob Omega: x2 SO LUONG drop
                if (mob_r >= rr_rarity_id_omega)
                    rolled_quantity *= 2;

                // 3. Tinh xac suat roi cho cac tier theo mob
                double chances[rr_rarity_id_max];
                rr_calculate_drop_probabilities(n, mob_r, chances);

                // 4. Roll bac roi dua theo CDF
                double r = (double)rr_frand();
                double cumulative = 0.0;
                uint8_t drop_rarity = 0;
                for (uint8_t d = 0; d < rr_rarity_id_max; ++d)
                {
                    cumulative += chances[d];
                    if (r < cumulative || d == rr_rarity_id_max - 1)
                    {
                        drop_rarity = d;
                        break;
                    }
                }

                // 5. Neu drop_rarity chua dat toi min_rarity cua petal -> MISS (khong rot)
                if (drop_rarity < RR_PETAL_DATA[id].min_rarity)
                    continue;

                // Mimic: chi rot tu mob Ultra (Exotic) tro len va chi rot petal Exotic tro len
                if (id == rr_petal_id_mimic && (mob_r < rr_rarity_id_exotic || drop_rarity < rr_rarity_id_exotic))
                    continue;

                // 6. Quy tac chong lam phat cua user:
                // Roll goc (roll 0): co the rot Ancient, Hyper, Omega binh thuong.
                // Cac roll them tu drop buff (roll > 0): CHI rot toi Exotic, KHONG rot Ancient+ de tranh lam phat!
                if (roll > 0 && drop_rarity > rr_rarity_id_exotic)
                    continue;

                if (count < 64)
                {
                    spawn_ids[count] = id;
                    spawn_rarities[count] = drop_rarity;
                    spawn_quantities[count] = rolled_quantity;
                    ++count;
                }
            }

            // Soul Splitter: Gravestone drop voi ti le 0.1% cho mob Omega va 0.0166% cho mob Hyper, chi drop Ancient
            if (this->id == rr_mob_id_gravestone && roll == 0 && count < 64)
            {
                float ss_chance = 0.0f;
                if (this->rarity == rr_rarity_id_omega)
                    ss_chance = 0.001f;     // 0.1%
                else if (this->rarity == rr_rarity_id_hyper)
                    ss_chance = 0.000166f;  // 0.0166%
                if (ss_chance > 0.0f && rr_frand() < ss_chance)
                {
                    spawn_ids[count] = rr_petal_id_soul_splitter;
                    spawn_rarities[count] = rr_rarity_id_ancient; // Chi drop rarity Ancient
                    spawn_quantities[count] = 1;
                    ++count;
                }
            }

            // Rainbow Dragon: Drop elemental petal, 4 regular dragon eggs at high rate, and its own egg at low rate
            if (this->id == rr_mob_id_rainbow_dragon && roll == 0 && count < 64)
            {
                // Drop Elemental petal
                spawn_ids[count] = rr_petal_id_elemental;
                spawn_rarities[count] = this->rarity;
                spawn_quantities[count] = 1;
                ++count;

                // High rate drop of 4 other dragon eggs (65% chance each)
                uint8_t const other_eggs[4] = {
                    rr_petal_id_ice_dragon_egg,
                    rr_petal_id_fire_dragon_egg,
                    rr_petal_id_lightning_dragon_egg,
                    rr_petal_id_earth_dragon_egg
                };
                for (int e = 0; e < 4; ++e)
                {
                    if (rr_frand() < 0.65f && count < 64)
                    {
                        spawn_ids[count] = other_eggs[e];
                        spawn_rarities[count] = this->rarity;
                        spawn_quantities[count] = 1;
                        ++count;
                    }
                }

                // Low rate drop of its own Rainbow Dragon egg
                float rainbow_egg_rate = (this->rarity >= rr_rarity_id_omega) ? 0.05f :
                                         (this->rarity >= rr_rarity_id_hyper) ? 0.02f : 0.01f;
                if (rr_frand() < rainbow_egg_rate && count < 64)
                {
                    spawn_ids[count] = rr_petal_id_rainbow_dragon_egg;
                    spawn_rarities[count] = this->rarity;
                    spawn_quantities[count] = 1;
                    ++count;
                }
            }
        }
        for (uint8_t i = 0; i < count; ++i)
        {
            uint8_t did = spawn_ids[i];
            uint8_t drarity = spawn_rarities[i];
            uint32_t qty = spawn_quantities[i];

            EntityIdx entity = rr_simulation_alloc_entity(simulation);
            struct rr_component_physical *drop_physical =
                rr_simulation_add_physical(simulation, entity);
            struct rr_component_drop *drop =
                rr_simulation_add_drop(simulation, entity);
            struct rr_component_relations *relations =
                rr_simulation_add_relations(simulation, entity);

            float offset_x = 0;
            float offset_y = 0;
            if (count > 1)
            {
                float angle = (float)i * (2.0f * 3.14159265f / (float)count);
                offset_x = cosf(angle) * 16.0f;
                offset_y = sinf(angle) * 16.0f;
            }
            rr_component_physical_set_x(drop_physical, entity_physical->x + offset_x);
            rr_component_physical_set_y(drop_physical, entity_physical->y + offset_y);
            rr_component_physical_set_radius(drop_physical, 20);

            rr_component_drop_set_id(drop, did);
            rr_component_drop_set_rarity(drop, drarity);
            rr_component_drop_set_count(drop, qty);

            rr_component_relations_set_team(relations,
                                            rr_simulation_team_id_players);
            drop->ticks_until_despawn = 25 * 10 * (drarity + 1);
            for (uint8_t pos = 0; pos < RR_SQUAD_MEMBER_COUNT; ++pos)
            {
                struct rr_squad_member *member =
                    &simulation->server->squads[squad].members[pos];
                if (member->in_use == 0)
                    continue;
                if (member->client->no_loot)
                    continue;
                uint8_t j = member->client - simulation->server->clients;
                rr_bitset_set(drop->can_be_picked_up_by, j);
            }
            drop_physical->arena = physical->arena;
            // Moi NHOM (id+rarity) van tung ra mot huong rieng:
            // cung loai thi 1 cuc, khac loai thi nam cho khac nhau
            if (count != 1)
            {
                float angle = M_PI * 2 * (i + 0.65 * rr_frand()) / count;
                rr_vector_from_polar(&drop_physical->velocity,
                                     15 + 20 * rr_frand(), angle);
                drop_physical->friction = 0.75;
            }
        }
    }
#endif
}

#ifdef RR_SERVER
void rr_component_mob_write(struct rr_component_mob *this,
                            struct proto_bug *encoder, int is_creation,
                            struct rr_component_player_info *client)
{
    uint64_t state = this->protocol_state | (state_flags_all * is_creation);
    proto_bug_write_varuint(encoder, state, "mob component state");
#define X(NAME, TYPE) RR_ENCODE_PUBLIC_FIELD(NAME, TYPE);
    FOR_EACH_PUBLIC_FIELD
#undef X
}

RR_DEFINE_PUBLIC_FIELD(mob, uint8, id)
RR_DEFINE_PUBLIC_FIELD(mob, uint8, rarity)
RR_DEFINE_PUBLIC_FIELD(mob, uint8, player_spawned)
RR_DEFINE_PUBLIC_FIELD(mob, uint8, sting_state)
RR_DEFINE_PUBLIC_FIELD(mob, uint8, sting_sway)
#endif

#ifdef RR_CLIENT
void rr_component_mob_read(struct rr_component_mob *this,
                           struct proto_bug *encoder)
{
    uint64_t state = proto_bug_read_varuint(encoder, "mob component state");
#define X(NAME, TYPE) RR_DECODE_PUBLIC_FIELD(NAME, TYPE);
    FOR_EACH_PUBLIC_FIELD
#undef X
}
#endif