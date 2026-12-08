#ifndef RR_DESERT_WALL_H
#define RR_DESERT_WALL_H

#include <stdint.h>
#include <stdbool.h>

#define RR_DESERT_WALL_MAX_BUMP (64.0f)

#ifdef __cplusplus
extern "C" {
#endif

// Returns the normal displacement (in world units) at coordinate along a vertical edge.
// positive = wall extrudes into the floor.
// negative = wall indents into the wall.
float rr_desert_wall_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size);

// Returns the normal displacement (in world units) at coordinate along a horizontal edge.
float rr_desert_wall_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size);

// Returns the radial displacement (in world units) at angle for a corner tile.
float rr_desert_wall_bump_corner(int32_t cell_x, int32_t cell_y, uint8_t tile_value, float angle, float grid_size);

// ---- Trias oasis water pools (deterministic, shared client/server) ----
// Pool effect: +5% max HP per second, -30% movement speed.
#define RR_TRIAS_POOL_HEAL_PER_SEC (0.05f)
#define RR_TRIAS_POOL_SLOW (0.70f)

struct rr_trias_pool {
    float center_x; // center in maze grid cells (0..80)
    float center_y;
    float radius;   // radius in grid cells (0.75f for 1.5x1.5 up to 1.50f for 3x3)
    uint32_t seed;
};

#define RR_TRIAS_POOL_COUNT 16
extern const struct rr_trias_pool RR_TRIAS_POOLS[RR_TRIAS_POOL_COUNT];

// Irregular shoreline radius for a given angle.
float rr_trias_pool_edge(uint32_t seed, float angle, float radius);

// True if world point (x, y) is inside any Trias pool.
bool rr_trias_in_water(float x, float y, float grid_size);

// True if grid coordinate is near any Trias pool.
bool rr_trias_near_pool(float grid_x, float grid_y, float margin_cells);

#ifdef __cplusplus
}
#endif

#endif // RR_DESERT_WALL_H
