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

#pragma once

#include <math.h>
#include <stdint.h>

#include <Shared/Component/Common.h>
#include <Shared/Entity.h>
#include <Shared/Utilities.h>

struct rr_simulation;
struct proto_bug;
RR_CLIENT_ONLY(struct rr_renderer;)
RR_SERVER_ONLY(struct rr_component_player_info;)

#define RR_HEALTH_FLAG_INVULNERABLE 8

struct rr_component_health
{
    float health;
    float phantom_health;
    RR_CLIENT_ONLY(float health_last_tick;)
    RR_CLIENT_ONLY(float lerp_health;)
    RR_CLIENT_ONLY(float lerp_prev_health;)
    RR_CLIENT_ONLY(float prev_health_animation;)
    RR_CLIENT_ONLY(float lerp_phantom_health;)
    float max_health;
    RR_CLIENT_ONLY(float damage_animation;)
    RR_SERVER_ONLY(float damage;)
    RR_SERVER_ONLY(float secondary_damage;)
    RR_SERVER_ONLY(float damage_reduction;)
    RR_SERVER_ONLY(float damage_reduction_ratio;)
    RR_SERVER_ONLY(float poison;)
    RR_SERVER_ONLY(uint16_t poison_ticks;)
    RR_SERVER_ONLY(float burn;)
    RR_SERVER_ONLY(uint16_t burn_ticks;)
    RR_SERVER_ONLY(uint8_t burn_timer;)
    EntityIdx parent_id;
    uint8_t flags;
    RR_SERVER_ONLY(uint8_t protocol_state;)
    RR_CLIENT_ONLY(uint8_t prev_flags;)
    RR_SERVER_ONLY(uint8_t damage_paused;)
    RR_SERVER_ONLY(float squad_damage_counter[RR_SQUAD_COUNT];)
    RR_SERVER_ONLY(float gradually_healed;)
    RR_SERVER_ONLY(uint8_t gradually_healed_ticks;)
    RR_SERVER_ONLY(float sponge_damage_pool;)
    RR_SERVER_ONLY(uint16_t sponge_remaining_ticks;)
    RR_SERVER_ONLY(float sponge_drain_rate;)
    RR_SERVER_ONLY(uint16_t sponge_max_ticks;)
    RR_SERVER_ONLY(EntityHash cotton_hash;)
    RR_SERVER_ONLY(float cotton_absorb_pool;)
    RR_SERVER_ONLY(uint8_t cotton_active;)
    RR_SERVER_ONLY(uint8_t cotton_has_spawned;)
};

void rr_component_health_init(struct rr_component_health *,
                              struct rr_simulation *);
void rr_component_health_free(struct rr_component_health *,
                              struct rr_simulation *);

RR_SERVER_ONLY(void rr_component_health_write(
                   struct rr_component_health *, struct proto_bug *, int,
                   struct rr_component_player_info *);)
RR_CLIENT_ONLY(void rr_component_health_read(struct rr_component_health *,
                                             struct proto_bug *);)

RR_DECLARE_PUBLIC_FIELD(health, float, health)
RR_DECLARE_PUBLIC_FIELD(health, float, max_health)
RR_DECLARE_PUBLIC_FIELD(health, uint8_t, flags)
RR_SERVER_ONLY(void rr_component_health_set_phantom_health(
                   struct rr_component_health *, float);)
RR_SERVER_ONLY(void rr_component_health_do_damage(struct rr_simulation *,
                                                  struct rr_component_health *,
                                                  EntityIdx, float, uint8_t);)

static inline uint16_t rr_sponge_encode_damage(float pool)
{
    if (pool <= 0.001f)
        return 0;
    if (pool <= 30000.0f)
        return (uint16_t)roundf(pool);
    if (pool >= 1000000.0f)
        return 65535;
    return (uint16_t)(30000.0f + roundf((pool - 30000.0f) / 30.0f));
}

static inline float rr_sponge_decode_damage(uint8_t chp, uint8_t cstk)
{
    uint16_t enc = ((uint16_t)chp << 8) | (uint16_t)cstk;
    if (enc == 0)
        return 0.0f;
    if (enc <= 30000)
        return (float)enc;
    return 30000.0f + (float)(enc - 30000) * 30.0f;
}
