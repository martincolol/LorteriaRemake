#ifndef RR_RENDER_HELLCREEK_WALL_H
#define RR_RENDER_HELLCREEK_WALL_H

#include <Client/Renderer/Renderer.h>
#include <Shared/StaticData.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Render prehistoric Hell Creek cliff walls using the rough organic multi-pass architecture
void render_hellcreek_rough_map(struct rr_renderer *r,
                               struct rr_maze_grid *grid,
                               uint32_t maze_dim,
                               float grid_size,
                               double leftX, double topY,
                               double rightX, double bottomY,
                               uint8_t detail_level);

// Render prehistoric Hell Creek background (primordial earth, riverbed rocks, and creeping vines)
void render_hellcreek_prehistoric_background(struct rr_renderer *r,
                                             double leftX, double topY,
                                             double rightX, double bottomY,
                                             uint8_t detail_level);

// Prehistoric Palette (Tone-sur-tone according to mob & flora design system)
#define COLOR_HC_LEAF_FILL          0xff397b19 // Lá chuẩn #397B19
#define COLOR_HC_LEAF_BORDER        0xff2c6212 // Viền lá chuẩn #2C6212
#define COLOR_HC_LEAF_FILL_UPPER    0xff43901e // Lá tầng trên sáng #43901E
#define COLOR_HC_LEAF_BORDER_UPPER  0xff326c16 // Viền lá tầng trên #326C16
#define COLOR_HC_LEAF_FILL_LOWER    0xff306815 // Lá tầng dưới tối #306815
#define COLOR_HC_LEAF_BORDER_LOWER  0xff244e0f // Viền lá tầng dưới #244E0F

#define COLOR_HC_WOOD_FILL          0xff4c270b // Cành/thân gỗ chuẩn #4C270B
#define COLOR_HC_WOOD_BORDER        0xff2d1806 // Viền cành/thân gỗ #2D1806
#define COLOR_HC_WOOD_FILL_UPPER    0xff5c300f // Cành gỗ tầng trên sáng #5C300F

#define COLOR_HC_AMBER_FILL         0xffdca64e // Nón hạt hổ phách #DCA64E
#define COLOR_HC_AMBER_BORDER       0xff2d1806 // Viền nón hổ phách #2D1806
#define COLOR_HC_AMBER_LIGHT        0xfffff2b4 // Điểm sáng hổ phách

// Shared prehistoric flora, thorns, vines & fossils
void draw_hc_iconic_leaf(struct rr_renderer *r,
                         float bx, float by,
                         float tx, float ty,
                         float width,
                         float curve_fac,
                         uint32_t fill_color,
                         uint32_t stroke_color,
                         float stroke_w);
void draw_hc_fast_leaf_cluster(struct rr_renderer *r, float x, float y, float ang, float sz);
void draw_hc_thorn(struct rr_renderer *r, float px, float py,
                   float nx, float ny, float tx, float ty,
                   float t_len, float t_base);
void draw_hc_plateau_creeping_vines(struct rr_renderer *r, float x0, float y0, float G, int32_t nx, int32_t ny);
void draw_hc_wall_vines_horizontal(struct rr_renderer *r, float x0, float x1, float y,
                                   int32_t nx, int32_t ny, bool is_top, float G);
void draw_hc_wall_vines_vertical(struct rr_renderer *r, float x, float y0, float y1,
                                 int32_t nx, int32_t ny, bool is_left, float G);

void draw_hc_fossil_ribcage(struct rr_renderer *r, float cx, float cy, float scale, float angle);
void draw_hc_fossil_skull(struct rr_renderer *r, float cx, float cy, float scale, float angle);
void draw_hc_fossil_ammonite(struct rr_renderer *r, float cx, float cy, float radius);
void draw_hc_fossil_skeleton(struct rr_renderer *r, float cx, float cy, float scale, float angle);
void draw_hc_fossil_mosasaurus(struct rr_renderer *r, float cx, float cy, float scale, float angle);
void draw_hc_fossil_fern(struct rr_renderer *r, float cx, float cy, float scale, float angle);
void draw_hc_fossil_bone(struct rr_renderer *r, float cx, float cy, float scale, float angle);

#define COLOR_HC_ROCK_BASE         0xff8e8072 // Weathered river slate / basalt #8e8072
#define COLOR_HC_ROCK_LIGHT        0xffa69686 // Sunlit rock facet #a69686
#define COLOR_HC_ROCK_HIGHLIGHT    0xffc0b2a2 // Ridge highlight #c0b2a2
#define COLOR_HC_ROCK_SHADOW       0x25000000 // Soft ground shadow
#define COLOR_HC_ROCK_MUDDY        0xff7e5a40 // Muddy river boulder #7e5a40

void draw_hc_boulder_fast(struct rr_renderer *r, float cx, float cy, float rx, float ry, float angle, uint32_t col);
void draw_hc_dinosaur_footprint_fast(struct rr_renderer *r, float fx, float fy, float ang, float sc);
void draw_hc_ground_vine_fast(struct rr_renderer *r, float vx0, float vy0, float vx1, float vy1, uint64_t seed);
void draw_hc_ground_fern_fast(struct rr_renderer *r, float cx, float cy, float base_ang, float sz);
void draw_hc_mud_patch_fast(struct rr_renderer *r, float cx, float cy, float rx, float ry, uint64_t seed);
void draw_hc_ground_fossil_fast(struct rr_renderer *r, float cx, float cy, float ang, float sc, uint32_t type);

void draw_hc_clifftop_fern_fast(struct rr_renderer *r, float cx, float cy, float R, float rot);
void draw_hc_clifftop_ancient_fern_fast(struct rr_renderer *r, float cx, float cy, float R, float rot);
void draw_hc_clifftop_star_cycad_fast(struct rr_renderer *r, float cx, float cy, float R, float rot);
void draw_hc_clifftop_canopy_tree_fast(struct rr_renderer *r, float cx, float cy, float R, float rot);
void draw_hc_clifftop_calamites_fast(struct rr_renderer *r, float cx, float cy, float R, float rot);
void draw_hc_clifftop_amber_cycad_fast(struct rr_renderer *r, float cx, float cy, float R, float rot);

#ifdef __cplusplus
}
#endif

#endif // RR_RENDER_HELLCREEK_WALL_H
