#include <Client/Ui/InGame/QuestTracker.h>
#include <Client/Ui/Engine.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Renderer/RenderWitchNPC.h>
#include <Client/InputData.h>
#include <Shared/Component/PlayerInfo.h>
#include <Shared/StaticData.h>
#include <Client/Storage.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static uint8_t s_tracker_minimized = 0;

static const char *s_potion_names[7] = {
    "", "Swiftness", "Strength", "Quick Petal", "Vitality", "Fortune", "Iron Skin"
};

static const char *s_rarity_labels[7] = {
    "Common", "Unusual", "Rare", "Epic", "Legendary", "Mythic", "Ultra"
};

// Quest target definitions per potion
struct rr_potion_quest_def
{
    uint8_t potion_id;
    uint8_t mob1_id;
    uint8_t mob2_id;
    const char *mob1_name;
    const char *mob2_name;
};

static const struct rr_potion_quest_def s_potion_quests[7] = {
    {0, 0, 0, "", ""},
    {RR_POTION_SWIFTNESS,   rr_mob_id_ornithomimus,       rr_mob_id_dakotaraptor, "Ornithomimus", "Dakotaraptor"},
    {RR_POTION_STRENGTH,    rr_mob_id_trex,               rr_mob_id_quetzalcoatlus, "T-Rex", "Quetzalcoatlus"},
    {RR_POTION_QUICK_PETAL, rr_mob_id_pachycephalosaurus, rr_mob_id_fern, "Pachycephalosaurus", "Fern"},
    {RR_POTION_VITALITY,    rr_mob_id_cactus,             rr_mob_id_fern, "Cactus", "Fern"},
    {RR_POTION_FORTUNE,     rr_mob_id_meteor,             rr_mob_id_edmontosaurus, "Meteor", "Edmontosaurus"},
    {RR_POTION_SHIELD,      rr_mob_id_cactus,             rr_mob_id_baby_ant, "Cactus", "Baby Ant"}
};

static uint8_t quest_tracker_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    (void)game;
    // Nhiệm vụ đã được xóa bỏ theo yêu cầu người dùng
    return 0;
}

static void quest_tracker_animate(struct rr_ui_element *this, struct rr_game *game)
{
    if (!game->renderer)
        return;

    // Dev accounts bypass quests completely
    if (game->is_dev)
    {
        if (game->potion_quest.active_quest_id > 0)
        {
            memset(&game->potion_quest, 0, sizeof(game->potion_quest));
        }
        return;
    }

    float scale = game->renderer->scale;
    if (scale <= 0.05f) scale = 1.0f;

    if (s_tracker_minimized)
    {
        this->width = 160.0f;
        this->height = 28.0f;
    }
    else
    {
        this->width = 230.0f;
        this->height = 92.0f;
    }

    this->abs_width = this->width * scale;
    this->abs_height = this->height * scale;

    // Anchor at left edge, cleanly below the player level & health bar (user requested red box)
    this->abs_x = (16.0f + this->width * 0.5f) * scale;
    this->abs_y = (175.0f + this->height * 0.5f) * scale;

    // Update quest progress from mob kills in real-time
    if (game->potion_quest.active_quest_id > 0 &&
        game->potion_quest.mob1_id > 0 && game->potion_quest.mob2_id > 0)
    {
        uint8_t q_rarity = game->potion_quest.target_rarity;
        if (q_rarity >= rr_rarity_id_max) q_rarity = 0;

        uint8_t m1 = game->potion_quest.mob1_id - 1;
        uint8_t m2 = game->potion_quest.mob2_id - 1;
        uint32_t current_mob1 = (m1 < rr_mob_id_max) ? game->cache.mob_kills[m1][q_rarity] : 0;
        uint32_t current_mob2 = (m2 < rr_mob_id_max) ? game->cache.mob_kills[m2][q_rarity] : 0;

        if (current_mob1 >= game->potion_quest.base_mob1_kills)
            game->potion_quest.mob1_kills =
                (uint16_t)(current_mob1 - game->potion_quest.base_mob1_kills);
        else
            game->potion_quest.mob1_kills = 0;

        if (current_mob2 >= game->potion_quest.base_mob2_kills)
            game->potion_quest.mob2_kills =
                (uint16_t)(current_mob2 - game->potion_quest.base_mob2_kills);
        else
            game->potion_quest.mob2_kills = 0;

        // Ensure requirements match 3 + rarity formula
        uint16_t req = 3 + q_rarity;
        if (game->potion_quest.mob1_req != req) game->potion_quest.mob1_req = req;
        if (game->potion_quest.mob2_req != req) game->potion_quest.mob2_req = req;

        // Accurate completion check: only complete when BOTH objectives are fully satisfied!
        if (game->potion_quest.mob1_kills >= game->potion_quest.mob1_req &&
            game->potion_quest.mob2_kills >= game->potion_quest.mob2_req)
        {
            game->potion_quest.completed = 1;
        }
        else
        {
            game->potion_quest.completed = 0;
        }

        // Backward compatibility sync
        game->potion_quest.kill_count_dakotaraptor = game->potion_quest.mob1_kills;
        game->potion_quest.kill_req_dakotaraptor = game->potion_quest.mob1_req;
        game->potion_quest.kill_count_ornithomimus = game->potion_quest.mob2_kills;
        game->potion_quest.kill_req_ornithomimus = game->potion_quest.mob2_req;
    }
}

static void quest_tracker_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_renderer *r = game->renderer;
    float scale = r->scale > 0.05f ? r->scale : 1.0f;
    float half_w = this->width * 0.5f;
    float half_h = this->height * 0.5f;

    if (game->potion_quest.active_quest_id > 0)
    {
        uint8_t pid = game->potion_quest.target_potion_id;
        if (pid < 1 || pid > 6) pid = 1;
        uint8_t q_rarity = game->potion_quest.target_rarity;
        if (q_rarity >= 7) q_rarity = 0;

        const char *pname = s_potion_names[pid];
        const char *rname = s_rarity_labels[q_rarity];

        const char *m1_name = "Target 1";
        const char *m2_name = "Target 2";
        if (pid >= 1 && pid <= 6)
        {
            m1_name = s_potion_quests[pid].mob1_name;
            m2_name = s_potion_quests[pid].mob2_name;
        }

        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(r, &state);
        rr_renderer_translate(r, this->abs_x, this->abs_y);
        rr_renderer_scale(r, scale);

        if (s_tracker_minimized)
        {
            // Minimized Pill Mode
            rr_renderer_begin_path(r);
            rr_renderer_round_rect(r, -half_w, -half_h, this->width, this->height, 14.0f);
            rr_renderer_set_fill(r, 0xee160e22);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 2.0f);
            rr_renderer_set_stroke(r, 0xffffca28);
            rr_renderer_stroke(r);

            rr_renderer_set_text_align(r, 0);
            rr_renderer_set_text_baseline(r, 1);
            rr_renderer_set_text_size(r, 11.0f);
            rr_renderer_set_fill(r, 0xffffca28);

            uint8_t done_count = (game->potion_quest.mob1_kills >= game->potion_quest.mob1_req) +
                                 (game->potion_quest.mob2_kills >= game->potion_quest.mob2_req);
            char min_buf[48];
            snprintf(min_buf, sizeof(min_buf), "🎃 Quest: %u/2  [+]", done_count);
            rr_renderer_fill_text(r, min_buf, -half_w + 12.0f, 0);
        }
        else
        {
            // Glassmorphic background
            rr_renderer_begin_path(r);
            rr_renderer_round_rect(r, -half_w, -half_h, this->width, this->height, 8.0f);
            rr_renderer_set_fill(r, 0xee160e22);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 2.0f);
            rr_renderer_set_stroke(r, 0xff7b3fe4); // Mystic Purple Border
            rr_renderer_stroke(r);

            // Header bar
            rr_renderer_begin_path(r);
            rr_renderer_round_rect(r, -half_w + 3, -half_h + 3, this->width - 6, 24.0f, 6.0f);
            rr_renderer_set_fill(r, 0xff25173d);
            rr_renderer_fill(r);

            // Quest Title
            rr_renderer_set_text_align(r, 0);    // Left
            rr_renderer_set_text_baseline(r, 1); // Middle
            rr_renderer_set_text_size(r, 11.5f);
            rr_renderer_set_fill(r, 0xffffca28); // Amber Gold
            char title_buf[64];
            snprintf(title_buf, sizeof(title_buf), "[QUEST] %s %s", rname, pname);
            rr_renderer_fill_text(r, title_buf, -half_w + 8.0f, -half_h + 15.0f);

            // Minimize [-] button
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, half_w - 32.0f, -half_h + 15.0f, 8.5f);
            rr_renderer_set_fill(r, 0xff4a3568);
            rr_renderer_fill(r);
            rr_renderer_set_text_align(r, 1);
            rr_renderer_set_text_size(r, 11.0f);
            rr_renderer_set_fill(r, 0xffffffff);
            rr_renderer_fill_text(r, "–", half_w - 32.0f, -half_h + 14.5f);

            // Abandon [X] button
            rr_renderer_begin_path(r);
            rr_renderer_arc(r, half_w - 12.0f, -half_h + 15.0f, 8.5f);
            rr_renderer_set_fill(r, 0xffd32f2f);
            rr_renderer_fill(r);
            rr_renderer_set_text_align(r, 1);
            rr_renderer_set_text_size(r, 10.0f);
            rr_renderer_set_fill(r, 0xffffffff);
            rr_renderer_fill_text(r, "X", half_w - 12.0f, -half_h + 15.0f);

            // Objective 1
            char obj1_buf[64];
            uint16_t c1 = game->potion_quest.mob1_kills;
            uint16_t r1 = game->potion_quest.mob1_req;
            if (c1 > r1) c1 = r1;
            snprintf(obj1_buf, sizeof(obj1_buf), "• Slay %s (%s): %u / %u", m1_name, rname, c1, r1);
            rr_renderer_set_text_align(r, 0);
            rr_renderer_set_text_size(r, 10.5f);
            rr_renderer_set_fill(r, (c1 >= r1) ? 0xff81c784 : 0xffffffff);
            rr_renderer_fill_text(r, obj1_buf, -half_w + 10.0f, -half_h + 42.0f);

            // Objective 2
            char obj2_buf[64];
            uint16_t c2 = game->potion_quest.mob2_kills;
            uint16_t r2 = game->potion_quest.mob2_req;
            if (c2 > r2) c2 = r2;
            snprintf(obj2_buf, sizeof(obj2_buf), "• Slay %s (%s): %u / %u", m2_name, rname, c2, r2);
            rr_renderer_set_fill(r, (c2 >= r2) ? 0xff81c784 : 0xffffffff);
            rr_renderer_fill_text(r, obj2_buf, -half_w + 10.0f, -half_h + 60.0f);

            // If completed: ready to claim prompt
            if (game->potion_quest.completed)
            {
                float pulse = 0.75f + 0.25f * sinf(game->daily_streak.local_timer * 4.0f);
                rr_renderer_set_text_size(r, 10.5f);
                rr_renderer_set_fill(r, 0xff66bb6a);
                rr_renderer_fill_text(r, "✨ Completed! Talk to Sky to Claim!", -half_w + 10.0f, -half_h + 78.0f);
            }
        }

        rr_renderer_context_state_free(r, &state);
    }

    // Confirmation Modal for Abandoning Quest
    if (game->witch_abandon_confirm_open)
    {
        float scr_w = (float)r->width / scale;
        float scr_h = (float)r->height / scale;
        float modal_w = fminf(380.0f, scr_w - 24.0f);
        float modal_h = 160.0f;
        float center_x = (float)r->width * 0.5f;
        float center_y = (float)r->height * 0.5f;

        // Dark dim backdrop
        struct rr_renderer_context_state bg_st;
        rr_renderer_context_state_init(r, &bg_st);
        rr_renderer_set_fill(r, 0x88000000);
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, 0, 0, (float)r->width, (float)r->height);
        rr_renderer_fill(r);
        rr_renderer_context_state_free(r, &bg_st);

        struct rr_renderer_context_state conf_st;
        rr_renderer_context_state_init(r, &conf_st);
        rr_renderer_translate(r, center_x, center_y);
        rr_renderer_scale(r, scale);

        // Modal Frame
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -modal_w * 0.5f, -modal_h * 0.5f, modal_w, modal_h, 12.0f);
        rr_renderer_set_fill(r, 0xf51c102a);
        rr_renderer_fill(r);
        rr_renderer_set_line_width(r, 2.5f);
        rr_renderer_set_stroke(r, 0xffd32f2f);
        rr_renderer_stroke(r);

        // Title
        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_baseline(r, 1);
        rr_renderer_set_text_size(r, 15.0f);
        rr_renderer_set_fill(r, 0xffff5252);
        rr_renderer_fill_text(r, "Abandon Quest?", 0, -modal_h * 0.5f + 28.0f);

        // Body message
        rr_renderer_set_text_size(r, 11.5f);
        rr_renderer_set_fill(r, 0xffe0e0e0);
        rr_renderer_fill_text(r, "Are you sure you want to abandon this quest?", 0, -modal_h * 0.5f + 56.0f);
        rr_renderer_set_text_size(r, 10.5f);
        rr_renderer_set_fill(r, 0xffaaaaaa);
        rr_renderer_fill_text(r, "All current hunting progress will be reset.", 0, -modal_h * 0.5f + 74.0f);

        // Buttons
        float b_w = fminf(110.0f, modal_w * 0.38f);
        float b_h = 36.0f;
        float b_y = modal_h * 0.5f - 40.0f;

        // [Abandon] Button
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, -b_w - 12.0f, b_y, b_w, b_h, 6.0f);
        rr_renderer_set_fill(r, 0xffd32f2f);
        rr_renderer_fill(r);
        rr_renderer_set_text_size(r, 12.5f);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill_text(r, "Abandon", -12.0f - b_w * 0.5f, b_y + b_h * 0.5f);

        // [Cancel] Button
        rr_renderer_begin_path(r);
        rr_renderer_round_rect(r, 12.0f, b_y, b_w, b_h, 6.0f);
        rr_renderer_set_fill(r, 0xff424242);
        rr_renderer_fill(r);
        rr_renderer_set_fill(r, 0xffffffff);
        rr_renderer_fill_text(r, "Cancel", 12.0f + b_w * 0.5f, b_y + b_h * 0.5f);

        rr_renderer_context_state_free(r, &conf_st);
    }
}

static void quest_tracker_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    if (!(game->input_data->mouse_buttons_up_this_tick & 1))
        return;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;
    float scale = game->renderer ? game->renderer->scale : 1.0f;
    if (scale <= 0.05f) scale = 1.0f;

    // 1. If abandon confirm dialog is open:
    if (game->witch_abandon_confirm_open)
    {
        float center_x = (float)game->renderer->width * 0.5f;
        float center_y = (float)game->renderer->height * 0.5f;
        float rel_x = (mouse_x - center_x) / scale;
        float rel_y = (mouse_y - center_y) / scale;

        float scr_w = (float)game->renderer->width / scale;
        float modal_w = fminf(380.0f, scr_w - 24.0f);
        float modal_h = 160.0f;
        float b_w = fminf(110.0f, modal_w * 0.38f);
        float b_h = 36.0f;
        float b_y = modal_h * 0.5f - 40.0f;

        // Check [Abandon] button click
        if (rel_x >= -b_w - 12.0f && rel_x <= -12.0f &&
            rel_y >= b_y && rel_y <= b_y + b_h)
        {
            memset(&game->potion_quest, 0, sizeof(game->potion_quest));
            game->witch_abandon_confirm_open = 0;
            rr_storage_save_potions(game);
            return;
        }

        // Check [Cancel] button click
        if (rel_x >= 12.0f && rel_x <= 12.0f + b_w &&
            rel_y >= b_y && rel_y <= b_y + b_h)
        {
            game->witch_abandon_confirm_open = 0;
            return;
        }

        // Click outside closes dialog
        if (fabsf(rel_x) > modal_w * 0.5f || fabsf(rel_y) > modal_h * 0.5f)
        {
            game->witch_abandon_confirm_open = 0;
            return;
        }

        return;
    }

    // 2. If tracker is shown:
    if (game->potion_quest.active_quest_id > 0)
    {
        float half_w = this->width * 0.5f;
        float half_h = this->height * 0.5f;
        float rel_x = (mouse_x - this->abs_x) / scale;
        float rel_y = (mouse_y - this->abs_y) / scale;

        if (s_tracker_minimized)
        {
            // Tap minimized pill to expand
            if (fabsf(rel_x) <= half_w && fabsf(rel_y) <= half_h)
            {
                s_tracker_minimized = 0;
                return;
            }
        }
        else
        {
            // Check [X] abandon button
            float close_x = half_w - 12.0f;
            float close_y = -half_h + 15.0f;
            float dx = rel_x - close_x;
            float dy = rel_y - close_y;
            if (dx * dx + dy * dy <= 16.0f * 16.0f)
            {
                game->witch_abandon_confirm_open = 1;
                return;
            }

            // Check [–] minimize button
            float min_x = half_w - 32.0f;
            float min_y = -half_h + 15.0f;
            float mdx = rel_x - min_x;
            float mdy = rel_y - min_y;
            if (mdx * mdx + mdy * mdy <= 16.0f * 16.0f)
            {
                s_tracker_minimized = 1;
                return;
            }
        }
    }
}

static void quest_tracker_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!quest_tracker_should_show(this, game))
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }
    quest_tracker_animate(this, game);
    rr_ui_element_check_if_focused(this, game);
}

struct rr_ui_element *rr_ui_quest_tracker_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->width = 230.0f;
    this->height = 92.0f;
    this->should_show = quest_tracker_should_show;
    this->animate = quest_tracker_animate;
    this->on_render = quest_tracker_on_render;
    this->on_event = quest_tracker_on_event;
    this->poll_events = quest_tracker_poll_events;
    return this;
}
