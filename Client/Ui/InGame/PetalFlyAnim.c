#include "PetalFlyAnim.h"

#include <Client/Game.h>
#include <Client/Ui/Ui.h>
#include <Client/Ui/Engine.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Assets/RenderFunctions.h>
#include "LoadoutDrag.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static struct rr_petal_fly_item anims[RR_MAX_PETAL_FLY_ANIMS];

void rr_petal_fly_anim_init(void)
{
    memset(anims, 0, sizeof anims);
}

static struct rr_petal_fly_item *alloc_fly_item(void)
{
    for (int i = 0; i < RR_MAX_PETAL_FLY_ANIMS; ++i)
    {
        if (!anims[i].active)
            return &anims[i];
    }
    int oldest = 0;
    float max_elapsed = -1.0f;
    for (int i = 0; i < RR_MAX_PETAL_FLY_ANIMS; ++i)
    {
        if (anims[i].elapsed > max_elapsed)
        {
            max_elapsed = anims[i].elapsed;
            oldest = i;
        }
    }
    return &anims[oldest];
}

void rr_petal_fly_anim_start_glide(struct rr_game *game,
                                   uint8_t id, uint8_t rarity,
                                   uint8_t target_slot,
                                   float from_x, float from_y,
                                   float start_size, float start_tilt,
                                   float duration)
{
    if (id == 0) return;

    float to_x = 0, to_y = 0;
    if (!rr_ui_get_slot_screen_pos(target_slot, &to_x, &to_y))
    {
        float sw = game->renderer ? (float)game->renderer->width : 800.0f;
        float sh = game->renderer ? (float)game->renderer->height : 600.0f;
        uint8_t slot_idx = target_slot % RR_MAX_SLOT_COUNT;
        to_x = sw * 0.5f + (slot_idx - 5.5f) * 65.0f;
        to_y = target_slot < RR_MAX_SLOT_COUNT ? (sh - 95.0f) : (sh - 35.0f);
    }

    struct rr_petal_fly_item *item = alloc_fly_item();
    item->active = 1;
    item->type = RR_FLY_EQUIP;
    item->id = id;
    item->rarity = rarity;
    item->target_slot = target_slot;
    item->fade_end = 0;
    item->start_x = from_x;
    item->start_y = from_y;
    item->target_x = to_x;
    item->target_y = to_y;
    item->start_size = start_size;
    item->target_size = (target_slot < RR_MAX_SLOT_COUNT) ? 60.0f : 50.0f;
    item->start_tilt = start_tilt;
    item->arc_height = 0.0f;
    item->elapsed = 0.0f;
    item->duration = duration > 0.04f ? duration : 0.14f;
}

void rr_petal_fly_anim_start_equip(struct rr_game *game,
                                   uint8_t id, uint8_t rarity,
                                   uint8_t target_slot,
                                   float from_x, float from_y)
{
    if (id == 0) return;

    float to_x = 0, to_y = 0;
    if (!rr_ui_get_slot_screen_pos(target_slot, &to_x, &to_y))
    {
        float sw = game->renderer ? (float)game->renderer->width : 800.0f;
        float sh = game->renderer ? (float)game->renderer->height : 600.0f;
        uint8_t slot_idx = target_slot % RR_MAX_SLOT_COUNT;
        to_x = sw * 0.5f + (slot_idx - 5.5f) * 65.0f;
        to_y = target_slot < RR_MAX_SLOT_COUNT ? (sh - 95.0f) : (sh - 35.0f);
    }

    float dx = to_x - from_x;
    float tilt = (dx >= 0.0f ? 1.0f : -1.0f) * fminf(fabsf(dx) * 0.00045f, 0.22f);

    struct rr_petal_fly_item *item = alloc_fly_item();
    item->active = 1;
    item->type = RR_FLY_EQUIP;
    item->id = id;
    item->rarity = rarity;
    item->target_slot = target_slot;
    item->fade_end = 0;
    item->start_x = from_x;
    item->start_y = from_y;
    item->target_x = to_x;
    item->target_y = to_y;
    item->start_size = 50.0f;
    item->target_size = (target_slot < RR_MAX_SLOT_COUNT) ? 60.0f : 50.0f;
    item->start_tilt = tilt;
    item->arc_height = 18.0f;
    item->elapsed = 0.0f;
    item->duration = 0.22f;
}

void rr_petal_fly_anim_start_unequip(struct rr_game *game,
                                     uint8_t id, uint8_t rarity,
                                     float from_x, float from_y)
{
    if (id == 0) return;

    float to_x = 0, to_y = 0;
    rr_ui_inventory_get_target_pos(game, id, rarity, &to_x, &to_y);

    float dx = to_x - from_x;
    float tilt = (dx >= 0.0f ? 1.0f : -1.0f) * fminf(fabsf(dx) * 0.00045f, 0.24f);

    struct rr_petal_fly_item *item = alloc_fly_item();
    item->active = 1;
    item->type = RR_FLY_UNEQUIP;
    item->id = id;
    item->rarity = rarity;
    item->target_slot = 255;
    item->fade_end = 1;
    item->start_x = from_x;
    item->start_y = from_y;
    item->target_x = to_x;
    item->target_y = to_y;
    item->start_size = 60.0f;
    item->target_size = 34.0f;
    item->start_tilt = tilt;
    item->arc_height = 16.0f;
    item->elapsed = 0.0f;
    item->duration = 0.22f;
}

void rr_petal_fly_anim_start_custom(struct rr_game *game,
                                    uint8_t id, uint8_t rarity,
                                    float from_x, float from_y,
                                    float to_x, float to_y,
                                    float start_size, float target_size,
                                    float start_tilt, float duration,
                                    float arc_height, uint8_t fade_end)
{
    (void)game;
    if (id == 0) return;

    struct rr_petal_fly_item *item = alloc_fly_item();
    item->active = 1;
    item->type = RR_FLY_CUSTOM;
    item->id = id;
    item->rarity = rarity;
    item->target_slot = 255;
    item->fade_end = fade_end;
    item->start_x = from_x;
    item->start_y = from_y;
    item->target_x = to_x;
    item->target_y = to_y;
    item->start_size = start_size;
    item->target_size = target_size;
    item->start_tilt = start_tilt;
    item->arc_height = arc_height;
    item->elapsed = 0.0f;
    item->duration = duration > 0.04f ? duration : 0.20f;
}

uint8_t rr_petal_fly_anim_is_slot_incoming(uint8_t slot)
{
    for (int i = 0; i < RR_MAX_PETAL_FLY_ANIMS; ++i)
    {
        if (anims[i].active &&
            anims[i].type == RR_FLY_EQUIP &&
            anims[i].target_slot == slot)
        {
            return 1;
        }
    }
    return 0;
}

static void petal_fly_layer_animate(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    float dt = game->lerp_delta;
    if (dt <= 0.0f) dt = 0.016f;
    if (dt > 0.1f) dt = 0.1f;

    for (int i = 0; i < RR_MAX_PETAL_FLY_ANIMS; ++i)
    {
        struct rr_petal_fly_item *it = &anims[i];
        if (!it->active) continue;

        it->elapsed += dt;
        if (it->elapsed >= it->duration)
        {
            it->active = 0;
            continue;
        }

        if (it->type == RR_FLY_EQUIP)
        {
            float nx, ny;
            if (rr_ui_get_slot_screen_pos(it->target_slot, &nx, &ny))
            {
                it->target_x = nx;
                it->target_y = ny;
            }
        }
    }
}

static void petal_fly_layer_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    float ui_scale = renderer ? renderer->scale : 1.0f;

    for (int i = 0; i < RR_MAX_PETAL_FLY_ANIMS; ++i)
    {
        struct rr_petal_fly_item *it = &anims[i];
        if (!it->active || it->id == 0) continue;

        float t = it->elapsed / it->duration;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        // Smooth cubic ease-out: 1 - (1 - t)^3
        float inv = 1.0f - t;
        float ease = 1.0f - inv * inv * inv;

        float cur_x = it->start_x + (it->target_x - it->start_x) * ease;
        float cur_y = it->start_y + (it->target_y - it->start_y) * ease;

        if (it->arc_height > 0.01f)
            cur_y -= sinf(t * (float)M_PI) * it->arc_height * ui_scale;

        float base_size = it->start_size + (it->target_size - it->start_size) * ease;
        float alpha = 1.0f;
        if (it->fade_end && t > 0.65f)
        {
            alpha = 1.0f - (t - 0.65f) / 0.35f;
            if (alpha < 0.0f) alpha = 0.0f;
        }

        // Tilt eases smoothly back to 0 upright upon landing
        float tilt = it->start_tilt * (1.0f - ease);
        float render_scale = ui_scale * (base_size / 60.0f);

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);

        rr_renderer_translate(renderer, cur_x - this->abs_x, cur_y - this->abs_y);
        if (alpha < 0.999f)
            rr_renderer_set_global_alpha(renderer, alpha);
        if (fabsf(tilt) > 0.001f)
            rr_renderer_rotate(renderer, tilt);

        rr_renderer_scale(renderer, render_scale);
        rr_renderer_draw_background(renderer, it->rarity, 1);
        rr_renderer_draw_petal_with_name(renderer, it->id, it->rarity);
        rr_renderer_set_global_alpha(renderer, 1.0f);

        rr_renderer_context_state_free(renderer, &state);
    }
}

static uint8_t petal_fly_layer_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    (void)game;
    for (int i = 0; i < RR_MAX_PETAL_FLY_ANIMS; ++i)
    {
        if (anims[i].active)
            return 1;
    }
    return 0;
}

struct rr_ui_element *rr_ui_petal_fly_layer_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_width = this->width = 60;
    this->abs_height = this->height = 60;
    this->animate = petal_fly_layer_animate;
    this->on_render = petal_fly_layer_on_render;
    this->should_show = petal_fly_layer_should_show;
    this->pass_on_event = 1;
    return this;
}
