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

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>

#include <Client/Ui/Engine.h>

#include <Shared/Utilities.h>
#include <Client/DOM.h>

#include <Client/Ui/InGame/LoadoutDrag.h>
#include <Client/Ui/InGame/PetalFlyAnim.h>
#include <Client/Renderer/RenderWitchNPC.h>

struct inventory_button_metadata
{
    uint8_t id;
    uint8_t rarity;
    uint32_t count;
    uint8_t stacked; // 1 = hien rarity cao nhat dang co, doi rarity linh hoat
};

// ---- Stack mode + search state ----
static uint8_t s_inventory_tab = 0; // 0 = Petals, 1 = Potions
static uint8_t inventory_stack_mode = 0;
static char inventory_search[64] = {0};
static uint8_t inventory_search_dom = 0;
static uint8_t inventory_order[256];
static uint8_t inventory_order_n = 0;

static float s_inv_button_x[rr_petal_id_max] = {0};
static float s_inv_button_y[rr_petal_id_max] = {0};
static uint8_t s_inv_button_known[rr_petal_id_max] = {0};
static struct rr_ui_element *s_inv_container = NULL;
static float s_inv_toggle_x = 40.0f;
static float s_inv_toggle_y = 600.0f;
static uint8_t s_inv_toggle_known = 0;

static void inventory_ensure_sorted(void)
{
    if (inventory_order_n)
        return;
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        inventory_order[inventory_order_n++] = id;
    // insertion sort A-Z theo ten petal
    for (uint8_t i = 1; i < inventory_order_n; ++i)
    {
        uint8_t key = inventory_order[i];
        uint8_t j = i;
        while (j > 0 &&
               strcmp(RR_PETAL_NAMES[inventory_order[j - 1]],
                      RR_PETAL_NAMES[key]) > 0)
        {
            inventory_order[j] = inventory_order[j - 1];
            --j;
        }
        inventory_order[j] = key;
    }
}

static uint8_t inventory_name_match(uint8_t id)
{
    if (inventory_search[0] == 0)
        return 1;
    const char *name = RR_PETAL_NAMES[id];
    size_t nl = strlen(name), sl = strlen(inventory_search);
    if (sl > nl)
        return 0;
    for (size_t i = 0; i + sl <= nl; ++i)
    {
        uint8_t ok = 1;
        for (size_t k = 0; k < sl; ++k)
        {
            char a = name[i + k], b = inventory_search[k];
            if (a >= 'A' && a <= 'Z')
                a += 32;
            if (b >= 'A' && b <= 'Z')
                b += 32;
            if (a != b)
            {
                ok = 0;
                break;
            }
        }
        if (ok)
            return 1;
    }
    return 0;
}

static uint8_t inventory_top_rarity(struct rr_game *game, uint8_t id)
{
    for (int r = rr_rarity_id_max - 1; r >= 0; --r)
        if (rr_game_get_adjusted_inventory_count(game, id, (uint8_t)r) > 0)
            return (uint8_t)r;
    return 255;
}

static void inventory_button_on_event(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    struct inventory_button_metadata *data = this->data;
    if (data->count == 0)
        return;

    if (game->input_data->mouse_buttons_down_this_tick & 1 &&
        game->pressed == this && !game->drag_state.active)
    {
        float click_off_x = game->input_data->mouse_x - this->abs_x;
        float click_off_y = game->input_data->mouse_y - this->abs_y;
        rr_ui_drag_start_inventory(game, data->id, data->rarity,
                                    click_off_x, click_off_y);
        return;
    }

    if ((game->input_data->mouse_buttons_up_this_tick & 1) &&
        game->pressed == this && !game->drag_state.active)
    {
        if (!game->simulation_ready)
        {
            for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
                if (i % RR_MAX_SLOT_COUNT < game->slots_unlocked &&
                    game->cache.loadout[i].id == 0)
                {
                    game->cache.loadout[i].id = data->id;
                    game->cache.loadout[i].rarity = data->rarity;
                    rr_petal_fly_anim_start_equip(game, data->id, data->rarity, i, this->abs_x, this->abs_y);
                    break;
                }
        }
        else if (game->player_info)
        {
            uint8_t total = game->player_info->slot_count;
            for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
            {
                uint8_t slot_mod = i % RR_MAX_SLOT_COUNT;
                if (slot_mod >= total)
                    continue;

                uint8_t is_empty = (i < RR_MAX_SLOT_COUNT)
                    ? (game->player_info->slots[slot_mod].id == 0)
                    : (game->player_info->secondary_slots[slot_mod].id == 0);

                if (is_empty)
                {
                    if (game->loadout_counts[data->id][data->rarity] >=
                        game->inventory[data->id][data->rarity])
                        break;

                    game->cache.loadout[i].id = data->id;
                    game->cache.loadout[i].rarity = data->rarity;
                    if (i < RR_MAX_SLOT_COUNT)
                    {
                        game->player_info->slots[slot_mod].id = data->id;
                        game->player_info->slots[slot_mod].rarity = data->rarity;
                    }
                    else
                    {
                        game->player_info->secondary_slots[slot_mod].id = data->id;
                        game->player_info->secondary_slots[slot_mod].rarity = data->rarity;
                    }
                    ++game->loadout_counts[data->id][data->rarity];
                    rr_game_send_equip_petal(game, i, data->id, data->rarity);
                    rr_petal_fly_anim_start_equip(game, data->id, data->rarity, i, this->abs_x, this->abs_y);
                    break;
                }
            }
        }
        return;
    }

    if (game->drag_state.active)
        return;

    rr_ui_set_tooltip_metadata(
        game->petal_tooltips[data->id][data->rarity],
        data->count, 255);
    rr_ui_render_tooltip_above(
        this, game->petal_tooltips[data->id][data->rarity], game);
    game->cursor = rr_game_cursor_pointer;
}

static uint8_t inventory_button_should_show(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    struct inventory_button_metadata *data = this->data;
    if (data->stacked)
    {
        uint8_t top = inventory_top_rarity(game, data->id);
        if (top == 255)
            return 0;
        data->rarity = top;
    }
    if (!inventory_name_match(data->id))
        return 0;
    data->count =
        rr_game_get_adjusted_inventory_count(game, data->id, data->rarity);
    return data->count > 0;
}

static uint8_t inventory_container_should_show(struct rr_ui_element *this,
                                               struct rr_game *game)
{
    uint8_t r = game->menu_open == rr_game_menu_inventory;
    if (!r && game->menu_open == rr_game_menu_inventory)
        game->menu_open = 0;
    return r;
}

static void inventory_container_animate(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    if (!inventory_search_dom)
    {
        rr_dom_create_text_element("_0xinvsearch", 64);
        inventory_search_dom = 1;
    }
    this->width = this->abs_width;
    this->height = this->abs_height;
    rr_renderer_translate(game->renderer, 0,
                          -(this->y - this->abs_height / 2) * 2 *
                              this->animation * game->renderer->scale);
}

static void inventory_button_on_render(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    if (!rr_ui_in_scroll_view(this, game))
        return; // nut nam ngoai viewport scroll -> bo qua ve
    struct inventory_button_metadata *data = this->data;
    struct rr_renderer *renderer = game->renderer;

    if (data->id < rr_petal_id_max)
    {
        s_inv_button_x[data->id] = this->abs_x;
        s_inv_button_y[data->id] = this->abs_y;
        s_inv_button_known[data->id] = 1;
    }

    if (game->drag_state.active &&
        game->drag_state.source_type == RR_DRAG_SOURCE_INVENTORY &&
        game->drag_state.source_id == data->id &&
        game->drag_state.source_rarity == data->rarity)
    {
        rr_renderer_set_global_alpha(renderer, 0.4f);
    }

    rr_renderer_scale(renderer, renderer->scale * this->width / 60);
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_draw_background(renderer, data->rarity, 1);
    rr_renderer_draw_petal_with_name(renderer, data->id, data->rarity);
    rr_renderer_context_state_free(renderer, &state);

    rr_renderer_set_global_alpha(renderer, 1.0f);
}

static void inventory_button_count_on_render(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    if (!rr_ui_in_scroll_view(this, game))
        return;
    struct inventory_button_metadata *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    if (data->count <= 1)
        return;
    rr_renderer_scale(renderer, renderer->scale * this->width / 60);
    rr_renderer_translate(renderer, 25, -25);
    rr_renderer_rotate(renderer, 0.5);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 18);
    rr_renderer_set_line_width(renderer, 18 * 0.12);

    char out[12] = "x";
    rr_sprintf(&out[1], data->count);
    rr_renderer_stroke_text(renderer, (char const *)&out, 0, 0);
    rr_renderer_fill_text(renderer, (char const *)&out, 0, 0);
}

static struct rr_ui_element *inventory_button_init(uint8_t id, uint8_t rarity)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct inventory_button_metadata *data = malloc(sizeof *data);
    data->id = id;
    data->rarity = rarity;
    data->stacked = 0;
    this->data = data;
    this->abs_width = this->width = 50;
    this->abs_height = this->height = 50;
    this->on_render = inventory_button_on_render;
    this->on_secondary_render = inventory_button_count_on_render;
    this->should_show = inventory_button_should_show;
    this->on_event = inventory_button_on_event;
    this->animate = rr_ui_scale_animate;
    return this;
}

// Nut stack mode: 1 o cho 1 loai petal, luon hien rarity cao nhat dang co.
// Trang bi het rarity nay thi hien rarity thap hon ke tiep (tinh lai moi frame).
static struct rr_ui_element *inventory_stack_button_init(uint8_t id)
{
    struct rr_ui_element *this = inventory_button_init(id, 0);
    ((struct inventory_button_metadata *)this->data)->stacked = 1;
    return this;
}

static uint8_t inventory_section_should_show(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    // data = rarity (ma hoa trong con tro)
    uint8_t rarity = (uint8_t)(uintptr_t)this->data;
    if (inventory_stack_mode)
        return 0;
    for (uint8_t k = 0; k < inventory_order_n; ++k)
    {
        uint8_t id = inventory_order[k];
        if (!inventory_name_match(id))
            continue;
        if (rr_game_get_adjusted_inventory_count(game, id, rarity) > 0)
            return 1;
    }
    return 0;
}

static void rarity_divider_on_render(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    if (!rr_ui_in_scroll_view(this, game))
        return;
    uint8_t rarity = (uint8_t)(uintptr_t)this->data;
    struct rr_renderer *renderer = game->renderer;
    char const *name = RR_RARITY_NAMES[rarity];
    float font_size = 15.0f;
    float text_w = rr_renderer_get_text_size(name) * font_size;

    rr_renderer_scale(renderer, renderer->scale);

    // Duong ke ngang 2 ben: ------- Name -------
    float margin = 8.0f;
    float gap = 8.0f;
    float left_start = -this->width / 2.0f + margin;
    float left_end = -text_w / 2.0f - gap;
    float right_start = text_w / 2.0f + gap;
    float right_end = this->width / 2.0f - margin;

    // Mau duong ke xanh giong mau divider trong mockup (#477faf)
    rr_renderer_set_stroke(renderer, 0xff477faf);
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_set_line_cap(renderer, 1); // round cap

    if (left_end > left_start)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, left_start, 0);
        rr_renderer_line_to(renderer, left_end, 0);
        rr_renderer_stroke(renderer);
    }
    if (right_end > right_start)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, right_start, 0);
        rr_renderer_line_to(renderer, right_end, 0);
        rr_renderer_stroke(renderer);
    }

    // Ve chu: dung mau rarity, vien den 0xff222222, khong background va khong border hop
    rr_renderer_set_text_baseline(renderer, 1); // middle
    rr_renderer_set_text_align(renderer, 1);    // center
    rr_renderer_set_fill(renderer, RR_RARITY_COLORS[rarity]);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, font_size);
    rr_renderer_set_line_width(renderer, font_size * 0.14f);
    rr_renderer_stroke_text(renderer, name, 0, 0);
    rr_renderer_fill_text(renderer, name, 0, 0);
}

static struct rr_ui_element *rarity_divider_init(uint8_t rarity)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->data = (void *)(uintptr_t)rarity;
    this->abs_width = this->width = 340;
    this->abs_height = this->height = 20;
    this->on_render = rarity_divider_on_render;
    this->animate = rr_ui_scale_animate;
    return this;
}

static uint8_t stack_grid_should_show(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    (void)this;
    (void)game;
    return s_inventory_tab == 0 && inventory_stack_mode;
}

static uint8_t normal_grid_should_show(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    (void)this;
    (void)game;
    return s_inventory_tab == 0 && !inventory_stack_mode;
}

struct potion_button_metadata
{
    uint8_t id;
    uint8_t rarity;
    uint32_t count;
};

static void potion_button_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    if (!rr_ui_in_scroll_view(this, game))
        return;
    struct potion_button_metadata *data = this->data;
    struct rr_renderer *renderer = game->renderer;

    // Use exact same background & border scaling as petal slots (width / 60)
    rr_renderer_scale(renderer, renderer->scale * this->width / 60.0f);
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // Exact Petal-Style Rarity Background & Outline
    rr_renderer_draw_background(renderer, data->rarity, 1);

    // Potion Bottle Vector Graphic positioned slightly upward
    struct rr_renderer_context_state bstate;
    rr_renderer_context_state_init(renderer, &bstate);
    rr_renderer_translate(renderer, 0, -4.0f);
    render_potion_bottle(renderer, data->id, data->rarity, 0.72f);
    rr_renderer_context_state_free(renderer, &bstate);

    // Potion Name displayed clearly on each slot
    const char *pname = "Potion";
    switch (data->id)
    {
        case RR_POTION_SWIFTNESS:   pname = "Swiftness"; break;
        case RR_POTION_STRENGTH:    pname = "Strength";  break;
        case RR_POTION_QUICK_PETAL: pname = "Quick";     break;
        case RR_POTION_VITALITY:    pname = "Vitality";  break;
        case RR_POTION_FORTUNE:     pname = "Fortune";   break;
    }

    // High contrast name badge at bottom of slot
    float badge_w = 44.0f;
    float badge_h = 12.5f;
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -badge_w * 0.5f, 13.0f, badge_w, badge_h, 3.0f);
    rr_renderer_set_fill(renderer, 0xd010091c);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 1.0f);
    rr_renderer_set_stroke(renderer, (data->rarity < rr_rarity_id_max) ? RR_RARITY_COLORS[data->rarity] : 0xffffffff);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_align(renderer, 1);    // Center
    rr_renderer_set_text_baseline(renderer, 1); // Middle
    rr_renderer_set_text_size(renderer, 9.0f);
    rr_renderer_set_line_width(renderer, 2.0f);
    rr_renderer_set_stroke(renderer, 0xff000000);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, pname, 0, 19.0f);
    rr_renderer_fill_text(renderer, pname, 0, 19.0f);

    rr_renderer_context_state_free(renderer, &state);
}

static struct rr_ui_element *s_potion_tooltips[7][rr_rarity_id_max];

static void get_potion_tooltip_count(struct rr_ui_element *this, struct rr_game *game)
{
    (void)game;
    struct rr_ui_dynamic_text_metadata *data = this->data;
    struct rr_ui_tooltip_metadata *tooltip_data = data->data;
    if (tooltip_data && tooltip_data->count)
        sprintf(data->text, "x%u", tooltip_data->count);
    else
        data->text[0] = 0;
}

static struct rr_ui_element *potion_tooltip_init(uint8_t id, uint8_t rarity)
{
    struct rr_ui_tooltip_metadata *tooltip_data = malloc(sizeof *tooltip_data);
    tooltip_data->id = id;
    tooltip_data->rarity = rarity;
    tooltip_data->count = 0;
    tooltip_data->pos = 255;

    struct rr_ui_element *count = rr_ui_dynamic_text_init(16, 0xffffffff, get_potion_tooltip_count);
    struct rr_ui_dynamic_text_metadata *d_data = count->data;
    d_data->data = tooltip_data;

    int buff_pct = 2 + 2 * (int)rarity;
    const char *pname = "Mystic Potion";
    char pdesc[64];
    snprintf(pdesc, sizeof(pdesc), "+%d%% Mystic Power", buff_pct);

    switch (id)
    {
        case RR_POTION_SWIFTNESS:
            pname = "Swiftness Potion";
            snprintf(pdesc, sizeof(pdesc), "+%d%% Movement Speed", buff_pct);
            break;
        case RR_POTION_STRENGTH:
            pname = "Strength Potion";
            snprintf(pdesc, sizeof(pdesc), "+%d%% Petal & Body Damage", buff_pct);
            break;
        case RR_POTION_QUICK_PETAL:
            pname = "Quick Petal Potion";
            snprintf(pdesc, sizeof(pdesc), "+%d%% Petal Reload Speed", buff_pct);
            break;
        case RR_POTION_VITALITY:
            pname = "Vitality Potion";
            snprintf(pdesc, sizeof(pdesc), "+%d%% Max Health & Regen", buff_pct);
            break;
        case RR_POTION_FORTUNE:
            pname = "Fortune Potion";
            snprintf(pdesc, sizeof(pdesc), "+%d%% Rare Drop Luck", buff_pct);
            break;
        case RR_POTION_SHIELD:
            pname = "Iron Skin Potion";
            snprintf(pdesc, sizeof(pdesc), "-%d%% Damage Taken", buff_pct);
            break;
    }

    char dur_str[32];
    int base_dur = 300 + (int)rarity * 30; // 5m 00s + 30s (+10%) per rarity tier
    if (base_dur % 60 == 0)
        snprintf(dur_str, sizeof(dur_str), "Duration: %dm", base_dur / 60);
    else
        snprintf(dur_str, sizeof(dur_str), "Duration: %dm %02ds", base_dur / 60, base_dur % 60);

    // rr_ui_text_init() stores the pointer instead of copying the string, and
    // these tooltips are cached for the whole session (see s_potion_tooltips),
    // so the text must outlive this function. Passing the stack buffers
    // directly made the description and duration render as garbage once the
    // stack was reused. Petal.c and Mob.c also hand the UI heap strings.
    char *pdesc_text = strdup(pdesc);
    char *dur_text = strdup(dur_str);

    struct rr_ui_element *this = rr_ui_set_background(
        rr_ui_v_container_init(
            rr_ui_tooltip_container_init(), 10, 5,
            rr_ui_set_justify(
                rr_ui_h_container_init(rr_ui_container_init(), 0, 10,
                    rr_ui_text_init(pname, 22, 0xffffffff),
                    count,
                    NULL
                ),
            -1, 0),
            rr_ui_set_justify(rr_ui_text_init(RR_RARITY_NAMES[rarity], 16,
                                              RR_RARITY_COLORS[rarity]),
                              -1, 0),
            rr_ui_static_space_init(6),
            rr_ui_set_justify(rr_ui_text_init(pdesc_text, 14, 0xff81c784), -1,
                              0),
            rr_ui_set_justify(rr_ui_text_init(dur_text, 13, 0xffb0bec5), -1, 0),
            rr_ui_static_space_init(4),
            rr_ui_set_justify(rr_ui_text_init("Click to drink potion", 12, 0xffffca28), -1, 0),
            NULL),
        0xee1a102a);
    this->stroke = RR_RARITY_COLORS[rarity]; // Rarity color border
    this->stroke_width = 2.4f;
    struct rr_ui_container_metadata *data = this->data;
    data->data = tooltip_data;
    return this;
}

static void potion_button_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    struct potion_button_metadata *data = this->data;
    if (data->count == 0)
        return;

    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        game->witch_drink_confirm_open = 1;
        game->witch_drink_confirm_potion_id = data->id;
        game->witch_drink_confirm_rarity = data->rarity;
        return;
    }

    if (data->id >= 1 && data->id <= 6 && data->rarity < rr_rarity_id_max)
    {
        if (!s_potion_tooltips[data->id][data->rarity])
        {
            s_potion_tooltips[data->id][data->rarity] = potion_tooltip_init(data->id, data->rarity);
            if (game->window)
                rr_ui_container_add_element(game->window, s_potion_tooltips[data->id][data->rarity]);
        }
        struct rr_ui_element *tip = s_potion_tooltips[data->id][data->rarity];
        rr_ui_set_tooltip_metadata(tip, data->count, 255);
        rr_ui_render_tooltip_above(this, tip, game);
        game->cursor = rr_game_cursor_pointer;
    }
}

static uint8_t potion_button_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    struct potion_button_metadata *data = this->data;
    if (game->is_dev)
    {
        for (uint8_t pid = 1; pid <= 6; ++pid)
            for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
            {
                if (game->potion_inventory[pid][r] < 1000)
                    game->potion_inventory[pid][r] = 1000;
                game->potion_recipe_unlocked[pid][r] = 1;
            }
    }
    data->count = game->potion_inventory[data->id][data->rarity];
    return data->count > 0;
}

static struct rr_ui_element *potion_button_init(uint8_t id, uint8_t rarity)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct potion_button_metadata *data = malloc(sizeof *data);
    data->id = id;
    data->rarity = rarity;
    data->count = 0;
    this->data = data;
    this->abs_width = this->width = 50;
    this->abs_height = this->height = 50;
    this->on_render = potion_button_on_render;
    this->on_secondary_render = inventory_button_count_on_render;
    this->on_event = potion_button_on_event;
    this->should_show = potion_button_should_show;
    this->animate = rr_ui_scale_animate;
    return this;
}

static uint8_t potion_section_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    (void)game;
    return s_inventory_tab == 1;
}

static void potion_divider_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    const char *name = "Mystic Potions";
    float font_size = 15.0f;
    float text_w = rr_renderer_get_text_size(name) * font_size;

    rr_renderer_scale(renderer, renderer->scale);

    float margin = 8.0f;
    float gap = 8.0f;
    float left_start = -this->width / 2.0f + margin;
    float left_end = -text_w / 2.0f - gap;
    float right_start = text_w / 2.0f + gap;
    float right_end = this->width / 2.0f - margin;

    rr_renderer_set_stroke(renderer, 0xffab47bc); // Mystic purple line
    rr_renderer_set_line_width(renderer, 3.5f);
    rr_renderer_set_line_cap(renderer, 1);

    if (left_end > left_start)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, left_start, 0);
        rr_renderer_line_to(renderer, left_end, 0);
        rr_renderer_stroke(renderer);
    }
    if (right_end > right_start)
    {
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, right_start, 0);
        rr_renderer_line_to(renderer, right_end, 0);
        rr_renderer_stroke(renderer);
    }

    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_fill(renderer, 0xffffca28); // Amber gold text
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, font_size);
    rr_renderer_set_line_width(renderer, font_size * 0.14f);
    rr_renderer_stroke_text(renderer, name, 0, 0);
    rr_renderer_fill_text(renderer, name, 0, 0);

    // Empty-state hint when player has no potions yet
    uint8_t has_any = 0;
    for (uint8_t id = 1; id <= 6; ++id)
        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
            if (game->potion_inventory[id][r] > 0)
                has_any = 1;

    if (!has_any)
    {
        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_size(renderer, 12.0f);
        rr_renderer_set_line_width(renderer, 12.0f * 0.12f);
        rr_renderer_set_fill(renderer, 0xffe1bee7);
        rr_renderer_stroke_text(renderer, "No potions brewed yet!", 0, 42.0f);
        rr_renderer_fill_text(renderer, "No potions brewed yet!", 0, 42.0f);

        rr_renderer_set_text_size(renderer, 11.0f);
        rr_renderer_set_fill(renderer, 0xffb39ddb);
        rr_renderer_stroke_text(renderer, "Visit Sky the Witch in Halloween Mire to brew.", 0, 64.0f);
        rr_renderer_fill_text(renderer, "Visit Sky the Witch in Halloween Mire to brew.", 0, 64.0f);
    }
}

static struct rr_ui_element *potion_divider_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 340;
    this->abs_height = this->height = 20;
    this->on_render = potion_divider_on_render;
    this->animate = rr_ui_scale_animate;
    return this;
}

static void inventory_tab_header_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    rr_renderer_scale(r, r->scale);

    float half_w = this->width * 0.5f;

    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_set_stroke(r, 0xff222222);

    if (s_inventory_tab == 0)
    {
        // "Inventory" title on left
        float font_size = 24.0f;
        rr_renderer_set_text_size(r, font_size);
        rr_renderer_set_line_width(r, font_size * 0.12f);
        rr_renderer_set_text_align(r, 0); // Left align
        rr_renderer_stroke_text(r, "Inventory", -half_w, 0);
        rr_renderer_fill_text(r, "Inventory", -half_w, 0);

        // Tab button '>' to switch to potions
        float btn_w = 46.0f;
        float btn_h = 24.0f;
        float btn_x = half_w - btn_w * 0.5f;
        float btn_y = 0.0f;

        float rel_x = (game->input_data->mouse_x - this->abs_x) / r->scale;
        float rel_y = (game->input_data->mouse_y - this->abs_y) / r->scale;
        uint8_t hover = (fabsf(rel_x - btn_x) <= btn_w * 0.5f && fabsf(rel_y - btn_y) <= btn_h * 0.5f);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, btn_x - btn_w * 0.5f, btn_y - btn_h * 0.5f,
                               btn_w, btn_h, btn_h * 0.05f); // 5% corner radius
        rr_renderer_set_fill(r, hover ? 0xd0ab47bc : 0x8025153a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 1.8f);
        rr_renderer_set_stroke(r, hover ? 0xffffffff : 0xffffca28);
        rr_renderer_stroke(r);

        rr_renderer_set_text_align(r, 1); // Center
        rr_renderer_set_text_size(r, 12.5f);
        rr_renderer_set_line_width(r, 1.5f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_stroke_text(r, "🧪 >", btn_x, btn_y);
        rr_renderer_fill_text(r, "🧪 >", btn_x, btn_y);
    }
    else
    {
        // Tab button '<' to switch back to petals
        float btn_w = 46.0f;
        float btn_h = 24.0f;
        float btn_x = -half_w + btn_w * 0.5f;
        float btn_y = 0.0f;

        float rel_x = (game->input_data->mouse_x - this->abs_x) / r->scale;
        float rel_y = (game->input_data->mouse_y - this->abs_y) / r->scale;
        uint8_t hover = (fabsf(rel_x - btn_x) <= btn_w * 0.5f && fabsf(rel_y - btn_y) <= btn_h * 0.5f);

        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, btn_x - btn_w * 0.5f, btn_y - btn_h * 0.5f,
                               btn_w, btn_h, btn_h * 0.05f); // 5% corner radius
        rr_renderer_set_fill(r, hover ? 0xd0ab47bc : 0x8025153a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 1.8f);
        rr_renderer_set_stroke(r, hover ? 0xffffffff : 0xffffca28);
        rr_renderer_stroke(r);

        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_size(r, 12.5f);
        rr_renderer_set_line_width(r, 1.5f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_stroke_text(r, "< 🌸", btn_x, btn_y);
        rr_renderer_fill_text(r, "< 🌸", btn_x, btn_y);

        // "Potions" title next to button
        float font_size = 24.0f;
        rr_renderer_set_text_size(r, font_size);
        rr_renderer_set_line_width(r, font_size * 0.12f);
        rr_renderer_set_text_align(r, 0); // Left align
        rr_renderer_stroke_text(r, "Potions", -half_w + 58.0f, 0);
        rr_renderer_fill_text(r, "Potions", -half_w + 58.0f, 0);
    }
}

static void inventory_tab_header_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (!(game->input_data->mouse_buttons_up_this_tick & 1))
        return;
    struct rr_renderer *r = game->renderer;
    if (!r) return;
    float rel_x = (game->input_data->mouse_x - this->abs_x) / r->scale;
    float rel_y = (game->input_data->mouse_y - this->abs_y) / r->scale;
    float half_w = this->width * 0.5f;

    if (s_inventory_tab == 0)
    {
        float arrow_w = 46.0f;
        float arrow_h = 24.0f;
        float arrow_x = half_w - arrow_w * 0.5f;
        if (fabsf(rel_x - arrow_x) <= arrow_w * 0.6f && fabsf(rel_y) <= arrow_h * 0.6f)
        {
            s_inventory_tab = 1;
        }
    }
    else
    {
        float arrow_w = 46.0f;
        float arrow_h = 24.0f;
        float arrow_x = -half_w + arrow_w * 0.5f;
        if (fabsf(rel_x - arrow_x) <= arrow_w * 0.6f && fabsf(rel_y) <= arrow_h * 0.6f)
        {
            s_inventory_tab = 0;
        }
    }
}

static struct rr_ui_element *inventory_tab_header_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 340;
    this->abs_height = this->height = 28;
    this->on_render = inventory_tab_header_on_render;
    this->on_event = inventory_tab_header_on_event;
    this->animate = rr_ui_scale_animate;
    return this;
}

static void inventory_subtitle_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    rr_renderer_scale(r, r->scale);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_align(r, 0); // Left align
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_set_stroke(r, 0xff222222);
    rr_renderer_set_text_size(r, 13);
    rr_renderer_set_line_width(r, 13 * 0.12f);
    const char *text = (s_inventory_tab == 0) ? "Drag a petal to equip it" : "Click a potion to drink it";
    rr_renderer_stroke_text(r, text, -this->width * 0.5f, 0);
    rr_renderer_fill_text(r, text, -this->width * 0.5f, 0);
}

static struct rr_ui_element *inventory_subtitle_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 340;
    this->abs_height = this->height = 16;
    this->on_render = inventory_subtitle_on_render;
    this->animate = rr_ui_scale_animate;
    return this;
}

static uint8_t inventory_search_row_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this; (void)game;
    return s_inventory_tab == 0;
}

struct rr_ui_element *rr_ui_inventory_container_init()
{
    inventory_ensure_sorted();

    // Che do thuong: moi rarity 1 section (thanh ten + grid A-Z)
    struct rr_ui_element *normal =
        rr_ui_v_container_init(rr_ui_container_init(), 4, 4, NULL);
    for (int r = rr_rarity_id_max - 1; r >= 0; --r)
    {
        struct rr_ui_element *grid = rr_ui_2d_container_init(5, 6, 15, 15);
        for (uint8_t k = 0; k < inventory_order_n; ++k)
            rr_ui_container_add_element(
                grid, inventory_button_init(inventory_order[k], (uint8_t)r));
        rr_ui_set_background(grid, 0x00000000);
        struct rr_ui_element *section = rr_ui_v_container_init(
            rr_ui_container_init(), 2, 2,
            rarity_divider_init((uint8_t)r), grid, NULL);
        section->data = (void *)(uintptr_t)(uint8_t)r;
        section->should_show = inventory_section_should_show;
        rr_ui_container_add_element(normal, section);
    }
    normal->should_show = normal_grid_should_show;

    // Che do stack: 1 o / 1 loai petal (A-Z), hien rarity cao nhat
    struct rr_ui_element *stacked = rr_ui_2d_container_init(5, 6, 15, 15);
    for (uint8_t k = 0; k < inventory_order_n; ++k)
        rr_ui_container_add_element(stacked,
                                    inventory_stack_button_init(inventory_order[k]));
    rr_ui_set_background(stacked, 0x00000000);
    stacked->should_show = stack_grid_should_show;

    // Potions Section
    struct rr_ui_element *potion_grid = rr_ui_2d_container_init(5, 6, 15, 15);
    for (uint8_t id = 1; id <= 6; ++id)
        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
            rr_ui_container_add_element(potion_grid, potion_button_init(id, r));
    rr_ui_set_background(potion_grid, 0x00000000);

    struct rr_ui_element *potion_section = rr_ui_v_container_init(
        rr_ui_container_init(), 2, 2,
        potion_divider_init(), potion_grid, NULL);
    potion_section->should_show = potion_section_should_show;

    struct rr_ui_element *list = rr_ui_v_container_init(
        rr_ui_container_init(), 4, 4, normal, stacked, potion_section, NULL);

    struct rr_ui_element *search_row = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 8,
        rr_ui_toggle_box_init_sized(&inventory_stack_mode, 22.5f),
        rr_ui_text_init("Stack", 12, 0xffffffff),
        rr_ui_text_input_init(170, 22, inventory_search,
                              64, "_0xinvsearch"),
        NULL);
    search_row->should_show = inventory_search_row_should_show;

    struct rr_ui_element *c = rr_ui_set_fill_stroke(
        rr_ui_pad(
            rr_ui_set_justify(rr_ui_v_container_init(
                                  rr_ui_container_init(), 10, 8,
                                  inventory_tab_header_init(),
                                  inventory_subtitle_init(),
                                  search_row,
                                  rr_ui_scroll_container_init(list, 400), NULL),
                              -1, 1),
            10),
        0xE65898d8, 0xff2f5f8f);
    c->stroke_width = 3;
    c->x += 60 + 10;
    c->animate = inventory_container_animate;
    c->should_show = inventory_container_should_show;
    s_inv_container = c;
    return c;
}

static void inventory_toggle_on_render(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    s_inv_toggle_x = this->abs_x;
    s_inv_toggle_y = this->abs_y;
    s_inv_toggle_known = 1;
    struct rr_renderer *renderer = game->renderer;
    if (game->focused == this)
        renderer->state.filter.amount = 0.2;
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, this->fill);
    renderer->state.filter.amount += 0.2;
    rr_renderer_set_stroke(renderer, 0xff2f5f8f);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->width / 2, -this->height / 2,
                           this->width, this->height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_scale(renderer, 0.8);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 23.33446, -2.6127010000000013);
    rr_renderer_bezier_curve_to(renderer, 24.2073886, 7.090080999999998,
                                18.967551, 16.315945, 10.187094,
                                20.536078999999997);
    rr_renderer_bezier_curve_to(
        renderer, 1.4066340000000004, 24.756217499999998, -9.070863000000001,
        23.0845447, -16.102187999999998, 16.341662999999997);
    rr_renderer_bezier_curve_to(
        renderer, -23.133512399999997, 9.598777399999996, -25.242334999999997,
        -0.7995510000000046, -21.393474499999996, -9.748982000000002);
    rr_renderer_bezier_curve_to(
        renderer, -17.544613299999995, -18.698411500000002, -8.546193999999996,
        -24.319875000000003, 1.1846275000000048, -23.8539005);
    rr_renderer_line_to(renderer, 0.8613395400000048, -17.102770900000003);
    rr_renderer_bezier_curve_to(
        renderer, -6.054159159999995, -17.433930000000004, -12.449156459999996,
        -13.438868100000004, -15.184465459999997, -7.078686900000003);
    rr_renderer_bezier_curve_to(
        renderer, -17.919774059999998, -0.7185069000000031, -16.421075859999995,
        6.6713780999999965, -11.424054159999997, 11.463412099999998);
    rr_renderer_bezier_curve_to(renderer, -6.427032459999997, 16.2554424,
                                1.019115840000003, 17.443465099999997,
                                7.2592118400000025, 14.444300499999997);
    rr_renderer_bezier_curve_to(
        renderer, 13.499308840000001, 11.445132099999997, 17.22315534,
        4.888497499999998, 16.602782840000003, -2.007077500000001);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -3.2152230000000017, -17.1968503);
    rr_renderer_line_to(renderer, 5.144357999999999, -16.939632420000002);
    rr_renderer_line_to(renderer, 7.9553797999999984, -16.750656130000003);
    rr_renderer_line_to(renderer, 10.519684199999999, -16.438320160000004);
    rr_renderer_line_to(renderer, 13.832020199999999, -15.939632420000004);
    rr_renderer_line_to(renderer, 14.393700039999999, -13.750656120000004);
    rr_renderer_line_to(renderer, 15.204723739999999, -11.002624520000005);
    rr_renderer_line_to(renderer, 15.832020189999998, -7.627296520000005);
    rr_renderer_line_to(renderer, 16.643043889999998, -1.2519685200000055);
    rr_renderer_line_to(renderer, 23.346458889999997, -2.2598420200000056);
    rr_renderer_line_to(renderer, 22.955379939999997, -5.750656220000005);
    rr_renderer_line_to(renderer, 21.018372039999996, -16.501312220000003);
    rr_renderer_line_to(renderer, 20.393700099999997, -18.501312220000003);
    rr_renderer_line_to(renderer, 19.393700099999997, -20.188976220000004);
    rr_renderer_line_to(renderer, 18.018371999999996, -21.627296620000003);
    rr_renderer_line_to(renderer, 16.393700099999997, -22.564304290000003);
    rr_renderer_line_to(renderer, 14.097115099999996, -23.070866050000003);
    rr_renderer_line_to(renderer, 0.45669409999999644, -23.87664038);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -14.692233, 15.376137);
    rr_renderer_bezier_curve_to(renderer, -16.0932187, 3.514208, -8.009691,
                                -7.385411999999999, 3.7481050000000007,
                                -9.488343);
    rr_renderer_line_to(renderer, 5.0527315, -2.1939876000000007);
    rr_renderer_bezier_curve_to(renderer, -2.8447465000000003,
                                -0.7814910000000006, -8.2742895, 6.5395654,
                                -7.333275499999999, 14.5069874);
    rr_renderer_fill(renderer);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 1.8865219999999994, -8.334557);
    rr_renderer_bezier_curve_to(renderer, 3.2485195999999994, -9.8537497,
                                5.5841844, -9.9811806, 7.103377999999999,
                                -8.619183);
    rr_renderer_bezier_curve_to(renderer, 7.832919799999999, -7.96512836,
                                8.272758199999998, -7.0480522, 8.3261334,
                                -6.069702599999999);
    rr_renderer_bezier_curve_to(
        renderer, 8.379512459999999, -5.0913528999999995, 8.0420567,
        -4.1318687999999995, 7.38800016, -3.402326999999999);
    rr_renderer_bezier_curve_to(
        renderer, 6.026004459999999, -1.8831352999999993, 3.69033776,
        -1.7557052999999991, 2.17114616, -3.1177028999999994);
    rr_renderer_bezier_curve_to(renderer, 0.6519544600000002, -4.4797005,
                                0.5245244600000001, -6.8153653,
                                1.8865220600000001, -8.334556899999999);
    rr_renderer_fill(renderer);
}

void inventory_toggle_button_on_event(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        if (game->menu_open == rr_game_menu_inventory)
            game->menu_open = rr_game_menu_none;
        else
            game->menu_open = rr_game_menu_inventory;
    }
    rr_ui_render_tooltip_right(this, game->inventory_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

void inventory_toggle_button_animate(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    if (rr_bitset_get_bit(game->input_data->keys_pressed_this_tick, 'Z') &&
        !game->text_input_focused)
    {
        if (game->menu_open == rr_game_menu_inventory)
            game->menu_open = rr_game_menu_none;
        else
            game->menu_open = rr_game_menu_inventory;
    }

    struct rr_ui_element *hotkey = this->data;
    if (game->menu_open == rr_game_menu_inventory ||
        game->menu_open == rr_game_menu_gallery ||
        game->menu_open == rr_game_menu_crafting ||
        game->focused == this)
        rr_ui_set_background(hotkey, 0x00000000);
    else
        rr_ui_set_background(hotkey, 0xffffffff);
}

struct rr_ui_element *rr_ui_inventory_toggle_button_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0xE65898d8);
    this->abs_width = this->abs_height = this->width = this->height = 60;
    this->animate = inventory_toggle_button_animate;
    this->on_event = inventory_toggle_button_on_event;
    this->on_render = inventory_toggle_on_render;
    struct rr_ui_element *hotkey = rr_ui_text_init("[Z]", 18, 0xffffffff);
    this->data = hotkey;
    return rr_ui_h_container_init(rr_ui_container_init(), 0, 10,
                                  this, hotkey, NULL);
}

uint8_t rr_ui_inventory_get_target_pos(struct rr_game *game,
                                       uint8_t id, uint8_t rarity,
                                       float *out_x, float *out_y)
{
    (void)rarity;
    if (game->menu_open == rr_game_menu_inventory)
    {
        if (id < rr_petal_id_max && s_inv_button_known[id])
        {
            *out_x = s_inv_button_x[id];
            *out_y = s_inv_button_y[id];
            return 1;
        }
        if (s_inv_container)
        {
            *out_x = s_inv_container->abs_x;
            *out_y = s_inv_container->abs_y;
            return 1;
        }
    }
    if (s_inv_toggle_known)
    {
        *out_x = s_inv_toggle_x;
        *out_y = s_inv_toggle_y;
        return 1;
    }
    if (game->renderer)
    {
        *out_x = 40.0f;
        *out_y = (float)game->renderer->height - 180.0f;
        return 1;
    }
    *out_x = 40.0f;
    *out_y = 600.0f;
    return 1;
}

uint8_t rr_ui_inventory_is_point_inside(struct rr_game *game,
                                        float mx, float my)
{
    if (game->menu_open != rr_game_menu_inventory || !s_inv_container)
        return 0;
    float scale = game->renderer ? game->renderer->scale : 1.0f;
    float half_w = s_inv_container->width * scale * 0.5f;
    float half_h = s_inv_container->height * scale * 0.5f;
    return fabsf(mx - s_inv_container->abs_x) <= half_w &&
           fabsf(my - s_inv_container->abs_y) <= half_h;
}
