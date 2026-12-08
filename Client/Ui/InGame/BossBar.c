#include <Client/Ui/InGame/BossBar.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Client/Ui/Engine.h>
#include <Shared/Component/Health.h>
#include <Shared/Component/Mob.h>
#include <Shared/Component/Physical.h>
#include <Shared/Component/PlayerInfo.h>
#include <Shared/StaticData.h>

static float boss_bar_alpha = 0.0f;
static EntityIdx active_boss_mob = RR_NULL_ENTITY;

static EntityIdx find_nearby_omega_mob(struct rr_game *game)
{
    if (!game->simulation_ready || !game->simulation || !game->player_info)
        return RR_NULL_ENTITY;

    float px = 0.0f, py = 0.0f;
    if (game->player_info->flower_id != RR_NULL_ENTITY &&
        rr_simulation_has_physical(game->simulation, game->player_info->flower_id))
    {
        struct rr_component_physical *phys =
            rr_simulation_get_physical(game->simulation, game->player_info->flower_id);
        px = phys->lerp_x;
        py = phys->lerp_y;
    }
    else
    {
        px = game->player_info->lerp_camera_x;
        py = game->player_info->lerp_camera_y;
    }

    EntityIdx closest_mob = RR_NULL_ENTITY;
    float min_dist_sq = 1600.0f * 1600.0f; // Near player / vision range

    for (uint32_t i = 0; i < game->simulation->mob_count; ++i)
    {
        EntityIdx entity = game->simulation->mob_vector[i];
        if (!rr_simulation_has_mob(game->simulation, entity) ||
            !rr_simulation_has_physical(game->simulation, entity) ||
            !rr_simulation_has_health(game->simulation, entity))
            continue;

        struct rr_component_mob *mob =
            rr_simulation_get_mob(game->simulation, entity);
        if (mob->rarity < rr_rarity_id_omega || mob->player_spawned)
            continue;

        struct rr_component_physical *phys =
            rr_simulation_get_physical(game->simulation, entity);

        struct rr_component_health *health =
            rr_simulation_get_health(game->simulation, entity);
        if (health->max_health <= 0 || health->lerp_health <= 0)
            continue;

        float dx = phys->lerp_x - px;
        float dy = phys->lerp_y - py;
        float dist_sq = dx * dx + dy * dy;

        if (dist_sq < min_dist_sq)
        {
            min_dist_sq = dist_sq;
            closest_mob = entity;
        }
    }

    return closest_mob;
}

static void boss_bar_animate(struct rr_ui_element *this, struct rr_game *game)
{
    this->abs_x = game->renderer->width * 0.5f;
    this->abs_y = 42.0f * game->renderer->scale;
    this->abs_width = 238.0f * game->renderer->scale;
    this->abs_height = 50.0f * game->renderer->scale;

    EntityIdx target = find_nearby_omega_mob(game);
    if (target != RR_NULL_ENTITY)
    {
        active_boss_mob = target;
        boss_bar_alpha += (1.0f - boss_bar_alpha) * 0.15f;
    }
    else
    {
        boss_bar_alpha += (0.0f - boss_bar_alpha) * 0.15f;
        if (boss_bar_alpha < 0.01f)
        {
            boss_bar_alpha = 0.0f;
            active_boss_mob = RR_NULL_ENTITY;
        }
    }
}

static uint8_t boss_bar_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (game->cache.hide_ui || !game->simulation_ready)
        return 0;
    return (boss_bar_alpha > 0.01f || find_nearby_omega_mob(game) != RR_NULL_ENTITY) ? 1 : 0;
}

static void boss_bar_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (active_boss_mob == RR_NULL_ENTITY ||
        !rr_simulation_has_mob(game->simulation, active_boss_mob) ||
        !rr_simulation_has_health(game->simulation, active_boss_mob))
    {
        active_boss_mob = find_nearby_omega_mob(game);
        if (active_boss_mob == RR_NULL_ENTITY)
            return;
    }

    struct rr_component_mob *mob =
        rr_simulation_get_mob(game->simulation, active_boss_mob);
    struct rr_component_health *health =
        rr_simulation_get_health(game->simulation, active_boss_mob);
    struct rr_renderer *renderer = game->renderer;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // Explicitly position at top-center of the screen
    rr_renderer_set_transform(renderer, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(renderer, renderer->width * 0.5f, 42.0f * renderer->scale);
    rr_renderer_scale(renderer, renderer->scale);

    // 10% opacity reduction (0.90f alpha)
    float eff_alpha = 0.90f * boss_bar_alpha * state.global_alpha;
    rr_renderer_set_global_alpha(renderer, eff_alpha);

    // 1. Mob Name on top (white, dark outline, centered)
    char const *mob_name =
        mob->id < rr_mob_id_max ? RR_MOB_NAMES[mob->id] : "Mob";
    rr_renderer_set_text_align(renderer, 1);    // Center
    rr_renderer_set_text_baseline(renderer, 2); // Bottom
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, 18.0f);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_stroke_text(renderer, mob_name, 0, -15.0f);
    rr_renderer_fill_text(renderer, mob_name, 0, -15.0f);

    // 2. Health bar background and fill (shortened by 30%: 145 -> 102)
    float bar_half = 102.0f;
    float start_x = -bar_half + 12.0f;
    float end_x = bar_half - 12.0f;
    float total_len = end_x - start_x;

    // Dark pill background
    rr_renderer_set_line_cap(renderer, 1); // Round cap
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_line_width(renderer, 24.0f);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, start_x, 0);
    rr_renderer_line_to(renderer, end_x, 0);
    rr_renderer_stroke(renderer);

    // Red damage animation (if prev_health > health)
    if (health->lerp_prev_health > health->lerp_health && health->max_health > 0)
    {
        float prev_pct = rr_fclamp(health->lerp_prev_health / health->max_health, 0.0f, 1.0f);
        if (prev_pct > 0.005f)
        {
            rr_renderer_set_stroke(renderer, 0xffdd3434);
            rr_renderer_set_line_width(renderer, 18.0f);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, start_x, 0);
            rr_renderer_line_to(renderer, start_x + total_len * prev_pct, 0);
            rr_renderer_stroke(renderer);
        }
    }

    // Green health fill (#75dd34)
    float pct = health->max_health > 0
                    ? rr_fclamp(health->lerp_health / health->max_health, 0.0f, 1.0f)
                    : 0.0f;
    if (pct > 0.005f)
    {
        rr_renderer_set_stroke(renderer, 0xff75dd34);
        rr_renderer_set_line_width(renderer, 18.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, start_x, 0);
        rr_renderer_line_to(renderer, start_x + total_len * pct, 0);
        rr_renderer_stroke(renderer);
    }

    // 3. Percentage text inside the green health bar
    char pct_buf[16];
    snprintf(pct_buf, sizeof pct_buf, "%.0f%%", pct * 100.0f);
    rr_renderer_set_text_baseline(renderer, 1); // Center
    rr_renderer_set_text_align(renderer, 1);    // Center
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, 13.0f);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_stroke_text(renderer, pct_buf, 0, 0);
    rr_renderer_fill_text(renderer, pct_buf, 0, 0);

    // 4. Rarity text below health bar
    char const *rarity_name =
        mob->rarity < rr_rarity_id_max ? RR_RARITY_NAMES[mob->rarity] : "Omega";
    uint32_t rarity_color =
        mob->rarity < rr_rarity_id_max ? RR_RARITY_COLORS[mob->rarity] : 0xff43e8d8;
    rr_renderer_set_text_baseline(renderer, 0); // Top
    rr_renderer_set_text_align(renderer, 1);    // Center
    rr_renderer_set_fill(renderer, rarity_color);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_set_text_size(renderer, 14.0f);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_stroke_text(renderer, rarity_name, 0, 14.0f);
    rr_renderer_fill_text(renderer, rarity_name, 0, 14.0f);

    rr_renderer_context_state_free(renderer, &state);
}

struct rr_ui_element *rr_ui_boss_bar_init(void)
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->should_show = boss_bar_should_show;
    this->animate = boss_bar_animate;
    this->on_render = boss_bar_on_render;
    this->width = 238.0f;
    this->height = 50.0f;
    return rr_ui_set_justify(this, 0, -1);
}
