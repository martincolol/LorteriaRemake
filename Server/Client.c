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

#include <Server/Client.h>

#include <libwebsockets.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Server/EntityAllocation.h>
#include <Server/Server.h>
#include <Server/Simulation.h>
#include <Shared/Binary.h>
#include <Shared/Component/PlayerInfo.h>
#include <Shared/Crypto.h>
#include <Shared/Entity.h>
#include <Shared/pb.h>
#include <Shared/MagicNumber.h>

double CRAFT_XP_GAINS[rr_rarity_id_max] = {1, 5, 25, 125, 500, 2500, 12500, 50000, 150000, 500000};

void rr_server_client_init(struct rr_server_client *this)
{
    memset(this, 0, sizeof *this);
    this->clientbound_encryption_key = rr_get_rand();
    this->serverbound_encryption_key = rr_get_rand();
    this->requested_verification = rr_get_rand();
    this->quick_verification = RR_SECRET8;
    this->nonce = rr_get_rand();
    memset(&this->dev_cheats, 0, sizeof(struct rr_server_client_dev_cheats));
    this->dev_cheats.speed_percent = 1;
    this->dev_cheats.fov_percent = 1;
    this->rotation_speed_mult = 1.0f;
    this->rotation_speed_mult_set = 1;
    this->sub_rotation_speed_mult = 1.0f;
    this->sub_rotation_speed_mult_set = 1;
    this->drop_buff_multiplier = 1;
    this->potion_speed_mult = 1.0f;
    this->potion_seconds_left = 0.0f;
    this->potion_damage_mult = 1.0f;
    this->potion_damage_seconds_left = 0.0f;
    memset(this->potion_buffs, 0, sizeof(this->potion_buffs));
}

void rr_server_client_create_flower(struct rr_server_client *this)
{
    if (this->player_info == NULL)
        return;
    if (this->player_info->flower_id != RR_NULL_ENTITY)
        return;
    // chống phân thân: 1 uuid chỉ được có 1 hoa sống cùng lúc
    if (this->rivet_account.uuid[0] != 0)
    {
        for (uint64_t j = 0; j < RR_MAX_CLIENT_COUNT; ++j)
        {
            if (this->server->clients + j == this)
                continue;
            struct rr_server_client *other = &this->server->clients[j];
            if (!other->in_use)
                continue;
            if (other->player_info == NULL)
                continue;
            if (other->player_info->flower_id == RR_NULL_ENTITY)
                continue;
            if (other->rivet_account.uuid[0] == 0)
                continue;
            if (strcmp(other->rivet_account.uuid,
                       this->rivet_account.uuid) != 0)
                continue;
            return;
        }
    }
    this->player_info->hell_form = 0;
    this->player_info->hell_ticks = 0;
    this->player_info->sub_flower_id = RR_NULL_ENTITY;
    this->player_info->active_split_index = 0;
    struct rr_simulation *simulation = &this->server->simulations[this->simulation_index];
    EntityIdx arena_id = this->player_info->arena;
    if (arena_id == 0) arena_id = 1;
    EntityIdx p =
        rr_simulation_alloc_player(simulation, arena_id, this->player_info->parent_id);
    uint32_t spawn_zone =
        this->player_info->level / 25 > 3 ? 3 : this->player_info->level / 25;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, p);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(simulation, physical->arena);
    struct rr_maze_declaration *decl = arena->maze;
    rr_component_physical_set_x(
        physical,
        2 * decl->grid_size * (decl->checkpoints[this->checkpoint].spawn_x +
                               rr_frand()));
    rr_component_physical_set_y(
        physical,
        2 * decl->grid_size * (decl->checkpoints[this->checkpoint].spawn_y +
                               rr_frand()));
    struct rr_binary_encoder encoder;
    rr_binary_encoder_init(&encoder, outgoing_message);
    rr_binary_encoder_write_uint8(&encoder, 3);
    for (uint64_t i = 0; i < RR_MAX_SLOT_COUNT; i++)
    {
        struct rr_component_player_info_petal_slot *slot =
            this->player_info->slots + i;
        rr_binary_encoder_write_uint8(&encoder, slot->id);
        rr_binary_encoder_write_uint8(&encoder, slot->rarity);
    }
    for (uint64_t i = 0; i < RR_MAX_SLOT_COUNT; i++)
    {
        struct rr_component_player_info_petal_slot *slot =
            this->player_info->secondary_slots + i;
        rr_binary_encoder_write_uint8(&encoder, slot->id);
        rr_binary_encoder_write_uint8(&encoder, slot->rarity);
    }
    rr_binary_encoder_write_uint8(&encoder, 0);
    lws_write(this->server->api_client, encoder.start,
              encoder.at - encoder.start, LWS_WRITE_BINARY);
}

void rr_server_client_write_message(struct rr_server_client *this,
                                    uint8_t *data, uint64_t size)
{
    if (this->message_length++ >= 512)
    {
        this->pending_kick = 1;
        lws_callback_on_writable(this->socket_handle);
        return;
    }
    if (this->received_first_packet)
    {
        this->clientbound_encryption_key =
            rr_get_hash(this->clientbound_encryption_key);
        rr_encrypt(data, size, this->clientbound_encryption_key);
    }
    struct rr_server_client_message *message = malloc(sizeof *message);
    uint8_t *packet = malloc(LWS_PRE + size);
    memcpy(packet + LWS_PRE, data, size);
    message->next = NULL;
    message->len = size;
    message->packet = packet;
    if (this->message_root == NULL)
        this->message_root = message;
    else
        this->message_at->next = message;
    this->message_at = message;
    lws_callback_on_writable(this->socket_handle);
    // lws_write(this->socket_handle, data, size, LWS_WRITE_BINARY);
}

void rr_server_client_write_account(struct rr_server_client *client)
{
    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_account_result, "header");
    proto_bug_write_float64(&encoder, client->experience, "xp");
    // FIX: gui inventory nguyen gian, khong tru loadout
    // inventory va loadout la 2 he thong doc lap:
    // - inventory = so luong petal so huu (luu vao database)
    // - loadout = petal dang equip (luu rieng trong member->loadout)
    // khong nen tru vi:
    // 1. Khi player chet, flower bi xoa nhung inventory khong mat
    // 2. Khi respawn, loadout duoc restore tu member->loadout
    // 3. Neu tru inventory, moi lan write_account se tru lai → bug
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (client->inventory[id][rarity] == 0)
                continue;
            proto_bug_write_uint8(&encoder, id, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_varuint(&encoder, client->inventory[id][rarity],
                                    "count");
        }
    proto_bug_write_uint8(&encoder, 0, "id");
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (client->craft_fails[id][rarity] == 0)
                continue;
            proto_bug_write_uint8(&encoder, id, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_varuint(&encoder, client->craft_fails[id][rarity],
                                    "count");
        }
    proto_bug_write_uint8(&encoder, 0, "id");
    for (uint8_t id = 0; id < rr_mob_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (client->mob_gallery[id][rarity] == 0)
                continue;
            proto_bug_write_uint8(&encoder, id + 1, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_varuint(&encoder, client->mob_gallery[id][rarity],
                                    "count");
        }
    proto_bug_write_uint8(&encoder, 0, "id");
    proto_bug_write_varuint(&encoder, client->play_seconds, "play seconds");
    proto_bug_write_varuint(&encoder, client->account_created_at,
                            "account created");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
    rr_server_client_write_daily_streak_sync(client);
}

uint32_t rr_daily_streak_cooldown_seconds(uint32_t streak_count)
{
    // Each claimed day adds 5 minutes to the next cooldown.
    // Day 1 -> 24h05m, day 7 -> 24h35m, day 28 -> 26h20m.
    if (streak_count > 28)
        streak_count = 28;
    return 86400u + 300u * streak_count;
}

void rr_server_client_write_daily_streak_sync(struct rr_server_client *client)
{
    time_t now = time(NULL);
    uint32_t cooldown_left = 0;
    uint8_t can_claim = 0;

    if (client->daily_last_claim_time == 0)
    {
        can_claim = 1;
        cooldown_left = 0;
    }
    else
    {
        uint32_t diff = (uint32_t)now - client->daily_last_claim_time;
        uint32_t cooldown =
            rr_daily_streak_cooldown_seconds(client->daily_streak_count);
        if (diff >= cooldown)
        {
            can_claim = 1;
            cooldown_left = 0;
            if (diff > 172800 && client->daily_streak_count > 0)
            {
                client->daily_streak_count = 0;
                rr_server_client_write_to_api(client);
            }
        }
        else
        {
            can_claim = 0;
            cooldown_left = cooldown - diff;
        }
    }

    uint32_t buff_left = 0;
    uint8_t mult = 1;
    if (client->drop_buff_expire_time > (uint32_t)now)
    {
        buff_left = client->drop_buff_expire_time - (uint32_t)now;
        mult = client->drop_buff_multiplier > 1 ? client->drop_buff_multiplier : 1;
    }
    else
    {
        client->drop_buff_multiplier = 1;
    }

    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_daily_streak_sync, "header");
    proto_bug_write_varuint(&encoder, client->daily_streak_count, "streak");
    proto_bug_write_varuint(&encoder, client->max_daily_streak, "max_streak");
    proto_bug_write_varuint(&encoder, client->daily_stars, "stars");
    proto_bug_write_uint8(&encoder, mult, "multiplier");
    proto_bug_write_varuint(&encoder, buff_left, "buff_left");
    proto_bug_write_varuint(&encoder, cooldown_left, "cooldown_left");
    proto_bug_write_uint8(&encoder, can_claim, "can_claim");
    proto_bug_write_varuint(&encoder, client->daily_last_claim_time, "last_claim_time");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
}

void rr_server_client_write_cheat_flags(struct rr_server_client *client)
{
    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_cheat_flags_sync, "header");
    uint8_t flags = 0;
    flags |= client->dev_cheats.invisible << 0;
    flags |= client->dev_cheats.invulnerable << 1;
    flags |= client->dev_cheats.no_aggro << 2;
    flags |= client->dev_cheats.no_wall_collision << 3;
    flags |= client->dev_cheats.no_collision << 4;
    flags |= client->dev_cheats.no_grid_influence << 5;
    proto_bug_write_uint8(&encoder, flags, "cheat flags");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
}

void rr_server_client_write_oauth2_data(struct rr_server_client *client) {
    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_oauth2_data, "header");
    proto_bug_write_string(&encoder, client->rivet_account.uuid,
                           sizeof client->rivet_account.uuid, "uuid");
    proto_bug_write_string(&encoder, client->rivet_account.token,
                           sizeof client->rivet_account.token, "token");
    proto_bug_write_string(&encoder, client->rivet_account.name,
                           sizeof client->rivet_account.name, "name");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
}

void rr_server_client_craft_petal(struct rr_server_client *this,
                                  struct rr_server *server, uint8_t id,
                                  uint8_t rarity, uint32_t count)
{
    // Max craft input la Ancient (ra toi da Hyper). Hyper va Omega khong the craft tiep trong ban craft.
    if (id >= rr_petal_id_max || rarity > rr_rarity_id_ancient)
        return;
    if (count < 5)
        return;
    if (this->inventory[id][rarity] < count)
        return;
    uint32_t now = count;
    uint32_t success = 0;
    uint32_t last_fails = this->craft_fails[id][rarity];
    double base = RR_CRAFT_CHANCES[rarity];
    double xp_gain = 0;
    while (now >= 5)
    {
        last_fails = this->craft_fails[id][rarity];
        if (id == rr_petal_id_basic ||
            rr_frand() < base * (1 + RR_CRAFT_LUCK_PER_FAIL *
                                          this->craft_fails[id][rarity]))
        {
            ++success;
            this->craft_fails[id][rarity] = 0;
            now -= 5;
        }
        else
        {
            ++this->craft_fails[id][rarity];
            now -= 1 + rand() % 4;
        }
        xp_gain += CRAFT_XP_GAINS[rarity];
    }
    if (success > 0)
        printf("[craft] %s: %s %s x%u\n", this->rivet_account.uuid,
               RR_RARITY_NAMES[rarity + 1], RR_PETAL_NAMES[id], success);
    this->inventory[id][rarity] -= (count - now);
    this->inventory[id][rarity + 1] += success;
    if (success > 0 && rarity + 1 == rr_rarity_id_hyper)
    {
        char msg[512];
        snprintf(msg, sizeof msg, "%s crafted %s (Hyper)!",
                 this->rivet_account.name, RR_PETAL_NAMES[id]);
        rr_server_broadcast_global_message(
            server, "SYSTEM", msg, 2 + rr_rarity_id_hyper);
        rr_server_send_discord_webhook_craft(
            server, 0, this->rivet_account.name, this->rivet_account.uuid, id, rr_rarity_id_hyper);
    }
    this->experience += xp_gain;
    uint32_t level = level_from_xp(this->experience);
    if (this->in_squad)
        rr_squad_get_client_slot(server, this)->level = level;
    if (this->player_info != NULL)
    {
        this->player_info->level = level;
        if (this->player_info->flower_id != RR_NULL_ENTITY)
        {
            rr_component_flower_set_level(
        rr_simulation_get_flower(&server->simulations[this->simulation_index],
                                 this->player_info->flower_id), level);
            struct rr_component_health *health =
                rr_simulation_get_health(&server->simulations[this->simulation_index],
                                         this->player_info->flower_id);
            rr_component_health_set_max_health(health,
                                               200 * pow(1.0256, level - 1));
            health->damage = health->max_health * 0.1;
        }
    }
    rr_server_client_write_to_api(this);

    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_craft_result, "header");
    proto_bug_write_uint8(&encoder, id, "craft id");
    proto_bug_write_uint8(&encoder, rarity, "craft rarity");
    proto_bug_write_varuint(&encoder, success, "success count");
    proto_bug_write_varuint(&encoder, count - now, "fail count");
    proto_bug_write_varuint(&encoder, this->craft_fails[id][rarity],
                            "attempts");
    proto_bug_write_varuint(&encoder, last_fails, "last attempts");
    proto_bug_write_float64(&encoder, xp_gain, "craft xp");
    rr_server_client_write_message(this, encoder.start,
                                   encoder.current - encoder.start);
}

int rr_server_client_read_from_api(struct rr_server_client *this,
                                   struct rr_binary_encoder *encoder)
{
    memset(this->inventory, 0, sizeof this->inventory);
    memset(this->craft_fails, 0, sizeof this->craft_fails);
    memset(this->forge_crafted_count, 0, sizeof this->forge_crafted_count);
    memset(this->mob_gallery, 0, sizeof this->mob_gallery);
    if (rr_binary_encoder_read_varuint(encoder) != this->nonce)
        return 0;
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.uuid);
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.token);
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.name);
    if (this->rivet_account.name[0] == 0)
    {
        // FIX: khong tu tao nua, de trong
        this->rivet_account.name[0] = 0;
    }
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.id);
    this->experience = rr_binary_encoder_read_float64(encoder);
    this->checkpoint = rr_binary_encoder_read_uint8(encoder);
    for (uint8_t biome = 0; biome < rr_biome_id_max; ++biome)
        this->record_wave[biome] = rr_binary_encoder_read_varuint(encoder);
    if (this->checkpoint >=
        rr_simulation_get_arena(
            &this->server->simulations[this->simulation_index], 1)->maze->checkpoint_count)
        this->checkpoint = 0;
    uint8_t id = rr_binary_encoder_read_uint8(encoder);
    while (id)
    {
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        uint32_t count = rr_binary_encoder_read_varuint(encoder);
        if (id < rr_petal_id_max && rarity < rr_rarity_id_max)
            this->inventory[id][rarity] = count;
        id = rr_binary_encoder_read_uint8(encoder);
    }
    id = rr_binary_encoder_read_uint8(encoder);
    while (id)
    {
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        uint32_t count = rr_binary_encoder_read_varuint(encoder);
        if (id < rr_petal_id_max && rarity < rr_rarity_id_max)
            this->craft_fails[id][rarity] = count;
        id = rr_binary_encoder_read_uint8(encoder);
    }
    id = rr_binary_encoder_read_uint8(encoder);
    while (id)
    {
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        uint32_t count = rr_binary_encoder_read_varuint(encoder);
        if (id - 1 < rr_mob_id_max && rarity < rr_rarity_id_max)
            this->mob_gallery[id - 1][rarity] = count;
        id = rr_binary_encoder_read_uint8(encoder);
    }
    this->code_redeemed = rr_binary_encoder_read_uint8(encoder);
    this->play_seconds = rr_binary_encoder_read_varuint(encoder);
    this->account_created_at = rr_binary_encoder_read_varuint(encoder);
    this->daily_streak_count = rr_binary_encoder_read_varuint(encoder);
    this->max_daily_streak = rr_binary_encoder_read_varuint(encoder);
    this->daily_stars = rr_binary_encoder_read_varuint(encoder);
    this->daily_last_claim_time = rr_binary_encoder_read_varuint(encoder);
    if (this->daily_last_claim_time > 0)
    {
        time_t now = time(NULL);
        if ((uint32_t)now - this->daily_last_claim_time > 172800)
        {
            this->daily_streak_count = 0;
        }
    }
    if (this->daily_streak_count > this->max_daily_streak)
        this->max_daily_streak = this->daily_streak_count;
    this->drop_buff_multiplier = rr_binary_encoder_read_uint8(encoder);
    if (this->drop_buff_multiplier == 0) this->drop_buff_multiplier = 1;
    this->drop_buff_expire_time = rr_binary_encoder_read_varuint(encoder);
    this->play_tick_acc = 0;
    if (this->dev)
    {
        this->checkpoint = 0;
        if (this->experience == 0)
            for (uint32_t lvl = 2; lvl <= 140; ++lvl)
                this->experience += xp_to_reach_level(lvl);
        for (uint8_t id = 1; id < rr_petal_id_max; ++id)
            for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
                if (this->inventory[id][rarity] == 0)
                    this->inventory[id][rarity] = 1000;
        for (uint8_t id = 0; id < rr_mob_id_max; ++id)
            for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
                if (this->mob_gallery[id][rarity] == 0)
                    this->mob_gallery[id][rarity] = 1;
    }
    return 1;
}

void rr_server_client_write_to_api(struct rr_server_client *this)
{
    // FIX: chi gui data len MasterServer khi da login
    if (!this->logged_in) return;
    if (this->server == NULL || this->server->api_client == NULL) return;
    struct rr_binary_encoder encoder;
    rr_binary_encoder_init(&encoder, outgoing_message);
    rr_binary_encoder_write_uint8(&encoder, 2);
    rr_binary_encoder_write_nt_string(&encoder, this->rivet_account.uuid);
    rr_binary_encoder_write_float64(&encoder, this->experience);
    rr_binary_encoder_write_uint8(&encoder, this->checkpoint);
    for (uint8_t biome = 0; biome < rr_biome_id_max; ++biome)
        rr_binary_encoder_write_varuint(&encoder, this->record_wave[biome]);
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (this->inventory[id][rarity] == 0)
                continue;
            rr_binary_encoder_write_uint8(&encoder, id);
            rr_binary_encoder_write_uint8(&encoder, rarity);
            rr_binary_encoder_write_varuint(&encoder,
                                            this->inventory[id][rarity]);
        }
    rr_binary_encoder_write_uint8(&encoder, 0);
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (this->craft_fails[id][rarity] == 0)
                continue;
            rr_binary_encoder_write_uint8(&encoder, id);
            rr_binary_encoder_write_uint8(&encoder, rarity);
            rr_binary_encoder_write_varuint(&encoder,
                                            this->craft_fails[id][rarity]);
        }
    rr_binary_encoder_write_uint8(&encoder, 0);
    for (uint8_t id = 0; id < rr_mob_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (this->mob_gallery[id][rarity] == 0)
                continue;
            rr_binary_encoder_write_uint8(&encoder, id + 1);
            rr_binary_encoder_write_uint8(&encoder, rarity);
            rr_binary_encoder_write_varuint(&encoder,
                                            this->mob_gallery[id][rarity]);
        }
    rr_binary_encoder_write_uint8(&encoder, 0);
    rr_binary_encoder_write_uint8(&encoder, this->code_redeemed);
    rr_binary_encoder_write_varuint(&encoder, this->play_seconds);
    rr_binary_encoder_write_varuint(&encoder, this->daily_streak_count);
    rr_binary_encoder_write_varuint(&encoder, this->max_daily_streak);
    rr_binary_encoder_write_varuint(&encoder, this->daily_stars);
    rr_binary_encoder_write_varuint(&encoder, this->daily_last_claim_time);
    rr_binary_encoder_write_uint8(&encoder, this->drop_buff_multiplier);
    rr_binary_encoder_write_varuint(&encoder, this->drop_buff_expire_time);
    lws_write(this->server->api_client, encoder.start,
              encoder.at - encoder.start, LWS_WRITE_BINARY);
}

void rr_server_client_add_experience(struct rr_server_client *this,
                                     struct rr_server *server, double xp)
{
    if (xp <= 0)
        return;
    this->experience += xp;
    uint32_t level = level_from_xp(this->experience);
    if (this->in_squad)
        rr_squad_get_client_slot(server, this)->level = level;
    if (this->player_info != NULL)
    {
        this->player_info->level = level;
        if (this->player_info->flower_id != RR_NULL_ENTITY)
        {
            rr_component_flower_set_level(
                rr_simulation_get_flower(&server->simulations[this->simulation_index],
                                         this->player_info->flower_id), level);
            struct rr_component_health *health =
                rr_simulation_get_health(&server->simulations[this->simulation_index],
                                         this->player_info->flower_id);
            float base_max = 200.0f * pow(1.0256, (double)(level - 1));
            float full_max = base_max + this->player_info->modifiers.max_health_bonus;
            rr_component_health_set_max_health(health, full_max);
            health->damage = base_max * 0.1f;
        }
    }
    rr_server_client_write_to_api(this);
}

