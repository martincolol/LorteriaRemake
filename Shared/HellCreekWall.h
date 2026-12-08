#ifndef RR_HELL_CREEK_WALL_H
#define RR_HELL_CREEK_WALL_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns the normal displacement (in world units) at coordinate along a vertical edge in Hell Creek
float rr_hc_wall_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size);

// Returns the normal displacement (in world units) at coordinate along a horizontal edge in Hell Creek
float rr_hc_wall_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size);

#ifdef __cplusplus
}
#endif

#endif // RR_HELL_CREEK_WALL_H
