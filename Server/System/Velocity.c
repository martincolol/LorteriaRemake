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

#include <Server/Client.h>
#include <Server/Simulation.h>
#include <Shared/DesertWall.h>
#include <Shared/HellCreekWall.h>
#include <Shared/Entity.h>
#include <Shared/StaticData.h>
#include <Shared/Vector.h>

static inline bool is_rough_wall_at(struct rr_component_arena *arena, int32_t gx, int32_t gy)
{
    if (gx < 0 || gy < 0 || gx >= (int32_t)arena->maze->maze_dim || gy >= (int32_t)arena->maze->maze_dim)
        return true;
    return rr_component_arena_get_grid(arena, gx, gy)->difficulty == 0;
}

static inline float get_rough_wall_bump_v(uint8_t biome, int32_t edge_x, int32_t cell_y, float world_y, float grid_size)
{
    if (biome == rr_biome_id_hell_creek || biome == rr_biome_id_garden || biome == rr_biome_id_ocean || biome == rr_biome_id_halloween)
        return rr_hc_wall_bump_v(edge_x, cell_y, world_y, grid_size);
    return rr_desert_wall_bump_v(edge_x, cell_y, world_y, grid_size);
}

static inline float get_rough_wall_bump_h(uint8_t biome, int32_t cell_x, int32_t edge_y, float world_x, float grid_size)
{
    if (biome == rr_biome_id_hell_creek || biome == rr_biome_id_garden || biome == rr_biome_id_ocean || biome == rr_biome_id_halloween)
        return rr_hc_wall_bump_h(cell_x, edge_y, world_x, grid_size);
    return rr_desert_wall_bump_h(cell_x, edge_y, world_x, grid_size);
}

static void perform_internal_bound_check_rough(
    struct rr_component_arena *arena, float test_x, float test_y, int32_t x,
    int32_t y, struct rr_component_physical *physical)
{
    float maze_dim = arena->maze->grid_size;
    float r = physical->radius;
    uint8_t biome = arena->biome;

    // 1. Cardinal face checks with rough bump displacement
    if (is_rough_wall_at(arena, x - 1, y))
    {
        float bump = get_rough_wall_bump_v(biome, x, y, test_y, maze_dim);
        float edge = x * maze_dim + bump;
        if (test_x - edge < r)
        {
            test_x = edge + r;
            rr_vector_set(&physical->wall_collision, 1, 0);
            if (physical->velocity.x < 0) physical->velocity.x = 0;
            if (physical->collision_velocity.x < 0) physical->collision_velocity.x = 0;
        }
    }

    if (is_rough_wall_at(arena, x + 1, y))
    {
        float bump = get_rough_wall_bump_v(biome, x + 1, y, test_y, maze_dim);
        float edge = (x + 1) * maze_dim - bump;
        if (edge - test_x < r)
        {
            test_x = edge - r;
            rr_vector_set(&physical->wall_collision, -1, 0);
            if (physical->velocity.x > 0) physical->velocity.x = 0;
            if (physical->collision_velocity.x > 0) physical->collision_velocity.x = 0;
        }
    }

    if (is_rough_wall_at(arena, x, y - 1))
    {
        float bump = get_rough_wall_bump_h(biome, x, y, test_x, maze_dim);
        float edge = y * maze_dim + bump;
        if (test_y - edge < r)
        {
            test_y = edge + r;
            rr_vector_set(&physical->wall_collision, 0, 1);
            if (physical->velocity.y < 0) physical->velocity.y = 0;
            if (physical->collision_velocity.y < 0) physical->collision_velocity.y = 0;
        }
    }

    if (is_rough_wall_at(arena, x, y + 1))
    {
        float bump = get_rough_wall_bump_h(biome, x, y + 1, test_x, maze_dim);
        float edge = (y + 1) * maze_dim - bump;
        if (edge - test_y < r)
        {
            test_y = edge - r;
            rr_vector_set(&physical->wall_collision, 0, -1);
            if (physical->velocity.y > 0) physical->velocity.y = 0;
            if (physical->collision_velocity.y > 0) physical->collision_velocity.y = 0;
        }
    }

    // 2. Convex corner points (sharp 90-degree corner vertices)
    if (!is_rough_wall_at(arena, x - 1, y) && !is_rough_wall_at(arena, x, y - 1) && is_rough_wall_at(arena, x - 1, y - 1))
    {
        float vx = x * maze_dim;
        float vy = y * maze_dim;
        float dx = test_x - vx;
        float dy = test_y - vy;
        if (dx > 0 && dy > 0 && (dx * dx + dy * dy < r * r))
        {
            float d = sqrtf(dx * dx + dy * dy);
            float nx = (d > 0.001f) ? (dx / d) : 0.7071f;
            float ny = (d > 0.001f) ? (dy / d) : 0.7071f;
            test_x = vx + nx * r;
            test_y = vy + ny * r;
            float vn = physical->velocity.x * nx + physical->velocity.y * ny;
            if (vn < 0) { physical->velocity.x -= vn * nx; physical->velocity.y -= vn * ny; }
            rr_vector_set(&physical->wall_collision, nx, ny);
        }
    }

    if (!is_rough_wall_at(arena, x + 1, y) && !is_rough_wall_at(arena, x, y - 1) && is_rough_wall_at(arena, x + 1, y - 1))
    {
        float vx = (x + 1) * maze_dim;
        float vy = y * maze_dim;
        float dx = test_x - vx;
        float dy = test_y - vy;
        if (dx < 0 && dy > 0 && (dx * dx + dy * dy < r * r))
        {
            float d = sqrtf(dx * dx + dy * dy);
            float nx = (d > 0.001f) ? (dx / d) : -0.7071f;
            float ny = (d > 0.001f) ? (dy / d) : 0.7071f;
            test_x = vx + nx * r;
            test_y = vy + ny * r;
            float vn = physical->velocity.x * nx + physical->velocity.y * ny;
            if (vn < 0) { physical->velocity.x -= vn * nx; physical->velocity.y -= vn * ny; }
            rr_vector_set(&physical->wall_collision, nx, ny);
        }
    }

    if (!is_rough_wall_at(arena, x - 1, y) && !is_rough_wall_at(arena, x, y + 1) && is_rough_wall_at(arena, x - 1, y + 1))
    {
        float vx = x * maze_dim;
        float vy = (y + 1) * maze_dim;
        float dx = test_x - vx;
        float dy = test_y - vy;
        if (dx > 0 && dy < 0 && (dx * dx + dy * dy < r * r))
        {
            float d = sqrtf(dx * dx + dy * dy);
            float nx = (d > 0.001f) ? (dx / d) : 0.7071f;
            float ny = (d > 0.001f) ? (dy / d) : -0.7071f;
            test_x = vx + nx * r;
            test_y = vy + ny * r;
            float vn = physical->velocity.x * nx + physical->velocity.y * ny;
            if (vn < 0) { physical->velocity.x -= vn * nx; physical->velocity.y -= vn * ny; }
            rr_vector_set(&physical->wall_collision, nx, ny);
        }
    }

    if (!is_rough_wall_at(arena, x + 1, y) && !is_rough_wall_at(arena, x, y + 1) && is_rough_wall_at(arena, x + 1, y + 1))
    {
        float vx = (x + 1) * maze_dim;
        float vy = (y + 1) * maze_dim;
        float dx = test_x - vx;
        float dy = test_y - vy;
        if (dx < 0 && dy < 0 && (dx * dx + dy * dy < r * r))
        {
            float d = sqrtf(dx * dx + dy * dy);
            float nx = (d > 0.001f) ? (dx / d) : -0.7071f;
            float ny = (d > 0.001f) ? (dy / d) : -0.7071f;
            test_x = vx + nx * r;
            test_y = vy + ny * r;
            float vn = physical->velocity.x * nx + physical->velocity.y * ny;
            if (vn < 0) { physical->velocity.x -= vn * nx; physical->velocity.y -= vn * ny; }
            rr_vector_set(&physical->wall_collision, nx, ny);
        }
    }

    rr_component_physical_set_x(physical, test_x);
    rr_component_physical_set_y(physical, test_y);
}

static void perform_internal_bound_check_custom_grid(
    struct rr_component_arena *arena, float test_x, float test_y, int32_t x,
    int32_t y, struct rr_component_physical *physical)
{
    bool is_rough = (arena->biome == rr_biome_id_desert || arena->biome == rr_biome_id_hell_creek || arena->biome == rr_biome_id_garden || arena->biome == rr_biome_id_ocean || arena->biome == rr_biome_id_halloween);
    if (is_rough)
    {
        perform_internal_bound_check_rough(arena, test_x, test_y, x, y, physical);
        return;
    }

    // add a check for in-wall
    uint32_t size = arena->maze->maze_dim;
    float maze_dim = arena->maze->grid_size;

#define offset(a, b)                                                           \
    ((x + a < 0 || y + b < 0 || x + a >= size || y + b >= size)                \
         ? 0                                                                   \
         : rr_component_arena_get_grid(arena, x + a, y + b)->value)

#define curve_check(c_cell_x, c_cell_y)                                        \
    {                                                                          \
        struct rr_vector dist = {test_x - cx, test_y - cy};                    \
        float bump = 0.0f;                                                     \
        float r_bound = maze_dim - (inverse ? -bump : bump);                   \
        if (rr_vector_magnitude_cmp(&dist, r_bound - physical->radius) == 1 && \
            inverse == 0)                                                      \
        {                                                                      \
            rr_vector_set_magnitude(&dist, r_bound - physical->radius);        \
            test_x = cx + dist.x;                                              \
            test_y = cy + dist.y;                                              \
            rr_vector_set(&physical->wall_collision, -dist.x, -dist.y);        \
            float dlen = sqrtf(dist.x * dist.x + dist.y * dist.y);             \
            if (dlen > 0.001f) {                                               \
                float nx = -dist.x / dlen, ny = -dist.y / dlen;                \
                float vn = physical->velocity.x * nx + physical->velocity.y * ny;\
                if (vn < 0) {                                                  \
                    physical->velocity.x -= vn * nx;                           \
                    physical->velocity.y -= vn * ny;                           \
                }                                                              \
            }                                                                  \
        }                                                                      \
        if (rr_vector_magnitude_cmp(&dist, r_bound + physical->radius) == -1 &&\
            inverse == 1)                                                      \
        {                                                                      \
            rr_vector_set_magnitude(&dist, r_bound + physical->radius);        \
            test_x = cx + dist.x;                                              \
            test_y = cy + dist.y;                                              \
            rr_vector_set(&physical->wall_collision, dist.x, dist.y);          \
            float dlen = sqrtf(dist.x * dist.x + dist.y * dist.y);             \
            if (dlen > 0.001f) {                                               \
                float nx = dist.x / dlen, ny = dist.y / dlen;                  \
                float vn = physical->velocity.x * nx + physical->velocity.y * ny;\
                if (vn < 0) {                                                  \
                    physical->velocity.x -= vn * nx;                           \
                    physical->velocity.y -= vn * ny;                           \
                }                                                              \
            }                                                                  \
        }                                                                      \
    }

    if (offset(0, 0) != 1)
    {
        uint8_t tile = offset(0, 0);
        if (tile != 0)
        {
            uint8_t left = (tile >> 1) & 1;
            uint8_t top = tile & 1;
            uint8_t inverse = ((tile >> 3) & 1);
            float cx = (x + left) * maze_dim;
            float cy = (y + top) * maze_dim;
            curve_check(x, y);
        }
    }
    float bump_left = 0.0f;
    if (offset(-1, 0) != 1 && test_x - (x * maze_dim + bump_left) < physical->radius)
    {
        uint8_t tile = offset(-1, 0);
        if (tile == 0)
        {
            test_x = x * maze_dim + bump_left + physical->radius;
            rr_vector_set(&physical->wall_collision, 1, 0);
            if (physical->velocity.x < 0) physical->velocity.x = 0;
            if (physical->collision_velocity.x < 0) physical->collision_velocity.x = 0;
        }
        else
        {
            uint8_t left = (tile >> 1) & 1;
            uint8_t top = tile & 1;
            uint8_t inverse = ((tile >> 3) & 1);
            float cx = (x - 1 + left) * maze_dim;
            float cy = (y + top) * maze_dim;
            curve_check(x - 1, y);
        }
    }
    float bump_top = 0.0f;
    if (offset(0, -1) != 1 && test_y - (y * maze_dim + bump_top) < physical->radius)
    {
        uint8_t tile = offset(0, -1);
        if (tile == 0)
        {
            test_y = y * maze_dim + bump_top + physical->radius;
            rr_vector_set(&physical->wall_collision, 0, 1);
            if (physical->velocity.y < 0) physical->velocity.y = 0;
            if (physical->collision_velocity.y < 0) physical->collision_velocity.y = 0;
        }
        else
        {
            uint8_t left = (tile >> 1) & 1;
            uint8_t top = tile & 1;
            uint8_t inverse = ((tile >> 3) & 1);
            float cx = (x + left) * maze_dim;
            float cy = (y - 1 + top) * maze_dim;
            curve_check(x, y - 1);
        }
    }
    float bump_right = 0.0f;
    if (offset(1, 0) != 1 && ((x + 1) * maze_dim - bump_right) - test_x < physical->radius)
    {
        uint8_t tile = offset(1, 0);
        if (tile == 0)
        {
            test_x = (x + 1) * maze_dim - bump_right - physical->radius;
            rr_vector_set(&physical->wall_collision, -1, 0);
            if (physical->velocity.x > 0) physical->velocity.x = 0;
            if (physical->collision_velocity.x > 0) physical->collision_velocity.x = 0;
        }
        else
        {
            uint8_t left = (tile >> 1) & 1;
            uint8_t top = tile & 1;
            uint8_t inverse = ((tile >> 3) & 1);
            float cx = (x + 1 + left) * maze_dim;
            float cy = (y + top) * maze_dim;
            curve_check(x + 1, y);
        }
    }
    float bump_bottom = 0.0f;
    if (offset(0, 1) != 1 && ((y + 1) * maze_dim - bump_bottom) - test_y < physical->radius)
    {
        uint8_t tile = offset(0, 1);
        if (tile == 0)
        {
            test_y = (y + 1) * maze_dim - bump_bottom - physical->radius;
            rr_vector_set(&physical->wall_collision, 0, -1);
            if (physical->velocity.y > 0) physical->velocity.y = 0;
            if (physical->collision_velocity.y > 0) physical->collision_velocity.y = 0;
        }
        else
        {
            uint8_t left = (tile >> 1) & 1;
            uint8_t top = tile & 1;
            uint8_t inverse = ((tile >> 3) & 1);
            float cx = (x + left) * maze_dim;
            float cy = (y + 1 + top) * maze_dim;
            curve_check(x, y + 1);
        }
    }
    rr_component_physical_set_x(physical, test_x);
    rr_component_physical_set_y(physical, test_y);
#undef offset
#undef curve_check
}

static void perform_internal_bound_check(struct rr_component_arena *arena,
                                         float test_x, float test_y,
                                         struct rr_component_physical *physical)
{
    int32_t x = test_x / arena->maze->grid_size;
    int32_t y = test_y / arena->maze->grid_size;
    perform_internal_bound_check_custom_grid(arena, test_x, test_y, x, y,
                                             physical);
}

static float reverse_lerp(float test, float start, float end)
{
    if (start == end)
        return 1;

    float proj = (test - start) / (end - start);
    if (proj > 1 || proj < 0)
        proj = 1;
    return proj;
}

static uint32_t min_of_4(float *arr)
{
    uint32_t min = 0;
    if (arr[1] < arr[min])
        min = 1;
    if (arr[2] < arr[min])
        min = 2;
    if (arr[3] < arr[min])
        min = 3;
    return min;
}

static void system_velocity(EntityIdx id, void *simulation)
{
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, id);
    rr_vector_scale(&physical->velocity, physical->friction);
    physical->acceleration_scale *=
        rr_lerp(physical->web_slowdown, 1, physical->slow_resist);
    if (physical->stun_ticks > 0)
    {
        if (!rr_simulation_has_petal(simulation, id))
            physical->acceleration_scale = 0;
        --physical->stun_ticks;
    }
    if (physical->pachy_stun_ticks > 0)
    {
        if (!rr_simulation_has_petal(simulation, id))
            physical->acceleration_scale *= 0.5;
        --physical->pachy_stun_ticks;
    }
    if (physical->shell_ignore_ticks > 0)
        --physical->shell_ignore_ticks;
    // Trias oasis: nguoi choi trong ho nuoc bi cham 30% va hoi 5% max HP / giay
    if (rr_simulation_has_flower(simulation, id))
    {
        struct rr_component_arena *w_arena =
            rr_simulation_get_arena(simulation, physical->arena);
        if (w_arena && w_arena->biome == rr_biome_id_desert &&
            w_arena->maze == &RR_MAZES[rr_biome_id_desert] &&
            rr_trias_in_water(physical->x, physical->y,
                              w_arena->maze->grid_size))
        {
            physical->acceleration_scale *= RR_TRIAS_POOL_SLOW;
            if (rr_simulation_has_health(simulation, id))
            {
                struct rr_component_health *hp =
                    rr_simulation_get_health(simulation, id);
                if (hp->health > 0 && hp->health < hp->max_health)
                {
                    float nh = hp->health +
                               hp->max_health * RR_TRIAS_POOL_HEAL_PER_SEC / 25.0f;
                    if (nh > hp->max_health)
                        nh = hp->max_health;
                    rr_component_health_set_health(hp, nh);
                }
            }
        }
    }
    struct rr_vector accel = {
        physical->acceleration.x * physical->acceleration_scale,
        physical->acceleration.y * physical->acceleration_scale};
    rr_vector_add(&physical->velocity, &accel);
    if (physical->bubbling ||
        (rr_simulation_has_petal(simulation, id) &&
         rr_simulation_get_petal(simulation, id)->detached &&
         rr_simulation_get_petal(simulation, id)->id == rr_petal_id_peas))
    {
        float vel = rr_vector_get_magnitude(&physical->velocity);
        if (physical->wall_collision.x || physical->wall_collision.y)
        {
            float angle = 2 * rr_vector_theta(&physical->wall_collision) -
                              (M_PI + rr_vector_theta(&physical->velocity));
            rr_vector_from_polar(&physical->velocity, vel, angle);
            if (rr_simulation_has_petal(simulation, id))
                rr_component_physical_set_angle(physical, angle);
        }
        if (vel < 25 && !rr_simulation_has_petal(simulation, id))
            physical->bubbling = 0;
    }
    physical->acceleration_scale = physical->web_slowdown = 1;
    struct rr_vector vel = {physical->velocity.x, physical->velocity.y};
    rr_vector_add(&vel, &physical->collision_velocity);
    if (rr_simulation_has_flower(simulation, id))
    {
        if (physical->acceleration.x != 0.0f ||
            physical->acceleration.y != 0.0f)
        {
            rr_component_flower_set_eye_angle(
                rr_simulation_get_flower(simulation, id),
                rr_vector_theta(&physical->acceleration));
        }
    }
    rr_vector_set(&physical->acceleration, 0, 0);
    rr_vector_set(&physical->wall_collision, 0, 0);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(simulation, physical->arena);
    if (rr_vector_magnitude_cmp(&vel, arena->maze->grid_size) == 1)
        rr_vector_set_magnitude(&vel, arena->maze->grid_size);
    float before_x = physical->x;
    float before_y = physical->y;
    int32_t extra = 3;
    float now_x = rr_fclamp(before_x + vel.x, physical->radius - extra * arena->maze->grid_size,
                            (arena->maze->maze_dim + extra) * arena->maze->grid_size -
                                physical->radius);
    float now_y = rr_fclamp(before_y + vel.y, physical->radius - extra * arena->maze->grid_size,
                            (arena->maze->maze_dim + extra) * arena->maze->grid_size -
                                physical->radius);

    if (arena->wave_radius > 0.0f)
    {
        float maze_w =
            (float)arena->maze->maze_dim * arena->maze->grid_size;
        float cx = maze_w * 0.5f;
        float cy = maze_w * 0.5f;
        float dx = now_x - cx;
        float dy = now_y - cy;
        float dist = sqrtf(dx * dx + dy * dy);
        float limit = arena->wave_radius - physical->radius;
        if (limit < 0.0f)
            limit = 0.0f;
        if (dist > limit && dist > 0.0001f)
        {
            float scale = limit / dist;
            now_x = cx + dx * scale;
            now_y = cy + dy * scale;
        }
    }

    if (physical->bubbling_to_death &&
        (now_x < 0 || now_x > arena->maze->maze_dim * arena->maze->grid_size ||
         now_y < 0 || now_y > arena->maze->maze_dim * arena->maze->grid_size))
    {
        if (!is_dead_flower(simulation, id))
            rr_component_flower_set_dead(
                rr_simulation_get_flower(simulation, id), simulation, 1);
        physical->friction = 0.75;
    }

    if (rr_simulation_has_web(simulation, id) ||
        (rr_simulation_has_petal(simulation, id) &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_hornet_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_honeybee_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_beetle_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_spinosaurus_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_ice_dragon_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_fire_dragon_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_lightning_dragon_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_earth_dragon_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_rainbow_dragon_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_mosasaurus_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_elasmosaurus_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_shonisaurus_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_tarbosaurus_egg &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_nest &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_meat &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_peas &&
         rr_simulation_get_petal(simulation, id)->id != rr_petal_id_moon) ||
        physical->bubbling_to_death ||
        dev_cheat_enabled(simulation, id, no_wall_collision))
    {
        rr_component_physical_set_x(physical, now_x);
        rr_component_physical_set_y(physical, now_y);
        return;
    }
    int32_t before_grid_x = floorf(before_x / arena->maze->grid_size);
    int32_t now_grid_x = floorf(now_x / arena->maze->grid_size);
    int32_t before_grid_y = floorf(before_y / arena->maze->grid_size);
    int32_t now_grid_y = floorf(now_y / arena->maze->grid_size);
    bool is_rough = (arena->biome == rr_biome_id_desert || arena->biome == rr_biome_id_hell_creek || arena->biome == rr_biome_id_garden || arena->biome == rr_biome_id_ocean || arena->biome == rr_biome_id_halloween);
#define grid(a, b)                                                             \
    ((before_grid_x + a < 0 || before_grid_y + b < 0 ||                        \
      before_grid_x + a >= arena->maze->maze_dim ||                            \
      before_grid_y + b >= arena->maze->maze_dim)                              \
         ? 0                                                                   \
         : (is_rough ? (rr_component_arena_get_grid(arena, before_grid_x + a,   \
                                                    before_grid_y + b)         \
                             ->difficulty == 0                                 \
                             ? 0                                               \
                             : 1)                                              \
                     : rr_component_arena_get_grid(arena, before_grid_x + a,   \
                                                   before_grid_y + b)          \
                           ->value))
    if (grid(0, 0) == 0)
    {
        int32_t best_dx = 0, best_dy = 0;
        float min_dist = 1e9f;
        for (int dy = -1; dy <= 1; ++dy)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                if (dx == 0 && dy == 0) continue;
                if (grid(dx, dy) != 0)
                {
                    float target_cx = (before_grid_x + dx + 0.5f) * arena->maze->grid_size;
                    float target_cy = (before_grid_y + dy + 0.5f) * arena->maze->grid_size;
                    float d = (before_x - target_cx) * (before_x - target_cx) + (before_y - target_cy) * (before_y - target_cy);
                    if (d < min_dist)
                    {
                        min_dist = d;
                        best_dx = dx;
                        best_dy = dy;
                    }
                }
            }
        }
        if (best_dx != 0 || best_dy != 0)
        {
            now_x = (before_grid_x + best_dx + 0.5f) * arena->maze->grid_size;
            now_y = (before_grid_y + best_dy + 0.5f) * arena->maze->grid_size;
            rr_component_physical_set_x(physical, now_x);
            rr_component_physical_set_y(physical, now_y);
            return;
        }
    }
    if (before_grid_x == now_grid_x && before_grid_y == now_grid_y)
        perform_internal_bound_check(arena, now_x, now_y, physical);
    else
    {
        float border_phase[4];
        border_phase[0] = reverse_lerp(before_grid_x * arena->maze->grid_size,
                                       before_x, now_x);
        border_phase[1] = reverse_lerp(
            (before_grid_x + 1) * arena->maze->grid_size, before_x, now_x);
        border_phase[2] = reverse_lerp(before_grid_y * arena->maze->grid_size,
                                       before_y, now_y);
        border_phase[3] = reverse_lerp(
            (before_grid_y + 1) * arena->maze->grid_size, before_y, now_y);
        // if (passes_behind_borders) fclamp(x and y)
        uint32_t phase = min_of_4(border_phase);
        // printf("phase is %d\n", phase);
        if (!is_rough && grid(0, 0) != 1)
        {
            uint8_t tile = grid(0, 0);
            uint8_t left = (tile >> 1) & 1;
            uint8_t top = tile & 1;
            uint8_t inverse = ((tile >> 3) & 1) ^ 1;
            uint8_t illegal_hor = (top ^ inverse) | 2;
            uint8_t illegal_ver = (left ^ inverse);
            if (phase == illegal_hor || phase == illegal_ver)
            {
                now_x = rr_fclamp(now_x, before_grid_x * arena->maze->grid_size,
                                  (before_grid_x + 1) * arena->maze->grid_size);
                now_y = rr_fclamp(now_y, before_grid_y * arena->maze->grid_size,
                                  (before_grid_y + 1) * arena->maze->grid_size);
                perform_internal_bound_check_custom_grid(
                    arena, now_x, now_y, before_grid_x, before_grid_y,
                    physical);
            }
            else
            {
                int32_t hor = phase < 2 ? ((phase & 1) * 2) - 1 : 0;
                int32_t ver = phase >= 2 ? ((phase & 1) * 2) - 1 : 0;
                if (grid(hor, ver) == 0)
                {
                    if (is_rough)
                    {
                        if (hor)
                        {
                            int32_t edge_x = (hor == 1) ? (before_grid_x + 1) : before_grid_x;
                            float bump = get_rough_wall_bump_v(arena->biome, edge_x, before_grid_y, now_y, arena->maze->grid_size);
                            if (hor == 1)
                            {
                                now_x = fminf(now_x, (before_grid_x + 1) * arena->maze->grid_size - bump - physical->radius);
                                if (physical->velocity.x > 0) physical->velocity.x = 0;
                                if (physical->collision_velocity.x > 0) physical->collision_velocity.x = 0;
                                rr_vector_set(&physical->wall_collision, -1, 0);
                            }
                            else
                            {
                                now_x = fmaxf(now_x, before_grid_x * arena->maze->grid_size + bump + physical->radius);
                                if (physical->velocity.x < 0) physical->velocity.x = 0;
                                if (physical->collision_velocity.x < 0) physical->collision_velocity.x = 0;
                                rr_vector_set(&physical->wall_collision, 1, 0);
                            }
                        }
                        else
                        {
                            int32_t edge_y = (ver == 1) ? (before_grid_y + 1) : before_grid_y;
                            float bump = get_rough_wall_bump_h(arena->biome, before_grid_x, edge_y, now_x, arena->maze->grid_size);
                            if (ver == 1)
                            {
                                now_y = fminf(now_y, (before_grid_y + 1) * arena->maze->grid_size - bump - physical->radius);
                                if (physical->velocity.y > 0) physical->velocity.y = 0;
                                if (physical->collision_velocity.y > 0) physical->collision_velocity.y = 0;
                                rr_vector_set(&physical->wall_collision, 0, -1);
                            }
                            else
                            {
                                now_y = fmaxf(now_y, before_grid_y * arena->maze->grid_size + bump + physical->radius);
                                if (physical->velocity.y < 0) physical->velocity.y = 0;
                                if (physical->collision_velocity.y < 0) physical->collision_velocity.y = 0;
                                rr_vector_set(&physical->wall_collision, 0, 1);
                            }
                        }
                    }
                    else
                    {
                        if (hor == 1)
                        {
                            now_x = fminf(now_x, (before_grid_x + 1) * arena->maze->grid_size - physical->radius);
                            if (physical->velocity.x > 0) physical->velocity.x = 0;
                            if (physical->collision_velocity.x > 0) physical->collision_velocity.x = 0;
                            rr_vector_set(&physical->wall_collision, -1, 0);
                        }
                        else if (hor == -1)
                        {
                            now_x = fmaxf(now_x, before_grid_x * arena->maze->grid_size + physical->radius);
                            if (physical->velocity.x < 0) physical->velocity.x = 0;
                            if (physical->collision_velocity.x < 0) physical->collision_velocity.x = 0;
                            rr_vector_set(&physical->wall_collision, 1, 0);
                        }
                        else if (ver == 1)
                        {
                            now_y = fminf(now_y, (before_grid_y + 1) * arena->maze->grid_size - physical->radius);
                            if (physical->velocity.y > 0) physical->velocity.y = 0;
                            if (physical->collision_velocity.y > 0) physical->collision_velocity.y = 0;
                            rr_vector_set(&physical->wall_collision, 0, -1);
                        }
                        else if (ver == -1)
                        {
                            now_y = fmaxf(now_y, before_grid_y * arena->maze->grid_size + physical->radius);
                            if (physical->velocity.y < 0) physical->velocity.y = 0;
                            if (physical->collision_velocity.y < 0) physical->collision_velocity.y = 0;
                            rr_vector_set(&physical->wall_collision, 0, 1);
                        }
                    }
                    rr_component_physical_set_x(physical, now_x);
                    rr_component_physical_set_y(physical, now_y);
                    perform_internal_bound_check_custom_grid(
                        arena, now_x, now_y, before_grid_x, before_grid_y,
                        physical);
                }
                else
                {
                    rr_component_physical_set_x(physical, now_x);
                    rr_component_physical_set_y(physical, now_y);
                    perform_internal_bound_check_custom_grid(
                        arena, now_x, now_y, before_grid_x + hor,
                        before_grid_y + ver, physical);
                }
            }
        }
        else
        {
            int32_t hor = phase < 2 ? ((phase & 1) * 2) - 1 : 0;
            int32_t ver = phase >= 2 ? ((phase & 1) * 2) - 1 : 0;
            if (grid(hor, ver) == 0)
            {
                if (is_rough)
                {
                    if (hor)
                    {
                        int32_t edge_x = (hor == 1) ? (before_grid_x + 1) : before_grid_x;
                        float bump = get_rough_wall_bump_v(arena->biome, edge_x, before_grid_y, now_y, arena->maze->grid_size);
                        if (hor == 1)
                        {
                            now_x = fminf(now_x, (before_grid_x + 1) * arena->maze->grid_size - bump - physical->radius);
                            if (physical->velocity.x > 0) physical->velocity.x = 0;
                            if (physical->collision_velocity.x > 0) physical->collision_velocity.x = 0;
                            rr_vector_set(&physical->wall_collision, -1, 0);
                        }
                        else
                        {
                            now_x = fmaxf(now_x, before_grid_x * arena->maze->grid_size + bump + physical->radius);
                            if (physical->velocity.x < 0) physical->velocity.x = 0;
                            if (physical->collision_velocity.x < 0) physical->collision_velocity.x = 0;
                            rr_vector_set(&physical->wall_collision, 1, 0);
                        }
                    }
                    else
                    {
                        int32_t edge_y = (ver == 1) ? (before_grid_y + 1) : before_grid_y;
                        float bump = get_rough_wall_bump_h(arena->biome, before_grid_x, edge_y, now_x, arena->maze->grid_size);
                        if (ver == 1)
                        {
                            now_y = fminf(now_y, (before_grid_y + 1) * arena->maze->grid_size - bump - physical->radius);
                            if (physical->velocity.y > 0) physical->velocity.y = 0;
                            if (physical->collision_velocity.y > 0) physical->collision_velocity.y = 0;
                            rr_vector_set(&physical->wall_collision, 0, -1);
                        }
                        else
                        {
                            now_y = fmaxf(now_y, before_grid_y * arena->maze->grid_size + bump + physical->radius);
                            if (physical->velocity.y < 0) physical->velocity.y = 0;
                            if (physical->collision_velocity.y < 0) physical->collision_velocity.y = 0;
                            rr_vector_set(&physical->wall_collision, 0, 1);
                        }
                    }
                }
                else
                {
                    if (hor == 1)
                    {
                        now_x = fminf(now_x, (before_grid_x + 1) * arena->maze->grid_size - physical->radius);
                        if (physical->velocity.x > 0) physical->velocity.x = 0;
                        if (physical->collision_velocity.x > 0) physical->collision_velocity.x = 0;
                        rr_vector_set(&physical->wall_collision, -1, 0);
                    }
                    else if (hor == -1)
                    {
                        now_x = fmaxf(now_x, before_grid_x * arena->maze->grid_size + physical->radius);
                        if (physical->velocity.x < 0) physical->velocity.x = 0;
                        if (physical->collision_velocity.x < 0) physical->collision_velocity.x = 0;
                        rr_vector_set(&physical->wall_collision, 1, 0);
                    }
                    else if (ver == 1)
                    {
                        now_y = fminf(now_y, (before_grid_y + 1) * arena->maze->grid_size - physical->radius);
                        if (physical->velocity.y > 0) physical->velocity.y = 0;
                        if (physical->collision_velocity.y > 0) physical->collision_velocity.y = 0;
                        rr_vector_set(&physical->wall_collision, 0, -1);
                    }
                    else if (ver == -1)
                    {
                        now_y = fmaxf(now_y, before_grid_y * arena->maze->grid_size + physical->radius);
                        if (physical->velocity.y < 0) physical->velocity.y = 0;
                        if (physical->collision_velocity.y < 0) physical->collision_velocity.y = 0;
                        rr_vector_set(&physical->wall_collision, 0, 1);
                    }
                }
                rr_component_physical_set_x(physical, now_x);
                rr_component_physical_set_y(physical, now_y);
                perform_internal_bound_check_custom_grid(
                    arena, now_x, now_y, before_grid_x, before_grid_y,
                    physical);
            }
            else
            {
                rr_component_physical_set_x(physical, now_x);
                rr_component_physical_set_y(physical, now_y);
                perform_internal_bound_check_custom_grid(
                    arena, now_x, now_y, before_grid_x + hor, before_grid_y + ver,
                    physical);
            }
        }
    }
}

void rr_system_velocity_tick(struct rr_simulation *simulation)
{
    rr_simulation_for_each_physical(simulation, simulation, system_velocity);
}
