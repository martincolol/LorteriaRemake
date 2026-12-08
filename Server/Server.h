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

#include <Server/Client.h>
#include <Server/Simulation.h>
#include <Server/Squad.h>

#ifndef NDEBUG
#define MESSAGE_BUFFER_SIZE (32 * 1024 * 1024)
#else
#define MESSAGE_BUFFER_SIZE (1024 * 1024)
#endif

extern uint8_t lws_message_data[MESSAGE_BUFFER_SIZE];
extern uint8_t *outgoing_message;

struct lws_context;
struct lws;
struct rr_server;
struct rr_squad_member;

#define RR_SIMULATION_COUNT 11
#define RR_WAVE_SIM_OFFSET 5
#define RR_ANCIENT_SIM_OFFSET 8

struct rr_server
{
    struct rr_simulation simulations[RR_SIMULATION_COUNT];
    uint8_t clients_in_use[RR_BITSET_ROUND(RR_MAX_CLIENT_COUNT)];
    struct rr_server_client clients[RR_MAX_CLIENT_COUNT];
    struct lws_context *server;
    struct lws_context *api_client_context;
    struct lws *api_client;
    struct rr_squad squads[RR_MAX_CLIENT_COUNT];
    uint8_t api_ws_ready;
    uint8_t api_hello_sent;
    char server_alias[16];
    uint32_t anonymous_counter;
};

uint8_t rr_biome_to_wave_sim(uint8_t biome);
uint8_t rr_biome_to_ancient_sim(uint8_t biome);
void rr_destroy_wave_arena(struct rr_simulation *, EntityIdx);
void rr_server_init(struct rr_server *);
void rr_server_free(struct rr_server *);

void rr_server_broadcast_global_message(struct rr_server *, char const *,
                                        char const *, uint8_t);

uint8_t rr_server_client_get_id(struct rr_server *, struct rr_server_client *);
uint8_t rr_client_create_squad(struct rr_server *, struct rr_server_client *,
                               uint8_t biome, uint8_t is_wave,
                               uint8_t is_ancient);
uint8_t rr_client_find_squad(struct rr_server *, struct rr_server_client *,
                             uint8_t biome, uint8_t is_wave,
                             uint8_t is_ancient);
uint8_t rr_client_join_squad_with_code(struct rr_server *,
                                        struct rr_server_client *, char *);
uint8_t rr_client_join_squad(struct rr_server *, struct rr_server_client *,
                             uint8_t);
void rr_client_leave_squad(struct rr_server *, struct rr_server_client *);
void rr_server_client_cleanup_player(struct rr_server *,
                                     struct rr_server_client *);
struct rr_squad_member *rr_squad_get_client_slot(struct rr_server *,
                                                 struct rr_server_client *);
struct rr_squad *rr_client_get_squad(struct rr_server *,
                                     struct rr_server_client *);

// Discord Webhook Dispatchers
void rr_server_send_discord_webhook_craft(struct rr_server *, uint8_t is_forge,
                                          char const *name, char const *uuid,
                                          uint8_t petal_id, uint8_t rarity);
void rr_server_send_discord_webhook_mob_spawn(struct rr_server *, uint8_t mob_id,
                                              uint8_t rarity, uint8_t biome_id);
void rr_server_send_discord_webhook_mob_defeated(struct rr_server *, char const *killer_name,
                                                 char const *killer_uuid, uint8_t mob_id,
                                                 uint8_t rarity, uint8_t biome_id);

// Blocking function. The only time this function will never end unless the
// server crashes
void rr_server_run(struct rr_server *);
