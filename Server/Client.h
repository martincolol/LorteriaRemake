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

#pragma once

#include <stdint.h>

#include <Shared/Bitset.h>
#include <Shared/Rivet.h>
#include <Shared/StaticData.h>

#define dev_cheat_enabled(simulation, entity, cheat_name)                      \
    (rr_simulation_has_player_info(simulation,                                 \
        rr_simulation_get_relations(simulation, entity)->root_owner) &&        \
        rr_simulation_get_player_info(simulation,                              \
            rr_simulation_get_relations(simulation, entity)->root_owner)       \
                ->client->dev_cheats.cheat_name)

struct rr_binary_encoder;

struct rr_server_client_message
{
    struct rr_server_client_message *next;
    uint64_t len;
    uint8_t *packet;
};

struct rr_server_client_dev_cheats
{
    uint8_t invisible : 1;
    uint8_t invulnerable : 1;
    uint8_t no_aggro : 1;
    uint8_t no_wall_collision : 1;
    uint8_t no_collision : 1;
    uint8_t no_grid_influence : 1;
    float speed_percent;
    float fov_percent;
};

struct rr_server_client
{
    struct rr_rivet_account rivet_account;
    uint64_t clientbound_encryption_key;
    uint64_t serverbound_encryption_key;
    uint64_t requested_verification;
    uint8_t quick_verification;
    uint16_t nonce;
    uint64_t message_length;
    struct rr_server *server;
    struct lws *socket_handle;
    struct rr_server_client_message *message_root;
    struct rr_server_client_message *message_at;
    struct rr_component_player_info *player_info;
    struct rr_server_client_dev_cheats dev_cheats;
    double experience;
    float player_accel_x;
    float player_accel_y;
    char ip_address[100];
    char afk_challenge[7];
    // FIX: flag cho phep login (da xac thuc qua Discord)
    uint8_t logged_in : 1;

    uint32_t inventory[rr_petal_id_max][rr_rarity_id_max];
    uint32_t craft_fails[rr_petal_id_max][rr_rarity_id_max];
    uint8_t forge_crafted_count[rr_petal_id_max];
    uint32_t mob_gallery[rr_mob_id_max][rr_rarity_id_max];
    uint32_t record_wave[rr_biome_id_max];
    uint32_t ticks_to_next_squad_action;
    uint32_t ticks_to_next_kick_vote;
    uint32_t ticks_to_next_summon;
    uint32_t disconnected_ticks;
    uint32_t afk_ticks;
    uint32_t play_seconds;      // tong so giay da choi (dong bo tu MasterServer)
    uint32_t account_created_at; // timestamp tao account (tu MasterServer)
    uint8_t play_tick_acc;       // dem tick -> du 25 tick thi +1 giay
    uint8_t joined_squad_before[RR_BITSET_ROUND(RR_SQUAD_COUNT)];
    char blocked_clients[RR_MAX_CLIENT_COUNT][37];
    uint8_t squad_pos;
    uint8_t squad;
    uint8_t simulation_index;
    uint8_t checkpoint;
    uint8_t received_first_packet : 1;
    uint8_t verified : 1;
    uint8_t dev : 1;
    uint8_t no_loot : 1;
    uint8_t gifted : 1;
    // Bitmask (luu xuong database duoi dang uint8):
    // bit 0 = code cu AllDataComeBackBut (da xoa, chi con gia tri lich su)
    // bit 1 = code HalloweenLorteria2026
    uint8_t code_redeemed : 8;
    uint8_t in_squad : 1;
    uint8_t pending_kick : 1;
    uint8_t in_use : 1;
    uint8_t pending_quick_join : 1;
    uint8_t disconnected : 1;
    // FIX: danh dau slot nay da bi rut state 1 lan (qua 1 lan takeover)
    // roi, khong cho cuop lai lan 2. Tach rieng khoi player_info == NULL
    // vi player_info == NULL cung xay ra khi client dang o sanh (da tao/
    // join squad nhung chua ready) -> truoc day bi nham la "da drained"
    // nen khong cuop lai duoc in_squad/squad/squad_pos -> tao ra 2 slot
    uint8_t taken_over : 1;
    float rotation_speed_mult;
    uint8_t rotation_speed_mult_set : 1;
    float sub_rotation_speed_mult;
    uint8_t sub_rotation_speed_mult_set : 1;

    uint32_t daily_streak_count;
    uint32_t max_daily_streak;
    uint32_t daily_stars;
    uint32_t daily_last_claim_time;
    uint8_t drop_buff_multiplier;
    uint32_t drop_buff_expire_time;

    float potion_speed_mult;
    float potion_seconds_left;
    float potion_damage_mult;
    float potion_damage_seconds_left;
    struct rr_server_potion_buff
    {
        uint8_t active;
        uint8_t rarity;
        float seconds_left;
        float mult;
    } potion_buffs[7];
};

void rr_server_client_init(struct rr_server_client *);
void rr_server_client_create_flower(struct rr_server_client *);

void rr_server_client_write_message(struct rr_server_client *, uint8_t *,
                                    uint64_t);
void rr_server_client_write_account(struct rr_server_client *);
void rr_server_client_write_oauth2_data(struct rr_server_client *);
void rr_server_client_write_cheat_flags(struct rr_server_client *);
uint32_t rr_daily_streak_cooldown_seconds(uint32_t streak_count);
void rr_server_client_write_daily_streak_sync(struct rr_server_client *);
void rr_server_client_craft_petal(struct rr_server_client *, struct rr_server *,
                                  uint8_t, uint8_t, uint32_t);
void rr_server_client_add_experience(struct rr_server_client *,
                                     struct rr_server *, double xp);
int rr_server_client_read_from_api(struct rr_server_client *,
                                   struct rr_binary_encoder *);
void rr_server_client_write_to_api(struct rr_server_client *);