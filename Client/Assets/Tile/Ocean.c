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

#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Renderer/RenderOceanWall.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// -------------------------------------------------------------
// TILE 1: Nền cát bùn đáy biển sâu & dòng trầm tích uốn lượn
// Kích thước chuẩn spritesheet: 256x256 (từ -128, -128 đến 128, 128)
// -------------------------------------------------------------
void rr_oc_tile_1_draw(struct rr_renderer *renderer)
{
    // Nền bùn cát đại dương sâu thẳm #0E3745
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_BASE);
    rr_renderer_fill_rect(renderer, -128.0f, -128.0f, 256.0f, 256.0f);

    // Dải rãnh vực thẳm sẫm uốn lượn #0A2934
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_TRENCH);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, -45.0f);
    rr_renderer_bezier_curve_to(renderer, -60.0f, -85.0f, 40.0f, -15.0f, 128.0f, -65.0f);
    rr_renderer_line_to(renderer, 128.0f, 15.0f);
    rr_renderer_bezier_curve_to(renderer, 40.0f, 65.0f, -60.0f, -5.0f, -128.0f, 35.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Dải cát biển phù sa sáng #144658
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_SILT);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, 40.0f);
    rr_renderer_bezier_curve_to(renderer, -50.0f, 10.0f, 30.0f, 75.0f, 128.0f, 25.0f);
    rr_renderer_line_to(renderer, 128.0f, 85.0f);
    rr_renderer_bezier_curve_to(renderer, 30.0f, 135.0f, -50.0f, 70.0f, -128.0f, 100.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Dòng hải lưu ngọc lam #1A566B
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_TURQUOISE);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, -110.0f);
    rr_renderer_bezier_curve_to(renderer, -40.0f, -125.0f, 50.0f, -90.0f, 128.0f, -105.0f);
    rr_renderer_line_to(renderer, 128.0f, -75.0f);
    rr_renderer_bezier_curve_to(renderer, 50.0f, -60.0f, -40.0f, -95.0f, -128.0f, -80.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Vệt nắng xuyên nước biển ngầm (Caustic wave)
    rr_renderer_set_stroke(renderer, 0x1838bdf8);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -115.0f, -20.0f);
    rr_renderer_bezier_curve_to(renderer, -35.0f, -65.0f, 45.0f, 15.0f, 115.0f, -30.0f);
    rr_renderer_stroke(renderer);
}

// -------------------------------------------------------------
// TILE 2: Nền cát biển với hóa thạch Cúc Đá (Ammonite) bán vùi
// -------------------------------------------------------------
void rr_oc_tile_2_draw(struct rr_renderer *renderer)
{
    // Nền bùn cát #0E3745
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_BASE);
    rr_renderer_fill_rect(renderer, -128.0f, -128.0f, 256.0f, 256.0f);

    // Dải trầm tích thoải #0A2934
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_TRENCH);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, -90.0f);
    rr_renderer_bezier_curve_to(renderer, -30.0f, -50.0f, 60.0f, -110.0f, 128.0f, -70.0f);
    rr_renderer_line_to(renderer, 128.0f, -20.0f);
    rr_renderer_bezier_curve_to(renderer, 60.0f, -60.0f, -30.0f, 0.0f, -128.0f, -40.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Dải cát phù sa #144658
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_SILT);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, 10.0f);
    rr_renderer_bezier_curve_to(renderer, -45.0f, 55.0f, 45.0f, -10.0f, 128.0f, 35.0f);
    rr_renderer_line_to(renderer, 128.0f, 85.0f);
    rr_renderer_bezier_curve_to(renderer, 45.0f, 40.0f, -45.0f, 105.0f, -128.0f, 60.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Vỏ cúc đá bán vùi ở tọa độ (-25, 15)
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_translate(renderer, -25.0f, 15.0f);
    rr_renderer_rotate(renderer, 0.65f);

    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Thân vỏ xà cừ ngà #BCCDCA, viền tone-sur-tone #768780
    rr_renderer_set_fill(renderer, 0xffbccdca);
    rr_renderer_set_stroke(renderer, 0xff768780);
    rr_renderer_set_line_width(renderer, 3.2f);

    rr_renderer_begin_path(renderer);
    const int STEPS = 20;
    const float radius = 28.0f;
    for (int i = 0; i <= STEPS; ++i)
    {
        float t = (float)i / (float)STEPS;
        float theta = t * 3.6f * (float)M_PI;
        float rad = radius * (0.2f + 0.8f * (t * t));
        float px = rad * cosf(theta);
        float py = rad * sinf(theta);
        if (i == 0) rr_renderer_move_to(renderer, px, py);
        else rr_renderer_line_to(renderer, px, py);
    }
    rr_renderer_stroke(renderer);
    rr_renderer_fill(renderer);

    // Rãnh ngăn buồng khí
    rr_renderer_set_stroke(renderer, 0xff768780);
    rr_renderer_set_line_width(renderer, 2.0f);
    for (int s = 1; s <= 7; ++s)
    {
        float t = (float)s / 8.0f;
        float theta = t * 3.6f * (float)M_PI;
        float r_inner = radius * (0.2f + 0.65f * (t * t));
        float r_outer = radius * (0.26f + 0.78f * (t * t));
        rr_renderer_begin_path(renderer);
        rr_renderer_move_to(renderer, r_inner * cosf(theta), r_inner * sinf(theta));
        rr_renderer_line_to(renderer, r_outer * cosf(theta + 0.35f), r_outer * sinf(theta + 0.35f));
        rr_renderer_stroke(renderer);
    }

    rr_renderer_context_state_free(renderer, &st);
}

// -------------------------------------------------------------
// TILE 3: Nền cát biển với đá cuội bazan & Sao biển đuôi rắn
// -------------------------------------------------------------
void rr_oc_tile_3_draw(struct rr_renderer *renderer)
{
    // Nền bùn cát #0E3745
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_BASE);
    rr_renderer_fill_rect(renderer, -128.0f, -128.0f, 256.0f, 256.0f);

    // Dải rãnh vực thẳm #0A2934
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_TRENCH);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, -30.0f);
    rr_renderer_bezier_curve_to(renderer, -55.0f, -75.0f, 35.0f, 15.0f, 128.0f, -25.0f);
    rr_renderer_line_to(renderer, 128.0f, 35.0f);
    rr_renderer_bezier_curve_to(renderer, 35.0f, 75.0f, -55.0f, -15.0f, -128.0f, 25.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // Dải hải lưu ngọc lam #1A566B
    rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_TURQUOISE);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -128.0f, 70.0f);
    rr_renderer_bezier_curve_to(renderer, -35.0f, 40.0f, 55.0f, 95.0f, 128.0f, 65.0f);
    rr_renderer_line_to(renderer, 128.0f, 115.0f);
    rr_renderer_bezier_curve_to(renderer, 55.0f, 145.0f, -35.0f, 90.0f, -128.0f, 120.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_fill(renderer);

    // 1. Tảng đá bazan đáy biển ngập nước ở (40, -45)
    {
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(renderer, &st);
        rr_renderer_translate(renderer, 40.0f, -45.0f);
        rr_renderer_rotate(renderer, 0.45f);

        rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_PEBBLE_FILL);
        rr_renderer_set_stroke(renderer, COLOR_OCEAN_BG_PEBBLE_BORDER);
        rr_renderer_set_line_width(renderer, 3.2f);
        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_set_line_join(renderer, 1);

        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0, 16.0f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        // Vệt phản xạ nước trên đá
        rr_renderer_set_stroke(renderer, 0xff1c4454);
        rr_renderer_set_line_width(renderer, 2.0f);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, -4.0f, -4.0f, 7.0f);
        rr_renderer_stroke(renderer);

        rr_renderer_context_state_free(renderer, &st);
    }

    // 2. Sao biển đuôi rắn tiền sử ở (-35, 45)
    {
        struct rr_renderer_context_state st;
        rr_renderer_context_state_init(renderer, &st);
        rr_renderer_translate(renderer, -35.0f, 45.0f);
        rr_renderer_rotate(renderer, 0.85f);

        rr_renderer_set_line_cap(renderer, 1);
        rr_renderer_set_line_join(renderer, 1);

        // 5 cánh sao biển uốn lượn: ruột #C8644E, viền #883824
        rr_renderer_set_stroke(renderer, COLOR_OCEAN_BG_STAR_BORDER);
        rr_renderer_set_line_width(renderer, 3.8f);
        for (int i = 0; i < 5; ++i)
        {
            float a = (float)i * (2.0f * (float)M_PI / 5.0f);
            float ax = cosf(a) * 22.0f;
            float ay = sinf(a) * 22.0f;
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0, 0);
            rr_renderer_quadratic_curve_to(renderer, ax * 0.5f + cosf(a + 0.6f) * 5.0f,
                                           ay * 0.5f + sinf(a + 0.6f) * 5.0f,
                                           ax, ay);
            rr_renderer_stroke(renderer);
        }

        rr_renderer_set_stroke(renderer, COLOR_OCEAN_BG_STAR_FILL);
        rr_renderer_set_line_width(renderer, 2.0f);
        for (int i = 0; i < 5; ++i)
        {
            float a = (float)i * (2.0f * (float)M_PI / 5.0f);
            float ax = cosf(a) * 22.0f;
            float ay = sinf(a) * 22.0f;
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, 0, 0);
            rr_renderer_quadratic_curve_to(renderer, ax * 0.5f + cosf(a + 0.6f) * 5.0f,
                                           ay * 0.5f + sinf(a + 0.6f) * 5.0f,
                                           ax, ay);
            rr_renderer_stroke(renderer);
        }

        // Đĩa tâm tròn
        rr_renderer_set_fill(renderer, COLOR_OCEAN_BG_STAR_FILL);
        rr_renderer_set_stroke(renderer, COLOR_OCEAN_BG_STAR_BORDER);
        rr_renderer_set_line_width(renderer, 2.8f);
        rr_renderer_begin_path(renderer);
        rr_renderer_arc(renderer, 0, 0, 6.5f);
        rr_renderer_fill(renderer);
        rr_renderer_stroke(renderer);

        rr_renderer_context_state_free(renderer, &st);
    }
}