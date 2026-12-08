#include <Client/Ui/InGame/ForgePanel.h>
#include <Client/Ui/Engine.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Renderer/RenderForgeNPC.h>
#include <Client/InputData.h>
#include <Client/Storage.h>
#include <Client/Assets/RenderFunctions.h>
#include <Shared/Bitset.h>
#include <Shared/StaticData.h>
#include <Shared/pb.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define FORGE_BASE_WIDTH 500.0f
#define FORGE_BASE_HEIGHT 440.0f
#define FORGE_CARDS_PER_ROW 8
#define FORGE_CARDS_PER_PAGE 16

static float s_forge_open_progress = 0.0f;
static float s_forge_slide_down = 0.0f;
static int s_forge_page = 0;

static uint8_t forge_panel_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (!game)
        return 0;
    return game->forge_panel_open || (s_forge_slide_down > 0.01f);
}

static void forge_panel_animate(struct rr_ui_element *this, struct rr_game *game)
{
    static uint8_t s_prev_open = 0;
    if (game->forge_panel_open && !s_prev_open)
    {
        s_forge_open_progress = 0.0f;
        s_forge_slide_down = 0.0f;
    }
    s_prev_open = game->forge_panel_open;

    float dist = 9999.0f;
    uint8_t near_npc = rr_forge_npc_is_near_player(game, &dist);

    if (game->forge_panel_open)
    {
        // Smooth slide-up transition from bottom to exact screen center
        s_forge_open_progress += (1.0f - s_forge_open_progress) * 0.22f;
        if (1.0f - s_forge_open_progress < 0.005f)
            s_forge_open_progress = 1.0f;

        if (rr_bitset_get_bit(game->input_data->keys_pressed_this_tick, 27)) // Escape
        {
            game->forge_panel_open = 0;
            s_forge_open_progress = 0.0f;
            s_forge_slide_down = 0.0f;
        }
        else if (!near_npc && s_forge_open_progress > 0.6f && dist > RR_FORGE_INTERACT_RADIUS + 60.0f)
        {
            // Auto close if player walked far away
            game->forge_panel_open = 0;
            s_forge_open_progress = 0.0f;
            s_forge_slide_down = 0.0f;
        }
    }
    else
    {
        s_forge_open_progress = 0.0f;
    }

    // Crafting slide-down transition
    if (game->forge_anim.active)
    {
        s_forge_slide_down += (1.0f - s_forge_slide_down) * 0.22f;
        if (1.0f - s_forge_slide_down < 0.005f)
            s_forge_slide_down = 1.0f;
    }
    else
    {
        s_forge_slide_down += (0.0f - s_forge_slide_down) * 0.20f;
        if (s_forge_slide_down < 0.005f)
            s_forge_slide_down = 0.0f;
    }

    if (game->renderer)
    {
        float scale = game->renderer->scale > 0.05f ? game->renderer->scale : 1.0f;
        float scr_w = (float)game->renderer->width / scale;
        float scr_h = (float)game->renderer->height / scale;

        float base_w = FORGE_BASE_WIDTH;
        float base_h = FORGE_BASE_HEIGHT;
        // Responsive scaling: adjusts smoothly to fit any screen size including mobile
        float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
        if (ui_scale < 0.35f) ui_scale = 0.35f;

        this->width = base_w;
        this->height = base_h;
        this->abs_width = base_w * scale * ui_scale;
        this->abs_height = base_h * scale * ui_scale;
        this->abs_x = (float)game->renderer->width * 0.5f;
        this->abs_y = (float)game->renderer->height * 0.5f;
    }
}

// Helper: collect all petals available for Forge
static int get_available_forge_petals(struct rr_game *game, uint8_t *out_petals, int max_out)
{
    int count = 0;
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
    {
        // Must own at least 1 Hyper petal, and must NOT have reached the 2 Omega limit for this petal
        if (game->inventory[id][rr_rarity_id_hyper] >= 1 && game->forge_crafted_count[id] < 2)
        {
            if (count < max_out)
            {
                out_petals[count++] = id;
            }
        }
    }
    return count;
}

static void forge_panel_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    if (!forge_panel_should_show(this, game))
        return;

    struct rr_renderer *r = game->renderer;
    float scale = r->scale > 0.05f ? r->scale : 1.0f;
    float scr_w = (float)r->width / scale;
    float scr_h = (float)r->height / scale;

    float base_w = FORGE_BASE_WIDTH;
    float base_h = FORGE_BASE_HEIGHT;
    float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
    if (ui_scale < 0.35f) ui_scale = 0.35f;

    float half_w = base_w * 0.5f;
    float half_h = base_h * 0.5f;

    // 1. Fullscreen Dim Backdrop with fade-in
    float bg_alpha_factor = s_forge_open_progress;
    if (bg_alpha_factor < 0.0f) bg_alpha_factor = 0.0f;
    if (bg_alpha_factor > 1.0f) bg_alpha_factor = 1.0f;
    uint32_t bg_alpha = (uint32_t)(0x85 * bg_alpha_factor);

    struct rr_renderer_context_state bg_st;
    rr_renderer_context_state_init(r, &bg_st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_set_fill(r, (bg_alpha << 24) | 0x0a0a0a);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, 0, 0, (float)r->width, (float)r->height);
    rr_renderer_fill(r);
    rr_renderer_context_state_free(r, &bg_st);

    // 2. Slide-up from bottom + Slide-down on craft
    float slide_up_offset = (1.0f - s_forge_open_progress) * ((float)r->height * 0.65f + 120.0f);
    float craft_down_offset = s_forge_slide_down * ((float)r->height * 0.75f + 360.0f);
    float center_x = (float)r->width * 0.5f;
    float center_y = (float)r->height * 0.5f + slide_up_offset + craft_down_offset;

    float eff_scale = scale * ui_scale;

    struct rr_renderer_context_state panel_st;
    rr_renderer_context_state_init(r, &panel_st);
    rr_renderer_set_transform(r, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(r, center_x, center_y);
    rr_renderer_scale(r, eff_scale);

    // 3. Khung Panel chính: VUÔNG VỨC 100% KO BO GÓC (Matching Image 1)
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, -half_w, -half_h, base_w, base_h);
    rr_renderer_set_fill(r, 0xfa383838);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 3.2f);
    rr_renderer_set_stroke(r, 0xff202020);
    rr_renderer_stroke(r);

    // 4. Tiêu đề "Forge"
    rr_renderer_set_text_align(r, 1);    // Center
    rr_renderer_set_text_baseline(r, 1); // Middle
    rr_renderer_set_text_size(r, 22.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill_text(r, "Forge", 0, -half_h + 30.0f);

    // 5. Nút đóng [X] màu đỏ ở góc trên bên phải: VUÔNG VỨC KO BO GÓC
    float close_size = 26.0f;
    float close_x = half_w - close_size * 0.5f - 14.0f;
    float close_y = -half_h + 30.0f;

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, close_x - close_size * 0.5f, close_y - close_size * 0.5f,
                     close_size, close_size);
    rr_renderer_set_fill(r, 0xffd34b4b);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.0f);
    rr_renderer_set_stroke(r, 0xff2b1b1b);
    rr_renderer_stroke(r);

    rr_renderer_set_text_size(r, 15.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill_text(r, "x", close_x, close_y - 1.0f);

    // Thu thập danh sách Petal có thể rèn
    uint8_t avail_petals[rr_petal_id_max];
    int avail_count = get_available_forge_petals(game, avail_petals, rr_petal_id_max);

    // Tự động chọn petal hợp lệ nếu chưa chọn hoặc petal hiện tại không còn khả dụng
    if (game->forge_selected_petal_id == 0 && avail_count > 0)
    {
        game->forge_selected_petal_id = avail_petals[0];
    }
    else if (game->forge_selected_petal_id > 0)
    {
        uint8_t found = 0;
        for (int i = 0; i < avail_count; ++i)
        {
            if (avail_petals[i] == game->forge_selected_petal_id)
            {
                found = 1;
                break;
            }
        }
        if (!found && avail_count > 0)
        {
            game->forge_selected_petal_id = avail_petals[0];
        }
    }

    uint8_t cur_petal = game->forge_selected_petal_id;
    if (cur_petal == 0 && avail_count > 0)
        cur_petal = avail_petals[0];
    if (cur_petal == 0)
        cur_petal = rr_petal_id_basic;

    uint32_t hyper_owned = (cur_petal > 0) ? game->inventory[cur_petal][rr_rarity_id_hyper] : 0;
    uint8_t crafted_times = (cur_petal > 0) ? game->forge_crafted_count[cur_petal] : 0;
    uint8_t can_craft = (cur_petal > 0 && hyper_owned >= 5 && crafted_times < 2);

    // 6. Khu vực giữa: Ô Preview lớn và nút "Forge" (Kích thước & render chuẩn ko bo góc)
    float preview_cx = -50.0f;
    float preview_cy = -115.0f;

    struct rr_renderer_context_state prev_st;
    rr_renderer_context_state_init(r, &prev_st);
    rr_renderer_translate(r, preview_cx, preview_cy);

    if (cur_petal > 0)
    {
        // Khung nền Omega chuẩn Panel Craft (Vuông vức, ko bo góc)
        rr_renderer_draw_background(r, rr_rarity_id_omega, 1);
        // Vẽ Petal với kích thước chuẩn Panel Craft
        rr_renderer_draw_petal_with_name(r, cur_petal, rr_rarity_id_omega);
    }
    else
    {
        rr_renderer_draw_background(r, rr_rarity_id_max + 1, 1);
    }
    rr_renderer_context_state_free(r, &prev_st);

    // Nút "Forge" bên phải ô Preview: VUÔNG VỨC KO BO GÓC
    float btn_w = 96.0f;
    float btn_h = 36.0f;
    float btn_x = 75.0f;
    float btn_y = preview_cy;

    rr_renderer_begin_path(r);
    rr_renderer_rect(r, btn_x - btn_w * 0.5f, btn_y - btn_h * 0.5f, btn_w, btn_h);
    rr_renderer_set_fill(r, can_craft ? 0xff5c5c5c : 0xff3a3a3a);
    rr_renderer_fill(r);
    rr_renderer_set_line_width(r, 2.2f);
    rr_renderer_set_stroke(r, can_craft ? 0xff888888 : 0xff262626);
    rr_renderer_stroke(r);

    rr_renderer_set_text_align(r, 1);
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_size(r, 15.0f);
    rr_renderer_set_fill(r, can_craft ? 0xffffffff : 0xff777777);
    rr_renderer_fill_text(r, "Forge", btn_x, btn_y);

    // 7. Đoạn text quy tắc rèn (5 Hyper -> 1 Omega, giới hạn 2)
    float desc_y = -50.0f;
    rr_renderer_set_text_size(r, 12.0f);
    rr_renderer_set_fill(r, 0xffffffff);
    rr_renderer_fill_text(r, "Unique petals are forged by tempering 5 Hyper petals into 1 Omega petal.", 0, desc_y);

    rr_renderer_set_text_size(r, 11.5f);
    rr_renderer_set_fill(r, 0xffdcdcdc);
    rr_renderer_fill_text(r, "Each adventurer can only forge up to 2 Omega petals of each type.", 0, desc_y + 18.0f);

    if (cur_petal > 0)
    {
        char status_msg[128];
        if (crafted_times >= 2)
        {
            snprintf(status_msg, sizeof(status_msg), "Maximum limit reached for %s (2/2 Omega forged)!",
                     RR_PETAL_NAMES[cur_petal]);
            rr_renderer_set_fill(r, 0xffff5252);
        }
        else if (hyper_owned < 5)
        {
            snprintf(status_msg, sizeof(status_msg), "Need 5 %s Hyper petals (You have %u/5).",
                     RR_PETAL_NAMES[cur_petal], hyper_owned);
            rr_renderer_set_fill(r, 0xffffb74d);
        }
        else
        {
            snprintf(status_msg, sizeof(status_msg), "Ready! 5 Hyper %s petals will be forged into 1 Omega (%u/2).",
                     RR_PETAL_NAMES[cur_petal], crafted_times);
            rr_renderer_set_fill(r, 0xff76ff03);
        }
        rr_renderer_set_text_size(r, 11.5f);
        rr_renderer_fill_text(r, status_msg, 0, desc_y + 36.0f);
    }
    else
    {
        rr_renderer_set_fill(r, 0xffaaaaaa);
        rr_renderer_set_text_size(r, 11.5f);
        rr_renderer_fill_text(r, "No Hyper petals in bag. Defeat high-tier mobs to obtain Hyper petals!", 0, desc_y + 36.0f);
    }

    // 8. Danh sách thẻ Petal bên dưới với Phân trang (Pagination) chuẩn Image 1
    float grid_start_y = 12.0f;
    float card_w = 48.0f;
    float card_h = 52.0f;
    float card_gap_x = 8.0f;
    float card_gap_y = 8.0f;
    int cards_per_row = FORGE_CARDS_PER_ROW;
    int cards_per_page = FORGE_CARDS_PER_PAGE;

    int total_pages = (avail_count + cards_per_page - 1) / cards_per_page;
    if (total_pages < 1) total_pages = 1;
    if (s_forge_page >= total_pages) s_forge_page = total_pages - 1;
    if (s_forge_page < 0) s_forge_page = 0;

    if (avail_count > 0)
    {
        int start_idx = s_forge_page * cards_per_page;
        int end_idx = start_idx + cards_per_page;
        if (end_idx > avail_count) end_idx = avail_count;
        int page_items = end_idx - start_idx;

        for (int i = start_idx; i < end_idx; ++i)
        {
            uint8_t pid = avail_petals[i];
            int rel_i = i - start_idx;
            int row = rel_i / cards_per_row;
            int col = rel_i % cards_per_row;

            int items_in_this_row = (page_items - row * cards_per_row > cards_per_row)
                                        ? cards_per_row
                                        : (page_items - row * cards_per_row);
            float row_w = (float)items_in_this_row * card_w + (float)(items_in_this_row - 1) * card_gap_x;
            float card_x = -row_w * 0.5f + (float)col * (card_w + card_gap_x) + card_w * 0.5f;
            float card_y = grid_start_y + (float)row * (card_h + card_gap_y) + card_h * 0.5f;

            uint8_t is_sel = (pid == cur_petal);
            uint32_t count = game->inventory[pid][rr_rarity_id_hyper];

            // Khung thẻ: VUÔNG VỨC 100% KO BO GÓC (Khung xám chuẩn Image 1)
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, card_x - card_w * 0.5f, card_y - card_h * 0.5f,
                             card_w, card_h);
            rr_renderer_set_fill(r, is_sel ? 0xff545454 : 0xff3c3c3c);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, is_sel ? 2.5f : 1.3f);
            rr_renderer_set_stroke(r, is_sel ? 0xffffffff : 0xff242424);
            rr_renderer_stroke(r);

            // Petal Icon & Name hiển thị chuẩn
            struct rr_renderer_context_state c_pet;
            rr_renderer_context_state_init(r, &c_pet);
            rr_renderer_translate(r, card_x, card_y - 2.0f);
            rr_renderer_scale(r, 42.0f / 60.0f);
            rr_renderer_draw_petal_with_name(r, pid, rr_rarity_id_hyper);
            rr_renderer_context_state_free(r, &c_pet);

            // Viền selection trắng vuông vức nổi bật nếu được chọn
            if (is_sel)
            {
                rr_renderer_begin_path(r);
                rr_renderer_rect(r, card_x - card_w * 0.5f - 1.0f, card_y - card_h * 0.5f - 1.0f,
                                 card_w + 2.0f, card_h + 2.0f);
                rr_renderer_set_line_width(r, 2.0f);
                rr_renderer_set_stroke(r, 0xffffffff);
                rr_renderer_stroke(r);
            }

            // Tỉ lệ sở hữu ở góc trên phải: X/5 (hoặc 2/2 nếu đã max)
            char count_str[16];
            uint8_t card_crafted = game->forge_crafted_count[pid];
            if (card_crafted >= 2)
                snprintf(count_str, sizeof(count_str), "MAX");
            else
                snprintf(count_str, sizeof(count_str), "%u/5", count);

            rr_renderer_set_text_align(r, 2); // Right
            rr_renderer_set_text_baseline(r, 1);
            rr_renderer_set_text_size(r, 9.5f);
            rr_renderer_set_fill(r, (card_crafted >= 2) ? 0xffff5252 : ((count >= 5) ? 0xff76ff03 : 0xffffffff));
            rr_renderer_fill_text(r, count_str, card_x + card_w * 0.5f - 3.0f, card_y - card_h * 0.5f + 8.0f);
        }

        // 9. Nút phân trang ở dưới cùng nếu có nhiều hơn 1 trang: [<] Page X / Y [>]
        if (total_pages > 1)
        {
            float nav_y = grid_start_y + 2.0f * (card_h + card_gap_y) + 16.0f;
            float nav_btn_w = 32.0f;
            float nav_btn_h = 24.0f;

            // Nút Prev [<]
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, -70.0f - nav_btn_w * 0.5f, nav_y - nav_btn_h * 0.5f, nav_btn_w, nav_btn_h);
            rr_renderer_set_fill(r, (s_forge_page > 0) ? 0xff4c4c4c : 0xff2c2c2c);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 1.2f);
            rr_renderer_set_stroke(r, 0xff202020);
            rr_renderer_stroke(r);

            rr_renderer_set_text_align(r, 1);
            rr_renderer_set_text_baseline(r, 1);
            rr_renderer_set_text_size(r, 13.0f);
            rr_renderer_set_fill(r, (s_forge_page > 0) ? 0xffffffff : 0xff666666);
            rr_renderer_fill_text(r, "<", -70.0f, nav_y);

            // Text "Page X / Y"
            char page_buf[32];
            snprintf(page_buf, sizeof(page_buf), "Page %d / %d", s_forge_page + 1, total_pages);
            rr_renderer_set_fill(r, 0xffffffff);
            rr_renderer_fill_text(r, page_buf, 0, nav_y);

            // Nút Next [>]
            rr_renderer_begin_path(r);
            rr_renderer_rect(r, 70.0f - nav_btn_w * 0.5f, nav_y - nav_btn_h * 0.5f, nav_btn_w, nav_btn_h);
            rr_renderer_set_fill(r, (s_forge_page < total_pages - 1) ? 0xff4c4c4c : 0xff2c2c2c);
            rr_renderer_fill(r);
            rr_renderer_set_line_width(r, 1.2f);
            rr_renderer_set_stroke(r, 0xff202020);
            rr_renderer_stroke(r);

            rr_renderer_set_fill(r, (s_forge_page < total_pages - 1) ? 0xffffffff : 0xff666666);
            rr_renderer_fill_text(r, ">", 70.0f, nav_y);
        }
    }
    else
    {
        // Thông báo không có Hyper petal nào
        rr_renderer_set_text_align(r, 1);
        rr_renderer_set_text_baseline(r, 1);
        rr_renderer_set_text_size(r, 13.0f);
        rr_renderer_set_fill(r, 0xff888888);
        rr_renderer_fill_text(r, "All available Omega petals of your current Hyper inventory are forged,", 0, grid_start_y + 40.0f);
        rr_renderer_fill_text(r, "or you don't have any Hyper petals yet.", 0, grid_start_y + 60.0f);
    }

    rr_renderer_context_state_free(r, &panel_st);
}

static void forge_panel_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    (void)this;
    if (!game || !game->forge_panel_open || s_forge_open_progress < 0.2f)
        return;

    // Chỉ nhận sự kiện click chuột trái
    if (!(game->input_data->mouse_buttons_up_this_tick & 1))
        return;

    float mouse_x = game->input_data->mouse_x;
    float mouse_y = game->input_data->mouse_y;

    struct rr_renderer *r = game->renderer;
    if (!r) return;

    float scale = r->scale > 0.05f ? r->scale : 1.0f;
    float scr_w = (float)r->width / scale;
    float scr_h = (float)r->height / scale;

    float base_w = FORGE_BASE_WIDTH;
    float base_h = FORGE_BASE_HEIGHT;
    float ui_scale = fminf(1.0f, fminf((scr_w - 20.0f) / base_w, (scr_h - 20.0f) / base_h));
    if (ui_scale < 0.35f) ui_scale = 0.35f;

    float slide_up_offset = (1.0f - s_forge_open_progress) * ((float)r->height * 0.65f + 120.0f);
    float craft_down_offset = s_forge_slide_down * ((float)r->height * 0.75f + 360.0f);
    float center_x = (float)r->width * 0.5f;
    float center_y = (float)r->height * 0.5f + slide_up_offset + craft_down_offset;
    float eff_scale = scale * ui_scale;

    float rel_x = (mouse_x - center_x) / eff_scale;
    float rel_y = (mouse_y - center_y) / eff_scale;

    float half_w = base_w * 0.5f;
    float half_h = base_h * 0.5f;

    // Click ra ngoài panel -> Đóng
    if (fabsf(rel_x) > half_w || fabsf(rel_y) > half_h)
    {
        if (s_forge_open_progress > 0.85f)
        {
            game->forge_panel_open = 0;
            return;
        }
        return;
    }

    // Click nút [X] đóng
    float close_size = 26.0f;
    float close_x = half_w - close_size * 0.5f - 14.0f;
    float close_y = -half_h + 30.0f;
    if (fabsf(rel_x - close_x) <= close_size * 0.75f &&
        fabsf(rel_y - close_y) <= close_size * 0.75f)
    {
        game->forge_panel_open = 0;
        return;
    }

    // Click nút "Forge"
    float btn_w = 96.0f;
    float btn_h = 36.0f;
    float btn_x = 75.0f;
    float btn_y = -115.0f;

    uint8_t cur_petal = game->forge_selected_petal_id;
    uint32_t hyper_owned = (cur_petal > 0) ? game->inventory[cur_petal][rr_rarity_id_hyper] : 0;
    uint8_t crafted_times = (cur_petal > 0) ? game->forge_crafted_count[cur_petal] : 0;
    uint8_t can_craft = (cur_petal > 0 && hyper_owned >= 5 && crafted_times < 2);

    if (fabsf(rel_x - btn_x) <= btn_w * 0.5f &&
        fabsf(rel_y - btn_y) <= btn_h * 0.5f)
    {
        if (can_craft)
        {
            // Gửi gói tin rèn lên Server
            struct proto_bug encoder;
            proto_bug_init(&encoder, RR_OUTGOING_PACKET);
            proto_bug_write_uint8(&encoder, game->socket.quick_verification, "qv");
            proto_bug_write_uint8(&encoder, rr_serverbound_forge_petal, "header");
            proto_bug_write_uint8(&encoder, cur_petal, "petal id");
            rr_websocket_send(&game->socket, encoder.current - encoder.start);

            // Cập nhật kho đồ Client ngay lập tức
            game->inventory[cur_petal][rr_rarity_id_hyper] -= 5;
            game->inventory[cur_petal][rr_rarity_id_omega] += 1;
            game->forge_crafted_count[cur_petal]++;

            // Lưu dữ liệu local
            rr_storage_save_forge(game);
            rr_game_cache_data(game);

            // Kích hoạt animation thế giới 3 giây trên bàn đe
            game->forge_anim.active = 1;
            game->forge_anim.start_time = game->daily_streak.local_timer;
            game->forge_anim.duration = 3.0f;
            game->forge_anim.petal_id = cur_petal;

            // Đóng panel: trượt xuống mượt mà
            game->forge_panel_open = 0;
            return;
        }
    }

    // Click chọn các thẻ Petal bên dưới hoặc chuyển trang
    uint8_t avail_petals[rr_petal_id_max];
    int avail_count = get_available_forge_petals(game, avail_petals, rr_petal_id_max);
    int total_pages = (avail_count + FORGE_CARDS_PER_PAGE - 1) / FORGE_CARDS_PER_PAGE;
    if (total_pages < 1) total_pages = 1;

    float grid_start_y = 12.0f;
    float card_w = 48.0f;
    float card_h = 52.0f;
    float card_gap_x = 8.0f;
    float card_gap_y = 8.0f;
    int cards_per_row = FORGE_CARDS_PER_ROW;
    int cards_per_page = FORGE_CARDS_PER_PAGE;

    // Kiểm tra click nút chuyển trang
    if (total_pages > 1)
    {
        float nav_y = grid_start_y + 2.0f * (card_h + card_gap_y) + 16.0f;
        float nav_btn_w = 32.0f;
        float nav_btn_h = 24.0f;

        // Click Prev [<]
        if (fabsf(rel_x - (-70.0f)) <= nav_btn_w * 0.5f &&
            fabsf(rel_y - nav_y) <= nav_btn_h * 0.5f)
        {
            if (s_forge_page > 0)
                s_forge_page--;
            return;
        }

        // Click Next [>]
        if (fabsf(rel_x - 70.0f) <= nav_btn_w * 0.5f &&
            fabsf(rel_y - nav_y) <= nav_btn_h * 0.5f)
        {
            if (s_forge_page < total_pages - 1)
                s_forge_page++;
            return;
        }
    }

    int start_idx = s_forge_page * cards_per_page;
    int end_idx = start_idx + cards_per_page;
    if (end_idx > avail_count) end_idx = avail_count;
    int page_items = end_idx - start_idx;

    for (int i = start_idx; i < end_idx; ++i)
    {
        int rel_i = i - start_idx;
        int row = rel_i / cards_per_row;
        int col = rel_i % cards_per_row;

        int items_in_this_row = (page_items - row * cards_per_row > cards_per_row)
                                    ? cards_per_row
                                    : (page_items - row * cards_per_row);
        float row_w = (float)items_in_this_row * card_w + (float)(items_in_this_row - 1) * card_gap_x;
        float card_x = -row_w * 0.5f + (float)col * (card_w + card_gap_x) + card_w * 0.5f;
        float card_y = grid_start_y + (float)row * (card_h + card_gap_y) + card_h * 0.5f;

        if (fabsf(rel_x - card_x) <= card_w * 0.5f &&
            fabsf(rel_y - card_y) <= card_h * 0.5f)
        {
            game->forge_selected_petal_id = avail_petals[i];
            return;
        }
    }
}

static void forge_panel_poll_events(struct rr_ui_element *this, struct rr_game *game)
{
    if (!forge_panel_should_show(this, game))
    {
        if (game->focused == this)
            game->focused = NULL;
        return;
    }

    game->focused = this;
    if (game->input_data->mouse_buttons_down_this_tick & 1)
        game->pressed = this;

    forge_panel_animate(this, game);

    // Mouse wheel scroll to change page
    if (fabsf(game->input_data->scroll_delta) > 0.001f)
    {
        uint8_t avail_petals[rr_petal_id_max];
        int avail_count = get_available_forge_petals(game, avail_petals, rr_petal_id_max);
        int total_pages = (avail_count + FORGE_CARDS_PER_PAGE - 1) / FORGE_CARDS_PER_PAGE;
        if (total_pages < 1) total_pages = 1;

        if (game->input_data->scroll_delta > 0.0f)
        {
            if (s_forge_page > 0) s_forge_page--;
        }
        else
        {
            if (s_forge_page < total_pages - 1) s_forge_page++;
        }
    }
}

struct rr_ui_element *rr_ui_forge_panel_init(struct rr_game *game)
{
    (void)game;
    struct rr_ui_element *this = rr_ui_element_init();
    this->width = FORGE_BASE_WIDTH;
    this->height = FORGE_BASE_HEIGHT;
    this->should_show = forge_panel_should_show;
    this->animate = forge_panel_animate;
    this->on_render = forge_panel_on_render;
    this->on_event = forge_panel_on_event;
    this->poll_events = forge_panel_poll_events;
    return this;
}
