#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Triassic (Kỷ Trias) Palette
#define COLOR_TRIAS_GROUND        0xffB96F46 // GROUND #B96F46
#define COLOR_TRIAS_DARK_GROUND   0xff7E4935 // DARK GROUND #7E4935
#define COLOR_TRIAS_SAND          0xffD2AA67 // SAND #D2AA67
#define COLOR_TRIAS_ROCK          0xff716052 // ROCK #716052
#define COLOR_TRIAS_RED_ROCK      0xff9E4938 // RED ROCK #9E4938
#define COLOR_TRIAS_PLANTS        0xff53633A // PLANTS #53633A
#define COLOR_TRIAS_DARK_PLANTS   0xff35452D // DARK PLANTS #35452D
#define COLOR_TRIAS_DRY_GRASS     0xff8A8C4A // DRY GRASS #8A8C4A

static void draw_tile_pebble(struct rr_renderer *r, float cx, float cy, float rx, float ry, float angle, uint32_t color)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_translate(r, cx, cy);
    rr_renderer_rotate(r, angle);
    rr_renderer_set_fill(r, color);
    rr_renderer_begin_path(r);
    rr_renderer_ellipse(r, 0, 0, rx, ry);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &st);
}

// Variant 1: Clean, expansive sandstone ground with a single gentle sand ripple
void rr_de_tile_1_draw(struct rr_renderer *renderer)
{
    // Base solid ground fill (-128 to 128)
    rr_renderer_set_fill(renderer, COLOR_TRIAS_GROUND);
    rr_renderer_fill_rect(renderer, -128, -128, 256, 256);

    // One single soft, gentle sand drift safely within tile interior
    draw_tile_pebble(renderer, -25.0f, -30.0f, 48.0f, 20.0f, 0.35f, COLOR_TRIAS_SAND);

    // One tiny sparse dry grass tuft
    rr_renderer_set_stroke(renderer, COLOR_TRIAS_DRY_GRASS);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 35.0f, 40.0f);
    rr_renderer_line_to(renderer, 39.0f, 30.0f);
    rr_renderer_move_to(renderer, 35.0f, 40.0f);
    rr_renderer_line_to(renderer, 31.0f, 32.0f);
    rr_renderer_stroke(renderer);
}

// Variant 2: Clean ground with a subtle darker ironstone sedimentary seam & single rock
void rr_de_tile_2_draw(struct rr_renderer *renderer)
{
    // Base solid ground fill (-128 to 128)
    rr_renderer_set_fill(renderer, COLOR_TRIAS_GROUND);
    rr_renderer_fill_rect(renderer, -128, -128, 256, 256);

    // One soft, gentle dark ground seam safely within tile interior
    draw_tile_pebble(renderer, 25.0f, 20.0f, 50.0f, 22.0f, -0.25f, COLOR_TRIAS_DARK_GROUND);

    // One single natural Red Rock slab
    draw_tile_pebble(renderer, -45.0f, -35.0f, 14.0f, 9.0f, 0.25f, 0x35000000);
    draw_tile_pebble(renderer, -47.0f, -37.0f, 14.0f, 9.0f, 0.25f, COLOR_TRIAS_RED_ROCK);
}

// Variant 3: Clean ground with an occasional solitary desert plant
void rr_de_tile_3_draw(struct rr_renderer *renderer)
{
    // Base solid ground fill (-128 to 128)
    rr_renderer_set_fill(renderer, COLOR_TRIAS_GROUND);
    rr_renderer_fill_rect(renderer, -128, -128, 256, 256);

    // One solitary Trias shrub safely within tile interior
    draw_tile_pebble(renderer, 35.0f, -30.0f, 15.0f, 12.0f, 0.2f, COLOR_TRIAS_PLANTS);
    draw_tile_pebble(renderer, 34.0f, -31.0f, 8.0f, 6.5f, 0.2f, COLOR_TRIAS_DARK_PLANTS);

    // One small weathered rock pebble
    draw_tile_pebble(renderer, -35.0f, 35.0f, 10.0f, 7.0f, -0.4f, COLOR_TRIAS_ROCK);
}
