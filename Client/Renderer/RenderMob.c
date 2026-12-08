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

#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Shared/StaticData.h>

#include <Client/Assets/RenderFunctions.h>

void rr_component_mob_render(EntityIdx entity, struct rr_game *game,
                             struct rr_simulation *simulation)
{
    struct rr_renderer *renderer = game->renderer;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, entity);
    struct rr_component_mob *mob = rr_simulation_get_mob(simulation, entity);
    struct rr_component_relations *player_relations =
        rr_simulation_get_relations(simulation, game->player_info->flower_id);
    uint8_t is_hell =
        player_relations->team >= rr_simulation_team_id_hell;
    uint8_t is_friendly =
        mob->player_spawned &&
        game->player_info != NULL &&
        game->player_info->flower_id != RR_NULL_ENTITY &&
        is_same_team(player_relations->team,
                      rr_simulation_get_relations(simulation, entity)->team);
    if (is_hell && is_friendly)
        rr_renderer_add_color_filter(renderer, 0xff8B1312, 0.65f);
    else if ((mob->id == rr_mob_id_trex || mob->id == rr_mob_id_meteor ||
               mob->id == rr_mob_id_beetle_mummy ||
               mob->id == rr_mob_id_beetle_king ||
               mob->id == rr_mob_id_elasmosaurus ||
               mob->id == rr_mob_id_diplodocus ||
               mob->id == rr_mob_id_pumpkin ||
               mob->id == rr_mob_id_dodo ||
               mob->id == rr_mob_id_mosasaurus ||
               mob->id == rr_mob_id_tarbosaurus ||
               mob->id == rr_mob_id_gravestone ||
               mob->id == rr_mob_id_ghost ||
               mob->id == rr_mob_id_fossil ||
               mob->id == rr_mob_id_jack ||
               mob->id == rr_mob_id_pumpkin_candy_bucket ||
               mob->id == rr_mob_id_halloween_bat ||
               mob->id == rr_mob_id_halloween_spider ||
               mob->id == rr_mob_id_spinosaurus ||
               mob->id == rr_mob_id_velociraptor ||
               (mob->id >= rr_mob_id_ice_dragon && mob->id <= rr_mob_id_rainbow_dragon)) &&
              is_friendly)
        rr_renderer_add_color_filter(renderer, 0xffffff63, 0.3);
    renderer->mob_player_spawned = mob->player_spawned;
    uint8_t has_arena = rr_simulation_has_arena(simulation, entity);
    float damage_animation = 0.0f;
    if (!has_arena && !game->cache.hide_damage)
    {
        struct rr_component_health *health =
            rr_simulation_get_health(simulation, entity);
        damage_animation = health->damage_animation;
        rr_renderer_add_color_filter(renderer, 0xffff0000,
                                     0.25 * damage_animation);
    }
    float alpha = 1.0f - physical->deletion_animation;
    if (mob->id == rr_mob_id_ghost)
        alpha *= 0.80f;
    rr_renderer_set_global_alpha(renderer, alpha);
    // [SỬA LỖI] scorpion: đuôi dài nên animation chết phóng to (mặc định
    // 0.5 = 1.5x) làm đuôi "tự phồng to" rất rõ khi trúng đòn chí mạng (lúc
    // đó đang sáng flash đỏ nên người chơi thấy như "bị đánh thì đuôi to").
    // Đã hạ xuống 0.1 vẫn còn thấy nên bỏ hẳn: scorpion chết chỉ fade, không
    // phóng. Các mob khác giữ nguyên hành vi gốc.
    float const deletion_grow =
        (mob->id == rr_mob_id_scorpion) ? 0.0f : 0.5f;
    rr_renderer_scale(renderer, 1 + physical->deletion_animation * deletion_grow);
    if (mob->id != rr_mob_id_ghost && mob->id != rr_mob_id_jack)
        rr_renderer_rotate(renderer, physical->lerp_angle);
    float render_scale = RR_MOB_RARITY_SCALING[mob->rarity].radius;
    if (mob->rarity >= rr_rarity_id_ancient &&
        !(mob->id == rr_mob_id_worker_ant || mob->id == rr_mob_id_worker_fire_ant ||
          mob->id == rr_mob_id_soldier_ant || mob->id == rr_mob_id_soldier_fire_ant ||
          mob->id == rr_mob_id_baby_ant || mob->id == rr_mob_id_baby_fire_ant ||
          mob->id == rr_mob_id_queen_ant || mob->id == rr_mob_id_queen_fire_ant ||
          mob->id == rr_mob_id_ant_egg || mob->id == rr_mob_id_ant_fire_egg ||
          mob->id == rr_mob_id_ant_hole || mob->id == rr_mob_id_ant_fire_hole))
        render_scale *= 1.25f;
    if (mob->id != rr_mob_id_cactus && mob->id != rr_mob_id_rock &&
        mob->id != rr_mob_id_boulder)
        // cac mob nay ve live theo physical->radius (da gom rarity scale) nen
        // KHONG nhan render_scale nua, khong thi rarity bi nhan doi lam render
        // to hon hitbox (vd exotic: 2x)
        rr_renderer_scale(renderer, render_scale);
    if (mob->id == rr_mob_id_meteor && mob->rarity >= rr_rarity_id_max &&
        !game->cache.hide_particles)
    {
        struct rr_simulation_animation *particle =
            rr_particle_alloc(&game->default_particle_manager,
                              rr_animation_type_default);
        if (particle != NULL)
        {
            float angle =
                rr_vector_theta(&physical->lerp_velocity) + M_PI - 0.5 +
                rr_frand();
            float dist = rr_frand() * 50;
            rr_vector_from_polar(&particle->velocity,
                                 (rr_frand() * 5 + 5) *
                                     RR_MOB_RARITY_SCALING[mob->rarity].radius,
                                 angle);
            particle->friction = 0.9;
            particle->x = physical->lerp_x + cosf(angle) * dist;
            particle->y = physical->lerp_y + sinf(angle) * dist;
            particle->size = (4 + rr_frand() * 2) *
                             RR_MOB_RARITY_SCALING[mob->rarity].radius;
            particle->opacity = 0.8;
            particle->disappearance = 6;
            particle->color = 0xffab3423;
        }
    }
    if (mob->id != rr_mob_id_elasmosaurus && mob->id != rr_mob_id_diplodocus &&
        mob->id != rr_mob_id_pumpkin && mob->id != rr_mob_id_dodo &&
        mob->id != rr_mob_id_mosasaurus && mob->id != rr_mob_id_tarbosaurus &&
        mob->id != rr_mob_id_trex && mob->id != rr_mob_id_gravestone &&
        mob->id != rr_mob_id_ghost && mob->id != rr_mob_id_jack &&
        mob->id != rr_mob_id_pumpkin_candy_bucket &&
        mob->id != rr_mob_id_halloween_bat &&
        mob->id != rr_mob_id_halloween_spider &&
        mob->id != rr_mob_id_spinosaurus &&
        mob->id != rr_mob_id_velociraptor &&
        (mob->id < rr_mob_id_ice_dragon || mob->id > rr_mob_id_rainbow_dragon) &&
        physical->animation_timer > 2 * M_PI)
        physical->animation_timer = fmod(physical->animation_timer, 2 * M_PI);
    physical->animation =
        rr_lerp(physical->animation, sinf(physical->animation_timer),
                30 * game->lerp_delta);

    uint8_t use_cache = (has_arena || damage_animation < 0.1) &&
                         !(is_hell && is_friendly);
    if (mob->id == rr_mob_id_cactus || mob->id == rr_mob_id_rock ||
        mob->id == rr_mob_id_boulder ||
        (mob->id >= rr_mob_id_ice_dragon && mob->id <= rr_mob_id_rainbow_dragon))
        use_cache = 0;
    if (mob->player_spawned &&
        (mob->id == rr_mob_id_worker_ant || mob->id == rr_mob_id_worker_fire_ant ||
         mob->id == rr_mob_id_soldier_ant || mob->id == rr_mob_id_soldier_fire_ant ||
         mob->id == rr_mob_id_baby_ant || mob->id == rr_mob_id_baby_fire_ant ||
         mob->id == rr_mob_id_queen_ant || mob->id == rr_mob_id_queen_fire_ant))
        // vẽ live để áp màu summon riêng (ant thường/fire ant)
        use_cache = 0;
    if (mob->id == rr_mob_id_scorpion ||
        mob->id == rr_mob_id_beetle_mummy ||
        mob->id == rr_mob_id_beetle_king ||
        mob->id == rr_mob_id_trex ||
        mob->id == rr_mob_id_elasmosaurus ||
        mob->id == rr_mob_id_diplodocus ||
        mob->id == rr_mob_id_pumpkin ||
        mob->id == rr_mob_id_dodo ||
        mob->id == rr_mob_id_mosasaurus ||
        mob->id == rr_mob_id_tarbosaurus ||
        mob->id == rr_mob_id_gravestone ||
        mob->id == rr_mob_id_ghost ||
        mob->id == rr_mob_id_fossil ||
        mob->id == rr_mob_id_jack ||
        mob->id == rr_mob_id_pumpkin_candy_bucket ||
        mob->id == rr_mob_id_halloween_bat ||
        mob->id == rr_mob_id_halloween_spider ||
        mob->id == rr_mob_id_spinosaurus ||
        mob->id == rr_mob_id_velociraptor)
        // Luôn vẽ từ cache, KHÔNG chuyển sang vẽ live khi bị đánh (hit-flash)
        // tránh tụt FPS và lỗi phình to/lệch kích thước (chuẩn MobRender skill)
        use_cache = !(is_hell && is_friendly);
    uint8_t is_centi_body =
        !rr_simulation_has_centipede(simulation, entity) ||
        !rr_simulation_get_centipede(simulation, entity)->is_head;
    rr_renderer_draw_mob(renderer, mob->id, physical->animation_timer,
                         physical->turning_animation - physical->lerp_angle,
                         use_cache | (is_friendly << 1) |
                             (is_centi_body << 2),
                         physical->radius, mob->sting_state, mob->sting_sway,
                         ((uint32_t)entity * 2654435761u));
}