// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <Client/Ui/Ui.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Client/Ui/Engine.h>
#include <Shared/StaticData.h>
#include <Shared/Utilities.h>

#define RR_WAVE_MOB_ICON_SIZE 54 // 60 * 0.9 (nhỏ lại 10%)
#define RR_WAVE_SUB_ICON_SIZE 49.5f // 55 * 0.9 (nhỏ lại 10%)
#define RR_WAVE_MOB_H_SPACING -6
#define RR_WAVE_MOB_V_SPACING -10
#define RR_WAVE_ROW_GAP 6
#define RR_WAVE_MOB_COLS 16

// Thanh tiến trình 2 pha: pha 1 (xanh) chạy đầy thanh trong N giây đầu,
// hết pha 1 thì pha 2 (đỏ) chạy đè lên và chạy đầy thanh trong N giây tiếp theo.
// NOTE: giả định wave_timer_ticks đếm ngược từ đúng RR_WAVE_BAR_TOTAL_TICKS.
// Nếu tổng thời gian wave thực tế khác 180s, sửa RR_WAVE_BAR_PHASE_SECONDS cho khớp.
#define RR_WAVE_TICKS_PER_SECOND 25u
#define RR_WAVE_BAR_PHASE_SECONDS 90u
#define RR_WAVE_BAR_PHASE_TICKS (RR_WAVE_BAR_PHASE_SECONDS * RR_WAVE_TICKS_PER_SECOND)
#define RR_WAVE_BAR_TOTAL_TICKS (RR_WAVE_BAR_PHASE_TICKS * 2u)

struct mob_rarity_entry
{
    uint8_t rarity;
    uint32_t count;
};

struct mob_group
{
    uint8_t id;
    struct mob_rarity_entry rarities[rr_rarity_id_max];
    uint8_t rarity_count;
    uint32_t total_count;
};

struct wave_timer_icon_pos
{
    uint8_t id;
    uint8_t rarity;
    uint32_t count;
    float sx, sy;
    float local_size;
    float pixel_radius;
};

struct wave_timer_data
{
    struct wave_timer_icon_pos icons[rr_mob_id_max * rr_rarity_id_max];
    uint32_t icon_count;
    struct rr_ui_element *active_tooltip;
};

static int group_sort(const void *a, const void *b)
{
    const struct mob_group *ea = a, *eb = b;
    uint8_t ha = ea->rarity_count ? ea->rarities[0].rarity : 0;
    uint8_t hb = eb->rarity_count ? eb->rarities[0].rarity : 0;
    if (ha != hb) return hb - ha;
    return (int)ea->id - (int)eb->id;
}

static uint8_t wave_timer_should_show(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    return !game->cache.hide_ui && game->squad.squad_is_wave &&
           game->simulation_ready &&
           game->squad.wave_state != rr_wave_state_lobby;
}

static void draw_mob_icon(struct rr_renderer *renderer, uint8_t id,
                          uint8_t rarity, float size)
{
    struct rr_renderer_context_state icon_state;
    rr_renderer_context_state_init(renderer, &icon_state);

    rr_renderer_scale(renderer, size / 60 * renderer->scale);
    rr_renderer_draw_background(renderer, rarity, 1);

    float mob_radius = RR_MOB_DATA[id].radius;
    float scale = 0.65f * 25.0f / (mob_radius > 25 ? mob_radius : 25);
    rr_renderer_scale(renderer, scale);
    rr_renderer_rotate(renderer, -0.78539816339f);
    rr_renderer_draw_mob(renderer, id, 0, 0, 1, RR_MOB_DATA[id].radius, 0, 0,
                         0);

    if (id == rr_mob_id_house_centipede)
    {
        rr_renderer_translate(renderer, -2 * RR_MOB_DATA[id].radius, 0);
        rr_renderer_draw_mob(renderer, id, 0, 0, 1 | 4,
                             RR_MOB_DATA[id].radius, 0, 0, 0);
    }

    rr_renderer_context_state_free(renderer, &icon_state);
}

static void draw_count(struct rr_renderer *renderer, uint32_t count,
                       float size, float ox, float oy)
{
    rr_renderer_scale(renderer, size / 60);
    rr_renderer_translate(renderer, ox, oy);
    rr_renderer_rotate(renderer, 0.5f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 15);
    rr_renderer_set_line_width(renderer, 15 * 0.16f);

    char ctext[12] = "x";
    sprintf(&ctext[1], "%u", count);
    rr_renderer_stroke_text(renderer, ctext, 0, 0);
    rr_renderer_fill_text(renderer, ctext, 0, 0);
}

static float group_bottom_extent(uint8_t rarity_count, float icon_size,
                                 float sub_size, float v_spacing)
{
    if (rarity_count <= 1)
        return icon_size / 2.0f;

    float sub_y = icon_size + v_spacing;
    float bottom = sub_y + sub_size / 2.0f;
    for (uint8_t ri = 2; ri < rarity_count; ++ri)
    {
        sub_y += sub_size + v_spacing;
        bottom = sub_y + sub_size / 2.0f;
    }
    return bottom;
}

static void wave_timer_on_render(struct rr_ui_element *this,
                                 struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_simulation *sim = game->simulation;
    struct wave_timer_data *data = this->data;

    if (data->active_tooltip)
    {
        data->active_tooltip->should_show = rr_ui_never_show;
        data->active_tooltip = NULL;
    }

    struct mob_group groups[rr_mob_id_max];
    uint32_t group_count = 0;
    uint32_t total_alive = 0;

    for (uint32_t e = 0; e < RR_MAX_ENTITY_COUNT; ++e)
    {
        EntityIdx idx = (EntityIdx)e;
        if (!(sim->entity_tracker[idx] & 1) || !rr_simulation_has_mob(sim, idx))
            continue;

        struct rr_component_mob *mob = rr_simulation_get_mob(sim, idx);
        if (!mob || mob->player_spawned) continue;

        uint32_t gi;
        for (gi = 0; gi < group_count; ++gi)
            if (groups[gi].id == mob->id) break;

        if (gi == group_count)
        {
            if (group_count >= rr_mob_id_max) continue;
            memset(&groups[group_count], 0, sizeof(struct mob_group));
            groups[group_count].id = mob->id;
            ++group_count;
            gi = group_count - 1;
        }

        uint8_t ri;
        struct mob_group *g = &groups[gi];
        for (ri = 0; ri < g->rarity_count; ++ri)
            if (g->rarities[ri].rarity == mob->rarity) break;

        if (ri == g->rarity_count)
        {
            if (g->rarity_count >= rr_rarity_id_max) continue;
            g->rarities[ri].rarity = mob->rarity;
            g->rarities[ri].count = 0;
            ++g->rarity_count;
        }

        ++g->rarities[ri].count;
        ++g->total_count;
        ++total_alive;
    }

    for (uint32_t gi = 0; gi < group_count; ++gi)
    {
        struct mob_group *g = &groups[gi];
        for (uint8_t ri = 0; ri < g->rarity_count; ++ri)
            for (uint8_t rj = ri + 1; rj < g->rarity_count; ++rj)
                if (g->rarities[rj].rarity > g->rarities[ri].rarity)
                {
                    struct mob_rarity_entry tmp = g->rarities[ri];
                    g->rarities[ri] = g->rarities[rj];
                    g->rarities[rj] = tmp;
                }
    }

    qsort(groups, group_count, sizeof(struct mob_group), group_sort);

    float view_w = (float)renderer->width / renderer->scale;
    float view_h = (float)renderer->height / renderer->scale;

    float cx = 0.0f;
    float y = 0.0f;
    float bar_w = 0.0f;
    float bar_h = 0.0f;
    float bar_r = 0.0f;
    float bar_x = 0.0f;
    float bar_y = 0.0f;
    float bar_center_y = 0.0f;
    float icon_size = 0.0f;
    float sub_size = 0.0f;
    float h_spacing = 0.0f;
    float v_spacing = 0.0f;
    float row_gap = 0.0f;
    uint32_t max_cols = 16;
    float count_font_sz = 13.0f;

    if (game->is_mobile)
    {
        // ------------------ RIENG CHO DIEN THOAI (MOBILE) ------------------
        y = -view_h * 0.46f + 8.0f;

        // 1. Tieu de Wave (to, ro rang, can giua)
        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_text_size(renderer, 24.0f);
        rr_renderer_set_line_width(renderer, 3.0f);

        char wave_text[32];
        sprintf(wave_text, "Wave %u", game->squad.selected_wave);
        rr_renderer_stroke_text(renderer, wave_text, cx, y);
        rr_renderer_fill_text(renderer, wave_text, cx, y);

        y += 20.0f;

        if (game->squad.special_wave_active)
        {
            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_fill(renderer, 0xffff4444);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_size(renderer, 14.0f);
            rr_renderer_set_line_width(renderer, 2.0f);
            rr_renderer_stroke_text(renderer, "SPECIAL", cx, y);
            rr_renderer_fill_text(renderer, "SPECIAL", cx, y);

            y += 14.0f;
        }

        // 2. Timer: Can giua ngay tren thanh mau de toan bo UI can xung hoan hao tren mobile
        if (game->squad.wave_state == rr_wave_state_active &&
            game->squad.wave_timer_ticks > 0)
        {
            uint32_t secs = game->squad.wave_timer_ticks / 25;
            uint32_t mins = secs / 60;
            secs %= 60;

            char timer_text[16];
            sprintf(timer_text, "%02u:%02u", mins, secs);

            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_fill(renderer, 0xffffcc44);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_size(renderer, 16.0f);
            rr_renderer_set_line_width(renderer, 2.5f);
            rr_renderer_stroke_text(renderer, timer_text, cx, y);
            rr_renderer_fill_text(renderer, timer_text, cx, y);

            y += 16.0f;
        }
        else if (game->squad.wave_state == rr_wave_state_countdown &&
                 game->squad.wave_countdown > 0)
        {
            char timer_text[32];
            sprintf(timer_text, "Next in %us", game->squad.wave_countdown);

            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_fill(renderer, 0xff44ff44);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_size(renderer, 15.0f);
            rr_renderer_set_line_width(renderer, 2.5f);
            rr_renderer_stroke_text(renderer, timer_text, cx, y);
            rr_renderer_fill_text(renderer, timer_text, cx, y);

            y += 16.0f;
        }

        // 3. Thanh tien trinh to ro rang (220-270px, day 20px)
        bar_w = fminf(view_w * 0.50f, 270.0f);
        if (bar_w < 220.0f) bar_w = 220.0f;
        bar_h = 20.0f;
        bar_r = bar_h / 2.0f;
        bar_x = cx - bar_w / 2.0f;
        bar_y = y;
        bar_center_y = bar_y + bar_h * 0.5f;

        count_font_sz = 13.5f;

        // 4. Icon mob to, ro rang (50px / 45px), can chinh theo chieu ngang
        icon_size = 50.0f;
        sub_size = 45.0f;
        h_spacing = -5.0f;
        v_spacing = -8.0f;
        row_gap = 6.0f;

        float c_w = icon_size + h_spacing;
        max_cols = (uint32_t)((view_w * 0.85f) / c_w);
        if (max_cols < 6) max_cols = 6;
        if (max_cols > 8) max_cols = 8;
    }
    else
    {
        // ------------------ DESKTOP PC (GIU NGUYEN 100%) ------------------
        y = -view_h * 0.33f;

        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_set_stroke(renderer, 0xff222222);
        rr_renderer_set_text_size(renderer, 30);
        rr_renderer_set_line_width(renderer, 30 * 0.12f);

        char wave_text[32];
        sprintf(wave_text, "Wave %u", game->squad.selected_wave);
        rr_renderer_stroke_text(renderer, wave_text, cx, y);
        rr_renderer_fill_text(renderer, wave_text, cx, y);

        y += 24;

        if (game->squad.special_wave_active)
        {
            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_fill(renderer, 0xffff4444);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_size(renderer, 16);
            rr_renderer_set_line_width(renderer, 16 * 0.12f);
            rr_renderer_stroke_text(renderer, "SPECIAL", cx, y);
            rr_renderer_fill_text(renderer, "SPECIAL", cx, y);

            y += 12;
        }

        bar_w = view_w * 0.28f;
        if (bar_w < 280.0f) bar_w = 280.0f;
        if (bar_w > 380.0f) bar_w = 380.0f;
        bar_w *= 0.5f; // giảm chiều dài thanh còn 1 nửa
        bar_w *= 1.2f; // dài thêm 20%

        bar_h = 18.0f;
        bar_r = bar_h / 2.0f;
        bar_x = cx - bar_w / 2.0f;
        bar_y = y + 2.0f;
        bar_center_y = bar_y + bar_h * 0.5f;

        if (game->squad.wave_state == rr_wave_state_active &&
            game->squad.wave_timer_ticks > 0)
        {
            uint32_t secs = game->squad.wave_timer_ticks / 25;
            uint32_t mins = secs / 60;
            secs %= 60;

            char timer_text[16];
            sprintf(timer_text, "%02u:%02u", mins, secs);

            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_fill(renderer, 0xffffcc44);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_size(renderer, 18);
            rr_renderer_set_line_width(renderer, 18 * 0.12f);
            rr_renderer_stroke_text(renderer, timer_text, cx + bar_w / 2.0f + 50.0f, bar_center_y);
            rr_renderer_fill_text(renderer, timer_text, cx + bar_w / 2.0f + 50.0f, bar_center_y);
        }
        else if (game->squad.wave_state == rr_wave_state_countdown &&
                 game->squad.wave_countdown > 0)
        {
            char timer_text[32];
            sprintf(timer_text, "Next in %us", game->squad.wave_countdown);

            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_fill(renderer, 0xff44ff44);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_size(renderer, 18);
            rr_renderer_set_line_width(renderer, 18 * 0.12f);
            rr_renderer_stroke_text(renderer, timer_text, cx + bar_w / 2.0f + 60.0f, bar_center_y);
            rr_renderer_fill_text(renderer, timer_text, cx + bar_w / 2.0f + 60.0f, bar_center_y);
        }

        count_font_sz = 13.0f;
        icon_size = (float)RR_WAVE_MOB_ICON_SIZE;
        sub_size = RR_WAVE_SUB_ICON_SIZE;
        h_spacing = RR_WAVE_MOB_H_SPACING;
        v_spacing = RR_WAVE_MOB_V_SPACING;
        row_gap = RR_WAVE_ROW_GAP;
        max_cols = RR_WAVE_MOB_COLS;
    }

    uint32_t mobs_total =
        game->squad.wave_mobs_to_spawn + game->squad.wave_mobs_spawned;
    uint32_t mobs_spawned = game->squad.wave_mobs_spawned;
    uint32_t killed = 0;

    if (mobs_spawned > total_alive)
        killed = mobs_spawned - total_alive;
    if (killed > mobs_total)
        killed = mobs_total;

    // Tính số tick đã trôi qua kể từ lúc wave active (đếm ngược -> suy elapsed).
    uint32_t elapsed_ticks = 0;
    if (game->squad.wave_state == rr_wave_state_active)
    {
        uint32_t remaining = game->squad.wave_timer_ticks;
        if (remaining < RR_WAVE_BAR_TOTAL_TICKS)
            elapsed_ticks = RR_WAVE_BAR_TOTAL_TICKS - remaining;
        else
            elapsed_ticks = 0;
    }

    // Pha 1 (xanh): 0 -> đầy thanh trong nửa thời gian đầu.
    // Pha 2 (đỏ): sau khi pha 1 đầy, chạy đè lên và đầy thanh trong nửa thời gian sau.
    float phase1_ratio, phase2_ratio;
    if (elapsed_ticks <= RR_WAVE_BAR_PHASE_TICKS)
    {
        phase1_ratio = (float)elapsed_ticks / (float)RR_WAVE_BAR_PHASE_TICKS;
        phase2_ratio = 0.0f;
    }
    else
    {
        phase1_ratio = 1.0f;
        phase2_ratio = (float)(elapsed_ticks - RR_WAVE_BAR_PHASE_TICKS) /
                       (float)RR_WAVE_BAR_PHASE_TICKS;
        if (phase2_ratio > 1.0f) phase2_ratio = 1.0f;
    }

    // Thanh nền: đen #1D1B10 + border đen như màu cũ
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, bar_x, bar_y, bar_w, bar_h, bar_r);
    rr_renderer_set_fill(renderer, 0xff1D1B10);
    rr_renderer_fill(renderer);
    rr_renderer_set_stroke(renderer, 0xff1D1B10);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_stroke(renderer);

    // Thanh xanh/đỏ: độ dày 80% thanh nền, chiều dài tối đa = 90% chiều rộng thanh nền,
    // căn giữa theo cả 2 chiều bên trong thanh nền.
    float fill_h = bar_h * 0.8f;
    float fill_r_full = fill_h / 2.0f;
    float fill_y = bar_center_y - fill_h / 2.0f;

    float max_fill_w = bar_w * 0.98f;
    float fill_area_x = bar_x + (bar_w - max_fill_w) / 2.0f;

    float green_w = max_fill_w * phase1_ratio;
    if (green_w > 0.5f)
    {
        float r = green_w < fill_h ? green_w / 2.0f : fill_r_full;
        rr_renderer_set_fill(renderer, 0xff44bb44);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, fill_area_x, fill_y, green_w, fill_h, r);
        rr_renderer_fill(renderer);
    }

    // Thanh đỏ #DC342D chạy đè lên thanh xanh trong nửa thời gian còn lại
    float red_w = max_fill_w * phase2_ratio;
    if (red_w > 0.5f)
    {
        float r = red_w < fill_h ? red_w / 2.0f : fill_r_full;
        rr_renderer_set_fill(renderer, 0xffDC342D);
        rr_renderer_begin_path(renderer);
        rr_renderer_round_rect(renderer, fill_area_x, fill_y, red_w, fill_h, r);
        rr_renderer_fill(renderer);
    }

    char mob_count_text[32];
    sprintf(mob_count_text, "%u/%u", killed, mobs_total);

    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, count_font_sz);
    rr_renderer_set_line_width(renderer, count_font_sz * 0.12f);
    rr_renderer_stroke_text(renderer, mob_count_text, cx, bar_center_y);
    rr_renderer_fill_text(renderer, mob_count_text, cx, bar_center_y);

    y = bar_y + bar_h + (game->is_mobile ? 8.0f : 12.0f) + icon_size / 2.0f;
    if (group_count == 0) return;

    float cell_w = icon_size + h_spacing;

    uint32_t cols = max_cols < group_count ? max_cols : group_count;
    uint32_t rows = (group_count + cols - 1) / cols;
    float grid_w = cols * cell_w - h_spacing;
    float start_x = cx - grid_w / 2.0f + icon_size / 2.0f;

    float row_heights[rr_mob_id_max];
    float row_offsets[rr_mob_id_max];

    for (uint32_t r = 0; r < rows; ++r)
    {
        float max_bottom = icon_size / 2.0f;
        for (uint32_t gi = r * cols; gi < group_count && gi < (r + 1) * cols; ++gi)
        {
            float bottom = group_bottom_extent(groups[gi].rarity_count, icon_size,
                                               sub_size, v_spacing);
            if (bottom > max_bottom) max_bottom = bottom;
        }
        row_heights[r] = icon_size / 2.0f + max_bottom;
    }

    row_offsets[0] = 0.0f;
    for (uint32_t r = 1; r < rows; ++r)
        row_offsets[r] = row_offsets[r - 1] + row_heights[r - 1] + row_gap;

    data->icon_count = 0;
    for (uint32_t gi = 0; gi < group_count; ++gi)
    {
        struct mob_group *g = &groups[gi];
        uint32_t col = gi % cols;
        uint32_t row = gi / cols;
        float gx = start_x + col * cell_w;
        float gy = y + row_offsets[row];

        if (data->icon_count < rr_mob_id_max * rr_rarity_id_max)
        {
            data->icons[data->icon_count].id = g->id;
            data->icons[data->icon_count].rarity = g->rarities[0].rarity;
            data->icons[data->icon_count].count = g->rarities[0].count;
            data->icons[data->icon_count].sx = this->abs_x + gx;
            data->icons[data->icon_count].sy = this->abs_y + gy;
            data->icons[data->icon_count].local_size = icon_size;
            data->icons[data->icon_count].pixel_radius = icon_size / 2.0f * renderer->scale;
            data->icon_count++;
        }

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, gx, gy);
        draw_mob_icon(renderer, g->id, g->rarities[0].rarity, icon_size);
        draw_count(renderer, g->rarities[0].count, icon_size, 16, -20);
        rr_renderer_context_state_free(renderer, &state);

        float sub_y = gy + icon_size + v_spacing;
        for (uint8_t ri = 1; ri < g->rarity_count; ++ri)
        {
            if (data->icon_count < rr_mob_id_max * rr_rarity_id_max)
            {
                data->icons[data->icon_count].id = g->id;
                data->icons[data->icon_count].rarity = g->rarities[ri].rarity;
                data->icons[data->icon_count].count = g->rarities[ri].count;
                data->icons[data->icon_count].sx = this->abs_x + gx + (icon_size - sub_size) / 2.0f;
                data->icons[data->icon_count].sy = this->abs_y + sub_y;
                data->icons[data->icon_count].local_size = sub_size;
                data->icons[data->icon_count].pixel_radius = sub_size / 2.0f * renderer->scale;
                data->icon_count++;
            }

            struct rr_renderer_context_state s2;
            rr_renderer_context_state_init(renderer, &s2);
            rr_renderer_translate(renderer, gx + (icon_size - sub_size) / 2.0f, sub_y);
            draw_mob_icon(renderer, g->id, g->rarities[ri].rarity, sub_size);
            draw_count(renderer, g->rarities[ri].count, sub_size, 16, -20);
            rr_renderer_context_state_free(renderer, &s2);

            sub_y += sub_size + v_spacing;
        }
    }
}

static void wave_timer_on_event(struct rr_ui_element *this,
                                struct rr_game *game)
{
    struct wave_timer_data *data = this->data;
    if (!data) return;

    float mx = game->input_data->mouse_x;
    float my = game->input_data->mouse_y;

    for (uint32_t i = 0; i < data->icon_count; ++i)
    {
        struct wave_timer_icon_pos *icon = &data->icons[i];
        if (mx >= icon->sx - icon->pixel_radius && mx <= icon->sx + icon->pixel_radius &&
            my >= icon->sy - icon->pixel_radius && my <= icon->sy + icon->pixel_radius)
        {
            struct rr_ui_element *tooltip = game->mob_tooltips[icon->id][icon->rarity];
            if (tooltip)
            {
                rr_ui_set_tooltip_metadata(tooltip, icon->count, 255);

                struct rr_ui_element dummy = {0};
                dummy.abs_x = icon->sx;
                dummy.abs_y = icon->sy;
                dummy.width = icon->local_size;
                dummy.height = icon->local_size;

                rr_ui_render_tooltip_below(&dummy, tooltip, game);
                data->active_tooltip = tooltip;
            }
            return;
        }
    }
}

struct rr_ui_element *rr_ui_wave_timer_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct wave_timer_data *data = calloc(1, sizeof(struct wave_timer_data));
    this->data = data;

    this->width = 1000;
    this->height = 1000;
    this->abs_width = 1000;
    this->abs_height = 1000;
    this->resizeable = 0;
    this->pass_on_event = 0;
    this->stop_event_propagation = 0;

    this->should_show = wave_timer_should_show;
    this->on_render = wave_timer_on_render;
    this->on_event = wave_timer_on_event;
    return this;
}