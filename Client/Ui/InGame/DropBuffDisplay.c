#include <Client/Ui/Ui.h>

#include <math.h>
#include <stdio.h>

#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

static float s_drop_curr_x = 0.0f;
static struct rr_ui_element *drop_tooltip = NULL;

bool rr_player_has_drop_buff(struct rr_game *game)
{
    if (!game->simulation_ready || game->cache.hide_ui)
        return false;
    return game->daily_streak.drop_buff_seconds_left > 0 &&
           game->daily_streak.drop_multiplier > 1;
}

static void drop_format_time(char *buf, size_t size, uint32_t secs)
{
    if (secs >= 3600)
    {
        uint32_t hours = secs / 3600;
        uint32_t mins = (secs % 3600) / 60;
        if (mins)
            snprintf(buf, size, "%uh %02um", hours, mins);
        else
            snprintf(buf, size, "%uh", hours);
    }
    else if (secs >= 60)
    {
        snprintf(buf, size, "%um", secs / 60);
    }
    else
    {
        snprintf(buf, size, "%us", secs);
    }
}

static void drop_update_pos(struct rr_ui_element *this, struct rr_game *game)
{
    if (!game->primary_loadout || game->primary_loadout->elements.size < 7)
        return;

    uint32_t slot_count = 10;
    if (game->player_info && game->player_info->slot_count > 0)
        slot_count = game->player_info->slot_count;
    if (slot_count > game->primary_loadout->elements.size - 2)
        slot_count = game->primary_loadout->elements.size - 2;

    struct rr_ui_element *first_slot = game->primary_loadout->elements.start[1];
    struct rr_ui_element *last_slot = game->primary_loadout->elements.start[slot_count];

    if (first_slot && last_slot && first_slot->abs_x != 0 && last_slot->abs_x != 0)
    {
        float center_x = (first_slot->abs_x + last_slot->abs_x) * 0.5f;
        float scale = game->renderer ? game->renderer->scale : 1.0f;

        uint8_t drop_active = rr_player_has_drop_buff(game) ? 1 : 0;
        uint8_t sponge_active = rr_player_has_sponge(game) ? 1 : 0;
        uint8_t active_potions = 0;
        for (uint8_t p = 1; p < 7; ++p)
            if (game->potion_buffs[p].active &&
                game->potion_buffs[p].seconds_left > 0.0f)
                active_potions++;
        uint8_t water_active = rr_player_is_in_water(game) ? 1 : 0;

        uint8_t total_active =
            drop_active + sponge_active + active_potions + water_active;
        if (total_active == 0)
            total_active = 1;

        // The drop bonus icon is rank 0: leftmost icon in the buff row.
        float target_x = center_x +
                         (0.0f - (float)(total_active - 1) * 0.5f) * 52.0f * scale;

        if (s_drop_curr_x == 0.0f)
            s_drop_curr_x = center_x; // Start from center then push outward

        s_drop_curr_x += (target_x - s_drop_curr_x) * 0.18f;

        this->abs_x = s_drop_curr_x;
        this->abs_y = first_slot->abs_y - 54.0f * scale;
    }
}

static void drop_display_animate(struct rr_ui_element *this, struct rr_game *game)
{
    drop_update_pos(this, game);
}

static uint8_t drop_display_should_show(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    (void)this;
    return rr_player_has_drop_buff(game) ? 1 : 0;
}

static void drop_display_poll_events(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    if (!drop_display_should_show(this, game) || this->completely_hidden)
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    drop_update_pos(this, game);
    rr_ui_element_check_if_focused(this, game);
}

static void drop_display_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    if (!drop_tooltip)
    {
        drop_tooltip = rr_ui_set_background(
            rr_ui_v_container_init(
                rr_ui_tooltip_container_init(), 10, 5,
                rr_ui_set_justify(rr_ui_text_init("Drop Bonus", 16, 0xff66bb6a), -1, 0),
                rr_ui_set_justify(rr_ui_text_init("Increases mob drops while active", 13, 0xffffffff), -1, 0),
                NULL),
            0xcc10321a);
        drop_tooltip->stroke = 0xff66bb6a;
        drop_tooltip->stroke_width = 2;
    }
    rr_ui_render_tooltip_above(this, drop_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

static void drop_display_on_render(struct rr_ui_element *this,
                                   struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    if (!r)
        return;

    char time_buf[24];
    char mult_buf[8];
    drop_format_time(time_buf, sizeof time_buf,
                     game->daily_streak.drop_buff_seconds_left);
    snprintf(mult_buf, sizeof mult_buf, "%ux",
             game->daily_streak.drop_multiplier);

    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(r, &st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, this->abs_x, this->abs_y);
    rr_renderer_scale(r, r->scale);

    // 1. Green circle background
    rr_renderer_set_fill(r, 0xff2e7d32);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 18.0f);
    rr_renderer_fill(r);

    // 2. Outer stroke border
    rr_renderer_set_stroke(r, 0xff66bb6a);
    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_begin_path(r);
    rr_renderer_arc(r, 0, 0, 18.0f);
    rr_renderer_stroke(r);

    // 3. Multiplier text inside the circle
    rr_renderer_set_text_align(r, 1);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, 15.0f);
    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_set_stroke(r, 0xff14361a);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_stroke_text(r, mult_buf, 0.0f, 1.0f);
    rr_renderer_fill_text(r, mult_buf, 0.0f, 1.0f);

    // 4. Remaining time above the circle
    rr_renderer_set_text_size(r, 12.5f);
    rr_renderer_set_line_width(r, 2.6f);
    rr_renderer_set_stroke(r, 0xff1a1a1a);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_stroke_text(r, time_buf, 0.0f, -22.0f);
    rr_renderer_fill_text(r, time_buf, 0.0f, -22.0f);

    rr_renderer_context_state_free(r, &st);
}

struct rr_ui_element *rr_ui_drop_buff_display_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 45.0f;
    this->abs_height = this->height = 45.0f;
    this->no_reposition = 1;
    this->should_show = drop_display_should_show;
    this->on_render = drop_display_on_render;
    this->animate = drop_display_animate;
    this->poll_events = drop_display_poll_events;
    this->on_event = drop_display_on_event;
    return this;
}
