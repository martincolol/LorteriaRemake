// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

#include <Client/Ui/Ui.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Shared/StaticData.h>

struct rr_renderer minimap;

static uint8_t previous_biome = 255;
static uint32_t previous_wave = 255;
static uint8_t previous_ancient = 255;
static uint8_t previous_hide_zone = 255;

// Minimap Modes:
// 0: Small zoomed-in local view (centered on player)
// 1: Medium full map in top-right
// 2: Large full map centered on screen
static uint8_t s_base_mode = 0;

static float s_anim_size = 88.0f;
static float s_anim_x = 0.0f;
static float s_anim_y = 0.0f;
static float s_anim_zoom = 4.0f;
static float s_anim_cx = 0.5f;
static float s_anim_cy = 0.5f;
static bool s_anim_inited = false;

void rr_minimap_cycle_mode(void)
{
    s_base_mode = (s_base_mode + 1) % 3;
}

#define DRAW_MINIMAP(renderer, grid)                                           \
    if (arena->biome != previous_biome ||                                      \
        game->squad.squad_is_wave != (previous_wave != 255) ||                 \
        (game->squad.squad_is_wave &&                                          \
         game->squad.selected_wave != previous_wave) ||                        \
        game->squad.squad_is_ancient != (previous_ancient != 255) ||           \
        game->cache.hide_zone != previous_hide_zone)                           \
    {                                                                          \
        previous_biome = arena->biome;                                         \
        previous_wave = game->squad.squad_is_wave                             \
                            ? game->squad.selected_wave                        \
                            : 255;                                             \
        previous_ancient = game->squad.squad_is_ancient ? 1 : 255;            \
        previous_hide_zone = game->cache.hide_zone;                            \
        float s = floorf(512.0f / (float)maze_dim);                            \
        if (s < 1.0f) s = 1.0f;                                                \
        rr_renderer_set_dimensions(renderer, s * maze_dim, s * maze_dim);     \
        (renderer)->state.filter.color = 0xffffffff;                           \
        for (int32_t x = 0; x < maze_dim; ++x)                                 \
            for (int32_t y = 0; y < maze_dim; ++y)                             \
            {                                                                  \
                uint8_t at = grid[y * maze_dim + x].value;                     \
                uint8_t difficulty = grid[y * maze_dim + x].difficulty / 4;    \
                if (at == 1)                                                   \
                {                                                              \
                    if (!game->cache.hide_zone && difficulty % 2 == 0)         \
                        (renderer)->state.filter.amount =                      \
                            (difficulty >= 4 && difficulty <= 8) ||            \
                            difficulty == 12 ? 0.3 : 0.5;                      \
                    else                                                       \
                        (renderer)->state.filter.amount = 0;                   \
                    uint8_t color_index = difficulty / 2;                      \
                    if (color_index >= rr_rarity_id_max)                       \
                        color_index = rr_rarity_id_max - 1;                    \
                    uint32_t fill_col = game->cache.hide_zone                  \
                        ? 0xffffffff                                           \
                        : RR_RARITY_COLORS[color_index];                       \
                    rr_renderer_set_fill(renderer, fill_col);                  \
                    rr_renderer_begin_path(renderer);                          \
                    rr_renderer_fill_rect(renderer, x * s, y * s, s, s);       \
                }                                                              \
                else if (at != 0)                                              \
                {                                                              \
                    for (int8_t i = -1; i <= 1; ++i)                           \
                        for (int8_t j = -1; j <= 1; ++j)                       \
                    {                                                          \
                        if (x + i < 0 || x + i >= maze_dim ||                  \
                            y + j < 0 || y + j >= maze_dim)                    \
                            continue;                                          \
                        uint8_t potential =                                    \
                            grid[(y + j) * maze_dim + (x + i)].difficulty / 4; \
                        if (potential > difficulty)                            \
                            difficulty = potential;                            \
                    }                                                          \
                    uint8_t left = (at >> 1) & 1;                              \
                    uint8_t top = at & 1;                                      \
                    uint8_t inverse = (at >> 3) & 1;                           \
                    if (!game->cache.hide_zone && difficulty % 2 == 0)         \
                        (renderer)->state.filter.amount =                      \
                            (difficulty >= 4 && difficulty <= 8) ||            \
                            difficulty == 12 ? 0.3 : 0.5;                      \
                    else                                                       \
                        (renderer)->state.filter.amount = 0;                   \
                    uint8_t color_index = difficulty / 2;                      \
                    if (color_index >= rr_rarity_id_max)                       \
                        color_index = rr_rarity_id_max - 1;                    \
                    uint32_t fill_col = game->cache.hide_zone                  \
                        ? 0xffffffff                                           \
                        : RR_RARITY_COLORS[color_index];                       \
                    rr_renderer_set_fill(renderer, fill_col);                  \
                    rr_renderer_begin_path(renderer);                          \
                    rr_renderer_move_to(renderer, (x + inverse ^ left) * s,    \
                                        (y + inverse ^ top) * s);              \
                    float start_angle = 0;                                     \
                    if (top == 0 && left == 1)                                 \
                        start_angle = M_PI / 2;                                \
                    else if (top == 1 && left == 1)                            \
                        start_angle = M_PI;                                    \
                    else if (top == 1 && left == 0)                            \
                        start_angle = M_PI * 3 / 2;                            \
                    rr_renderer_partial_arc(renderer, (x + left) * s,          \
                                            (y + top) * s, s, start_angle,     \
                                            start_angle + M_PI / 2, 0);        \
                    rr_renderer_fill(renderer);                                \
                }                                                              \
                (renderer)->state.filter.amount = 0;                           \
            }                                                                  \
            if (game->squad.squad_is_wave)                                     \
            {                                                                  \
                float mw = s * maze_dim;                                       \
                float cxm = mw * 0.5f;                                         \
                float r = rr_wave_radius_for(game->squad.selected_wave) *      \
                          (mw / ((float)maze_dim * grid_size));                \
                (renderer)->state.filter.amount = 0;                           \
                rr_renderer_set_fill(renderer,                                 \
                                      rr_wave_outside_color(arena->biome));     \
                rr_renderer_begin_path(renderer);                              \
                rr_renderer_rect(renderer, 0, 0, mw, mw);                      \
                rr_renderer_reverse_arc(renderer, cxm, cxm, r);                \
                rr_renderer_fill(renderer);                                    \
                rr_renderer_set_stroke(renderer, 0xff8a6d1d);                  \
                rr_renderer_set_line_width(renderer, 1);                       \
                rr_renderer_begin_path(renderer);                              \
                rr_renderer_arc(renderer, cxm, cxm, r);                        \
                rr_renderer_stroke(renderer);                                  \
            }                                                                  \
    }

static void minimap_on_animate(struct rr_ui_element *this, struct rr_game *game)
{
    if (!game->simulation_ready)
        return;

    // Hover expand: Chi ap dung tren PC (chu khong phai mobile).
    // Tren mobile cam ung, hover se lam map bi thu nho lai khi cham joystick di chuyen!
    bool is_hovered = rr_ui_mouse_over(this, game);
    uint8_t effective_mode = s_base_mode;
    if (!game->is_mobile && s_base_mode == 0 && is_hovered)
        effective_mode = 1;

    // Mobile direct touch detection: cham vao minimap se chuyen mode (Mode 0 -> 1 -> 2 -> 0)
    if (game->is_mobile)
    {
        static bool s_touch_was_down = false;
        static uint8_t s_touch_id = 255;
        bool touch_now = false;

        float box_size_px = s_anim_size * game->renderer->scale;
        float h_box = box_size_px * 0.5f;

        if (s_touch_id != 255)
        {
            if (s_touch_id < 16 && game->input_data->touches[s_touch_id].active)
            {
                touch_now = true;
            }
            else
            {
                s_touch_id = 255;
            }
        }

        if (s_touch_id == 255)
        {
            for (uint8_t i = 0; i < 16; ++i)
            {
                if (game->input_data->touches[i].active != 1) continue;
                float tx = game->input_data->touches[i].touch_x;
                float ty = game->input_data->touches[i].touch_y;
                if (fabsf(tx - this->abs_x) <= h_box + 12.0f &&
                    fabsf(ty - this->abs_y) <= h_box + 12.0f)
                {
                    s_touch_id = i;
                    touch_now = true;
                    break;
                }
            }
        }

        if (s_touch_was_down && !touch_now)
        {
            rr_minimap_cycle_mode();
        }
        s_touch_was_down = touch_now;
    }

    float win_w = this->container ? this->container->abs_width : (game->renderer->width / game->renderer->scale);
    float win_h = this->container ? this->container->abs_height : (game->renderer->height / game->renderer->scale);

    const float margin = 28.0f; // Padding from top and right screen borders
    float target_size = 88.0f;
    float target_x = win_w * 0.5f - target_size * 0.5f - margin;
    float target_y = -win_h * 0.5f + target_size * 0.5f + margin;
    float target_zoom = 4.0f;
    float target_cx = 0.5f;
    float target_cy = 0.5f;

    // Get player's normalized map coordinates
    struct rr_component_arena *arena =
        rr_simulation_get_arena(game->simulation, game->player_info->arena);
    float grid_size = 1024.0f;
    uint32_t maze_dim = 80;
    if (arena)
    {
        uint8_t b = arena->biome;
        if (b < rr_biome_id_max)
        {
            grid_size = RR_MAZES[b].grid_size;
            maze_dim = RR_MAZES[b].maze_dim;
        }
    }

    if (game->player_info)
    {
        EntityIdx active_flower = (game->player_info->soul_splitter_active &&
                                   game->player_info->active_split_index == 1 &&
                                   game->player_info->sub_flower_id != RR_NULL_ENTITY)
                                      ? (EntityIdx)game->player_info->sub_flower_id
                                      : (EntityIdx)game->player_info->flower_id;
        if (active_flower != RR_NULL_ENTITY)
        {
            struct rr_component_physical *phys =
                rr_simulation_get_physical(game->simulation, active_flower);
            if (phys && grid_size > 0 && maze_dim > 0)
            {
                float total_map = grid_size * maze_dim;
                target_cx = phys->lerp_x / total_map;
                target_cy = phys->lerp_y / total_map;
                if (target_cx < 0.0f) target_cx = 0.0f;
                if (target_cx > 1.0f) target_cx = 1.0f;
                if (target_cy < 0.0f) target_cy = 0.0f;
                if (target_cy > 1.0f) target_cy = 1.0f;
            }
        }
    }

    float mobile_scale = game->is_mobile ? 1.30f : 1.0f;

    if (effective_mode == 0)
    {
        target_size = 88.0f * mobile_scale; // Tren mobile to len 30% (~114.4f)
        target_x = win_w * 0.5f - target_size * 0.5f - margin;
        target_y = -win_h * 0.5f + target_size * 0.5f + margin;
        target_zoom = 4.0f;
        // target_cx and target_cy already set to player's normalized pos
    }
    else if (effective_mode == 1)
    {
        target_size = fminf(136.0f * mobile_scale, win_h * (game->is_mobile ? 0.31f : 0.24f));
        target_x = win_w * 0.5f - target_size * 0.5f - margin;
        target_y = -win_h * 0.5f + target_size * 0.5f + margin;
        target_zoom = 1.0f;
        target_cx = 0.5f;
        target_cy = 0.5f;
    }
    else // Mode 2: Center Large (to hon 30% theo yeu cau)
    {
        float min_dim = fminf(win_w, win_h);
        target_size = min_dim * 0.75f; // 0.576f * 1.30 = 0.7488f (~30% to hon)
        if (target_size > 520.0f) target_size = 520.0f;
        if (target_size < 312.0f) target_size = 312.0f;
        if (target_size > min_dim * 0.88f) target_size = min_dim * 0.88f;
        target_x = 0.0f;
        target_y = 0.0f;
        target_zoom = 1.0f;
        target_cx = 0.5f;
        target_cy = 0.5f;
    }

    if (!s_anim_inited)
    {
        s_anim_size = target_size;
        s_anim_x = target_x;
        s_anim_y = target_y;
        s_anim_zoom = target_zoom;
        s_anim_cx = target_cx;
        s_anim_cy = target_cy;
        s_anim_inited = true;
    }
    else
    {
        float dt = game->lerp_delta > 0.0f ? game->lerp_delta : 0.016f;
        float speed = 1.0f - expf(-9.0f * dt); // 2x slower smoother transition
        s_anim_size += (target_size - s_anim_size) * speed;
        s_anim_x += (target_x - s_anim_x) * speed;
        s_anim_y += (target_y - s_anim_y) * speed;
        s_anim_zoom += (target_zoom - s_anim_zoom) * speed;
        s_anim_cx += (target_cx - s_anim_cx) * speed;
        s_anim_cy += (target_cy - s_anim_cy) * speed;
    }

    this->x = s_anim_x;
    this->y = s_anim_y;
    this->width = this->abs_width = s_anim_size;
    this->height = this->abs_height = s_anim_size;
}

static void minimap_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    if (!game->simulation_ready)
        return;
    struct rr_renderer *renderer = game->renderer;
    rr_renderer_set_global_alpha(renderer, 0.90f);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(game->simulation, game->player_info->arena);
    float grid_size;
    uint32_t maze_dim;
    struct rr_maze_grid *grid;
    struct rr_maze_declaration const *maze;
    if (game->squad.squad_is_ancient)
    {
        uint8_t wi;
        switch (arena->biome)
        {
        case 0: wi = 0; break;
        case 1: wi = 1; break;
        case 3: wi = 2; break;
        default: wi = 0;
        }
        grid_size = RR_ANCIENT_MAZES[wi].grid_size;
        maze_dim = RR_ANCIENT_MAZES[wi].maze_dim;
        grid = RR_ANCIENT_MAZES[wi].maze;
        maze = &RR_ANCIENT_MAZES[wi];
    }
    else if (game->squad.squad_is_wave)
    {
        uint8_t wi;
        switch (arena->biome)
        {
        case 0: wi = 0; break;
        case 1: wi = 1; break;
        case 3: wi = 2; break;
        default: wi = 0;
        }
        grid_size = RR_WAVE_MAZES[wi].grid_size;
        maze_dim = RR_WAVE_MAZES[wi].maze_dim;
        grid = RR_WAVE_MAZES[wi].maze;
        maze = &RR_WAVE_MAZES[wi];
    }
    else
    {
        grid_size = RR_MAZES[arena->biome].grid_size;
        maze_dim = RR_MAZES[arena->biome].maze_dim;
        grid = RR_MAZES[arena->biome].maze;
        maze = &RR_MAZES[arena->biome];
    }

    DRAW_MINIMAP(&minimap, grid);

    float box_size = s_anim_size;

    // 1. Draw solid dark background and outer stroke matching florr.io
    rr_renderer_set_fill(renderer, 0xdd000000);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -box_size * 0.5f, -box_size * 0.5f, box_size, box_size, 6);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Clip to inside of box
    struct rr_renderer_context_state clip_state;
    rr_renderer_context_state_init(renderer, &clip_state);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -box_size * 0.5f, -box_size * 0.5f, box_size, box_size, 6);
    rr_renderer_clip(renderer);

    // 3. Draw map image with zoom and pan
    float map_display_size = box_size * s_anim_zoom;
    float pan_x = (0.5f - s_anim_cx) * map_display_size;
    float pan_y = (0.5f - s_anim_cy) * map_display_size;

    struct rr_renderer_context_state map_state;
    rr_renderer_context_state_init(renderer, &map_state);
    rr_renderer_translate(renderer, pan_x, pan_y);
    rr_renderer_scale(renderer, map_display_size / minimap.width);
    rr_renderer_draw_image(renderer, &minimap);
    rr_renderer_context_state_free(renderer, &map_state);

    // 4. Checkpoints
    for (uint8_t i = 0; i < maze->checkpoint_count; ++i)
    {
        if (game->squad.squad_is_wave)
            continue;
        struct rr_checkpoint checkpoint = maze->checkpoints[i];
        float norm_x = (2.0f * checkpoint.x + checkpoint.w) / (float)maze_dim;
        float norm_y = (2.0f * checkpoint.y + checkpoint.h) / (float)maze_dim;
        float checkpoint_x = (norm_x - 0.5f) * map_display_size + pan_x;
        float checkpoint_y = (norm_y - 0.5f) * map_display_size + pan_y;

        rr_renderer_set_fill(renderer, 0xff00ff00);
        rr_renderer_set_stroke(renderer, 0xff000000);
        rr_renderer_set_line_width(renderer, 1);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, checkpoint_x, checkpoint_y, 5);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        char checkpoint_number[4];
        snprintf(checkpoint_number, sizeof checkpoint_number, "%u",
                 (unsigned)(i + 1));
        rr_renderer_set_fill(renderer, 0xff000000);
        rr_renderer_set_text_size(renderer, 10);
        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_fill_text(renderer, checkpoint_number, checkpoint_x,
                              checkpoint_y);
    }

    // 5. Squad & Player dots
    for (uint32_t i = RR_SQUAD_MEMBER_COUNT; i > 0; --i)
    {
        if (game->player_infos[i - 1] == RR_NULL_ENTITY)
            continue;
        struct rr_component_player_info *player_info =
            rr_simulation_get_player_info(game->simulation,
                                          game->player_infos[i - 1]);
        if (player_info->arena != game->player_info->arena)
            continue;
        if (player_info->flower_id == RR_NULL_ENTITY)
            continue;
        struct rr_component_physical *physical =
            rr_simulation_get_physical(game->simulation,
                                       player_info->flower_id);
        if (physical == NULL)
            continue;

        float norm_x = physical->lerp_x / (grid_size * maze_dim);
        float norm_y = physical->lerp_y / (grid_size * maze_dim);
        float dot_x = (norm_x - 0.5f) * map_display_size + pan_x;
        float dot_y = (norm_y - 0.5f) * map_display_size + pan_y;

        if (i == 1) // Local Player
        {
            if (player_info->soul_splitter_active &&
                player_info->sub_flower_id != RR_NULL_ENTITY)
            {
                struct rr_component_physical *phys_sub =
                    rr_simulation_get_physical(game->simulation,
                                               (EntityIdx)player_info->sub_flower_id);
                if (phys_sub != NULL)
                {
                    float norm_sub_x = phys_sub->lerp_x / (grid_size * maze_dim);
                    float norm_sub_y = phys_sub->lerp_y / (grid_size * maze_dim);
                    float dot_sub_x = (norm_sub_x - 0.5f) * map_display_size + pan_x;
                    float dot_sub_y = (norm_sub_y - 0.5f) * map_display_size + pan_y;

                    // Ethereal tether line connecting Main Body (P1) and Split Clone (P2)
                    rr_renderer_set_stroke(renderer, 0x8840c4ff);
                    rr_renderer_set_line_width(renderer, 1.5f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_move_to(renderer, dot_x, dot_y);
                    rr_renderer_line_to(renderer, dot_sub_x, dot_sub_y);
                    rr_renderer_stroke(renderer);

                    uint8_t controlling_sub = (player_info->active_split_index == 1);

                    // --- P1 (Main Body) Dot ---
                    // Aura
                    rr_renderer_set_fill(renderer, controlling_sub ? 0x3300e6ff : 0x6600e6ff);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, dot_x, dot_y, controlling_sub ? 6.5f : 8.5f);
                    rr_renderer_fill(renderer);
                    // Core
                    rr_renderer_set_fill(renderer, controlling_sub ? 0xff00b0ff : 0xff00e6ff);
                    rr_renderer_set_stroke(renderer, 0xff000000);
                    rr_renderer_set_line_width(renderer, 1.5f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, dot_x, dot_y, controlling_sub ? 4.0f : 5.0f);
                    rr_renderer_fill(renderer);
                    rr_renderer_stroke(renderer);
                    // Label P1
                    rr_renderer_set_text_align(renderer, 1);
                    rr_renderer_set_text_baseline(renderer, 1);
                    rr_renderer_set_text_size(renderer, 9.0f);
                    rr_renderer_set_stroke(renderer, 0xff000000);
                    rr_renderer_set_line_width(renderer, 2.0f);
                    rr_renderer_stroke_text(renderer, "P1", dot_x, dot_y - 9.0f);
                    rr_renderer_set_fill(renderer, controlling_sub ? 0xffb3e5fc : 0xffffffff);
                    rr_renderer_fill_text(renderer, "P1", dot_x, dot_y - 9.0f);

                    // --- P2 (Split Clone Body) Dot ---
                    // Aura
                    rr_renderer_set_fill(renderer, controlling_sub ? 0x66e040fb : 0x33e040fb);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, dot_sub_x, dot_sub_y, controlling_sub ? 8.5f : 6.5f);
                    rr_renderer_fill(renderer);
                    // Core
                    rr_renderer_set_fill(renderer, controlling_sub ? 0xffe040fb : 0xffba68c8);
                    rr_renderer_set_stroke(renderer, 0xff000000);
                    rr_renderer_set_line_width(renderer, 1.5f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, dot_sub_x, dot_sub_y, controlling_sub ? 5.0f : 4.0f);
                    rr_renderer_fill(renderer);
                    rr_renderer_stroke(renderer);
                    // Label P2
                    rr_renderer_set_text_align(renderer, 1);
                    rr_renderer_set_text_baseline(renderer, 1);
                    rr_renderer_set_text_size(renderer, 9.0f);
                    rr_renderer_set_stroke(renderer, 0xff000000);
                    rr_renderer_set_line_width(renderer, 2.0f);
                    rr_renderer_stroke_text(renderer, "P2", dot_sub_x, dot_sub_y - 9.0f);
                    rr_renderer_set_fill(renderer, controlling_sub ? 0xffffffff : 0xffe1bee7);
                    rr_renderer_fill_text(renderer, "P2", dot_sub_x, dot_sub_y - 9.0f);
                }
                else
                {
                    rr_renderer_set_fill(renderer, 0xff00e6ff);
                    rr_renderer_set_stroke(renderer, 0xff000000);
                    rr_renderer_set_line_width(renderer, 1.5f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, dot_x, dot_y, 4.5f);
                    rr_renderer_fill(renderer);
                    rr_renderer_stroke(renderer);
                }
            }
            else
            {
                rr_renderer_set_fill(renderer, 0xff00e6ff); // Bright gold/cyan player dot
                rr_renderer_set_stroke(renderer, 0xff000000);
                rr_renderer_set_line_width(renderer, 1.5f);
                rr_renderer_begin_path(renderer);
                rr_renderer_arc(renderer, dot_x, dot_y, 4.5f);
                rr_renderer_fill(renderer);
                rr_renderer_stroke(renderer);
            }
        }
        else
        {
            rr_renderer_set_fill(renderer, 0xffff00ff);
            rr_renderer_set_stroke(renderer, 0xff000000);
            rr_renderer_set_line_width(renderer, 1.5f);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, dot_x, dot_y, 3.5f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);

            if (player_info->soul_splitter_active && player_info->sub_flower_id != RR_NULL_ENTITY)
            {
                struct rr_component_physical *phys_sub =
                    rr_simulation_get_physical(game->simulation, (EntityIdx)player_info->sub_flower_id);
                if (phys_sub != NULL)
                {
                    float norm_sub_x = phys_sub->lerp_x / (grid_size * maze_dim);
                    float norm_sub_y = phys_sub->lerp_y / (grid_size * maze_dim);
                    float dot_sub_x = (norm_sub_x - 0.5f) * map_display_size + pan_x;
                    float dot_sub_y = (norm_sub_y - 0.5f) * map_display_size + pan_y;

                    rr_renderer_set_fill(renderer, 0xffba68c8);
                    rr_renderer_set_stroke(renderer, 0xff000000);
                    rr_renderer_set_line_width(renderer, 1.0f);
                    rr_renderer_begin_path(renderer);
                    rr_renderer_arc(renderer, dot_sub_x, dot_sub_y, 3.0f);
                    rr_renderer_fill(renderer);
                    rr_renderer_stroke(renderer);
                }
            }
        }
    }

    if (game->squad.squad_is_wave)
    {
        for (uint8_t i = 0; i < maze->checkpoint_count; ++i)
        {
            struct rr_checkpoint checkpoint = maze->checkpoints[i];
            float norm_x = (2.0f * checkpoint.x + checkpoint.w) / (float)maze_dim;
            float norm_y = (2.0f * checkpoint.y + checkpoint.h) / (float)maze_dim;
            float checkpoint_x = (norm_x - 0.5f) * map_display_size + pan_x;
            float checkpoint_y = (norm_y - 0.5f) * map_display_size + pan_y;

            rr_renderer_set_fill(renderer, 0xff00ff00);
            rr_renderer_set_stroke(renderer, 0xff000000);
            rr_renderer_set_line_width(renderer, 1);
            rr_renderer_begin_path(renderer);
            rr_renderer_arc(renderer, checkpoint_x, checkpoint_y, 5);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            char checkpoint_number[4];
            snprintf(checkpoint_number, sizeof checkpoint_number, "%u",
                     (unsigned)(i + 1));
            rr_renderer_set_fill(renderer, 0xff000000);
            rr_renderer_set_text_size(renderer, 10);
            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_fill_text(renderer, checkpoint_number, checkpoint_x,
                                  checkpoint_y);
        }
    }

    // 6. Restore clip state
    rr_renderer_context_state_free(renderer, &clip_state);

    // 7. Biome label beneath the minimap
    const char *biome_name = "Primeval Forest";
    if (arena->biome == rr_biome_id_desert)
        biome_name = game->squad.squad_is_wave ? "Triassic Wave" : "Triassic";
    else if (arena->biome == rr_biome_id_hell_creek)
        biome_name = game->squad.squad_is_wave ? "Hell Creek Wave" : "Hell Creek";
    else if (arena->biome == rr_biome_id_ocean)
        biome_name = game->squad.squad_is_wave ? "Mesozoic Sea Wave" : "Mesozoic Sea";
    else if (arena->biome == rr_biome_id_halloween)
        biome_name = game->squad.squad_is_wave ? "Halloween Wave" : "Halloween Crypt";
    else
        biome_name = game->squad.squad_is_wave ? "Primeval Forest Wave" : "Primeval Forest";

    float text_y = box_size * 0.5f + 14.0f;
    rr_renderer_set_text_size(renderer, box_size > 300.0f ? 16 : 13);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_stroke(renderer, 0xff000000);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_stroke_text(renderer, (char *)biome_name, 0, text_y);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, (char *)biome_name, 0, text_y);

    rr_renderer_set_global_alpha(renderer, 1.0f);
}

static void minimap_redraw(void *captures)
{
    (void)captures;
    previous_biome = 255;
    previous_wave = 255;
    previous_ancient = 255;
    previous_hide_zone = 255;
}

static void minimap_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    game->cursor = rr_game_cursor_pointer;

    if ((game->input_data->mouse_buttons_up_this_tick & 1) && game->pressed == this)
    {
        rr_minimap_cycle_mode();
    }
}

struct rr_ui_element *rr_ui_minimap_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();

    this->abs_width = this->width = this->abs_height = this->height = 110;
    this->h_justify = 0;
    this->v_justify = 0;
    this->animate = minimap_on_animate;
    this->on_render = minimap_on_render;
    this->on_event = minimap_on_event;
    rr_renderer_init(&minimap);
    minimap.on_context_restore = minimap_redraw;
    return this;
}