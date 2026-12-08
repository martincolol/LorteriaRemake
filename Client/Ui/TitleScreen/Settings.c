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

#include <Client/Ui/Ui.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>
#include <Client/Assets/RenderFunctions.h>
#include <Client/DOM.h>

#include <Shared/Rivet.h>
#include <Shared/Utilities.h>

static uint8_t settings_container_should_show(struct rr_ui_element *this,
                                              struct rr_game *game)
{
    return game->menu_open == rr_game_menu_settings &&
           (!game->cache.hide_ui || !game->simulation_ready);
}

static void settings_container_animate(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    this->width = this->abs_width;
    this->height = this->abs_height;
    rr_renderer_translate(
        game->renderer, -(this->x + this->abs_width / 2) * 2 * this->animation,
        0);
}

static void settings_toggle_button_on_render(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    if (game->focused == this)
        renderer->state.filter.amount = 0.2;
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, this->fill);
    renderer->state.filter.amount += 0.2;
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->abs_width / 2,
                           -this->abs_height / 2, this->abs_width,
                           this->abs_height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff555555);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_stroke(renderer);
    rr_renderer_scale(renderer, 1.2);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 12.00, 1.62);
    rr_renderer_line_to(renderer, 12.00, -1.62);
    rr_renderer_bezier_curve_to(renderer, 10.35, -2.20, 9.31, -2.37, 8.78,
                                -3.64);
    rr_renderer_bezier_curve_to(renderer, 8.25, -4.91, 8.88, -5.77, 9.63,
                                -7.34);
    rr_renderer_line_to(renderer, 7.34, -9.63);
    rr_renderer_bezier_curve_to(renderer, 5.78, -8.89, 4.91, -8.25, 3.64,
                                -8.78);
    rr_renderer_bezier_curve_to(renderer, 2.37, -9.31, 2.20, -10.36, 1.62,
                                -12.00);
    rr_renderer_line_to(renderer, -1.62, -12.00);
    rr_renderer_bezier_curve_to(renderer, -2.20, -10.37, -2.37, -9.31, -3.64,
                                -8.78);
    rr_renderer_bezier_curve_to(renderer, -4.91, -8.25, -5.77, -8.88, -7.34,
                                -9.63);
    rr_renderer_line_to(renderer, -9.63, -7.34);
    rr_renderer_bezier_curve_to(renderer, -8.88, -5.78, -8.25, -4.91, -8.78,
                                -3.64);
    rr_renderer_bezier_curve_to(renderer, -9.31, -2.37, -10.37, -2.20, -12.00,
                                -1.62);
    rr_renderer_line_to(renderer, -12.00, 1.62);
    rr_renderer_bezier_curve_to(renderer, -10.37, 2.20, -9.31, 2.37, -8.78,
                                3.64);
    rr_renderer_bezier_curve_to(renderer, -8.25, 4.92, -8.90, 5.80, -9.63,
                                7.34);
    rr_renderer_line_to(renderer, -7.34, 9.63);
    rr_renderer_bezier_curve_to(renderer, -5.78, 8.88, -4.91, 8.25, -3.64,
                                8.78);
    rr_renderer_bezier_curve_to(renderer, -2.37, 9.31, -2.20, 10.36, -1.62,
                                12.00);
    rr_renderer_line_to(renderer, 1.62, 12.00);
    rr_renderer_bezier_curve_to(renderer, 2.20, 10.36, 2.37, 9.31, 3.64, 8.78);
    rr_renderer_bezier_curve_to(renderer, 4.91, 8.25, 5.76, 8.88, 7.34, 9.63);
    rr_renderer_line_to(renderer, 9.63, 7.34);
    rr_renderer_bezier_curve_to(renderer, 8.88, 5.78, 8.25, 4.91, 8.78, 3.64);
    rr_renderer_bezier_curve_to(renderer, 9.31, 2.37, 10.37, 2.20, 12.00, 1.62);
    rr_renderer_arc(renderer, 0, 0, 4);
    rr_renderer_fill(renderer);
}

static void ram_usage_get_text(struct rr_ui_element *this,
                               struct rr_game *game)
{
    (void)game;
    struct rr_ui_dynamic_text_metadata *data = this->data;
    double gb = rr_renderer_get_tab_ram_gb();
    double mb = gb * 1024.0;
    snprintf(data->text, 64, "Chrome Tab RAM: %.2f GB (%.0f MB)", gb, mb);
}

static struct rr_ui_element *ram_usage_text_init()
{
    return rr_ui_dynamic_text_init(15, 0xffa8ffb2, ram_usage_get_text);
}

static void poor_eqm_toggle_on_event(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
        *((uint8_t *)this->data) ^= 1;
    rr_renderer_text_cache_redraw(NULL);
    game->cursor = rr_game_cursor_pointer;
}

static struct rr_ui_element *poor_eqm_toggle_init()
{
    struct rr_ui_element *this = rr_ui_toggle_box_init(&g_poor_eqm);
    this->on_event = poor_eqm_toggle_on_event;
    return this;
}

static void settings_toggle_button_on_event(struct rr_ui_element *this,
                                            struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        if (game->menu_open == rr_game_menu_settings)
            game->menu_open = rr_game_menu_none;
        else
            game->menu_open = rr_game_menu_settings;
    }
    rr_ui_render_tooltip_below(this, game->settings_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

struct rr_ui_element *rr_ui_settings_toggle_button_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0x80888888);
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_event = settings_toggle_button_on_event;
    this->on_render = settings_toggle_button_on_render;
    return this;
}

static uint8_t settings_active_tab = 0;

struct settings_tab_button_metadata
{
    uint8_t tab_index;
    char const *title;
};

static void settings_tab_button_on_event(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        struct settings_tab_button_metadata *data = this->data;
        settings_active_tab = data->tab_index;
    }
    game->cursor = rr_game_cursor_pointer;
}

static void settings_tab_button_on_render(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    struct settings_tab_button_metadata *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    uint8_t is_active = (settings_active_tab == data->tab_index);

    if (rr_ui_mouse_over(this, game))
        rr_renderer_add_color_filter(renderer, 0xffffffff, 0.15f);

    rr_renderer_scale(renderer, renderer->scale);

    // Active vs Inactive tab color
    if (is_active)
    {
        rr_renderer_set_fill(renderer, 0xff555555);
        rr_renderer_set_stroke(renderer, 0xff333333);
        rr_renderer_set_line_width(renderer, 3);
    }
    else
    {
        rr_renderer_set_fill(renderer, 0xff777777);
        rr_renderer_set_stroke(renderer, 0xff505050);
        rr_renderer_set_line_width(renderer, 2);
    }

    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->abs_width / 2, -this->abs_height / 2,
                           this->abs_width, this->abs_height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Text label
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_fill(renderer, is_active ? 0xffffffff : 0xffdddddd);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, 14);
    rr_renderer_set_line_width(renderer, 14 * 0.12f);
    rr_renderer_stroke_text(renderer, data->title, 0, 0);
    rr_renderer_fill_text(renderer, data->title, 0, 0);
}

static struct rr_ui_element *settings_tab_button_init(uint8_t tab_index, char const *title, float w)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct settings_tab_button_metadata *data = malloc(sizeof *data);
    data->tab_index = tab_index;
    data->title = title;
    this->data = data;
    this->abs_width = this->width = w;
    this->abs_height = this->height = 28;
    this->on_render = settings_tab_button_on_render;
    this->on_event = settings_tab_button_on_event;
    return this;
}

static uint8_t tab_game_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this; (void)game;
    return settings_active_tab == 0;
}
static uint8_t tab_graphics_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this; (void)game;
    return settings_active_tab == 1;
}
static uint8_t tab_controls_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this; (void)game;
    return settings_active_tab == 2;
}
static uint8_t tab_credits_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this; (void)game;
    return settings_active_tab == 3;
}

static struct rr_ui_element *make_setting_toggle(uint8_t *pointer, char const *label_text, char const *hotkey_text)
{
    struct rr_ui_element *box = rr_ui_toggle_box_init(pointer);
    box->abs_width = box->abs_height = box->width = box->height = 24;
    struct rr_ui_element *left = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 14,
        box,
        rr_ui_text_init(label_text, 15, 0xffffffff),
        NULL
    );
    if (hotkey_text && hotkey_text[0])
    {
        struct rr_ui_element *row = rr_ui_flex_container_init(
            left, rr_ui_text_init(hotkey_text, 14, 0xffffe65d), 10);
        row->abs_width = row->width = 330;
        return row;
    }
    struct rr_ui_element *row = rr_ui_set_justify(left, -1, -1);
    row->abs_width = row->width = 330;
    return row;
}

static struct rr_ui_element *make_poor_eqm_setting()
{
    struct rr_ui_element *box = poor_eqm_toggle_init();
    box->abs_width = box->abs_height = box->width = box->height = 24;
    struct rr_ui_element *row = rr_ui_set_justify(
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 14,
            box,
            rr_ui_text_init("Poor eqm mode", 15, 0xffffffff),
            NULL),
        -1, -1);
    row->abs_width = row->width = 330;
    return row;
}

static void graphic_detail_get_text(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_dynamic_text_metadata *data = this->data;
    uint8_t lvl = game->cache.graphic_detail_level;
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;
    static const char *const lvl_names[5] = {
        "1 - Low", "1 - Low", "2 - Med", "3 - High", "4 - Ultra"
    };
    snprintf(data->text, 64, "%s", lvl_names[lvl]);
}

static void graphic_detail_slider_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    float val = game->graphic_detail_slider;
    int lvl = 1 + (int)floorf(val * 3.0f + 0.5f);
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;
    game->graphic_detail_slider = (float)(lvl - 1) / 3.0f;
    game->cache.graphic_detail_level = (uint8_t)lvl;
    game->cache.hide_custom_walls = (lvl <= 1);
    game->cache.hide_background = (lvl <= 1);
    game->cursor = rr_game_cursor_pointer;
}

static void graphic_detail_slider_animate(struct rr_ui_element *this, struct rr_game *game)
{
    float val = game->graphic_detail_slider;
    int lvl = 1 + (int)floorf(val * 3.0f + 0.5f);
    if (lvl < 1) lvl = 1;
    if (lvl > 4) lvl = 4;
    game->cache.graphic_detail_level = (uint8_t)lvl;
    game->cache.hide_custom_walls = (lvl <= 1);
    game->cache.hide_background = (lvl <= 1);
}

static struct rr_ui_element *make_graphic_detail_setting(struct rr_game *game)
{
    struct rr_ui_element *slider = rr_ui_h_slider_init(120, 20, &game->graphic_detail_slider, 1);
    slider->animate = graphic_detail_slider_animate;
    slider->on_event = graphic_detail_slider_on_event;

    struct rr_ui_element *badge = rr_ui_dynamic_text_init(14, 0xffffe65d, graphic_detail_get_text);
    badge->abs_width = badge->width = 75;

    struct rr_ui_element *row = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 10,
        rr_ui_text_init("Graphic detail", 15, 0xffffffff),
        slider,
        badge,
        NULL
    );
    row->abs_width = row->width = 330;
    return row;
}

static void settings_discord_btn_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        rr_page_open("https://discord.gg/epEaBuQ4Wj", 0);
    }
    game->cursor = rr_game_cursor_pointer;
}

static void settings_discord_btn_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    if (rr_ui_mouse_over(this, game))
        rr_renderer_add_color_filter(renderer, 0xffffffff, 0.15f);
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, 0xff5865f2);
    rr_renderer_set_stroke(renderer, 0xff4752c4);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->abs_width / 2, -this->abs_height / 2,
                           this->abs_width, this->abs_height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, 15);
    rr_renderer_set_line_width(renderer, 15 * 0.12f);
    rr_renderer_stroke_text(renderer, "Join Discord Server", 0, 0);
    rr_renderer_fill_text(renderer, "Join Discord Server", 0, 0);
}

static struct rr_ui_element *settings_discord_btn_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 200;
    this->abs_height = this->height = 34;
    this->on_render = settings_discord_btn_on_render;
    this->on_event = settings_discord_btn_on_event;
    return this;
}

struct rr_ui_element *rr_ui_settings_container_init(struct rr_game *game)
{
    struct rr_ui_element *tab_bar = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 6,
        settings_tab_button_init(0, "Game", 70),
        settings_tab_button_init(1, "Graphics", 82),
        settings_tab_button_init(2, "Controls", 82),
        settings_tab_button_init(3, "Credits", 74),
        NULL
    );

    // TAB 0: Game (Co che & Loi choi)
    struct rr_ui_element *tab_game_v = rr_ui_v_container_init(
        rr_ui_container_init(), 4, 6,
        make_setting_toggle(&game->cache.use_mouse, "Mouse movement", NULL),
        make_setting_toggle(&game->cache.hold_attack, "Hold attack", "[ [ ]"),
        make_setting_toggle(&game->cache.hold_defense, "Hold defense", "[ ] ]"),
        make_setting_toggle(&game->cache.disable_leave_hotkey, "Disable [Esc] hotkey", NULL),
        make_setting_toggle(&game->cache.no_loot, "No loot", NULL),
        make_setting_toggle(&game->cache.hate_anti_afk, "I hate anti AFK", NULL),
        make_setting_toggle(&game->cache.disable_chat, "Disable chat", NULL),
        NULL
    );
    struct rr_ui_element *tab_game = rr_ui_scroll_container_init(tab_game_v, 240);
    tab_game->should_show = tab_game_should_show;

    // TAB 1: Graphics (Do hoa & Hieu nang)
    struct rr_ui_element *tab_graphics_v = rr_ui_v_container_init(
        rr_ui_container_init(), 4, 6,
        make_setting_toggle(&game->cache.low_performance_mode, "Low performance mode", "[P]"),
        make_setting_toggle(&game->cache.hide_ui, "Hide UI", "[I]"),
        make_setting_toggle(&game->cache.hide_zone, "Hide zone", "[J]"),
        make_setting_toggle(&game->cache.screen_shake, "Screen shake", NULL),
        make_setting_toggle(&game->cache.hide_other_petals, "Hide other petals", NULL),
        make_setting_toggle(&game->cache.hide_particles, "Hide particles", NULL),
        make_setting_toggle(&game->cache.hide_damage, "Hide damage numbers", NULL),
        make_setting_toggle(&game->cache.hide_decor, "Hide decor", NULL),
        make_setting_toggle(&game->cache.hide_background, "Hide background", NULL),
        make_setting_toggle(&game->cache.hide_mobs, "Hide mobs", NULL),
        make_setting_toggle(&game->cache.hide_pet, "Hide pet", NULL),
        make_graphic_detail_setting(game),
        make_poor_eqm_setting(),
        NULL
    );
    struct rr_ui_element *tab_graphics = rr_ui_scroll_container_init(tab_graphics_v, 240);
    tab_graphics->should_show = tab_graphics_should_show;

    // TAB 2: Controls & Debug (Phim tat & He thong)
    struct rr_ui_element *tab_controls_v = rr_ui_v_container_init(
        rr_ui_container_init(), 4, 6,
        make_setting_toggle(&game->cache.show_hitboxes, "Show hitboxes", "[H]"),
        make_setting_toggle(&game->cache.show_loot, "Show loot", "[O]"),
        make_setting_toggle(&game->cache.show_coordinates, "Show coordinates", NULL),
        make_setting_toggle(&game->cache.displaying_debug_information, "Debug mode", "[;]"),
        rr_ui_set_justify(
            rr_ui_h_container_init(
                rr_ui_container_init(), 0, 8,
                ram_usage_text_init(),
                NULL),
            -1, -1),
        NULL
    );
    struct rr_ui_element *tab_controls = rr_ui_scroll_container_init(tab_controls_v, 240);
    tab_controls->should_show = tab_controls_should_show;

    // TAB 3: Credits (Thong tin game & Discord)
    struct rr_ui_element *tab_credits_v = rr_ui_set_justify(
        rr_ui_v_container_init(
            rr_ui_container_init(), 6, 6,
            rr_ui_text_init("Lorteria", 22, 0xffffe65d),
            rr_ui_text_init("Real-time Multiplayer Battle Arena", 13, 0xffffffff),
            rr_ui_text_init("Base engine: Paul Johnson & Maxim Nesterov", 13, 0xffcccccc),
            rr_ui_text_init("Customizations & features: Lorteria Team", 13, 0xffcccccc),
            rr_ui_static_space_init(4),
            rr_ui_text_init("Official Discord Community:", 14, 0xffffffff),
            settings_discord_btn_init(),
            NULL
        ),
        0, 0
    );
    struct rr_ui_element *tab_credits = rr_ui_scroll_container_init(tab_credits_v, 240);
    tab_credits->should_show = tab_credits_should_show;

    struct rr_ui_element *content = rr_ui_v_container_init(
        rr_ui_container_init(), 0, 0,
        tab_game,
        tab_graphics,
        tab_controls,
        tab_credits,
        NULL
    );

    struct rr_ui_element *main_v = rr_ui_v_container_init(
        rr_ui_container_init(), 10, 8,
        rr_ui_text_init("Settings", 24, 0xffffffff),
        tab_bar,
        content,
        NULL
    );

    struct rr_ui_element *this = rr_ui_pad(
        rr_ui_set_fill_stroke(
            rr_ui_v_pad(
                rr_ui_set_justify(main_v, -1, -1),
                50
            ),
            0xf0888888, 0xff555555
        ),
        10
    );
    this->stroke_width = 3;
    this->animate = settings_container_animate;
    this->should_show = settings_container_should_show;
    return this;
}