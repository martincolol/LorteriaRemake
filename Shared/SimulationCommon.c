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

#include <Shared/SimulationCommon.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Shared/Bitset.h>
#include <Shared/Utilities.h>

int rr_simulation_has_entity(struct rr_simulation *this, EntityIdx entity)
{
    return this->entity_tracker[entity] & 1;
}

void rr_simulation_request_entity_deletion(struct rr_simulation *this,
                                           EntityIdx entity)
{
#ifndef NDEBUG
    printf("<rr_simulation::request_delete::%u>\n", entity);
#endif
    assert(rr_simulation_has_entity(this, entity));
    rr_bitset_set(this->pending_deletions, entity);
}

void __rr_simulation_pending_deletion_free_components(uint64_t i,
                                                      void *captures)
{
    struct rr_simulation *this = captures;
    assert(rr_simulation_has_entity(this, i));
    if (rr_simulation_has_mob(this, i))
        rr_component_mob_free(rr_simulation_get_mob(this, i), this, i);
    if (rr_simulation_has_ai(this, i))
        rr_component_ai_free(rr_simulation_get_ai(this, i), this);
    if (rr_simulation_has_flower(this, i))
        rr_component_flower_free(rr_simulation_get_flower(this, i), this);
    if (rr_simulation_has_centipede(this, i))
        rr_component_centipede_free(rr_simulation_get_centipede(this, i),
                                    this);
    if (rr_simulation_has_web(this, i))
        rr_component_web_free(rr_simulation_get_web(this, i), this);
    if (rr_simulation_has_health(this, i))
        rr_component_health_free(rr_simulation_get_health(this, i), this);
    if (rr_simulation_has_arena(this, i))
        rr_component_arena_free(rr_simulation_get_arena(this, i), this);
    if (rr_simulation_has_relations(this, i))
        rr_component_relations_free(rr_simulation_get_relations(this, i),
                                    this);
    if (rr_simulation_has_physical(this, i))
        rr_component_physical_free(rr_simulation_get_physical(this, i), this);
    if (rr_simulation_has_drop(this, i))
        rr_component_drop_free(rr_simulation_get_drop(this, i), this);
    if (rr_simulation_has_player_info(this, i))
        rr_component_player_info_free(
            rr_simulation_get_player_info(this, i), this);
    if (rr_simulation_has_petal(this, i))
        rr_component_petal_free(rr_simulation_get_petal(this, i), this);
    if (rr_simulation_has_nest(this, i))
        rr_component_nest_free(rr_simulation_get_nest(this, i), this);
}

void __rr_simulation_pending_deletion_unset_entity(uint64_t i, void *captures)
{
    struct rr_simulation *this = captures;
    assert(rr_simulation_has_entity(this, i));
#ifndef NDEBUG
    RR_SERVER_ONLY(printf("<rr_simulation::deletion::%lu>\n", i);)
#endif

    this->entity_tracker[(EntityIdx)i] = 0;
}

void rr_simulation_create_component_vectors(struct rr_simulation *this)
{
#define XX(COMPONENT, ID) this->COMPONENT##_count = 0;
    RR_FOR_EACH_COMPONENT;
#undef XX
    for (EntityIdx entity = 1; entity < RR_MAX_ENTITY_COUNT; ++entity)
    {
        if (!(this->entity_tracker[entity] & 1))
            continue;
#define XX(COMPONENT, ID)                                                      \
    if (this->entity_tracker[entity] & (1 << ID))                              \
        this->COMPONENT##_vector[this->COMPONENT##_count++] = entity;
RR_FOR_EACH_COMPONENT;
#undef XX
    }
}

RR_SERVER_ONLY(
uint8_t rr_relations_friendly(struct rr_simulation *sim, EntityIdx a, EntityIdx b)
{
    struct rr_component_relations *ra = rr_simulation_get_relations(sim, a);
    struct rr_component_relations *rb = rr_simulation_get_relations(sim, b);
    if (is_same_team(ra->team, rb->team))
        return 1;
    if (ra->root_owner == RR_NULL_ENTITY || rb->root_owner == RR_NULL_ENTITY)
        return 0;
    EntityIdx idx_a = (EntityIdx)ra->root_owner;
    EntityIdx idx_b = (EntityIdx)rb->root_owner;
    if (!rr_simulation_has_entity(sim, idx_a) || !rr_simulation_has_entity(sim, idx_b))
        return 0;
    if (!rr_simulation_has_player_info(sim, idx_a) || !rr_simulation_has_player_info(sim, idx_b))
        return 0;
    struct rr_component_player_info *pa = rr_simulation_get_player_info(sim, idx_a);
    struct rr_component_player_info *pb = rr_simulation_get_player_info(sim, idx_b);
    return pa->squad == pb->squad;
}
)

void rr_simulation_for_each_entity(struct rr_simulation *this,
                                    void *user_captures,
                                    void (*cb)(EntityIdx, void *))
{

    for (uint64_t i = 1; i < RR_MAX_ENTITY_COUNT; ++i)
        if (this->entity_tracker[i])
            cb(i, user_captures);
}

#define XX(COMPONENT, ID)                                                      \
    void rr_simulation_for_each_##COMPONENT(struct rr_simulation *this,        \
                                            void *user_captures,               \
                                            void (*cb)(EntityIdx, void *))     \
    {                                                                          \
        for (EntityIdx pos = 0; pos < this->COMPONENT##_count; ++pos)          \
            cb(this->COMPONENT##_vector[pos], user_captures);                  \
        return;                                                                \
    }                                                                          \
                                                                               \
    uint8_t rr_simulation_has_##COMPONENT(struct rr_simulation *this,          \
                                          EntityIdx entity)                    \
    {                                                                          \
        assert(rr_simulation_has_entity(this, entity));                        \
        return (this->entity_tracker[entity] >> ID) & 1;                       \
    }                                                                          \
    struct rr_component_##COMPONENT *rr_simulation_add_##COMPONENT(            \
        struct rr_simulation *this, EntityIdx entity)                          \
    {                                                                          \
        assert(rr_simulation_has_entity(this, entity));                        \
        this->entity_tracker[entity] |= (1 << ID);                             \
        rr_component_##COMPONENT##_init(&this->COMPONENT##_components[entity], \
                                        this);                                 \
        this->COMPONENT##_components[entity].parent_id = entity;               \
        this->COMPONENT##_vector[this->COMPONENT##_count++] = entity;          \
        return rr_simulation_get_##COMPONENT(this, entity);                    \
    }                                                                          \
    struct rr_component_##COMPONENT *rr_simulation_get_##COMPONENT(            \
        struct rr_simulation *this, EntityIdx entity)                          \
    {                                                                          \
        assert(rr_simulation_has_##COMPONENT(this, entity));                   \
        return &this->COMPONENT##_components[entity];                          \
    }
RR_FOR_EACH_COMPONENT;
#undef XX
