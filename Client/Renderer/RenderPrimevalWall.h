#ifndef RR_RENDER_PRIMEVAL_WALL_H
#define RR_RENDER_PRIMEVAL_WALL_H

#include <stdint.h>
#include <stdbool.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/StaticData.h>

#ifdef __cplusplus
extern "C" {
#endif

// Render Primeval Forest prehistoric dinosaur walls (Green & Earthy Gray palette)
void render_primeval_forest_map(struct rr_renderer *r,
                                struct rr_maze_grid *grid,
                                uint32_t maze_dim,
                                float grid_size,
                                double leftX, double topY,
                                double rightX, double bottomY,
                                uint8_t detail_level,
                                uint8_t hide_decor);

// Render Primeval Forest prehistoric background (Green & Earthy Gray forest floor)
void render_primeval_forest_background(struct rr_renderer *r,
                                       double leftX, double topY,
                                       double rightX, double bottomY,
                                       uint8_t detail_level,
                                       uint8_t hide_decor,
                                       uint8_t hide_background);

#ifdef __cplusplus
}
#endif

#endif // RR_RENDER_PRIMEVAL_WALL_H
