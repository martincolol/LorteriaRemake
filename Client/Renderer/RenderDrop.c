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

#include <Client/Renderer/ComponentRender.h>

#include <math.h>
#include <stdio.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>

void rr_component_drop_render(EntityIdx entity, struct rr_game *game,
                              struct rr_simulation *simulation)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_drop *drop = rr_simulation_get_drop(simulation, entity);
    if (physical->deletion_type == 2)
    {
        struct rr_component_player_info *player_info = game->player_info;
        rr_renderer_translate(renderer,
                              (player_info->lerp_camera_x - physical->lerp_x) *
                                  physical->deletion_animation,
                              (player_info->lerp_camera_y - physical->lerp_y) *
                                  physical->deletion_animation);
    }

    // 1. Ti le xoay tu 1 den 10 do (on dinh theo tung entity)
    float tilt_deg = 1.0f + ((float)((entity * 37) % 91) / 10.0f); // 1.0 den 10.0 do
    float tilt_rad = tilt_deg * (M_PI / 180.0f);
    rr_renderer_rotate(renderer, tilt_rad);

    // 2. Scale theo ban kinh va animation nhat / xoa
    rr_renderer_scale(renderer, 1.0f - physical->deletion_animation);
    rr_renderer_scale(renderer, physical->lerp_radius * 0.04f);

    // 3. Phong to thu nho lai 10%
    float pulse = 1.0f + sinf(physical->animation_timer * 0.08f) * 0.10f;
    rr_renderer_scale(renderer, pulse);

    // 4. Layer den mo to hon petal 5% o duoi cung (khong lam mo petal vi nam o lop duoi)
    // The petal co vien ngoai la 63x63 (nua rong 31.5f). To hon 5% la 66.15f (nua rong 33.075f)
    rr_renderer_set_fill(renderer, 0x59000000); // Den mo ~35% opacity
    rr_renderer_round_rect(renderer, -33.075f, -33.075f, 66.15f, 66.15f, 1.323f);
    rr_renderer_fill(renderer);

    // 5. Ve the petal (background mau rarity va icon kem ten petal)
    struct rr_renderer_context_state st_card;
    rr_renderer_context_state_init(renderer, &st_card);
    rr_renderer_draw_background(renderer, drop->rarity, 1);
    rr_renderer_draw_petal_with_name(renderer, drop->id, drop->rarity);
    rr_renderer_context_state_free(renderer, &st_card);

    // 6. Neu duoc stack (count > 1), hien "x2", "x3", ... o goc tren ben phai
    if (drop->count > 1)
    {
        char buf[16];
        snprintf(buf, sizeof buf, "x%u", drop->count);
        struct rr_renderer_context_state st_badge;
        rr_renderer_context_state_init(renderer, &st_badge);

        // Dat o goc tren ben phai the petal (x = 21.0f, y = -21.0f)
        rr_renderer_translate(renderer, 21.0f, -21.0f);
        // Nghieng nhe theo goc cheo cua the petal
        rr_renderer_rotate(renderer, -12.0f * (M_PI / 180.0f));

        rr_renderer_set_fill(renderer, 0xffffffff);
        rr_renderer_set_stroke(renderer, 0xff000000);
        rr_renderer_set_text_align(renderer, 1);
        rr_renderer_set_text_baseline(renderer, 1);
        rr_renderer_set_text_size(renderer, 16.0f);
        rr_renderer_set_line_width(renderer, 3.0f);
        rr_renderer_stroke_text(renderer, buf, 0, 0);
        rr_renderer_fill_text(renderer, buf, 0, 0);

        rr_renderer_context_state_free(renderer, &st_badge);
    }
}