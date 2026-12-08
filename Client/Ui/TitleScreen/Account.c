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

#include <Client/DOM.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#include <Shared/Squad.h>
#include <Shared/StaticData.h>
#include <Shared/Utilities.h>

#include <time.h>

static uint8_t account_container_should_show(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    return game->menu_open == rr_game_menu_account;
}

static uint8_t account_button_should_show(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    // if (game->account_linked == 0 && !game->simulation_ready)
    // {
    //     rr_ui_render_tooltip_right(this, game->link_reminder_tooltip, game);
    // }
    return 1;
}

static void account_container_animate(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    this->width = this->abs_width;
    this->height = this->abs_height;
    rr_renderer_translate(
        game->renderer, -(this->x + this->abs_width / 2) * 2 * this->animation,
        0);
}

static void account_toggle_button_on_render(struct rr_ui_element *this,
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
    rr_renderer_set_stroke(renderer, 0xff8f2a2a);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_stroke(renderer);
    rr_renderer_scale(renderer, 0.025);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 211.43, -3.40);
    rr_renderer_bezier_curve_to(renderer, 157.31, 44.35, 85.45, 73.66, 6.27,
                                73.66);
    rr_renderer_bezier_curve_to(renderer, -74.10, 73.66, -147.13, 43.40,
                                -201.50, -5.76);
    rr_renderer_bezier_curve_to(renderer, -327.95, 27.33, -406.19, 140.31,
                                -406.19, 275.28);
    rr_renderer_line_to(renderer, -406.19, 344.06);
    rr_renderer_bezier_curve_to(renderer, -406.19, 505.03, 406.20, 505.03,
                                406.20, 344.06);
    rr_renderer_line_to(renderer, 406.20, 275.28);
    rr_renderer_bezier_curve_to(renderer, 406.19, 143.86, 331.98, 32.77, 211.43,
                                -3.40);
    rr_renderer_move_to(renderer, 6.27, 24.73);
    rr_renderer_bezier_curve_to(renderer, 146.43, 24.73, 260.36, -84.71, 260.36,
                                -219.91);
    rr_renderer_bezier_curve_to(renderer, 260.36, -355.11, 146.67, -464.78,
                                6.27, -464.78);
    rr_renderer_bezier_curve_to(renderer, -133.66, -464.78, -247.59, -355.11,
                                -247.59, -219.91);
    rr_renderer_bezier_curve_to(renderer, -247.59, -84.70, -133.66, 24.73, 6.27,
                                24.73);
    rr_renderer_fill(renderer);
}

static void account_toggle_button_on_event(struct rr_ui_element *this,
                                           struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        if (game->menu_open == rr_game_menu_account)
            game->menu_open = rr_game_menu_none;
        else
            game->menu_open = rr_game_menu_account;
    }
    rr_ui_render_tooltip_below(this, game->account_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

struct rr_ui_element *rr_ui_account_toggle_button_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0xE6d04444);
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_event = account_toggle_button_on_event;
    this->on_render = account_toggle_button_on_render;
    this->should_show = account_button_should_show;
    return this;
}

static void render_link(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    if (rr_ui_mouse_over(this, game))
        rr_renderer_add_color_filter(renderer, 0xff000000, 0.2);
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, 0x80888888);
    renderer->state.filter.amount += 0.2;
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->abs_width / 2,
                           -this->abs_height / 2, this->abs_width,
                           this->abs_height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_scale(renderer, 0.85);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 14.60, -10.21);
    rr_renderer_line_to(renderer, 10.52, -14.24);
    rr_renderer_bezier_curve_to(renderer, 8.71, -16.02, 5.78, -16.03, 3.97,
                                -14.26);
    rr_renderer_line_to(renderer, -0.55, -9.85);
    rr_renderer_bezier_curve_to(renderer, -2.36, -8.08, -2.37, -5.20, -0.57,
                                -3.42);
    rr_renderer_line_to(renderer, 2.02, -5.91);
    rr_renderer_bezier_curve_to(renderer, 1.75, -6.70, 2.08, -7.60, 2.72,
                                -8.23);
    rr_renderer_line_to(renderer, 5.60, -11.04);
    rr_renderer_bezier_curve_to(renderer, 6.51, -11.92, 7.97, -11.92, 8.87,
                                -11.03);
    rr_renderer_line_to(renderer, 11.32, -8.61);
    rr_renderer_bezier_curve_to(renderer, 12.22, -7.72, 12.22, -6.28, 11.31,
                                -5.39);
    rr_renderer_line_to(renderer, 8.43, -2.59);
    rr_renderer_bezier_curve_to(renderer, 7.82, -1.99, 6.82, -1.67, 6.05,
                                -1.87);
    rr_renderer_line_to(renderer, 3.51, 0.61);
    rr_renderer_bezier_curve_to(renderer, 5.32, 2.39, 8.24, 2.40, 10.06, 0.63);
    rr_renderer_line_to(renderer, 14.58, -3.78);
    rr_renderer_bezier_curve_to(renderer, 16.39, -5.55, 16.40, -8.43, 14.60,
                                -10.21);
    rr_renderer_move_to(renderer, -1.97, 5.95);
    rr_renderer_bezier_curve_to(renderer, -1.76, 6.72, -2.10, 7.72, -2.72,
                                8.33);
    rr_renderer_line_to(renderer, -5.41, 10.96);
    rr_renderer_bezier_curve_to(renderer, -6.33, 11.86, -7.83, 11.85, -8.74,
                                10.94);
    rr_renderer_line_to(renderer, -11.24, 8.48);
    rr_renderer_bezier_curve_to(renderer, -12.16, 7.58, -12.15, 6.10, -11.23,
                                5.21);
    rr_renderer_line_to(renderer, -8.54, 2.58);
    rr_renderer_bezier_curve_to(renderer, -7.88, 1.94, -6.94, 1.62, -6.12,
                                1.89);
    rr_renderer_line_to(renderer, -3.52, -0.68);
    rr_renderer_bezier_curve_to(renderer, -5.36, -2.49, -8.35, -2.50, -10.19,
                                -0.70);
    rr_renderer_line_to(renderer, -14.56, 3.56);
    rr_renderer_bezier_curve_to(renderer, -16.40, 5.37, -16.41, 8.30, -14.58,
                                10.11);
    rr_renderer_line_to(renderer, -10.42, 14.22);
    rr_renderer_bezier_curve_to(renderer, -8.59, 16.03, -5.60, 16.04, -3.75,
                                14.24);
    rr_renderer_line_to(renderer, 0.61, 9.98);
    rr_renderer_bezier_curve_to(renderer, 2.45, 8.17, 2.46, 5.24, 0.63, 3.43);
    rr_renderer_line_to(renderer, -1.97, 5.95);
    rr_renderer_move_to(renderer, -4.81, 4.78);
    rr_renderer_bezier_curve_to(renderer, -4.20, 5.39, -3.20, 5.40, -2.57,
                                4.78);
    rr_renderer_line_to(renderer, 4.88, -2.63);
    rr_renderer_bezier_curve_to(renderer, 5.50, -3.25, 5.51, -4.25, 4.89,
                                -4.87);
    rr_renderer_bezier_curve_to(renderer, 4.28, -5.48, 3.28, -5.48, 2.66,
                                -4.87);
    rr_renderer_line_to(renderer, -4.80, 2.54);
    rr_renderer_bezier_curve_to(renderer, -5.42, 3.16, -5.42, 4.16, -4.81,
                                4.78);
    rr_renderer_fill(renderer);
}

static void link_rivet_account(struct rr_ui_element *this, struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
        rr_discord_oauth2_link_account();
    rr_ui_render_tooltip_right(this, game->link_account_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

struct profile_card_metadata
{
    const char *label;
    void (*get_val_fn)(struct rr_game *, char *, size_t);
    char static_val[64];
    float val_font_sz;
    void (*on_click)(struct rr_game *);
    uint8_t show_copy_tooltip;
    uint8_t is_action_btn;
};

static void profile_card_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct profile_card_metadata *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_scale(renderer, renderer->scale);

    float w = this->width;
    float h = this->height;
    uint8_t hover = rr_ui_mouse_over(this, game);

    // Card background: deep reddish/maroon pill card matching reference profile
    uint32_t fill_color = hover ? 0xddb63838 : 0xdda03030;
    uint32_t stroke_color = hover ? 0xffffffff : 0xff772020;

    rr_renderer_set_fill(renderer, fill_color);
    rr_renderer_set_stroke(renderer, stroke_color);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -w * 0.5f, -h * 0.5f, w, h, 6.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Label at top
    rr_renderer_set_text_align(renderer, 1); // center
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 11.5f);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_set_stroke(renderer, 0xff3b0a0a);
    rr_renderer_set_fill(renderer, 0xfff0d0d0);
    rr_renderer_stroke_text(renderer, data->label, 0.0f, -h * 0.22f);
    rr_renderer_fill_text(renderer, data->label, 0.0f, -h * 0.22f);

    // Dynamic value at bottom
    char val_str[128] = "--";
    if (data->get_val_fn)
        data->get_val_fn(game, val_str, sizeof val_str);
    else if (data->static_val[0])
        strncpy(val_str, data->static_val, sizeof val_str);

    float val_sz = data->val_font_sz > 0.0f ? data->val_font_sz : 14.5f;
    rr_renderer_set_text_size(renderer, val_sz);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_set_stroke(renderer, 0xff250505);
    rr_renderer_set_fill(renderer, data->is_action_btn ? 0xffffe89e : 0xffffffff);
    rr_renderer_stroke_text(renderer, val_str, 0.0f, h * 0.22f);
    rr_renderer_fill_text(renderer, val_str, 0.0f, h * 0.22f);

    rr_renderer_context_state_free(renderer, &state);
}

static void profile_card_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    struct profile_card_metadata *data = this->data;
    if (rr_ui_mouse_over(this, game))
    {
        if (data->on_click)
        {
            game->cursor = rr_game_cursor_pointer;
            if ((game->input_data->mouse_buttons_up_this_tick & 1) && game->pressed == this)
            {
                data->on_click(game);
            }
        }
        if (data->show_copy_tooltip && game->click_to_copy_tooltip)
        {
            rr_ui_render_tooltip_above(this, game->click_to_copy_tooltip, game);
        }
    }
}

static struct rr_ui_element *profile_card_init(
    float w, float h, const char *label,
    void (*get_val_fn)(struct rr_game *, char *, size_t),
    const char *static_val, float val_font_sz,
    void (*on_click)(struct rr_game *),
    uint8_t show_copy_tooltip, uint8_t is_action_btn)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct profile_card_metadata *data = malloc(sizeof *data);
    memset(data, 0, sizeof *data);
    data->label = label;
    data->get_val_fn = get_val_fn;
    if (static_val)
        strncpy(data->static_val, static_val, sizeof(data->static_val) - 1);
    data->val_font_sz = val_font_sz;
    data->on_click = on_click;
    data->show_copy_tooltip = show_copy_tooltip;
    data->is_action_btn = is_action_btn;

    this->data = data;
    this->abs_width = this->width = w;
    this->abs_height = this->height = h;
    this->on_render = profile_card_on_render;
    this->on_event = profile_card_on_event;
    return this;
}

static void get_val_xp(struct rr_game *game, char *buf, size_t sz)
{
    double xp = game->cache.experience;
    uint32_t lvl = level_from_xp(xp);
    if (xp >= 1e12)
        snprintf(buf, sz, "%.2fT (Lvl %u)", xp / 1e12, lvl);
    else if (xp >= 1e9)
        snprintf(buf, sz, "%.2fB (Lvl %u)", xp / 1e9, lvl);
    else if (xp >= 1e6)
        snprintf(buf, sz, "%.2fM (Lvl %u)", xp / 1e6, lvl);
    else if (xp >= 1e3)
        snprintf(buf, sz, "%.2fK (Lvl %u)", xp / 1e3, lvl);
    else
        snprintf(buf, sz, "%.0f (Lvl %u)", xp, lvl);
}

static void get_val_time_joined(struct rr_game *game, char *buf, size_t sz)
{
    uint32_t t = game->cache.account_created_at;
    if (t == 0)
        snprintf(buf, sz, "--");
    else
    {
        time_t tt = (time_t)t;
        struct tm *tm = localtime(&tt);
        if (tm == NULL)
            snprintf(buf, sz, "--");
        else
            strftime(buf, sz, "%m/%d/%Y", tm);
    }
}

static void get_val_time_played(struct rr_game *game, char *buf, size_t sz)
{
    uint32_t s = game->cache.account_play_seconds;
    if (s == 0)
        snprintf(buf, sz, "--");
    else if (s < 3600)
        snprintf(buf, sz, "%um %02us", s / 60, s % 60);
    else if (s < 86400)
        snprintf(buf, sz, "%uh %02um", s / 3600, (s / 60) % 60);
    else
        snprintf(buf, sz, "%ud %02uh", s / 86400, (s / 3600) % 24);
}

static void get_val_max_wave(struct rr_game *game, char *buf, size_t sz)
{
    uint32_t mw = game->squad.max_wave;
    if (mw >= RR_WAVE_FIRST)
        snprintf(buf, sz, "%u", mw - RR_WAVE_FIRST + 1);
    else
        snprintf(buf, sz, "%u", mw);
}

static void format_commas(uint64_t num, char *out, size_t out_sz)
{
    char temp[64];
    snprintf(temp, sizeof temp, "%llu", (unsigned long long)num);
    int len = (int)strlen(temp);
    int out_idx = 0;
    for (int i = 0; i < len; ++i)
    {
        if (i > 0 && (len - i) % 3 == 0 && out_idx + 1 < (int)out_sz)
            out[out_idx++] = ',';
        if (out_idx + 1 < (int)out_sz)
            out[out_idx++] = temp[i];
    }
    out[out_idx] = '\0';
}

static void get_val_mobs_killed(struct rr_game *game, char *buf, size_t sz)
{
    uint64_t total = 0;
    for (int i = 0; i < rr_mob_id_max; ++i)
        for (int r = 0; r < rr_rarity_id_max; ++r)
            total += game->cache.mob_kills[i][r];
    format_commas(total, buf, sz);
}

static void get_val_petals_owned(struct rr_game *game, char *buf, size_t sz)
{
    uint64_t total = 0;
    for (int i = 1; i < rr_petal_id_max; ++i)
        for (int r = 0; r < rr_rarity_id_max; ++r)
            total += game->inventory[i][r];
    format_commas(total, buf, sz);
}

static void get_val_max_streak(struct rr_game *game, char *buf, size_t sz)
{
    uint32_t ms = game->daily_streak.max_streak_count;
    if (ms == 0 && game->daily_streak.streak_count > 0)
        ms = game->daily_streak.streak_count;
    snprintf(buf, sz, "%u %s", ms, ms == 1 ? "Day" : "Days");
}

static void get_val_account_name(struct rr_game *game, char *buf, size_t sz)
{
    if (game->rivet_account.name[0])
        snprintf(buf, sz, "%s", game->rivet_account.name);
    else if (game->cache.nickname[0])
        snprintf(buf, sz, "%s", game->cache.nickname);
    else
        snprintf(buf, sz, "Player");
}

static void get_val_uuid(struct rr_game *game, char *buf, size_t sz)
{
    if (game->rivet_account.uuid[0])
        snprintf(buf, sz, "%s", game->rivet_account.uuid);
    else
        snprintf(buf, sz, "No UUID");
}

static void get_val_discord_status(struct rr_game *game, char *buf, size_t sz)
{
    if (game->account_linked)
        snprintf(buf, sz, "Linked");
    else
        snprintf(buf, sz, "Link Account");
}

static void click_uuid_action(struct rr_game *game)
{
    if (game->rivet_account.uuid[0])
        rr_copy_string(game->rivet_account.uuid);
}

static void click_discord_action(struct rr_game *game)
{
    if (!game->account_linked)
        rr_discord_oauth2_link_account();
}

static void get_profile_title_text(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_dynamic_text_metadata *data = this->data;
    const char *name = game->rivet_account.name[0] ? game->rivet_account.name :
                       (game->cache.nickname[0] ? game->cache.nickname : "Player");
    snprintf(data->text, 64, "%s's Profile", name);
}

static void get_profile_footer_text(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_dynamic_text_metadata *data = this->data;
    if (game->account_linked)
        snprintf(data->text, 64, "Account synchronized with Discord");
    else
        snprintf(data->text, 64, "Login with Discord to save progress across devices");
}

struct rr_ui_element *rr_ui_account_container_init(struct rr_game *game)
{
    (void)game;
    // Row 1: Xp (150) | Time Joined (106) | Time Played (106) | Max Wave (94) -> total width 474
    struct rr_ui_element *row1 = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 6,
        profile_card_init(150.0f, 46.0f, "Xp", get_val_xp, NULL, 14.0f, NULL, 0, 0),
        profile_card_init(106.0f, 46.0f, "Time Joined", get_val_time_joined, NULL, 13.0f, NULL, 0, 0),
        profile_card_init(106.0f, 46.0f, "Time Played", get_val_time_played, NULL, 13.0f, NULL, 0, 0),
        profile_card_init(94.0f, 46.0f, "Max Wave", get_val_max_wave, NULL, 14.5f, NULL, 0, 0),
        NULL
    );

    // Row 2: Mobs Killed (114) | Petals Owned (114) | Max Streak (114) | Account Name (114) -> total width 474
    struct rr_ui_element *row2 = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 6,
        profile_card_init(114.0f, 46.0f, "Mobs Killed", get_val_mobs_killed, NULL, 14.0f, NULL, 0, 0),
        profile_card_init(114.0f, 46.0f, "Petals Owned", get_val_petals_owned, NULL, 14.0f, NULL, 0, 0),
        profile_card_init(114.0f, 46.0f, "Max Streak", get_val_max_streak, NULL, 14.0f, NULL, 0, 0),
        profile_card_init(114.0f, 46.0f, "Account Name", get_val_account_name, NULL, 13.0f, NULL, 0, 0),
        NULL
    );

    // Row 3: Account UUID (318) | Discord Status (150) -> total width 474
    struct rr_ui_element *row3 = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 6,
        profile_card_init(318.0f, 46.0f, "UUID (Click to Copy)", get_val_uuid, NULL, 11.0f, click_uuid_action, 1, 0),
        profile_card_init(150.0f, 46.0f, "Discord", get_val_discord_status, NULL, 13.5f, click_discord_action, 0, 1),
        NULL
    );

    struct rr_ui_element *main_v = rr_ui_v_container_init(
        rr_ui_container_init(), 10, 6,
        rr_ui_dynamic_text_init(22, 0xffffffff, get_profile_title_text),
        rr_ui_static_space_init(2),
        row1,
        row2,
        row3,
        rr_ui_static_space_init(2),
        rr_ui_dynamic_text_init(12, 0xd0f0d0d0, get_profile_footer_text),
        NULL
    );

    struct rr_ui_element *this = rr_ui_pad(
        rr_ui_set_fill_stroke(
            rr_ui_v_pad(
                rr_ui_set_justify(main_v, -1, -1),
                50
            ),
            0xE6d04444, 0xff8f2a2a
        ),
        10
    );
    this->stroke_width = 3;
    this->animate = account_container_animate;
    this->should_show = account_container_should_show;
    return this;
}
