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

#include <Shared/SimulationCommon.h>
#include <Shared/Utilities.h>
#include <Shared/pb.h>

#include "LoadoutDrag.h"
#include "PetalFlyAnim.h"

struct loadout_slot_data
{
    uint8_t pos;
    uint8_t prev_id;
    uint8_t prev_rarity;
    float secondary_animation;
    float lerp_cd;
    float lerp_hp;
};

static inline uint8_t get_effective_slot(struct rr_game *game, uint8_t pos)
{
    (void)game;
    return pos;
}

static inline struct rr_component_player_info_petal_slot *
loadout_get_effective_slot_ptr(struct rr_game *game, uint8_t slot_idx)
{
    if (!game->simulation_ready || !game->player_info)
        return NULL;
    if (game->player_info->soul_splitter_active && game->player_info->active_split_index == 1)
    {
        return (slot_idx < RR_MAX_SLOT_COUNT)
            ? &game->player_info->sub_slots[slot_idx]
            : &game->player_info->sub_secondary_slots[slot_idx - RR_MAX_SLOT_COUNT];
    }
    else
    {
        return (slot_idx < RR_MAX_SLOT_COUNT)
            ? &game->player_info->slots[slot_idx]
            : &game->player_info->secondary_slots[slot_idx - RR_MAX_SLOT_COUNT];
    }
}

static void loadout_get_petal(struct rr_game *game, uint8_t slot_idx,
                              uint8_t *id, uint8_t *rarity)
{
    struct rr_component_player_info_petal_slot *slot =
        loadout_get_effective_slot_ptr(game, slot_idx);
    if (slot)
    {
        if (id) *id = slot->id;
        if (rarity) *rarity = slot->rarity;
    }
    else
    {
        if (id) *id = game->cache.loadout[slot_idx].id;
        if (rarity) *rarity = game->cache.loadout[slot_idx].rarity;
    }
}

static uint8_t slot_has_petal(struct rr_game *game, uint8_t slot_idx)
{
    struct rr_component_player_info_petal_slot *slot =
        loadout_get_effective_slot_ptr(game, slot_idx);
    if (slot)
        return slot->id != 0;
    return game->cache.loadout[slot_idx].id != 0;
}

static void loadout_slot_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    struct loadout_slot_data *data = this->data;
    uint8_t pos = get_effective_slot(game, data->pos);

    if ((game->input_data->mouse_buttons_down_this_tick & 1) &&
        game->pressed == this && slot_has_petal(game, pos) &&
        !game->drag_state.active)
    {
        float click_off_x = game->input_data->mouse_x - this->abs_x;
        float click_off_y = game->input_data->mouse_y - this->abs_y;
        rr_ui_drag_start_slot(game, pos, click_off_x, click_off_y);
        return;
    }

    if (game->drag_state.active)
        return;

    if (slot_has_petal(game, pos))
    {
        rr_ui_set_tooltip_metadata(
            game->petal_tooltips[data->prev_id][data->prev_rarity], 0,
            pos % RR_MAX_SLOT_COUNT);
        rr_ui_render_tooltip_above(
            this, game->petal_tooltips[data->prev_id][data->prev_rarity], game);
        game->cursor = rr_game_cursor_pointer;
    }
}

static uint8_t loadout_slot_should_show(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    struct loadout_slot_data *data = this->data;

    if (game->simulation_ready)
    {
        struct rr_component_player_info *player_info = game->player_info;
        if (!player_info) return 0;
        return player_info->slot_count > data->pos % RR_MAX_SLOT_COUNT;
    }

    return data->pos % RR_MAX_SLOT_COUNT < game->slots_unlocked;
}

static void loadout_slot_animate(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    if (this->completely_hidden) return;

    struct loadout_slot_data *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    uint8_t pos = get_effective_slot(game, data->pos);

    this->width = this->abs_width * (1 - this->animation);
    this->height = this->abs_height * (1 - this->animation);
    rr_renderer_scale(renderer, (1 - this->animation));

    rr_ui_drag_register_slot(pos, this->abs_x, this->abs_y,
                             this->width, this->height);

    rr_renderer_scale(renderer, renderer->scale * this->width / 60);
    rr_renderer_draw_background(renderer, rr_rarity_id_max + 1, 1);

    uint8_t id = 0, rarity = 0;
    if (game->simulation_ready && game->player_info)
    {
        struct rr_component_player_info_petal_slot *slot =
            loadout_get_effective_slot_ptr(game, pos);
        id = slot ? slot->id : 0;
        rarity = slot ? slot->rarity : 0;

        if (id != 0)
        {
            data->prev_id = id;
            data->prev_rarity = rarity;
        }

        data->secondary_animation = rr_lerp(
            data->secondary_animation,
            id != data->prev_id || rarity != data->prev_rarity || id == 0,
            12 * game->lerp_delta);

        float cd = (game->flower_dead || !slot || slot->id == rr_petal_id_soul_splitter ? 0 : slot->client_cooldown) * (1.0f / 255);
        data->lerp_cd = rr_lerp(data->lerp_cd, cd, 12 * game->lerp_delta);
        float hp = (game->flower_dead || !slot || slot->id == rr_petal_id_sponge || slot->id == rr_petal_id_soul_splitter ? 255 : slot->client_health) * (1.0f / 255);
        data->lerp_hp = rr_lerp(data->lerp_hp, hp, 12 * game->lerp_delta);
    }
    else
    {
        id = game->cache.loadout[pos].id;
        rarity = game->cache.loadout[pos].rarity;

        if (id != 0)
        {
            data->prev_id = id;
            data->prev_rarity = rarity;
        }
        data->secondary_animation = rr_lerp(
            data->secondary_animation, id == 0, 12 * game->lerp_delta);
    }

    rr_renderer_set_global_alpha(renderer, 1.0f);
}

static void loadout_slot_on_render(struct rr_ui_element *this,
                                    struct rr_game *game)
{
    struct loadout_slot_data *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    uint8_t pos = get_effective_slot(game, data->pos);
    struct rr_drag_state *d = &game->drag_state;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    uint8_t is_drag_source = d->active &&
        d->source_type == RR_DRAG_SOURCE_LOADOUT &&
        d->source_slot == pos;

    if (is_drag_source || rr_petal_fly_anim_is_slot_incoming(pos))
        goto done;

    /* Normal rendering: scale → bg (sets clip) → cooldown → petal */
    {
        struct rr_renderer_context_state s2;
        rr_renderer_context_state_init(renderer, &s2);
        rr_renderer_scale(renderer, (1 - data->secondary_animation));
        rr_renderer_draw_background(renderer, data->prev_rarity, 1);

        if (game->simulation_ready)
        {
            float pct = data->lerp_cd * data->lerp_cd * (3 - 2 * data->lerp_cd);
            rr_renderer_set_fill(renderer, 0x40000000);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0, 0);
            rr_renderer_partial_arc(renderer, 0, 0, 90,
                                    -M_PI / 2 - pct * M_PI * 10,
                                    -M_PI / 2 - pct * M_PI * 8, 0);
            rr_renderer_fill(renderer);
            rr_renderer_fill_rect(renderer, -30.0f, -30.0f, 60.0f,
                                  60.0f * (1 - data->lerp_hp));
        }

        rr_renderer_draw_petal_with_name(renderer, data->prev_id,
                                          data->prev_rarity);
        rr_renderer_context_state_free(renderer, &s2);
    }

    if (data->prev_id == rr_petal_id_totem && game->simulation_ready && game->player_info)
    {
        struct rr_component_player_info_petal_slot *slot =
            loadout_get_effective_slot_ptr(game, pos);
        if (slot && slot->client_stack > 0)
        {
            struct rr_renderer_context_state s3;
            rr_renderer_context_state_init(renderer, &s3);
            rr_renderer_translate(renderer, 25, -25);
            rr_renderer_rotate(renderer, 0.5);
            rr_renderer_set_fill(renderer, 0xffffffff);
            rr_renderer_set_stroke(renderer, 0xff222222);
            rr_renderer_set_text_align(renderer, 1);
            rr_renderer_set_text_baseline(renderer, 1);
            rr_renderer_set_text_size(renderer, 18);
            rr_renderer_set_line_width(renderer, 18 * 0.12);
            char out[12];
            rr_sprintf(out, slot->client_stack);
            rr_renderer_stroke_text(renderer, out, 0, 0);
            rr_renderer_fill_text(renderer, out, 0, 0);
            rr_renderer_context_state_free(renderer, &s3);
        }
    }

done:
    rr_renderer_context_state_free(renderer, &state);
}

static struct rr_ui_element *loadout_slot_init(uint8_t pos)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct loadout_slot_data *data = malloc(sizeof *data);
    data->pos = pos;
    data->prev_id = 0;
    data->prev_rarity = 0;
    data->secondary_animation = 1;
    data->lerp_cd = 0;
    data->lerp_hp = 255;
    this->data = data;
    this->abs_width = this->width = pos < RR_MAX_SLOT_COUNT ? 60 : 50;
    this->abs_height = this->height = pos < RR_MAX_SLOT_COUNT ? 60 : 50;
    this->on_render = loadout_slot_on_render;
    this->animate = loadout_slot_animate;
    this->should_show = loadout_slot_should_show;
    this->on_event = loadout_slot_on_event;
    return this;
}

struct rr_ui_element *rr_ui_title_screen_loadout_button_init(uint8_t pos)
{
    return loadout_slot_init(pos);
}

struct rr_ui_element *rr_ui_loadout_button_init(uint8_t pos)
{
    return loadout_slot_init(pos);
}

static uint8_t secondary_loadout_should_show(struct rr_ui_element *this,
                                              struct rr_game *game)
{
    return this->elements.start[0]->should_show(this->elements.start[0], game);
}

struct rr_ui_element *rr_ui_secondary_loadout_button_init(uint8_t pos)
{
    struct rr_ui_element *slot = loadout_slot_init(pos + RR_MAX_SLOT_COUNT);

    char *text = pos == 0   ? "[1]"
                 : pos == 1 ? "[2]"
                 : pos == 2 ? "[3]"
                 : pos == 3 ? "[4]"
                 : pos == 4 ? "[5]"
                 : pos == 5 ? "[6]"
                 : pos == 6 ? "[7]"
                 : pos == 7 ? "[8]"
                 : pos == 8 ? "[9]"
                 : pos == 9 ? "[0]"
                 : pos == 10 ? "[-]" : "[=]";

    struct rr_ui_element *c = rr_ui_v_container_init(
        rr_ui_container_init(), 0, 10, slot,
        rr_ui_text_init(text, 14, 0xffffffff), NULL);
    c->should_show = secondary_loadout_should_show;
    return c;
}

static void loadout_actions_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    this->abs_width = this->width = 46.0f;
    this->abs_height = this->height = 48.0f;

    struct rr_renderer *renderer = game->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_scale(renderer, renderer->scale);

    float my = (game->input_data->mouse_y - this->abs_y) / renderer->scale;
    bool is_hovered = rr_ui_mouse_over(this, game);
    bool hover_reset = is_hovered && my < 0.0f;
    bool hover_clear = is_hovered && my >= 0.0f;

    // Reset button (top half - size 44x21 vua gon 1 nua o)
    uint32_t reset_bg = 0xff5a4d41;
    if (game->reset_cooldown_timer > 0.0f)
        reset_bg = 0xff40362e;
    else if (hover_reset)
        reset_bg = 0xff736558;

    rr_renderer_set_fill(renderer, reset_bg);
    rr_renderer_set_stroke(renderer, 0xff383028);
    rr_renderer_set_line_width(renderer, 1.6f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -22.0f, -23.0f, 44.0f, 21.0f, 3.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 11.0f);
    rr_renderer_set_line_width(renderer, 1.6f);
    rr_renderer_set_stroke(renderer, 0xff201b16);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "Reset", 0.0f, -12.5f);
    rr_renderer_fill_text(renderer, "Reset", 0.0f, -12.5f);

    // Clear button (bottom half - size 44x21 vua gon 1 nua o)
    uint32_t clear_bg = 0xff5a4d41;
    if (game->clear_cooldown_timer > 0.0f)
        clear_bg = 0xff40362e;
    else if (hover_clear)
        clear_bg = 0xff736558;

    rr_renderer_set_fill(renderer, clear_bg);
    rr_renderer_set_stroke(renderer, 0xff383028);
    rr_renderer_set_line_width(renderer, 1.6f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -22.0f, 2.0f, 44.0f, 21.0f, 3.5f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 11.0f);
    rr_renderer_set_line_width(renderer, 1.6f);
    rr_renderer_set_stroke(renderer, 0xff201b16);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "Clear", 0.0f, 12.5f);
    rr_renderer_fill_text(renderer, "Clear", 0.0f, 12.5f);

    rr_renderer_context_state_free(renderer, &state);
}

static void loadout_actions_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    game->cursor = rr_game_cursor_pointer;

    if ((game->input_data->mouse_buttons_up_this_tick & 1) && game->pressed == this)
    {
        float my = game->input_data->mouse_y - this->abs_y;
        if (my < 0.0f)
        {
            // Reset clicked
            if (game->reset_cooldown_timer <= 0.0f)
            {
                game->reset_cooldown_timer = 1.0f;
                if (game->simulation_ready)
                    rr_game_send_petal_reset(game);
            }
        }
        else
        {
            // Clear clicked
            if (game->clear_cooldown_timer <= 0.0f)
            {
                game->clear_cooldown_timer = 1.0f;
                if (game->simulation_ready && game->player_info)
                {
                    struct rr_component_player_info_petal_slot *p_slots =
                        (game->player_info->soul_splitter_active && game->player_info->active_split_index == 1)
                            ? game->player_info->sub_slots
                            : game->player_info->slots;
                    struct rr_component_player_info_petal_slot *s_slots =
                        (game->player_info->soul_splitter_active && game->player_info->active_split_index == 1)
                            ? game->player_info->sub_secondary_slots
                            : game->player_info->secondary_slots;
                    for (uint8_t i = 0; i < game->player_info->slot_count; ++i)
                    {
                        if (p_slots[i].id != 0)
                        {
                            float sx = 0, sy = 0;
                            rr_ui_get_slot_screen_pos(i, &sx, &sy);
                            rr_petal_fly_anim_start_unequip(game, p_slots[i].id, p_slots[i].rarity, sx, sy);
                            rr_game_send_unequip_petal(game, i);
                            p_slots[i].id = 0;
                            p_slots[i].rarity = 0;
                        }
                        if (s_slots[i].id != 0)
                        {
                            float sx = 0, sy = 0;
                            rr_ui_get_slot_screen_pos(i + RR_MAX_SLOT_COUNT, &sx, &sy);
                            rr_petal_fly_anim_start_unequip(game, s_slots[i].id, s_slots[i].rarity, sx, sy);
                            rr_game_send_unequip_petal(game, i + RR_MAX_SLOT_COUNT);
                            s_slots[i].id = 0;
                            s_slots[i].rarity = 0;
                        }
                    }
                    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
                    {
                        game->cache.loadout[i].id = 0;
                        game->cache.loadout[i].rarity = 0;
                    }
                    memset(game->loadout_counts, 0, sizeof game->loadout_counts);
                    rr_game_validate_loadout(game);
                }
                else
                {
                    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
                    {
                        if (game->cache.loadout[i].id != 0)
                        {
                            float sx = 0, sy = 0;
                            rr_ui_get_slot_screen_pos(i, &sx, &sy);
                            rr_petal_fly_anim_start_unequip(game, game->cache.loadout[i].id, game->cache.loadout[i].rarity, sx, sy);
                            game->cache.loadout[i].id = 0;
                            game->cache.loadout[i].rarity = 0;
                        }
                    }
                    memset(game->loadout_counts, 0, sizeof game->loadout_counts);
                    rr_game_validate_loadout(game);
                }
            }
        }
    }
}

struct rr_ui_element *rr_ui_loadout_actions_button_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    // 2 nut Reset + Clear ghep lai vua bang 1 o loadout (46x48)
    this->abs_width = this->width = 46.0f;
    this->abs_height = this->height = 48.0f;
    this->on_render = loadout_actions_on_render;
    this->on_event = loadout_actions_on_event;
    this->should_show = rr_ui_always_show;
    return this;
}

static void loadout_spacer_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    (void)game;
}

struct rr_ui_element *rr_ui_loadout_spacer_init(float w)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = w;
    this->abs_height = this->height = 1.0f;
    this->on_render = loadout_spacer_on_render;
    this->should_show = rr_ui_always_show;
    return this;
}

static void loadout_r_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    if (!(game->player_info && game->player_info->soul_splitter_active))
        return;

    struct rr_renderer *renderer = game->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_scale(renderer, renderer->scale);

    uint8_t is_part2 = (game->player_info && game->player_info->active_split_index == 1);
    bool is_hovered = rr_ui_mouse_over(this, game);

    // Background button rect
    uint32_t bg_color = is_part2 ? (is_hovered ? 0xff3b786d : 0xff27524a)
                                 : (is_hovered ? 0xff736558 : 0xff5a4d41);
    rr_renderer_set_fill(renderer, bg_color);
    rr_renderer_set_stroke(renderer, is_part2 ? 0xff163832 : 0xff383028);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -22.0f, -23.0f, 44.0f, 46.0f, 4.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 11.5f);
    rr_renderer_set_line_width(renderer, 1.6f);
    rr_renderer_set_stroke(renderer, 0xff201b16);
    rr_renderer_set_fill(renderer, is_part2 ? 0xff4effd0 : 0xffffffff);

    const char *label = is_part2 ? "[R] P2" : "[R] P1";
    rr_renderer_stroke_text(renderer, label, 0.0f, 0.0f);
    rr_renderer_fill_text(renderer, label, 0.0f, 0.0f);

    rr_renderer_context_state_free(renderer, &state);
}

static void loadout_r_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if ((game->input_data->mouse_buttons_up_this_tick & 1) &&
        game->pressed == this &&
        game->player_info && game->player_info->soul_splitter_active)
    {
        rr_game_send_soul_splitter_toggle(game);
    }
}

static uint8_t loadout_r_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    return game->simulation_ready && !game->cache.hide_ui;
}

struct rr_ui_element *rr_ui_loadout_r_button_init(float w)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = w;
    this->abs_height = this->height = 48.0f;
    this->on_render = loadout_r_on_render;
    this->on_event = loadout_r_on_event;
    this->should_show = loadout_r_should_show;
    return this;
}

static void speed_widget_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    float mx = game->input_data->mouse_x - this->abs_x;
    bool is_hovered = rr_ui_mouse_over(this, game);

    // Left key: [Q] (nho lai 1.5 lan)
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 9.5f);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_set_stroke(renderer, 0xff201b16);
    rr_renderer_set_fill(renderer, (is_hovered && mx < -12.0f) ? 0xffffff99 : 0xffffffff);
    rr_renderer_stroke_text(renderer, "[Q]", -22.0f, 0.0f);
    rr_renderer_fill_text(renderer, "[Q]", -22.0f, 0.0f);

    // Right key: [E] (nho lai 1.5 lan)
    rr_renderer_set_fill(renderer, (is_hovered && mx > 12.0f) ? 0xffffff99 : 0xffffffff);
    rr_renderer_stroke_text(renderer, "[E]", 22.0f, 0.0f);
    rr_renderer_fill_text(renderer, "[E]", 22.0f, 0.0f);

    bool is_part2 = (game->player_info && game->player_info->active_split_index == 1);
    float cur_rotation_speed = is_part2 ? game->sub_petal_rotation_speed : game->petal_rotation_speed;
    float cur_widget_angle = is_part2 ? game->sub_speed_widget_angle : game->speed_widget_angle;

    // Center circular Speed widget (ban kinh giam 1.5 lan: 21.0f -> 14.0f)
    float R = 14.0f;
    rr_renderer_set_fill(renderer, is_part2 ? 0xff27524a : 0xff5a5047);
    rr_renderer_set_stroke(renderer, is_part2 ? 0xff163832 : 0xff38312a);
    rr_renderer_set_line_width(renderer, 1.7f);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0.0f, 0.0f, R);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Calculate effective speed (taking into account berry bonus and player's speed multiplier)
    float berry_bonus = 0.0f;
    if (game->simulation_ready && game->player_info)
    {
        if (is_part2)
        {
            for (uint32_t i = 0; i < game->player_info->slot_count; ++i)
            {
                uint8_t eff_id = game->player_info->sub_slots[i].id;
                uint8_t eff_rar = game->player_info->sub_slots[i].rarity;
                if (eff_id == rr_petal_id_mimic)
                {
                    for (int32_t l = (int32_t)i - 1; l >= 0; --l)
                    {
                        if (game->player_info->sub_slots[l].id != 0 && game->player_info->sub_slots[l].id != rr_petal_id_mimic)
                        {
                            eff_id = game->player_info->sub_slots[l].id;
                            if (game->player_info->sub_slots[l].rarity < eff_rar)
                                eff_rar = game->player_info->sub_slots[l].rarity;
                            break;
                        }
                    }
                }
                if (eff_id == rr_petal_id_berry)
                    berry_bonus += (0.02f + 0.0084f * eff_rar);
            }
        }
        else
        {
            for (uint32_t i = 0; i < game->player_info->slot_count; ++i)
            {
                uint8_t eff_id = game->player_info->slots[i].id;
                uint8_t eff_rar = game->player_info->slots[i].rarity;
                if (eff_id == rr_petal_id_mimic)
                {
                    for (int32_t l = (int32_t)i - 1; l >= 0; --l)
                    {
                        if (game->player_info->slots[l].id != 0 && game->player_info->slots[l].id != rr_petal_id_mimic)
                        {
                            eff_id = game->player_info->slots[l].id;
                            if (game->player_info->slots[l].rarity < eff_rar)
                                eff_rar = game->player_info->slots[l].rarity;
                            break;
                        }
                    }
                }
                if (eff_id == rr_petal_id_berry)
                    berry_bonus += (0.02f + 0.0084f * eff_rar);
            }
        }
    }
    float total_speed = (0.10f + berry_bonus) * cur_rotation_speed;
    float effective_mult = total_speed / 0.10f;
    float max_mult = 1.0f;
    float ratio = effective_mult / max_mult;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    // Translucent white sector for speed representation
    if (ratio > 0.001f)
    {
        rr_renderer_set_fill(renderer, 0x45ffffff);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, 0.0f, 0.0f);
        rr_renderer_partial_arc(renderer, 0.0f, 0.0f, R - 0.7f, -M_PI / 2.0f, -M_PI / 2.0f + ratio * 2.0f * M_PI, 0);
        rr_renderer_fill(renderer);
    }

    // 5 white dots orbiting the speed widget (orb giam 1.5 lan: 18.0f -> 12.0f)
    float orb = 12.0f;
    rr_renderer_set_fill(renderer, is_part2 ? 0xff4effd0 : 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff25201a);
    rr_renderer_set_line_width(renderer, 0.7f);
    for (int i = 0; i < 5; ++i)
    {
        float a = cur_widget_angle + i * (2.0f * M_PI / 5.0f);
        float dx = cosf(a) * orb;
        float dy = sinf(a) * orb;
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, dx, dy, 2.0f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);
    }

    // Text inside circle: shows the speed value (default is "1")
    char text_buf[16];
    float text_sz = 9.5f;
    if (fabsf(effective_mult - roundf(effective_mult)) < 0.05f)
        snprintf(text_buf, sizeof text_buf, "%.0f", roundf(effective_mult));
    else
        snprintf(text_buf, sizeof text_buf, "%.1f", effective_mult);

    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, text_sz);
    rr_renderer_set_line_width(renderer, 1.8f);
    rr_renderer_set_stroke(renderer, 0xff201b16);
    rr_renderer_set_fill(renderer, is_part2 ? 0xff4effd0 : 0xffffffff);
    rr_renderer_stroke_text(renderer, text_buf, 0.0f, 0.0f);
    rr_renderer_fill_text(renderer, text_buf, 0.0f, 0.0f);

    rr_renderer_context_state_free(renderer, &state);
}

static void speed_widget_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    game->cursor = rr_game_cursor_pointer;
    if ((game->input_data->mouse_buttons_up_this_tick & 1) && game->pressed == this)
    {
        bool is_part2 = (game->player_info && game->player_info->active_split_index == 1);
        float *target_speed = is_part2 ? &game->sub_petal_rotation_speed : &game->petal_rotation_speed;

        float mx = game->input_data->mouse_x - this->abs_x;
        if (mx < -5.0f)
        {
            *target_speed = rr_fclamp(*target_speed - 0.1f, 0.15f, 1.0f);
            rr_game_send_petal_speed(game, is_part2 ? 1 : 0, *target_speed);
        }
        else if (mx > 5.0f)
        {
            *target_speed = rr_fclamp(*target_speed + 0.1f, 0.15f, 1.0f);
            rr_game_send_petal_speed(game, is_part2 ? 1 : 0, *target_speed);
        }
        else
        {
            *target_speed = 1.0f;
            rr_game_send_petal_speed(game, is_part2 ? 1 : 0, 1.0f);
        }
    }
}

static uint8_t speed_widget_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    return game->simulation_ready && !game->cache.hide_ui;
}

struct rr_ui_element *rr_ui_speed_widget_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    // Kich thuoc nho lai 1.5 lan (60x34)
    this->abs_width = this->width = 60.0f;
    this->abs_height = this->height = 34.0f;
    this->on_render = speed_widget_on_render;
    this->on_event = speed_widget_on_event;
    this->should_show = speed_widget_should_show;
    return this;
}
