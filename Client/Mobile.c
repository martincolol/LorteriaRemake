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

#include <Client/Mobile.h>

#include <math.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Socket.h>
#include <Shared/Utilities.h>
#include <Shared/pb.h>
#include <Client/Renderer/RenderWitchNPC.h>
#include <Client/Renderer/RenderForgeNPC.h>

static uint8_t joystick_press = 255;
static uint8_t attack_press = 255;
static uint8_t defend_press = 255;
static uint8_t speed_down_press = 255;
static uint8_t speed_up_press = 255;

static void draw_mobile_joystick(struct rr_game *this,
                                 struct proto_bug *encoder)
{
    struct rr_renderer *renderer = this->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 200 * renderer->scale,
                          renderer->height / 2);
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, 0x80000000);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, 0, 100);
    rr_renderer_fill(renderer);
    float cx = 200 * renderer->scale;
    float cy = renderer->height / 2;
    if (joystick_press != 255 &&
        this->input_data->touches[joystick_press].active)
    {
        struct rr_input_touch *touch =
            &this->input_data->touches[joystick_press];
        struct rr_vector delta = {touch->touch_x - cx, touch->touch_y - cy};
        if (rr_vector_magnitude_cmp(&delta, 100 * renderer->scale) == 1)
            rr_vector_set_magnitude(&delta, 100 * renderer->scale);
        rr_renderer_set_fill(renderer, 0x80ffffff);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, delta.x, delta.y, 15);
        rr_renderer_fill(renderer);
        proto_bug_write_float32(encoder, delta.x, "mouse x");
        proto_bug_write_float32(encoder, delta.y, "mouse y");
    }
    else
    {
        joystick_press = 255;
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1)
                continue;
            struct rr_input_touch *touch = &this->input_data->touches[i];
            float x = touch->touch_x;
            float y = touch->touch_y;
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <
                100 * 100 * renderer->scale * renderer->scale)
            {
                joystick_press = i;
                break;
            }
        }
        proto_bug_write_float32(encoder, 0, "mouse x");
        proto_bug_write_float32(encoder, 0, "mouse y");
    }
    rr_renderer_context_state_free(renderer, &state);
}

static uint8_t draw_mobile_attack_button(struct rr_game *this)
{
    struct rr_renderer *renderer = this->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, renderer->width - 250 * renderer->scale,
                          renderer->height / 2);
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, (attack_press != 255) ? 0xa0303030 : 0x80000000);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, 0, 100);
    rr_renderer_fill(renderer);

    // Chu 'A' dai dien cho Attack
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 55.0f);
    rr_renderer_set_line_width(renderer, 6.0f);
    rr_renderer_set_stroke(renderer, 0x90000000);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "A", 0, 0);
    rr_renderer_fill_text(renderer, "A", 0, 0);

    float cx = renderer->width - 250 * renderer->scale;
    float cy = renderer->height / 2;
    rr_renderer_context_state_free(renderer, &state);
    if (attack_press != 255 && this->input_data->touches[attack_press].active)
    {
        return 1;
    }
    else
    {
        attack_press = 255;
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1)
                continue;
            struct rr_input_touch *touch = &this->input_data->touches[i];
            float x = touch->touch_x;
            float y = touch->touch_y;
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <
                100 * 100 * renderer->scale * renderer->scale)
            {
                attack_press = i;
                break;
            }
        }
        if (attack_press != 255)
            return 1;

        if (this->input_data->mouse_buttons & 1)
        {
            float dx = this->input_data->mouse_x - cx;
            float dy = this->input_data->mouse_y - cy;
            if (dx * dx + dy * dy < 100 * 100 * renderer->scale * renderer->scale)
                return 1;
        }
        return 0;
    }
}

static uint8_t draw_mobile_defend_button(struct rr_game *this)
{
    struct rr_renderer *renderer = this->renderer;
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, renderer->width - 100 * renderer->scale,
                          renderer->height / 2 + 100 * renderer->scale);
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, (defend_press != 255) ? 0xa0303030 : 0x80000000);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, 0, 50);
    rr_renderer_fill(renderer);

    // Chu 'D' dai dien cho Defend
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 36.0f);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_set_stroke(renderer, 0x90000000);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_stroke_text(renderer, "D", 0, 0);
    rr_renderer_fill_text(renderer, "D", 0, 0);

    float cx = renderer->width - 100 * renderer->scale;
    float cy = renderer->height / 2 + 100 * renderer->scale;
    rr_renderer_context_state_free(renderer, &state);
    if (defend_press != 255 && this->input_data->touches[defend_press].active)
    {
        return 1;
    }
    else
    {
        defend_press = 255;
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1)
                continue;
            struct rr_input_touch *touch = &this->input_data->touches[i];
            float x = touch->touch_x;
            float y = touch->touch_y;
            if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <
                50 * 50 * renderer->scale * renderer->scale)
            {
                defend_press = i;
                break;
            }
        }
        if (defend_press != 255)
            return 1;

        if (this->input_data->mouse_buttons & 1)
        {
            float dx = this->input_data->mouse_x - cx;
            float dy = this->input_data->mouse_y - cy;
            if (dx * dx + dy * dy < 50 * 50 * renderer->scale * renderer->scale)
                return 1;
        }
        return 0;
    }
}

static void draw_mobile_speed_buttons(struct rr_game *this)
{
    struct rr_renderer *renderer = this->renderer;
    float scale = renderer->scale;
    float delta = this->lerp_delta;
    if (delta <= 0.0f || delta > 0.1f) delta = 0.04f;

    // Nut '-' (giam toc do petal, nhu phim Q): nam o duoi nut Attack
    float minus_cx = renderer->width - 250 * scale;
    float minus_cy = renderer->height / 2 + 155 * scale;
    float minus_r = 45.0f;

    // Nut '+' (tang toc do petal, nhu phim E): nam o duoi nut Defend
    float plus_cx = renderer->width - 100 * scale;
    float plus_cy = renderer->height / 2 + 185 * scale;
    float plus_r = 45.0f;

    bool minus_down_this_frame = false;
    bool minus_held = false;

    if (speed_down_press != 255)
    {
        if (this->input_data->touches[speed_down_press].active)
            minus_held = true;
        else
            speed_down_press = 255;
    }

    if (speed_down_press == 255)
    {
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1)
                continue;
            if (i == joystick_press || i == attack_press || i == defend_press || i == speed_up_press)
                continue;
            struct rr_input_touch *touch = &this->input_data->touches[i];
            float dx = touch->touch_x - minus_cx;
            float dy = touch->touch_y - minus_cy;
            if (dx * dx + dy * dy < minus_r * minus_r * scale * scale)
            {
                speed_down_press = i;
                minus_held = true;
                minus_down_this_frame = true;
                break;
            }
        }
    }

    if (!minus_held && (this->input_data->mouse_buttons & 1))
    {
        float dx = this->input_data->mouse_x - minus_cx;
        float dy = this->input_data->mouse_y - minus_cy;
        if (dx * dx + dy * dy < minus_r * minus_r * scale * scale)
        {
            minus_held = true;
            if (this->input_data->mouse_buttons_down_this_tick & 1)
                minus_down_this_frame = true;
        }
    }

    bool plus_down_this_frame = false;
    bool plus_held = false;

    if (speed_up_press != 255)
    {
        if (this->input_data->touches[speed_up_press].active)
            plus_held = true;
        else
            speed_up_press = 255;
    }

    if (speed_up_press == 255)
    {
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1)
                continue;
            if (i == joystick_press || i == attack_press || i == defend_press || i == speed_down_press)
                continue;
            struct rr_input_touch *touch = &this->input_data->touches[i];
            float dx = touch->touch_x - plus_cx;
            float dy = touch->touch_y - plus_cy;
            if (dx * dx + dy * dy < plus_r * plus_r * scale * scale)
            {
                speed_up_press = i;
                plus_held = true;
                plus_down_this_frame = true;
                break;
            }
        }
    }

    if (!plus_held && (this->input_data->mouse_buttons & 1))
    {
        float dx = this->input_data->mouse_x - plus_cx;
        float dy = this->input_data->mouse_y - plus_cy;
        if (dx * dx + dy * dy < plus_r * plus_r * scale * scale)
        {
            plus_held = true;
            if (this->input_data->mouse_buttons_down_this_tick & 1)
                plus_down_this_frame = true;
        }
    }

    bool is_part2 = (this->player_info && this->player_info->active_split_index == 1);
    float *target_speed = is_part2 ? &this->sub_petal_rotation_speed : &this->petal_rotation_speed;

    float prev_speed = *target_speed;
    if (minus_down_this_frame)
    {
        *target_speed = rr_fclamp(*target_speed - 0.1f, 0.15f, 1.0f);
        this->speed_widget_number_timer = 1.5f;
    }
    else if (minus_held)
    {
        *target_speed = rr_fclamp(*target_speed - 0.6f * delta, 0.15f, 1.0f);
        this->speed_widget_number_timer = 1.5f;
    }

    if (plus_down_this_frame)
    {
        *target_speed = rr_fclamp(*target_speed + 0.1f, 0.15f, 1.0f);
        this->speed_widget_number_timer = 1.5f;
    }
    else if (plus_held)
    {
        *target_speed = rr_fclamp(*target_speed + 0.6f * delta, 0.15f, 1.0f);
        this->speed_widget_number_timer = 1.5f;
    }

    if (fabsf(*target_speed - prev_speed) > 0.0001f)
    {
        rr_game_send_petal_speed(this, is_part2 ? 1 : 0, *target_speed);
    }

    // Render '-' button
    {
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, minus_cx, minus_cy);
        rr_renderer_scale(renderer, scale);
        rr_renderer_set_fill(renderer, minus_held ? 0xb0303030 : 0x80000000);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0, minus_r);
        rr_renderer_fill(renderer);

        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_text_size(renderer, 46.0f);
        rr_renderer_set_line_width(renderer, 5.0f);
        rr_renderer_set_stroke(renderer, 0x90000000);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_stroke_text(renderer, "-", 0, -2.0f);
        rr_renderer_fill_text(renderer, "-", 0, -2.0f);
        rr_renderer_context_state_free(renderer, &state);
    }

    // Render '+' button
    {
        struct rr_renderer_context_state state;
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, plus_cx, plus_cy);
        rr_renderer_scale(renderer, scale);
        rr_renderer_set_fill(renderer, plus_held ? 0xb0303030 : 0x80000000);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0, plus_r);
        rr_renderer_fill(renderer);

        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_text_size(renderer, 46.0f);
        rr_renderer_set_line_width(renderer, 5.0f);
        rr_renderer_set_stroke(renderer, 0x90000000);
        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_stroke_text(renderer, "+", 0, 0);
        rr_renderer_fill_text(renderer, "+", 0, 0);
        rr_renderer_context_state_free(renderer, &state);
    }
}

static void draw_mobile_witch_talk_button(struct rr_game *this)
{
    float dist = 9999.0f;
    if (!rr_witch_npc_is_near_player(this, &dist))
        return;
    if (this->witch_dialogue_open || this->witch_crafting_open)
        return;

    struct rr_renderer *renderer = this->renderer;
    float scale = renderer->scale > 0.05f ? renderer->scale : 1.0f;
    float cx = renderer->width - 100.0f * scale;
    float cy = renderer->height * 0.5f - 85.0f * scale;
    float r = 38.0f;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, cx, cy);
    rr_renderer_scale(renderer, scale);

    // Glowing Witch Purple Pill
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, 0, r);
    rr_renderer_set_fill(renderer, 0xee4a148c);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_set_stroke(renderer, 0xffffca28);
    rr_renderer_stroke(renderer);

    // Text: "💬 Talk"
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 15.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "💬 Talk", 0, 0);

    rr_renderer_context_state_free(renderer, &state);

    // Check Touch or Click
    uint8_t tapped = 0;
    if (this->input_data->mouse_buttons_up_this_tick & 1)
    {
        float dx = this->input_data->mouse_x - cx;
        float dy = this->input_data->mouse_y - cy;
        if (dx * dx + dy * dy <= r * r * scale * scale)
            tapped = 1;
    }
    if (!tapped)
    {
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1) continue;
            float dx = this->input_data->touches[i].touch_x - cx;
            float dy = this->input_data->touches[i].touch_y - cy;
            if (dx * dx + dy * dy <= r * r * scale * scale)
            {
                tapped = 1;
                break;
            }
        }
    }

    if (tapped)
    {
        this->witch_dialogue_open = 1;
        if (this->witch_dialogue_custom_msg[0] == 0)
        {
            snprintf(this->witch_dialogue_custom_msg, sizeof(this->witch_dialogue_custom_msg),
                     "Greetings, traveler! What mystic brew do you seek today?");
        }
    }
}

static void draw_mobile_forge_button(struct rr_game *this)
{
    float dist = 9999.0f;
    if (!rr_forge_npc_is_near_player(this, &dist))
        return;
    if (this->forge_panel_open)
        return;

    struct rr_renderer *renderer = this->renderer;
    float scale = renderer->scale > 0.05f ? renderer->scale : 1.0f;
    float cx = renderer->width - 100.0f * scale;
    float cy = renderer->height * 0.5f - 85.0f * scale;
    float r = 38.0f;

    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, cx, cy);
    rr_renderer_scale(renderer, scale);

    // Glowing Dark Iron Forge Button
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, 0, r);
    rr_renderer_set_fill(renderer, 0xee2c2c2c);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 3.0f);
    rr_renderer_set_stroke(renderer, 0xffffffff);
    rr_renderer_stroke(renderer);

    // Text: "Forge"
    rr_renderer_set_text_align(renderer, 1);
    rr_renderer_set_text_baseline(renderer, 1);
    rr_renderer_set_text_size(renderer, 15.0f);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_fill_text(renderer, "Forge", 0, 0);

    rr_renderer_context_state_free(renderer, &state);

    // Check Touch or Click
    uint8_t tapped = 0;
    if (this->input_data->mouse_buttons_up_this_tick & 1)
    {
        float dx = this->input_data->mouse_x - cx;
        float dy = this->input_data->mouse_y - cy;
        if (dx * dx + dy * dy <= r * r * scale * scale)
            tapped = 1;
    }
    if (!tapped)
    {
        for (uint8_t i = 0; i < 16; ++i)
        {
            if (this->input_data->touches[i].active != 1) continue;
            float dx = this->input_data->touches[i].touch_x - cx;
            float dy = this->input_data->touches[i].touch_y - cy;
            if (dx * dx + dy * dy <= r * r * scale * scale)
            {
                tapped = 1;
                break;
            }
        }
    }

    if (tapped)
    {
        this->forge_panel_open = 1;
    }
}

void rr_write_serverbound_packet_mobile(struct rr_game *this)
{
    struct proto_bug encoder;
    proto_bug_init(&encoder, RR_OUTGOING_PACKET);
    proto_bug_write_uint8(&encoder, this->socket.quick_verification, "qv");
    proto_bug_write_uint8(&encoder, rr_serverbound_input, "header");
    uint8_t is_attack = draw_mobile_attack_button(this);
    uint8_t is_defend = draw_mobile_defend_button(this);
    draw_mobile_speed_buttons(this);
    draw_mobile_witch_talk_button(this);
    draw_mobile_forge_button(this);

    uint8_t cur_split = (this->player_info && this->player_info->soul_splitter_active)
                            ? this->player_info->active_split_index
                            : 0;

    uint8_t dyn_input = (is_attack ? 1 : 0) | (is_defend ? 2 : 0);

    uint8_t input0 = 0;
    if (cur_split == 0)
        input0 |= dyn_input;
    if (!(input0 & 3))
    {
        input0 |= this->cache.hold_attack << 0;
        input0 |= this->cache.hold_defense << 1;
    }

    uint8_t input1 = 0;
    if (cur_split == 1)
        input1 |= dyn_input;
    if (!(input1 & 3))
    {
        input1 |= this->cache.sub_hold_attack << 0;
        input1 |= this->cache.sub_hold_defense << 1;
    }

    proto_bug_write_uint8(&encoder,
                          (1 << 6) | ((input0 & 3) << 4),
                          "movement kb flags");
    draw_mobile_joystick(this, &encoder);
    if (this->player_info && this->player_info->soul_splitter_active)
    {
        proto_bug_write_uint8(&encoder, input1 & 3, "sub input");
    }
    rr_websocket_send(&this->socket, encoder.current - encoder.start);
    return;
}
