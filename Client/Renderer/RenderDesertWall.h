#ifndef RR_RENDER_DESERT_WALL_H
#define RR_RENDER_DESERT_WALL_H

#include <stdint.h>
#include <stdbool.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/StaticData.h>

#ifdef __cplusplus
extern "C" {
#endif

void render_desert_rough_map(struct rr_renderer *renderer,
                             struct rr_maze_grid *grid,
                             uint32_t maze_dim,
                             float grid_size,
                             double leftX, double topY,
                             double rightX, double bottomY,
                             uint8_t detail_level,
                             uint8_t hide_decor);


// Oasis water pools (heal 5%/s, slow 30%)
void render_trias_pools(struct rr_renderer *renderer, float grid_size,
                        uint32_t maze_dim, double leftX, double topY,
                        double rightX, double bottomY,
                        uint8_t detail_level,
                        uint8_t hide_decor);

// Continuous flowing Triassic desert dunes & subtle sand dust (like Image 2)
void render_trias_desert_background(struct rr_renderer *renderer,
                                    double leftX, double topY,
                                    double rightX, double bottomY,
                                    uint8_t detail_level,
                                    uint8_t hide_decor,
                                    uint8_t hide_background);

#ifdef __cplusplus
}
#endif

#endif // RR_RENDER_DESERT_WALL_H
