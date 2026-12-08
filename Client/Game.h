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

#include <Client/Particle.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Socket.h>
#include <Client/Ui/Ui.h>
#include <Client/Ui/InGame/LoadoutDrag.h>
#include <Shared/Entity.h>
#include <Shared/Rivet.h>
#include <Shared/Squad.h>
#include <Shared/StaticData.h>
#include <Shared/pb.h>

#define RR_DEBUG_POLL_SIZE 10

enum rr_game_menu
{
    rr_game_menu_none,
    rr_game_menu_inventory,
    rr_game_menu_gallery,
    rr_game_menu_crafting,
    rr_game_menu_settings,
    rr_game_menu_account,
    rr_game_menu_changelog,
    rr_game_menu_dev_squad_panel,
    rr_game_menu_saved_loadouts,
    rr_game_menu_daily_streak
};

enum rr_game_cursor
{
    rr_game_cursor_default,
    rr_game_cursor_pointer
};

struct rr_game_debug_info
{
    uint8_t frame_pos;
    uint8_t websocket_pos;
    long tick_times[RR_DEBUG_POLL_SIZE];
    long frame_times[RR_DEBUG_POLL_SIZE];
    long message_sizes[RR_DEBUG_POLL_SIZE];
};

struct rr_game_crafting_data
{
    float animation;
    float anim_total;
    float result_pop_time;
    float autocraft_animation;
    uint32_t count;
    uint32_t success_count;
    uint32_t last_attempts;
    uint8_t crafting_id;
    uint8_t crafting_rarity;
    uint32_t temp_successes;
    uint32_t temp_fails;
    uint32_t temp_attempts;
    double temp_xp;
    uint8_t autocraft;
};

struct rr_game_chat_message
{
    uint8_t type;
    char sender_name[16];
    char message[512];
    char text[560];
};

#define CHAT_MAX_SUGGESTIONS 12
// Lich su chat giu toi da 100 tin (FIFO).
// Tin 101 den thi xoa tin 1 (ghi de tin cu nhat - ring buffer).
#define CHAT_MAX_MESSAGES 100

struct rr_game_chat
{
    uint8_t chat_active; // 0 = inactive, 1 = local, 2 = squad
    uint8_t chat_type;
    uint8_t chat_follow_bottom;
    uint8_t count;
    uint32_t at;
    struct rr_game_chat_message messages[CHAT_MAX_MESSAGES];
    char sending[64];
    char suggestions[CHAT_MAX_SUGGESTIONS][64];
    uint8_t suggestion_count;
    uint8_t selected_suggestion;
    uint8_t suggestion_has_id[CHAT_MAX_SUGGESTIONS];
    uint16_t suggestion_ids[CHAT_MAX_SUGGESTIONS];
    char history[15][64];
    uint8_t history_count;
    uint8_t history_cursor;
    char history_saved[64];
};

#define CHAT_MAX_BUBBLES 8

struct rr_game_chat_bubble
{
    char sender_name[16];
    char message[512];
    float elapsed;
};

// anything cross reload
struct rr_game_cache
{
    double experience;
    uint32_t mob_kills[rr_mob_id_max][rr_rarity_id_max];
    struct rr_id_rarity_pair loadout[RR_MAX_SLOT_COUNT * 2];
    uint8_t use_mouse;
    uint8_t displaying_debug_information;
    uint8_t tint_petals;
    uint8_t screen_shake;
    uint8_t low_performance_mode;
    uint8_t disable_chat;
    uint8_t show_coordinates;
    uint8_t show_hitboxes;
    uint8_t hide_ui;
    uint8_t hold_attack;
    uint8_t hold_defense;
    uint8_t sub_hold_attack;
    uint8_t sub_hold_defense;
    uint8_t show_loot;
    uint8_t disable_leave_hotkey;
    uint8_t hide_other_petals;
    uint8_t hide_custom_walls;
    uint8_t hide_decor;
    uint8_t hide_mobs;
    uint8_t hide_pet;
    uint8_t hide_damage;
    uint8_t hide_particles;
    uint8_t no_loot;
    uint8_t hate_anti_afk;
    uint8_t hide_zone;
    uint8_t hide_background;
    uint8_t graphic_detail_level; // 1 = Low (default), 2 = Med, 3 = High, 4 = Ultra
    char nickname[128];
    uint32_t account_play_seconds; // tong gio choi, server dong bo
    uint32_t account_created_at;    // timestamp tao acc, server dong bo (0 = chua biet)
};

struct rr_game_squad
{
    struct rr_squad_member squad_members[RR_SQUAD_MEMBER_COUNT];
    uint8_t squad_index;
    uint8_t squad_owner;
    uint8_t squad_pos;
    uint8_t squad_private;
    uint8_t squad_expose_code;
    uint8_t squad_biome;
    uint8_t squad_is_wave;
    uint8_t squad_is_ancient;
    uint8_t wave_state;
    uint8_t wave_countdown;
    uint32_t selected_wave;
    uint32_t max_wave;
    uint16_t wave_timer_ticks;
    uint16_t wave_mobs_to_spawn;
    uint16_t wave_mobs_spawned;
    uint8_t special_wave_active;
    uint8_t special_wave_type;
    uint8_t special_wave_mobs_left;
    float wave_slider;
    char squad_code[32];
};

struct rr_dev_cheats
{
    float summon_mob_id;
    char summon_mob_id_text[32];
    float summon_mob_rarity;
    char summon_mob_rarity_text[32];
    uint8_t invisible;
    uint8_t invulnerable;
    uint8_t no_aggro;
    uint8_t no_wall_collision;
    uint8_t no_collision;
    uint8_t no_grid_influence;
    float speed_percent;
    float fov_percent;
    uint8_t flags_last_tick;
    float speed_percent_last_tick;
    float fov_percent_last_tick;
    float give_petal_id;
    float give_petal_rarity;
    char give_petal_id_text[32];
    char give_petal_rarity_text[32];
    char command_text[128];
    uint8_t selected_suggestion;
    float wave_number;
    float wave_special_id;
    char wave_number_text[32];
    char wave_special_text[64];
};

struct rr_game
{
    struct rr_particle_manager default_particle_manager;
    struct rr_particle_manager foreground_particle_manager;
    struct rr_particle_manager crafting_particle_manager;
    struct rr_game_crafting_data crafting_data;
    struct rr_game_debug_info debug_info;
    struct rr_game_chat chat;
    struct rr_game_chat_bubble chat_bubbles[CHAT_MAX_BUBBLES];
    uint8_t bubble_at;
    struct rr_game_cache cache;
    uint8_t sent_no_loot;
    struct rr_game_squad squad;
    struct rr_dev_cheats dev_cheats;
    struct rr_game_squad other_squads[RR_SQUAD_COUNT];
    uint16_t pending_wave_join;
    uint16_t pending_wave_start;
    uint8_t last_wave_biome;

    struct rr_rivet_account rivet_account;
    struct rr_websocket socket;

    struct rr_ui_element *petal_tooltips[rr_petal_id_max][rr_rarity_id_max];
    struct rr_ui_element *mob_tooltips[rr_mob_id_max][rr_rarity_id_max];
    struct rr_ui_element *link_account_tooltip;
    struct rr_ui_element *inventory_tooltip;
    struct rr_ui_element *gallery_tooltip;
    struct rr_ui_element *craft_tooltip;
    struct rr_ui_element *settings_tooltip;
    struct rr_ui_element *changelog_tooltip;
    struct rr_ui_element *account_tooltip;
    struct rr_ui_element *squads_tooltip;
    struct rr_ui_element *discord_tooltip;
    struct rr_ui_element *daily_streak_tooltip;
    struct rr_ui_element *github_tooltip;
    struct rr_ui_element *gardn_tooltip;
    struct rr_ui_element *fullscreen_tooltip;
    struct rr_ui_element *abandon_game_tooltip;
    struct rr_ui_element *leave_squad_tooltip;
    struct rr_ui_element *click_to_copy_tooltip;
    struct rr_ui_element *kick_from_squad_tooltip;
    struct rr_ui_element *vote_for_kick_tooltip;
    struct rr_ui_element *block_in_chat_tooltip;
    struct rr_ui_element *unblock_in_chat_tooltip;
    struct rr_ui_element *transfer_ownership_tooltip;
    struct rr_ui_element *squad_owner_tooltip;
    struct rr_ui_element *experience_tooltip;
    struct rr_ui_element *link_reminder_tooltip;
    struct rr_ui_element *oasis_tooltip;
    struct rr_ui_element *primary_loadout;
    struct rr_ui_element *oasis_indicator;
    struct rr_ui_element *window;
    struct rr_ui_element *prev_focused;
    struct rr_ui_element *focused;
    struct rr_ui_element *pressed;
    struct rr_ui_element *anti_afk;
    struct rr_drag_state drag_state;

    float ui_clip_top;
    float ui_clip_bottom;
    float ui_clip_left;
    float ui_clip_right;
    uint8_t ui_clip_active;

    struct rr_renderer *renderer;
    struct rr_input_data *input_data;
    struct rr_simulation *simulation;
    struct rr_simulation *deletion_simulation;
    struct rr_component_player_info *player_info;

    uint32_t inventory[rr_petal_id_max][rr_rarity_id_max];
    uint32_t failed_crafts[rr_petal_id_max][rr_rarity_id_max];
    uint8_t loadout_counts[rr_petal_id_max][rr_rarity_id_max];
    EntityIdx player_infos[RR_SQUAD_MEMBER_COUNT];
    uint64_t dev_flag;
    float lerp_delta;
    float graphic_detail_slider;
    uint16_t afk_ticks;
    uint8_t afk_auto_sent;

    uint8_t socket_ready : 1;
    uint8_t socket_pending : 1;
    uint8_t joined_squad : 1;
    uint8_t simulation_ready : 1;
    uint8_t flower_dead : 1;
    uint8_t block_ui_input : 1;
    uint8_t block_fov_adjustment : 1;
    uint8_t is_mobile : 1;
    uint8_t logged_in : 1;
    uint8_t account_linked : 1;
    uint8_t is_dev : 1;
    uint8_t text_input_focused : 1;
    uint8_t l_combo_used : 1;
    uint8_t socket_error;
    uint8_t menu_open;
    uint8_t ticks_until_text_cache;
    uint8_t selected_biome;
    uint8_t wave_mode;
    uint8_t ancient_mode;
    uint8_t event_modal_open;
    float event_modal_anim;
    uint8_t slots_unlocked;
    uint8_t cursor;
    uint8_t significant_rarity;
    int8_t kick_vote_pos;

    char rivet_player_token[400];
    char connect_code[40];
    char afk_challenge[7];

    float petal_rotation_speed;
    float sub_petal_rotation_speed;
    float speed_widget_angle;
    float sub_speed_widget_angle;
    float speed_widget_number_timer;
    float reset_cooldown_timer;
    float clear_cooldown_timer;

    struct rr_daily_streak_state
    {
        uint32_t streak_count;
        uint32_t max_streak_count;
        uint32_t stars;
        uint8_t drop_multiplier;
        uint32_t drop_buff_seconds_left;
        uint32_t cooldown_seconds_left;
        uint8_t can_claim;
        uint32_t last_claim_time;
        float local_timer;
        uint8_t view_mode; // 0 = Compact Card (Image 1), 1 = Season Pass Track
        uint8_t collapsed; // 0 = Visible under star button, 1 = Collapsed
        float scroll_x;
        float target_scroll_x;
        float open_anim;  // 0.0f (compact) -> 1.0f (season pass track)
        float entry_anim; // 0.0f (initial load) -> 1.0f (visible)
    } daily_streak;

    // --- Sky the Witch & Potion System ---
    uint32_t potion_inventory[7][rr_rarity_id_max];
    uint8_t potion_recipe_unlocked[7][rr_rarity_id_max];

    struct rr_witch_cauldron_anim
    {
        uint8_t active;
        float start_time;
        float duration;
        uint8_t potion_id;
        uint8_t rarity;
        uint32_t count;
    } witch_cauldron_anim;

    struct rr_potion_quest_state
    {
        uint8_t active_quest_id; // 0 = none, 1..6 = potion id
        uint8_t target_potion_id;
        uint8_t target_rarity;
        uint8_t mob1_id;
        uint8_t mob2_id;
        uint16_t mob1_kills;
        uint16_t mob1_req;
        uint16_t mob2_kills;
        uint16_t mob2_req;
        uint32_t base_mob1_kills;
        uint32_t base_mob2_kills;
        uint8_t completed;
        uint16_t kill_count_dakotaraptor;
        uint16_t kill_req_dakotaraptor;
        uint16_t kill_count_ornithomimus;
        uint16_t kill_req_ornithomimus;
        uint32_t base_dakotaraptor_kills;
        uint32_t base_ornithomimus_kills;
    } potion_quest;

    struct rr_potion_buff_state
    {
        uint8_t active;
        uint8_t potion_id;
        uint8_t rarity;
        float seconds_left;
        float total_duration;
        double expire_time;
        float speed_multiplier;
        float damage_multiplier;
    } potion_buffs[7], potion_buff;

    uint8_t witch_dialogue_open;
    uint8_t witch_crafting_open;
    uint8_t witch_crafting_rarity;
    uint8_t witch_selected_recipe_id;
    uint8_t witch_crafting_amount;
    uint8_t witch_abandon_confirm_open;
    uint8_t witch_drink_confirm_open;
    uint8_t witch_drink_confirm_potion_id;
    uint8_t witch_drink_confirm_rarity;
    char witch_dialogue_custom_msg[128];
    float witch_dialogue_msg_timer;

    // --- Forger NPC & Omega Petal Forge ---
    uint8_t forge_panel_open;
    uint8_t forge_selected_petal_id;
    uint8_t forge_crafted_count[rr_petal_id_max];
    struct rr_forge_anim
    {
        uint8_t active;
        float start_time;
        float duration;
        uint8_t petal_id;
    } forge_anim;
};

void rr_game_init(struct rr_game *);
void rr_game_tick(struct rr_game *, float);
void rr_game_connect_socket(struct rr_game *);
void rr_simulation_read_binary(struct rr_game *, struct proto_bug *);
void rr_write_dev_cheat_packets(struct rr_game *, uint8_t);
void rr_game_send_petal_swap_slots(struct rr_game *, uint8_t, uint8_t,
                                    uint8_t, uint8_t);
void rr_game_send_equip_petal(struct rr_game *, uint8_t, uint8_t, uint8_t);
void rr_game_send_unequip_petal(struct rr_game *, uint8_t);
void rr_game_send_petal_reset(struct rr_game *);
void rr_game_send_petal_speed(struct rr_game *, uint8_t, float);
void rr_game_validate_loadout(struct rr_game *);
void rr_game_send_claim_daily_streak(struct rr_game *);
void rr_game_send_potion_drink(struct rr_game *, uint8_t, uint8_t);
void rr_game_send_soul_splitter_toggle(struct rr_game *);
void rr_game_sync_cache_loadout_from_active_split(struct rr_game *);

void rr_game_websocket_on_event_function(enum rr_websocket_event_type, void *,
                                         void *, uint64_t);

uint32_t rr_game_get_adjusted_inventory_count(struct rr_game *, uint8_t,
                                              uint8_t);
