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

#include <stdlib.h>
#include <time.h>

#include <Server/Client.h>
#include <Server/Server.h>
#include <Server/Simulation.h>

struct drop_pick_up_captures
{
    struct rr_simulation *simulation;
    struct rr_component_player_info *player_info;
    struct rr_component_physical *flower_physical;
    float pickup_dist;
    uint8_t client_idx;
};

static void drop_vacuum_cb(EntityIdx entity, void *_captures)
{
    struct drop_pick_up_captures *captures = _captures;
    struct rr_simulation *this = captures->simulation;
    if (!rr_simulation_has_drop(this, entity))
        return;

    struct rr_component_drop *drop = rr_simulation_get_drop(this, entity);
    if (drop->ticks_until_despawn > 25 * 10 * (drop->rarity + 1) - 10)
        return;
    if (drop->ticks_until_despawn == 0)
        return;

    if (rr_bitset_get_bit(drop->can_be_picked_up_by, captures->client_idx) ==
        0)
        return;
    if (rr_bitset_get_bit(drop->picked_up_by, captures->client_idx))
        return;

    struct rr_component_physical *physical =
        rr_simulation_get_physical(this, entity);
    struct rr_vector delta = {physical->x - captures->flower_physical->x,
                              physical->y - captures->flower_physical->y};
    if (rr_vector_magnitude_cmp(&delta, captures->pickup_dist +
                                           physical->radius) == 1)
        return;

    struct rr_component_player_info *player_info = captures->player_info;
    if (player_info->drops_this_tick_size >= RR_MAX_SLOT_COUNT)
        return; // tran bo dem tick nay, de danh tick sau (khong mat)
    rr_bitset_set(drop->picked_up_by, captures->client_idx);

    uint32_t count = drop->count;

    player_info->collected_this_run[drop->id * rr_rarity_id_max +
                                    drop->rarity] += count;
    rr_component_player_info_set_update_loot(player_info);
    player_info->drops_this_tick[player_info->drops_this_tick_size].id =
        drop->id;
    player_info->drops_this_tick[player_info->drops_this_tick_size].rarity =
        drop->rarity;
    player_info->drops_this_tick[player_info->drops_this_tick_size].count =
        count;
    ++player_info->drops_this_tick_size;
}

static void drop_pick_up(EntityIdx entity, void *_captures)
{
    struct rr_simulation *this = _captures;
    if (is_dead_flower(this, entity))
        return;

    struct rr_component_relations *flower_relations =
        rr_simulation_get_relations(this, entity);
    struct rr_component_player_info *player_info =
        rr_simulation_get_player_info(this, flower_relations->owner);
    if (rr_simulation_entity_alive(this, flower_relations->owner) == 0)
        return;
    if (player_info->client->disconnected)
        return;

    struct rr_component_physical *flower_physical =
        rr_simulation_get_physical(this, entity);
    if (flower_physical->bubbling_to_death)
        return;

    // Magnet hut SACH: tat ca drop trong pickup radius deu bi hut 1 lan,
    // khong nhat tung cuc gan nhat nua. Radius van theo cong thuc cu
    // (flower radius + drop_pickup_radius, magnet chi mo rong range).
    struct rr_component_arena *arena =
        rr_simulation_get_arena(this, flower_physical->arena);
    struct drop_pick_up_captures captures;
    captures.simulation = this;
    captures.player_info = player_info;
    captures.flower_physical = flower_physical;
    captures.pickup_dist =
        flower_physical->radius + player_info->modifiers.drop_pickup_radius;
    captures.client_idx = player_info->client - this->server->clients;
    rr_spatial_hash_query(&arena->spatial_hash, flower_physical->x,
                          flower_physical->y, captures.pickup_dist,
                          captures.pickup_dist, &captures, drop_vacuum_cb);
}

static void drop_despawn_tick(EntityIdx entity, void *_captures)
{
    struct rr_simulation *this = _captures;
    struct rr_component_drop *drop = rr_simulation_get_drop(this, entity);

    // Kiem tra neu tat ca nguoi choi co the nhat deu da nhat roi
    uint8_t has_eligible = 0;
    uint8_t all_picked = 1;
    for (uint32_t k = 0; k < RR_BITSET_ROUND(RR_MAX_CLIENT_COUNT); ++k)
    {
        if (drop->can_be_picked_up_by[k] != 0)
            has_eligible = 1;
        if ((drop->can_be_picked_up_by[k] & ~drop->picked_up_by[k]) != 0)
        {
            all_picked = 0;
            break;
        }
    }
    // Neu da nhat xong het, giu toi da 2 tick de client nhan goi animation hut roi xoa ngay
    if (has_eligible && all_picked && drop->ticks_until_despawn > 2)
    {
        drop->ticks_until_despawn = 2;
    }

    if (drop->ticks_until_despawn == 0)
    {
        rr_simulation_request_entity_deletion(this, entity);
        return;
    }
    --drop->ticks_until_despawn;
}

static void drop_merge_all(struct rr_simulation *this)
{
    for (uint32_t i = 0; i < this->drop_count; ++i)
    {
        EntityIdx a = this->drop_vector[i];
        if (rr_bitset_get_bit(this->pending_deletions, a))
            continue;
        if (!rr_simulation_has_drop(this, a) || !rr_simulation_has_physical(this, a))
            continue;
        struct rr_component_drop *drop_a = rr_simulation_get_drop(this, a);
        struct rr_component_physical *phys_a = rr_simulation_get_physical(this, a);
        if (drop_a->ticks_until_despawn == 0)
            continue;

        // TUYET DOI KHONG GOP VAO DROP DA BI NHAT!
        uint8_t a_picked = 0;
        for (uint32_t k = 0; k < RR_BITSET_ROUND(RR_MAX_CLIENT_COUNT); ++k)
        {
            if (drop_a->picked_up_by[k] != 0)
            {
                a_picked = 1;
                break;
            }
        }
        if (a_picked)
            continue;

        for (uint32_t j = i + 1; j < this->drop_count; ++j)
        {
            EntityIdx b = this->drop_vector[j];
            if (rr_bitset_get_bit(this->pending_deletions, b))
                continue;
            if (!rr_simulation_has_drop(this, b) || !rr_simulation_has_physical(this, b))
                continue;
            struct rr_component_drop *drop_b = rr_simulation_get_drop(this, b);
            struct rr_component_physical *phys_b = rr_simulation_get_physical(this, b);
            if (drop_b->ticks_until_despawn == 0)
                continue;

            // TUYET DOI KHONG GOP DROP B NEU DA BI NHAT!
            uint8_t b_picked = 0;
            for (uint32_t k = 0; k < RR_BITSET_ROUND(RR_MAX_CLIENT_COUNT); ++k)
            {
                if (drop_b->picked_up_by[k] != 0)
                {
                    b_picked = 1;
                    break;
                }
            }
            if (b_picked)
                continue;

            // Phai cung arena, cung loai petal (id) va cung pham cap (rarity)
            if (phys_a->arena != phys_b->arena)
                continue;
            if (drop_a->id != drop_b->id || drop_a->rarity != drop_b->rarity)
                continue;

            // Khoang cach xung quanh trong vong 75 don vi
            float dx = phys_a->x - phys_b->x;
            float dy = phys_a->y - phys_b->y;
            if (dx * dx + dy * dy <= 75.0f * 75.0f)
            {
                // Gop b vao a: tang count, cap nhat thoi gian bien mat va quyen nhat
                rr_component_drop_set_count(drop_a, drop_a->count + drop_b->count);
                if (drop_b->ticks_until_despawn > drop_a->ticks_until_despawn)
                    drop_a->ticks_until_despawn = drop_b->ticks_until_despawn;
                for (uint32_t k = 0; k < RR_BITSET_ROUND(RR_MAX_CLIENT_COUNT); ++k)
                {
                    drop_a->can_be_picked_up_by[k] |= drop_b->can_be_picked_up_by[k];
                }
                rr_simulation_request_entity_deletion(this, b);
            }
        }
    }
}

void rr_system_drops_tick(struct rr_simulation *this)
{
    drop_merge_all(this);
    rr_simulation_for_each_drop(this, this, drop_despawn_tick);
    rr_simulation_for_each_flower(this, this, drop_pick_up);
}
