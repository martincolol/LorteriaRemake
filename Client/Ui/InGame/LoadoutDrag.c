#include "LoadoutDrag.h"
#include "PetalFlyAnim.h"

#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Assets/RenderFunctions.h>
#include <Client/Ui/Ui.h>
#include <Client/Ui/Engine.h>

#include <Shared/Component/PlayerInfo.h>
#include <Shared/Entity.h>
#include <Shared/Utilities.h>
#include <Shared/pb.h>

#include <math.h>

#define MAX_SLOT_REGISTRY (RR_MAX_SLOT_COUNT * 2)

static struct slot_entry
{
    uint8_t pos;
    float abs_x, abs_y;
    float width, height;
} slot_registry[MAX_SLOT_REGISTRY];

static uint8_t slot_registry_count = 0;

static inline struct rr_component_player_info_petal_slot *
loadout_drag_get_effective_slot(struct rr_game *game, uint8_t slot)
{
    if (!game->simulation_ready || !game->player_info)
        return NULL;
    uint8_t is_sec = (slot >= RR_MAX_SLOT_COUNT);
    uint8_t s_idx = slot % RR_MAX_SLOT_COUNT;
    if (game->player_info->soul_splitter_active && game->player_info->active_split_index == 1)
        return is_sec ? &game->player_info->sub_secondary_slots[s_idx]
                      : &game->player_info->sub_slots[s_idx];
    else
        return is_sec ? &game->player_info->secondary_slots[s_idx]
                      : &game->player_info->slots[s_idx];
}

void rr_ui_drag_register_slot(uint8_t pos, float abs_x, float abs_y,
                              float width, float height)
{
    for (uint8_t i = 0; i < slot_registry_count; ++i)
    {
        if (slot_registry[i].pos == pos)
        {
            slot_registry[i].abs_x = abs_x;
            slot_registry[i].abs_y = abs_y;
            slot_registry[i].width = width;
            slot_registry[i].height = height;
            return;
        }
    }
    if (slot_registry_count < MAX_SLOT_REGISTRY)
    {
        slot_registry[slot_registry_count].pos = pos;
        slot_registry[slot_registry_count].abs_x = abs_x;
        slot_registry[slot_registry_count].abs_y = abs_y;
        slot_registry[slot_registry_count].width = width;
        slot_registry[slot_registry_count].height = height;
        ++slot_registry_count;
    }
}

void rr_ui_drag_clear_slot_registry(void)
{
    slot_registry_count = 0;
}

uint8_t rr_ui_get_slot_screen_pos(uint8_t pos, float *out_x, float *out_y)
{
    for (uint8_t i = 0; i < slot_registry_count; ++i)
    {
        if (slot_registry[i].pos == pos)
        {
            *out_x = slot_registry[i].abs_x;
            *out_y = slot_registry[i].abs_y;
            return 1;
        }
    }
    return 0;
}

void rr_ui_drag_start_inventory(struct rr_game *game,
                                uint8_t id, uint8_t rarity,
                                float click_x, float click_y)
{
    struct rr_drag_state *d = &game->drag_state;
    float mx = game->input_data->mouse_x;
    float my = game->input_data->mouse_y;
    d->active = 1;
    d->source_type = RR_DRAG_SOURCE_INVENTORY;
    d->source_id = id;
    d->source_rarity = rarity;
    d->source_slot = 0;
    d->target_slot = 255;
    d->preview_active = 0;
    d->prev_target_slot = 255;
    d->wobble_time = 0;
    d->drag_time = 0;
    d->preview_transition = 0;
    d->click_off_x = click_x;
    d->click_off_y = click_y;
    d->start_mouse_x = mx;
    d->start_mouse_y = my;
    d->cur_x = d->prev_x = mx - click_x;
    d->cur_y = d->prev_y = my - click_y;
    d->tilt_angle = 0.0f;
    d->cur_size = 50.0f;
    d->has_moved = 0;
}

void rr_ui_drag_start_slot(struct rr_game *game, uint8_t slot,
                           float click_x, float click_y)
{
    struct rr_drag_state *d = &game->drag_state;
    float mx = game->input_data->mouse_x;
    float my = game->input_data->mouse_y;
    d->active = 1;
    d->source_type = RR_DRAG_SOURCE_LOADOUT;
    d->source_slot = slot;
    d->source_id = 0;
    d->source_rarity = 0;
    d->target_slot = 255;
    d->preview_active = 0;
    d->prev_target_slot = 255;
    d->wobble_time = 0;
    d->drag_time = 0;
    d->preview_transition = 0;
    d->click_off_x = click_x;
    d->click_off_y = click_y;
    d->start_mouse_x = mx;
    d->start_mouse_y = my;
    d->cur_x = d->prev_x = mx - click_x;
    d->cur_y = d->prev_y = my - click_y;
    d->tilt_angle = 0.0f;
    d->cur_size = (slot < RR_MAX_SLOT_COUNT) ? 60.0f : 50.0f;
    d->has_moved = 0;
}

void rr_ui_drag_cancel(struct rr_game *game)
{
    struct rr_drag_state *d = &game->drag_state;
    d->active = 0;
    d->source_type = RR_DRAG_SOURCE_NONE;
    d->target_slot = 255;
    d->prev_target_slot = 255;
    d->preview_active = 0;
    d->wobble_time = 0;
    d->tilt_angle = 0.0f;
    d->has_moved = 0;
}

uint8_t rr_ui_drag_is_over_slot(struct rr_game *game,
                                uint8_t slot_pos,
                                float slot_abs_x, float slot_abs_y,
                                float slot_width, float slot_height)
{
    (void)slot_pos;
    struct rr_drag_state *d = &game->drag_state;
    if (!d->active) return 0;

    float mx = game->input_data->mouse_x;
    float my = game->input_data->mouse_y;
    float half_w = slot_width * game->renderer->scale / 2.0f;
    float half_h = slot_height * game->renderer->scale / 2.0f;

    return fabsf(mx - slot_abs_x) < half_w &&
           fabsf(my - slot_abs_y) < half_h;
}

static uint8_t rr_ui_drag_find_target_slot(struct rr_game *game)
{
    float mx = game->input_data->mouse_x;
    float my = game->input_data->mouse_y;
    float scale = game->renderer->scale;
    for (uint8_t i = 0; i < slot_registry_count; ++i)
    {
        struct slot_entry *e = &slot_registry[i];
        float half_w = e->width * scale / 2.0f;
        float half_h = e->height * scale / 2.0f;
        if (fabsf(mx - e->abs_x) < half_w && fabsf(my - e->abs_y) < half_h)
            return e->pos;
    }
    return 255;
}

void rr_ui_drag_drop_to_slot(struct rr_game *game, uint8_t target_slot)
{
    struct rr_drag_state *d = &game->drag_state;
    if (!d->active) return;

    if (d->source_type == RR_DRAG_SOURCE_INVENTORY)
    {
        uint8_t old_id = game->cache.loadout[target_slot].id;
        uint8_t old_rarity = game->cache.loadout[target_slot].rarity;
        if (game->simulation_ready && game->player_info)
        {
            struct rr_component_player_info_petal_slot *target_ptr =
                loadout_drag_get_effective_slot(game, target_slot);
            if (target_ptr)
            {
                old_id = target_ptr->id;
                old_rarity = target_ptr->rarity;
            }
        }
        uint32_t used = game->loadout_counts[d->source_id][d->source_rarity];
        if (old_id == d->source_id && old_rarity == d->source_rarity && used > 0)
            --used;
        if (used >= game->inventory[d->source_id][d->source_rarity])
        {
            rr_ui_drag_cancel(game);
            return;
        }
        game->cache.loadout[target_slot].id = d->source_id;
        game->cache.loadout[target_slot].rarity = d->source_rarity;

        if (game->simulation_ready && game->player_info)
        {
            struct rr_component_player_info_petal_slot *target_ptr =
                loadout_drag_get_effective_slot(game, target_slot);
            if (target_ptr)
            {
                target_ptr->id = d->source_id;
                target_ptr->rarity = d->source_rarity;
            }
            if (old_id)
                --game->loadout_counts[old_id][old_rarity];
            ++game->loadout_counts[d->source_id][d->source_rarity];
            rr_game_send_equip_petal(game, target_slot, d->source_id, d->source_rarity);
        }

        // Smooth glide from release position straight into target slot
        rr_petal_fly_anim_start_glide(game, d->source_id, d->source_rarity,
                                      target_slot, d->cur_x, d->cur_y,
                                      d->cur_size, d->tilt_angle, 0.14f);
        // Displaced petal flies cleanly back to inventory
        if (old_id && !(old_id == d->source_id && old_rarity == d->source_rarity))
        {
            float sx = d->cur_x, sy = d->cur_y;
            rr_ui_get_slot_screen_pos(target_slot, &sx, &sy);
            rr_petal_fly_anim_start_unequip(game, old_id, old_rarity, sx, sy);
        }
    }
    else if (d->source_type == RR_DRAG_SOURCE_LOADOUT)
    {
        uint8_t src = d->source_slot;
        uint8_t dst = target_slot;

        if (src == dst)
        {
            if (!d->has_moved && !game->simulation_ready)
            {
                // Quick click on Title Screen loadout slot unequips smoothly
                uint8_t old_id = game->cache.loadout[src].id;
                uint8_t old_rarity = game->cache.loadout[src].rarity;
                game->cache.loadout[src].id = 0;
                game->cache.loadout[src].rarity = 0;
                if (old_id)
                    rr_petal_fly_anim_start_unequip(game, old_id, old_rarity,
                                                    d->cur_x, d->cur_y);
            }
            else if (d->has_moved)
            {
                uint8_t id = game->cache.loadout[src].id;
                uint8_t rar = game->cache.loadout[src].rarity;
                if (game->simulation_ready && game->player_info)
                {
                    struct rr_component_player_info_petal_slot *p =
                        loadout_drag_get_effective_slot(game, src);
                    if (p) { id = p->id; rar = p->rarity; }
                }
                if (id)
                    rr_petal_fly_anim_start_glide(game, id, rar, src,
                                                  d->cur_x, d->cur_y,
                                                  d->cur_size, d->tilt_angle, 0.12f);
            }
            rr_ui_drag_cancel(game);
            return;
        }

        uint8_t moved_id = game->cache.loadout[src].id;
        uint8_t moved_rar = game->cache.loadout[src].rarity;
        uint8_t swapped_id = game->cache.loadout[dst].id;
        uint8_t swapped_rar = game->cache.loadout[dst].rarity;

        struct rr_id_rarity_pair tmp = game->cache.loadout[src];
        game->cache.loadout[src] = game->cache.loadout[dst];
        game->cache.loadout[dst] = tmp;

        if (game->simulation_ready && game->player_info)
        {
            uint8_t inv_a = src >= RR_MAX_SLOT_COUNT ? 1 : 0;
            uint8_t inv_b = dst >= RR_MAX_SLOT_COUNT ? 1 : 0;
            uint8_t slot_a = src % RR_MAX_SLOT_COUNT;
            uint8_t slot_b = dst % RR_MAX_SLOT_COUNT;
            struct rr_component_player_info_petal_slot *a =
                loadout_drag_get_effective_slot(game, src);
            struct rr_component_player_info_petal_slot *b =
                loadout_drag_get_effective_slot(game, dst);
            if (a && b)
            {
                moved_id = a->id;
                moved_rar = a->rarity;
                swapped_id = b->id;
                swapped_rar = b->rarity;
                struct rr_component_player_info_petal_slot stmp = *a;
                *a = *b;
                *b = stmp;
            }
            rr_game_send_petal_swap_slots(game, inv_a, slot_a, inv_b, slot_b);
        }

        // Smooth snap-glide for dragged petal into dst slot
        if (moved_id)
            rr_petal_fly_anim_start_glide(game, moved_id, moved_rar, dst,
                                          d->cur_x, d->cur_y,
                                          d->cur_size, d->tilt_angle, 0.14f);
        // Smooth swap-glide for displaced petal from dst into src slot
        if (swapped_id)
        {
            float dst_x = d->cur_x, dst_y = d->cur_y;
            rr_ui_get_slot_screen_pos(dst, &dst_x, &dst_y);
            float dst_size = (dst < RR_MAX_SLOT_COUNT) ? 60.0f : 50.0f;
            float src_x = dst_x, src_y = dst_y;
            rr_ui_get_slot_screen_pos(src, &src_x, &src_y);
            float swap_tilt = ((src_x - dst_x) >= 0.0f ? 1.0f : -1.0f) * 0.14f;
            rr_petal_fly_anim_start_glide(game, swapped_id, swapped_rar, src,
                                          dst_x, dst_y, dst_size, swap_tilt, 0.18f);
        }
    }

    d->preview_active = 0;
    rr_ui_drag_cancel(game);
}

uint8_t rr_ui_drag_drop_to_empty_slot(struct rr_game *game)
{
    struct rr_drag_state *d = &game->drag_state;
    if (!d->active || d->source_type != RR_DRAG_SOURCE_INVENTORY)
        return 0;

    uint8_t total = game->simulation_ready
                        ? (game->player_info ? game->player_info->slot_count
                                             : RR_MAX_SLOT_COUNT)
                        : game->slots_unlocked;

    for (uint8_t i = 0; i < RR_MAX_SLOT_COUNT * 2; ++i)
    {
        uint8_t slot_mod = i % RR_MAX_SLOT_COUNT;
        if (slot_mod >= total)
            continue;

        uint8_t is_empty = 0;
        if (game->simulation_ready && game->player_info)
        {
            struct rr_component_player_info_petal_slot *slot_ptr =
                loadout_drag_get_effective_slot(game, i);
            is_empty = (slot_ptr && slot_ptr->id == 0);
        }
        else
        {
            is_empty = (game->cache.loadout[i].id == 0);
        }

        if (is_empty)
        {
            if (game->loadout_counts[d->source_id][d->source_rarity] >=
                game->inventory[d->source_id][d->source_rarity])
                return 0;
            game->cache.loadout[i].id = d->source_id;
            game->cache.loadout[i].rarity = d->source_rarity;
            if (game->simulation_ready && game->player_info)
            {
                struct rr_component_player_info_petal_slot *slot_ptr =
                    loadout_drag_get_effective_slot(game, i);
                if (slot_ptr)
                {
                    slot_ptr->id = d->source_id;
                    slot_ptr->rarity = d->source_rarity;
                }
                ++game->loadout_counts[d->source_id][d->source_rarity];
                rr_game_send_equip_petal(game, i, d->source_id, d->source_rarity);
            }
            rr_petal_fly_anim_start_equip(game, d->source_id, d->source_rarity,
                                          i, d->cur_x, d->cur_y);
            d->preview_active = 0;
            rr_ui_drag_cancel(game);
            return 1;
        }
    }
    return 0;
}

struct drag_ghost_data
{
    uint8_t dummy;
};

static void drag_ghost_animate(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_drag_state *d = &game->drag_state;
    if (!d->active) return;

    float dt = game->lerp_delta;
    if (dt <= 0.0f) dt = 0.016f;
    if (dt > 0.1f) dt = 0.1f;

    float mx = game->input_data->mouse_x;
    float my = game->input_data->mouse_y;
    float ui_scale = game->renderer ? fmaxf(game->renderer->scale, 0.25f) : 1.0f;

    if (!d->has_moved)
    {
        float dx = mx - d->start_mouse_x;
        float dy = my - d->start_mouse_y;
        float thresh = 6.0f * ui_scale;
        if (dx * dx + dy * dy > thresh * thresh)
            d->has_moved = 1;
    }

    // Florr.io UX: dragging a petal out of Inventory auto-closes the panel
    if (d->source_type == RR_DRAG_SOURCE_INVENTORY && d->has_moved &&
        game->menu_open == rr_game_menu_inventory &&
        !rr_ui_inventory_is_point_inside(game, mx, my))
    {
        game->menu_open = rr_game_menu_none;
    }

    // Spring-follow cursor while preserving exact grab offset
    float target_x = mx - d->click_off_x;
    float target_y = my - d->click_off_y;
    float follow_k = 1.0f - expf(-32.0f * dt);
    d->prev_x = d->cur_x;
    d->prev_y = d->cur_y;
    d->cur_x += (target_x - d->cur_x) * follow_k;
    d->cur_y += (target_y - d->cur_y) * follow_k;

    // Velocity-driven pendulum tilt (upright when still, tilts naturally when dragged)
    float vx = (d->cur_x - d->prev_x) / fmaxf(dt, 0.001f);
    float norm_vx = vx / ui_scale;
    float target_tilt = rr_fclamp(norm_vx * 0.00028f, -0.28f, 0.28f);
    float tilt_k = 1.0f - expf(-14.0f * dt);
    d->tilt_angle += (target_tilt - d->tilt_angle) * tilt_k;

    d->target_slot = rr_ui_drag_find_target_slot(game);
    if (d->target_slot != d->prev_target_slot)
    {
        d->prev_target_slot = d->target_slot;
        d->preview_active = d->target_slot != 255;
    }

    // Smoothly adapt card size between primary (60) and secondary (50) slot
    float target_size = 60.0f;
    if (d->target_slot != 255 && d->target_slot >= RR_MAX_SLOT_COUNT)
        target_size = 50.0f;
    else if (!d->has_moved && d->source_type == RR_DRAG_SOURCE_INVENTORY)
        target_size = 50.0f;
    float size_k = 1.0f - expf(-16.0f * dt);
    d->cur_size += (target_size - d->cur_size) * size_k;

    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (d->target_slot != 255)
        {
            rr_ui_drag_drop_to_slot(game, d->target_slot);
        }
        else if (d->source_type == RR_DRAG_SOURCE_INVENTORY)
        {
            if (!d->has_moved)
            {
                // Quick click in Inventory -> fly straight into next empty slot
                if (!rr_ui_drag_drop_to_empty_slot(game))
                {
                    rr_ui_drag_cancel(game);
                }
            }
            else
            {
                // Dragged out and dropped on empty space -> fly cleanly back to inventory
                rr_petal_fly_anim_start_unequip(game, d->source_id, d->source_rarity,
                                                d->cur_x, d->cur_y);
                rr_ui_drag_cancel(game);
            }
        }
        else if (d->source_type == RR_DRAG_SOURCE_LOADOUT)
        {
            uint8_t src = d->source_slot;
            if (game->simulation_ready && game->player_info)
            {
                struct rr_component_player_info_petal_slot *slot_ptr =
                    loadout_drag_get_effective_slot(game, src);
                uint8_t old_id = 0, old_rarity = 0;
                if (slot_ptr)
                {
                    old_id = slot_ptr->id;
                    old_rarity = slot_ptr->rarity;
                    slot_ptr->id = 0;
                    slot_ptr->rarity = 0;
                }
                game->cache.loadout[src].id = 0;
                game->cache.loadout[src].rarity = 0;
                if (old_id)
                {
                    --game->loadout_counts[old_id][old_rarity];
                    rr_petal_fly_anim_start_unequip(game, old_id, old_rarity,
                                                    d->cur_x, d->cur_y);
                }
                rr_game_send_unequip_petal(game, src);
            }
            else if (!game->simulation_ready)
            {
                uint8_t old_id = game->cache.loadout[src].id;
                uint8_t old_rarity = game->cache.loadout[src].rarity;
                game->cache.loadout[src].id = 0;
                game->cache.loadout[src].rarity = 0;
                if (old_id)
                    rr_petal_fly_anim_start_unequip(game, old_id, old_rarity,
                                                    d->cur_x, d->cur_y);
            }
            rr_ui_drag_cancel(game);
        }
        else
        {
            rr_ui_drag_cancel(game);
        }
        return;
    }

    d->drag_time += dt;

    // Render full-opacity dragged petal card at exact Florr.io scale
    {
        struct rr_renderer *renderer = game->renderer;
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);

        rr_renderer_translate(renderer, d->cur_x - this->abs_x,
                              d->cur_y - this->abs_y);

        uint8_t id = 0, rarity = 0;
        if (d->source_type == RR_DRAG_SOURCE_INVENTORY)
        {
            id = d->source_id;
            rarity = d->source_rarity;
        }
        else
        {
            if (game->simulation_ready && game->player_info)
            {
                struct rr_component_player_info_petal_slot *slot_ptr =
                    loadout_drag_get_effective_slot(game, d->source_slot);
                if (slot_ptr)
                {
                    id = slot_ptr->id;
                    rarity = slot_ptr->rarity;
                }
            }
            else
            {
                id = game->cache.loadout[d->source_slot].id;
                rarity = game->cache.loadout[d->source_slot].rarity;
            }
        }

        if (id != 0)
        {
            if (fabsf(d->tilt_angle) > 0.001f)
                rr_renderer_rotate(renderer, d->tilt_angle);
            rr_renderer_scale(renderer, ui_scale * (d->cur_size / 60.0f));
            rr_renderer_draw_background(renderer, rarity, 1);
            rr_renderer_draw_petal_with_name(renderer, id, rarity);
        }

        rr_renderer_context_state_free(renderer, &state);
    }
}

static uint8_t drag_ghost_should_show(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    (void)this;
    return game->drag_state.active;
}

struct rr_ui_element *rr_ui_drag_ghost_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct drag_ghost_data *data = malloc(sizeof *data);
    this->data = data;
    this->abs_width = this->width = 60;
    this->abs_height = this->height = 60;
    this->animate = drag_ghost_animate;
    this->should_show = drag_ghost_should_show;
    this->pass_on_event = 1;
    return this;
}
