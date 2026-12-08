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

#include <Shared/Component/PlayerInfo.h>

#include <stdlib.h>
#include <string.h>

#ifdef RR_SERVER
#include <pthread.h>
#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>

#include <Server/Client.h>
#endif
#include <Shared/Api.h>
#include <Shared/Component/Health.h>
#include <Shared/Rivet.h>
#include <Shared/SimulationCommon.h>
#include <Shared/StaticData.h>
#include <Shared/pb.h>

#define FOR_EACH_PUBLIC_FIELD                                                  \
    X(camera_y, float32)                                                       \
    X(camera_fov, float32)                                                     \
    X(flower_id, varuint)                                                      \
    X(camera_x, float32)                                                       \
    X(slot_count, varuint)                                                     \
    X(squad_pos, uint8)                                                        \
    X(arena, varuint)                                                          \
    X(spectate_target, varuint)                                                \
    X(crown_reload_speed, float32)                                             \
    X(sub_flower_id, varuint)                                                  \
    X(active_split_index, uint8)                                               \
    X(soul_splitter_active, uint8)                                             \
    X(petal_attract_range, float32)

enum
{
    state_flags_flower_id = 1ULL << 0,
    state_flags_camera_fov = 1ULL << 1,
    state_flags_camera_x = 1ULL << 2,
    state_flags_slot_count = 1ULL << 3,
    state_flags_squad_pos = 1ULL << 4,
    state_flags_arena = 1ULL << 5,
    state_flags_camera_y = 1ULL << 6,
    state_flags_petals_collected = 1ULL << 7,
    state_flags_petals = 1ULL << 8,
    state_flags_spectate_target = 1ULL << 9,
    state_flags_crown_reload_speed = 1ULL << 10,
    state_flags_sub_flower_id = 1ULL << 11,
    state_flags_active_split_index = 1ULL << 12,
    state_flags_soul_splitter_active = 1ULL << 13,
    state_flags_petal_attract_range = 1ULL << 14,
    state_flags_all = (1ULL << 15) - 1
};

#ifdef RR_SERVER
void rr_component_player_info_mark_petals_dirty(struct rr_component_player_info *this)
{
    this->protocol_state |= state_flags_petals;
}
#endif

void rr_component_player_info_init(struct rr_component_player_info *this,
                                   struct rr_simulation *simulation)
{
    memset(this, 0, sizeof *this);
    this->camera_fov = RR_BASE_FOV;
    RR_SERVER_ONLY(this->modifiers.drop_pickup_radius = 25;)
    this->collected_this_run =
        malloc(rr_petal_id_max * rr_rarity_id_max * sizeof(uint32_t));
    memset(this->collected_this_run, 0,
           rr_petal_id_max * rr_rarity_id_max * sizeof(uint32_t));
#ifdef RR_SERVER
    this->entities_in_view = malloc(RR_BITSET_ROUND(RR_MAX_ENTITY_COUNT));
    memset(this->entities_in_view, 0, RR_BITSET_ROUND(RR_MAX_ENTITY_COUNT));
#endif
}

#ifdef RR_SERVER
#include <Server/Simulation.h>
#include <Server/Squad.h>
#endif

void rr_component_player_info_free(struct rr_component_player_info *this,
                                   struct rr_simulation *simulation)
{
    free(this->collected_this_run);
#ifdef RR_SERVER
    free(this->entities_in_view);
    if (rr_simulation_entity_alive(simulation, this->flower_id))
        rr_simulation_request_entity_deletion(simulation, this->flower_id);
    if (rr_simulation_entity_alive(simulation, this->sub_flower_id))
        rr_simulation_request_entity_deletion(simulation, this->sub_flower_id);
#endif
}

#ifdef RR_SERVER
static inline struct rr_component_player_info_petal_slot *
get_player_info_slot_by_pos(struct rr_component_player_info *this, uint8_t pos)
{
    if (pos < RR_MAX_SLOT_COUNT)
        return &this->slots[pos];
    if (pos < RR_MAX_SLOT_COUNT * 2)
        return &this->secondary_slots[pos - RR_MAX_SLOT_COUNT];
    if (pos < RR_MAX_SLOT_COUNT * 3)
        return &this->sub_slots[pos - RR_MAX_SLOT_COUNT * 2];
    return &this->sub_secondary_slots[pos - RR_MAX_SLOT_COUNT * 3];
}

void rr_component_player_info_set_slot_cd(struct rr_component_player_info *this,
                                          uint8_t pos, uint8_t cd)
{
    struct rr_component_player_info_petal_slot *slot = get_player_info_slot_by_pos(this, pos);
    this->protocol_state |=
        (slot->client_cooldown != cd) * state_flags_petals;
    slot->client_cooldown = cd;
}

void rr_component_player_info_set_slot_hp(struct rr_component_player_info *this,
                                          uint8_t pos, uint8_t hp)
{
    struct rr_component_player_info_petal_slot *slot = get_player_info_slot_by_pos(this, pos);
    this->protocol_state |=
        (slot->client_health != hp) * state_flags_petals;
    slot->client_health = hp;
}

void rr_component_player_info_set_slot_stack(
    struct rr_component_player_info *this, uint8_t pos, uint8_t stack)
{
    struct rr_component_player_info_petal_slot *slot = get_player_info_slot_by_pos(this, pos);
    this->protocol_state |=
        (slot->client_stack != stack) * state_flags_petals;
    slot->client_stack = stack;
}

void rr_component_player_info_set_update_loot(
    struct rr_component_player_info *this)
{
    this->protocol_state |= state_flags_petals_collected;
}

void rr_component_player_info_petal_swap(struct rr_component_player_info *this,
                                         struct rr_simulation *simulation,
                                         uint8_t pos)
{
    if (pos >= RR_MAX_SLOT_COUNT) return;
    struct rr_component_player_info_petal_slot *slot =
        (this->active_split_index == 1) ? &this->sub_slots[pos] : &this->slots[pos];
    struct rr_component_player_info_petal_slot *s_slot =
        (this->active_split_index == 1) ? &this->sub_secondary_slots[pos] : &this->secondary_slots[pos];
    for (uint32_t i = 0; i < slot->count; ++i)
    {
        EntityHash id = slot->petals[i].entity_hash;
        if (id != RR_NULL_ENTITY && rr_simulation_has_entity(simulation, id))
        {
            if (!rr_simulation_has_player_info(simulation, id) &&
                !rr_simulation_has_flower(simulation, id))
                rr_simulation_request_entity_deletion(simulation, id);
            else
                puts("would crash");
            slot->petals[i].entity_hash = RR_NULL_ENTITY;
        }
    }
    uint8_t temp = slot->id;
    slot->id = s_slot->id;
    s_slot->id = temp;
    temp = slot->rarity;
    slot->rarity = s_slot->rarity;
    s_slot->rarity = temp;

    slot->count = RR_PETAL_DATA[slot->id].count[slot->rarity];
    for (uint32_t i = 0; i < slot->count; ++i)
        slot->petals[i].cooldown_ticks = RR_PETAL_DATA[slot->id].cooldown + 25;
    this->totem_stacks[pos] = 0;
    for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
        this->totem_stack_ticks[pos][i] = 0;
    this->protocol_state |= state_flags_petals;
}

void rr_component_player_info_swap_slots(struct rr_component_player_info *this,
                                         struct rr_simulation *simulation,
                                         uint8_t inventory_a, uint8_t slot_a,
                                         uint8_t inventory_b, uint8_t slot_b)
{
    if (slot_a >= RR_MAX_SLOT_COUNT || slot_b >= RR_MAX_SLOT_COUNT)
        return;
    struct rr_component_player_info_petal_slot *a;
    struct rr_component_player_info_petal_slot *b;
    if (this->active_split_index == 1)
    {
        a = inventory_a ? &this->sub_secondary_slots[slot_a] : &this->sub_slots[slot_a];
        b = inventory_b ? &this->sub_secondary_slots[slot_b] : &this->sub_slots[slot_b];
    }
    else
    {
        a = inventory_a ? &this->secondary_slots[slot_a] : &this->slots[slot_a];
        b = inventory_b ? &this->secondary_slots[slot_b] : &this->slots[slot_b];
    }
    if (a == b) return;

    if (!inventory_a)
        for (uint32_t i = 0; i < a->count; ++i)
            if (a->petals[i].entity_hash != RR_NULL_ENTITY &&
                rr_simulation_has_entity(simulation, a->petals[i].entity_hash))
            {
                if (!rr_simulation_has_player_info(
                        simulation, a->petals[i].entity_hash) &&
                    !rr_simulation_has_flower(
                        simulation, a->petals[i].entity_hash))
                    rr_simulation_request_entity_deletion(
                        simulation, a->petals[i].entity_hash);
                a->petals[i].entity_hash = RR_NULL_ENTITY;
            }
    if (!inventory_b)
        for (uint32_t i = 0; i < b->count; ++i)
            if (b->petals[i].entity_hash != RR_NULL_ENTITY &&
                rr_simulation_has_entity(simulation, b->petals[i].entity_hash))
            {
                if (!rr_simulation_has_player_info(
                        simulation, b->petals[i].entity_hash) &&
                    !rr_simulation_has_flower(
                        simulation, b->petals[i].entity_hash))
                    rr_simulation_request_entity_deletion(
                        simulation, b->petals[i].entity_hash);
                b->petals[i].entity_hash = RR_NULL_ENTITY;
            }

    uint8_t tmp_id = a->id, tmp_rarity = a->rarity;
    a->id = b->id;
    a->rarity = b->rarity;
    b->id = tmp_id;
    b->rarity = tmp_rarity;

    this->totem_stacks[slot_a] = 0;
    for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
        this->totem_stack_ticks[slot_a][i] = 0;
    this->totem_stacks[slot_b] = 0;
    for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
        this->totem_stack_ticks[slot_b][i] = 0;

    if (!inventory_a)
    {
        a->count = RR_PETAL_DATA[a->id].count[a->rarity];
        for (uint32_t i = 0; i < a->count; ++i)
            a->petals[i].cooldown_ticks = RR_PETAL_DATA[a->id].cooldown + 25;
    }
    if (!inventory_b)
    {
        b->count = RR_PETAL_DATA[b->id].count[b->rarity];
        for (uint32_t i = 0; i < b->count; ++i)
            b->petals[i].cooldown_ticks = RR_PETAL_DATA[b->id].cooldown + 25;
    }

    this->protocol_state |= state_flags_petals;
}

void rr_component_player_info_set_slot(struct rr_component_player_info *this,
                                       struct rr_simulation *simulation,
                                       uint8_t slot, uint8_t id, uint8_t rarity)
{
    uint8_t is_secondary = slot >= RR_MAX_SLOT_COUNT;
    uint8_t slot_idx = slot % RR_MAX_SLOT_COUNT;
    struct rr_component_player_info_petal_slot *s;
    if (this->active_split_index == 1)
        s = is_secondary ? &this->sub_secondary_slots[slot_idx] : &this->sub_slots[slot_idx];
    else
        s = is_secondary ? &this->secondary_slots[slot_idx] : &this->slots[slot_idx];
    if (!is_secondary)
        for (uint32_t i = 0; i < s->count; ++i)
            if (s->petals[i].entity_hash != RR_NULL_ENTITY &&
                rr_simulation_has_entity(simulation, s->petals[i].entity_hash))
            {
                if (!rr_simulation_has_player_info(
                        simulation, s->petals[i].entity_hash) &&
                    !rr_simulation_has_flower(
                        simulation, s->petals[i].entity_hash))
                    rr_simulation_request_entity_deletion(
                        simulation, s->petals[i].entity_hash);
                s->petals[i].entity_hash = RR_NULL_ENTITY;
            }
    s->id = id;
    s->rarity = rarity;
    if (!is_secondary)
    {
        this->totem_stacks[slot_idx] = 0;
        for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
            this->totem_stack_ticks[slot_idx][i] = 0;
        s->count = RR_PETAL_DATA[id].count[rarity];
        for (uint32_t i = 0; i < s->count; ++i)
            s->petals[i].cooldown_ticks = RR_PETAL_DATA[id].cooldown + 25;
    }
    this->protocol_state |= state_flags_petals;
}

void rr_component_player_info_clear_slot(struct rr_component_player_info *this,
                                         struct rr_simulation *simulation,
                                         uint8_t slot)
{
    uint8_t is_secondary = slot >= RR_MAX_SLOT_COUNT;
    uint8_t slot_idx = slot % RR_MAX_SLOT_COUNT;
    struct rr_component_player_info_petal_slot *s;
    if (this->active_split_index == 1)
        s = is_secondary ? &this->sub_secondary_slots[slot_idx] : &this->sub_slots[slot_idx];
    else
        s = is_secondary ? &this->secondary_slots[slot_idx] : &this->slots[slot_idx];
    if (!is_secondary)
        for (uint32_t i = 0; i < s->count; ++i)
            if (s->petals[i].entity_hash != RR_NULL_ENTITY &&
                rr_simulation_has_entity(simulation, s->petals[i].entity_hash))
            {
                if (!rr_simulation_has_player_info(
                        simulation, s->petals[i].entity_hash) &&
                    !rr_simulation_has_flower(
                        simulation, s->petals[i].entity_hash))
                    rr_simulation_request_entity_deletion(
                        simulation, s->petals[i].entity_hash);
                s->petals[i].entity_hash = RR_NULL_ENTITY;
            }
    s->id = 0;
    s->rarity = 0;
    if (!is_secondary)
    {
        this->totem_stacks[slot_idx] = 0;
        for (uint8_t i = 0; i < RR_TOTEM_MAX_STACKS; ++i)
            this->totem_stack_ticks[slot_idx][i] = 0;
        s->count = 0;
    }
    this->protocol_state |= state_flags_petals;
}

void rr_component_player_info_reset_petals(struct rr_component_player_info *this,
                                           struct rr_simulation *simulation)
{
    struct rr_component_player_info_petal_slot *target_slots =
        (this->active_split_index == 1) ? this->sub_slots : this->slots;
    for (uint64_t i = 0; i < this->slot_count; ++i)
    {
        struct rr_component_player_info_petal_slot *slot = &target_slots[i];
        if (slot->id == 0) continue;
        uint32_t slot_cd = RR_PETAL_DATA[slot->id].cooldown;
        for (uint32_t inner = 0; inner < slot->count; ++inner)
        {
            if (slot->petals[inner].entity_hash != RR_NULL_ENTITY)
            {
                if (rr_simulation_entity_alive(simulation, slot->petals[inner].entity_hash))
                    rr_simulation_request_entity_deletion(simulation, slot->petals[inner].entity_hash);
                slot->petals[inner].entity_hash = RR_NULL_ENTITY;
            }
            slot->petals[inner].cooldown_ticks = slot_cd;
        }
        this->totem_stacks[i] = 0;
        for (uint8_t t = 0; t < RR_TOTEM_MAX_STACKS; ++t)
            this->totem_stack_ticks[i][t] = 0;
    }
    this->protocol_state |= state_flags_petals;
}

void rr_component_player_info_write(struct rr_component_player_info *this,
                                    struct proto_bug *encoder, int is_creation,
                                    struct rr_component_player_info *client)
{
    uint64_t state = this->protocol_state | (state_flags_all * is_creation);
    if (this->parent_id != client->parent_id)
        state &= ~(state_flags_petals | state_flags_petals_collected);
    proto_bug_write_varuint(encoder, state, "player_info component state");
#define X(NAME, TYPE) RR_ENCODE_PUBLIC_FIELD(NAME, TYPE);
    FOR_EACH_PUBLIC_FIELD
#undef X
    if (state & state_flags_petals)
    {
        for (uint32_t i = 0; i < this->slot_count; ++i)
        {
            proto_bug_write_uint8(encoder, this->slots[i].id, "p_id");
            proto_bug_write_uint8(encoder, this->slots[i].rarity, "p_rar");
            proto_bug_write_uint8(encoder, this->slots[i].client_cooldown,
                                  "p_ccd");
            proto_bug_write_uint8(encoder, this->slots[i].client_health,
                                  "p_chp");
            proto_bug_write_uint8(encoder, this->slots[i].client_stack,
                                  "p_stk");

            proto_bug_write_uint8(encoder, this->secondary_slots[i].id, "p_id2");
            proto_bug_write_uint8(encoder, this->secondary_slots[i].rarity,
                                  "p_rar2");
            proto_bug_write_uint8(encoder, this->secondary_slots[i].client_cooldown,
                                  "p_ccd2");
            proto_bug_write_uint8(encoder, this->secondary_slots[i].client_health,
                                  "p_chp2");
            proto_bug_write_uint8(encoder, this->secondary_slots[i].client_stack,
                                  "p_stk2");

            proto_bug_write_uint8(encoder, this->sub_slots[i].id, "p_sub_id");
            proto_bug_write_uint8(encoder, this->sub_slots[i].rarity, "p_sub_rar");
            proto_bug_write_uint8(encoder, this->sub_slots[i].client_cooldown,
                                  "p_sub_ccd");
            proto_bug_write_uint8(encoder, this->sub_slots[i].client_health,
                                  "p_sub_chp");
            proto_bug_write_uint8(encoder, this->sub_slots[i].client_stack,
                                  "p_sub_stk");

            proto_bug_write_uint8(encoder, this->sub_secondary_slots[i].id, "p_sub_id2");
            proto_bug_write_uint8(encoder, this->sub_secondary_slots[i].rarity,
                                  "p_sub_rar2");
            proto_bug_write_uint8(encoder, this->sub_secondary_slots[i].client_cooldown,
                                  "p_sub_ccd2");
            proto_bug_write_uint8(encoder, this->sub_secondary_slots[i].client_health,
                                  "p_sub_chp2");
            proto_bug_write_uint8(encoder, this->sub_secondary_slots[i].client_stack,
                                  "p_sub_stk2");
        }
    }
    if (state & state_flags_petals_collected)
    {
        for (uint32_t id = 1; id < rr_petal_id_max; ++id)
        {
            for (uint32_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
            {
                if (this->collected_this_run[id * rr_rarity_id_max + rarity] ==
                    0)
                    continue;
                proto_bug_write_uint8(encoder, id, "dr_id");
                proto_bug_write_uint8(encoder, rarity, "dr_rar");
                proto_bug_write_varuint(
                    encoder,
                    this->collected_this_run[id * rr_rarity_id_max + rarity],
                    "dr_cnt");
            }
        }
        proto_bug_write_uint8(encoder, 0, "dr_id");
    }
}

RR_DEFINE_PUBLIC_FIELD(player_info, float, camera_x)
RR_DEFINE_PUBLIC_FIELD(player_info, float, camera_y)
RR_DEFINE_PUBLIC_FIELD(player_info, float, camera_fov)
RR_DEFINE_PUBLIC_FIELD(player_info, uint32_t, slot_count)
RR_DEFINE_PUBLIC_FIELD(player_info, EntityHash, flower_id);
RR_DEFINE_PUBLIC_FIELD(player_info, EntityIdx, arena);
RR_DEFINE_PUBLIC_FIELD(player_info, uint8_t, squad_pos);
RR_DEFINE_PUBLIC_FIELD(player_info, EntityHash, spectate_target);
RR_DEFINE_PUBLIC_FIELD(player_info, float, crown_reload_speed);
RR_DEFINE_PUBLIC_FIELD(player_info, EntityHash, sub_flower_id);
RR_DEFINE_PUBLIC_FIELD(player_info, uint8_t, active_split_index);
RR_DEFINE_PUBLIC_FIELD(player_info, uint8_t, soul_splitter_active);
RR_DEFINE_PUBLIC_FIELD(player_info, float, petal_attract_range);
#endif

#ifdef RR_CLIENT
void rr_component_player_info_read(struct rr_component_player_info *this,
                                   struct proto_bug *encoder)
{
    uint64_t state =
        proto_bug_read_varuint(encoder, "player_info component state");
#define X(NAME, TYPE) RR_DECODE_PUBLIC_FIELD(NAME, TYPE);
    FOR_EACH_PUBLIC_FIELD
#undef X
    if (state & state_flags_petals)
    {
        for (uint32_t i = 0; i < this->slot_count; ++i)
        {
            this->slots[i].id = proto_bug_read_uint8(encoder, "p_id");
            this->slots[i].rarity = proto_bug_read_uint8(encoder, "p_rar");
            this->slots[i].client_cooldown =
                proto_bug_read_uint8(encoder, "p_ccd");
            this->slots[i].client_health =
                proto_bug_read_uint8(encoder, "p_chp");
            this->slots[i].client_stack =
                proto_bug_read_uint8(encoder, "p_stk");

            this->secondary_slots[i].id = proto_bug_read_uint8(encoder, "p_id2");
            this->secondary_slots[i].rarity =
                proto_bug_read_uint8(encoder, "p_rar2");
            this->secondary_slots[i].client_cooldown =
                proto_bug_read_uint8(encoder, "p_ccd2");
            this->secondary_slots[i].client_health =
                proto_bug_read_uint8(encoder, "p_chp2");
            this->secondary_slots[i].client_stack =
                proto_bug_read_uint8(encoder, "p_stk2");

            this->sub_slots[i].id = proto_bug_read_uint8(encoder, "p_sub_id");
            this->sub_slots[i].rarity = proto_bug_read_uint8(encoder, "p_sub_rar");
            this->sub_slots[i].client_cooldown =
                proto_bug_read_uint8(encoder, "p_sub_ccd");
            this->sub_slots[i].client_health =
                proto_bug_read_uint8(encoder, "p_sub_chp");
            this->sub_slots[i].client_stack =
                proto_bug_read_uint8(encoder, "p_sub_stk");

            this->sub_secondary_slots[i].id = proto_bug_read_uint8(encoder, "p_sub_id2");
            this->sub_secondary_slots[i].rarity =
                proto_bug_read_uint8(encoder, "p_sub_rar2");
            this->sub_secondary_slots[i].client_cooldown =
                proto_bug_read_uint8(encoder, "p_sub_ccd2");
            this->sub_secondary_slots[i].client_health =
                proto_bug_read_uint8(encoder, "p_sub_chp2");
            this->sub_secondary_slots[i].client_stack =
                proto_bug_read_uint8(encoder, "p_sub_stk2");
        }
    }
    if (state & state_flags_petals_collected)
    {
        uint8_t id = proto_bug_read_uint8(encoder, "dr_id");
        while (id)
        {
            uint8_t rarity = proto_bug_read_uint8(encoder, "dr_rar");
            this->collected_this_run[id * rr_rarity_id_max + rarity] =
                proto_bug_read_varuint(encoder, "dr_cnt");
            id = proto_bug_read_uint8(encoder, "dr_id");
        }
    }
}
#endif