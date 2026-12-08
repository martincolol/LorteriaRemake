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

#include <Shared/Entity.h>

enum rr_animation_type
{
    rr_animation_type_default = 0,
    rr_animation_type_lightningbolt = 1,
    rr_animation_type_damagenumber = 2,
    rr_animation_type_chat = 3,
    rr_animation_type_area_damage = 4,
};

enum rr_animation_color_type
{
    rr_animation_color_type_damage,
    rr_animation_color_type_heal,
    rr_animation_color_type_uranium,
    rr_animation_color_type_fireball,
    rr_animation_color_type_lightning,
};

enum rr_serverbound_packet_header
{
    rr_serverbound_input,
    rr_serverbound_petal_switch,
    rr_serverbound_squad_join,
    rr_serverbound_squad_ready,
    rr_serverbound_squad_update,
    rr_serverbound_private_update,
    rr_serverbound_expose_code_update,
    rr_serverbound_squad_kick,
    rr_serverbound_squad_transfer_ownership,
    rr_serverbound_petals_craft,
    rr_serverbound_chat,
    rr_serverbound_chat_block,
    rr_serverbound_dev_cheat,
    rr_serverbound_petal_swap_slots,
    rr_serverbound_equip_petal,
    rr_serverbound_unequip_petal,
    rr_serverbound_wave_select,
    rr_serverbound_wave_start,
    rr_serverbound_settings_update,
    rr_serverbound_petal_reset,
    rr_serverbound_petal_speed,
    rr_serverbound_claim_daily_streak,
    rr_serverbound_potion_drink,
    rr_serverbound_soul_splitter_toggle,
    rr_serverbound_forge_petal,
};

enum rr_clientbound_packet_header
{
    rr_clientbound_update,
    rr_clientbound_animation_update,
    rr_clientbound_squad_dump,
    rr_clientbound_squad_fail,
    rr_clientbound_squad_leave,
    rr_clientbound_account_result,
    rr_clientbound_craft_result,
    rr_clientbound_oauth2_data,
    rr_clientbound_cheat_flags_sync,
    rr_clientbound_daily_streak_sync,
};

enum rr_dev_cheat_type
{
    rr_dev_cheat_summon_mob,
    rr_dev_cheat_kill_mobs,
    rr_dev_cheat_flags,
    rr_dev_cheat_speed_percent,
    rr_dev_cheat_fov_percent,
    rr_dev_cheat_give_petal,
    rr_dev_cheat_wave_set,
    rr_dev_cheat_wave_special
};

#define RR_SLOT_COUNT_FROM_LEVEL(level)                                        \
    (level < (20 * (RR_MAX_SLOT_COUNT - 5))                                    \
        ? 5 + (level) / 20 : RR_MAX_SLOT_COUNT)
#define RR_PLAYER_SPEED (4.0f)
#define RR_AFK_TIMEOUT (30 * 60 * 25)
#define RR_AFK_WARNING (27 * 60 * 25)

enum rr_biome_id
{
    rr_biome_id_hell_creek,
    rr_biome_id_garden,
    rr_biome_id_ocean,
    rr_biome_id_desert,
    rr_biome_id_halloween,
    rr_biome_id_max
};

enum rr_rarity_id
{
    rr_rarity_id_common,    // 0
    rr_rarity_id_unusual,   // 1
    rr_rarity_id_rare,      // 2
    rr_rarity_id_epic,      // 3
    rr_rarity_id_legendary, // 4
    rr_rarity_id_mythic,    // 5
    rr_rarity_id_exotic,    // 6
    rr_rarity_id_ancient,   // 7
    rr_rarity_id_hyper,     // 8
    rr_rarity_id_omega,     // 9
    rr_rarity_id_max        // 10
};

#define rr_rarity_id_ultimate rr_rarity_id_ancient
// Legacy compatibility aliases mapped safely into the 10-rarity system
#define rr_rarity_id_eternal rr_rarity_id_hyper
#define rr_rarity_id_unique rr_rarity_id_hyper
#define rr_rarity_id_celestial rr_rarity_id_omega
#define rr_rarity_id_supernova rr_rarity_id_omega

enum rr_petal_id
{
    rr_petal_id_none,      // 0
    rr_petal_id_basic,     // 1
    rr_petal_id_pellet,    // 2
    rr_petal_id_fossil,    // 3
    rr_petal_id_stinger,   // 4
    rr_petal_id_berry,     // 5
    rr_petal_id_shell,     // 6
    rr_petal_id_peas,      // 7
    rr_petal_id_leaf,      // 8
    rr_petal_id_egg,       // 9
    rr_petal_id_magnet,    // 10
    rr_petal_id_uranium,   // 11
    rr_petal_id_feather,   // 12
    rr_petal_id_azalea,    // 13
    rr_petal_id_bone,      // 14
    rr_petal_id_web,       // 15
    rr_petal_id_seed,      // 16
    rr_petal_id_gravel,    // 17
    rr_petal_id_club,      // 18
    rr_petal_id_crest,     // 19
    rr_petal_id_droplet,   // 20
    rr_petal_id_beak,      // 21
    rr_petal_id_lightning, // 22
    rr_petal_id_third_eye, // 23
    rr_petal_id_nest,      // 24
    rr_petal_id_fireball,  // 25
    rr_petal_id_meat,      // 26
    rr_petal_id_bubble,    // 27
    rr_petal_id_meteor,    // 28

    rr_petal_id_mandible,  // 29
    rr_petal_id_wax,       // 30
    rr_petal_id_sand,      // 31
    rr_petal_id_mint,        // 32
    rr_petal_id_hornet_egg,  // 33
    rr_petal_id_honeybee_egg,// 34
    rr_petal_id_sawblade,    // 35
    rr_petal_id_rock,        // 36
    rr_petal_id_stick,       // 37
    rr_petal_id_mjolnir,     // 38
    rr_petal_id_moon,        // 39
    rr_petal_id_cactus,      // 40
    rr_petal_id_cactus_golden, // 41
    rr_petal_id_fangs,         // 42
    rr_petal_id_sponge,        // 43
    rr_petal_id_cotton,        // 44
    rr_petal_id_missle,        // 45
    rr_petal_id_staff,         // 46

    rr_petal_id_hell_star,     // 47
    rr_petal_id_crown,         // 48
    rr_petal_id_totem,         // 49
    rr_petal_id_soil,          // 50
    rr_petal_id_shovel,        // 51
    rr_petal_id_corn,          // 52
    rr_petal_id_rice,          // 53
    rr_petal_id_chitin,        // 54

    rr_petal_id_beetle_egg,    // 55
    rr_petal_id_crown_pharaoh, // 56
    rr_petal_id_pincer,        // 57
    rr_petal_id_iris,          // 58
    rr_petal_id_ant_egg,       // 59
    rr_petal_id_antfire_egg,   // 60
    rr_petal_id_candy_h,       // 61
    rr_petal_id_scythe,        // 62
    rr_petal_id_spinosaurus_egg,// 63
    rr_petal_id_mimic,         // 64
    rr_petal_id_lentil,        // 65
    rr_petal_id_soul_splitter, // 66
    rr_petal_id_snowflake,     // 67
    rr_petal_id_boulder,       // 68
    rr_petal_id_elemental,     // 69
    rr_petal_id_ice_dragon_egg,       // 70
    rr_petal_id_fire_dragon_egg,      // 71
    rr_petal_id_lightning_dragon_egg, // 72
    rr_petal_id_earth_dragon_egg,     // 73
    rr_petal_id_rainbow_dragon_egg,   // 74
    rr_petal_id_mosasaurus_egg,       // 75
    rr_petal_id_elasmosaurus_egg,     // 76
    rr_petal_id_shonisaurus_egg,      // 77
    rr_petal_id_tarbosaurus_egg,      // 78

    rr_petal_id_max,           // 79
};

enum rr_mob_id
{
    rr_mob_id_triceratops,        // 0
    rr_mob_id_trex,               // 1
    rr_mob_id_fern,               // 2
    rr_mob_id_tree,               // 3
    rr_mob_id_pteranodon,         // 4
    rr_mob_id_dakotaraptor,       // 5
    rr_mob_id_pachycephalosaurus, // 6
    rr_mob_id_ornithomimus,       // 7
    rr_mob_id_ankylosaurus,       // 8
    rr_mob_id_meteor,             // 9
    rr_mob_id_quetzalcoatlus,     // 10
    rr_mob_id_edmontosaurus,      // 11

    rr_mob_id_worker_ant,          // 12
    rr_mob_id_hornet,             // 13
    rr_mob_id_dragonfly,          // 14
    rr_mob_id_honeybee,           // 15
    rr_mob_id_beehive,            // 16
    rr_mob_id_spider,             // 17
    rr_mob_id_house_centipede,    // 18
    rr_mob_id_lanternfly,         // 19
    rr_mob_id_sandstorm,          // 20

    rr_mob_id_kelp,               // 21
    rr_mob_id_king_mackarel,      // 22
    rr_mob_id_seagull,            // 23
    rr_mob_id_sea_snail,          // 24
    rr_mob_id_pectinodon,         // 25
    rr_mob_id_shonisaurus,        // 26

    rr_mob_id_worker_fire_ant,    // 27
    rr_mob_id_soldier_ant,        // 28
    rr_mob_id_soldier_fire_ant,   // 29
    rr_mob_id_baby_ant,           // 30
    rr_mob_id_baby_fire_ant,      // 31
    rr_mob_id_queen_ant,          // 32
    rr_mob_id_queen_fire_ant,     // 33
    rr_mob_id_ant_hole,           // 34
    rr_mob_id_ant_fire_hole,      // 35
    rr_mob_id_ant_egg,            // 36
    rr_mob_id_ant_fire_egg,       // 37

    rr_mob_id_whirlpool,          // 38
    rr_mob_id_beetle,             // 39
    rr_mob_id_scorpion,           // 40
    rr_mob_id_cactus,             // 41
    rr_mob_id_rock,               // 42
    rr_mob_id_boulder,            // 43
    rr_mob_id_square,             // 44
    rr_mob_id_florr_hornet,       // 45
    rr_mob_id_florr_bee,          // 46
    rr_mob_id_beetle_mummy,       // 47
    rr_mob_id_beetle_king,        // 48
    rr_mob_id_elasmosaurus,       // 49
    rr_mob_id_diplodocus,         // 50
    rr_mob_id_pumpkin,            // 51
    rr_mob_id_dodo,               // 52
    rr_mob_id_mosasaurus,         // 53
    rr_mob_id_tarbosaurus,        // 54
    rr_mob_id_gravestone,         // 55
    rr_mob_id_ghost,              // 56
    rr_mob_id_fossil,             // 57
    rr_mob_id_jack,               // 58
    rr_mob_id_pumpkin_candy_bucket,// 59
    rr_mob_id_halloween_bat,       // 60
    rr_mob_id_halloween_spider,    // 61
    rr_mob_id_spinosaurus,         // 62
    rr_mob_id_velociraptor,        // 63
    rr_mob_id_ice_dragon,          // 64
    rr_mob_id_fire_dragon,         // 65
    rr_mob_id_lightning_dragon,    // 66
    rr_mob_id_earth_dragon,        // 67
    rr_mob_id_rainbow_dragon,      // 68
    rr_mob_id_bubble,              // 69

    rr_mob_id_max,                // 70
};

struct rr_petal_base_stat_scale
{
    float health;
    float damage;
};

struct rr_loot_data
{
    uint8_t id;
    float seed;
};

// 6-tier standardized mob drop rates (Seed ranges & standards)
#define RR_DROP_RATE_COMMON     0.50f  // Tier 1: Common (~50%, 40-70%)
#define RR_DROP_RATE_UNCOMMON   0.30f  // Tier 2: Uncommon (~30%, 25-40%)
#define RR_DROP_RATE_RARE       0.15f  // Tier 3: Rare (~15%, 12-25%)
#define RR_DROP_RATE_EPIC       0.06f  // Tier 4: Epic (~6%, 4-10%)
#define RR_DROP_RATE_LEGENDARY  0.015f // Tier 5: Legendary (~1.5%, 1-3%)
#define RR_DROP_RATE_MYTHIC     0.004f // Tier 6: Mythic (~0.4%, 0.1-0.8%)

struct rr_mob_data
{
    uint8_t id;
    uint8_t min_rarity;
    uint8_t max_rarity;
    float health;
    float damage;
    float radius;
    uint8_t ai_passive_rarity;
    uint8_t ai_neutral_rarity;
    uint8_t ai_aggro_rarity;
    struct rr_loot_data loot[4];
    float health_max; // > 0: health rolled health..health_max at spawn
    float radius_max; // > 0: radius rolled radius..radius_max at spawn
};

struct rr_petal_data
{
    uint8_t id;
    uint8_t min_rarity; // minimum rarity petal can spawn at
    struct rr_petal_base_stat_scale const *scale;
    float damage;
    float health;
    float clump_radius;
    uint32_t cooldown;
    uint32_t secondary_cooldown; // for stuff like projectiles
    uint8_t count[rr_rarity_id_max];
};

struct rr_petal_rarity_scale
{
    float heal;
    float seed_cooldown;
    float web_radius;
};

struct rr_mob_rarity_scale
{
    double health;
    double damage;
    float radius;
};

extern struct rr_petal_data RR_PETAL_DATA[rr_petal_id_max];

// Totem petal regen rate in HP/s per stack, indexed by rarity
extern float const RR_TOTEM_REGEN_RATES[rr_rarity_id_max];
#define RR_TOTEM_MAX_STACKS (10)
#define RR_TOTEM_TICKS_PER_STACK (375) // 15 seconds at 25 tps

// Shovel petal: cooldown in seconds then effect duration in seconds, per rarity
extern float const RR_SHOVEL_COOLDOWN[rr_rarity_id_max];
extern float const RR_SHOVEL_DURATION[rr_rarity_id_max];

// Lentil petal: attraction range increase per rarity
extern float const RR_LENTIL_RANGE[rr_rarity_id_max];

// Pincer/Iris petal poison: total damage dealt per proc, indexed by rarity
extern float const RR_PINCER_POISON_DAMAGE[rr_rarity_id_max];
// Pincer/Iris petal poison: duration in 0.1 seconds, indexed by rarity
extern uint8_t const RR_PINCER_POISON_DURATION[rr_rarity_id_max];
extern char const *RR_PETAL_NAMES[rr_petal_id_max];
extern char const *RR_PETAL_DESCRIPTIONS[rr_petal_id_max];
extern struct rr_mob_data RR_MOB_DATA[rr_mob_id_max];
extern char const *RR_MOB_NAMES[rr_mob_id_max];
extern char const *RR_MOB_DESCRIPTIONS[rr_mob_id_max];
extern struct rr_mob_rarity_scale RR_MOB_RARITY_SCALING[rr_rarity_id_max];
extern struct rr_petal_rarity_scale RR_PETAL_RARITY_SCALE[rr_rarity_id_max];
extern double RR_MOB_LOOT_RARITY_COEFFICIENTS[rr_rarity_id_max];
extern double RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_max];
extern double RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_max + 1];

void rr_calculate_drop_probabilities(float drop_constant, uint8_t mob_rarity,
                                     double out_chances[rr_rarity_id_max]);

extern uint32_t RR_MOB_DIFFICULTY_COEFFICIENTS[rr_mob_id_max];
extern double RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];
extern double RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];
extern double RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];
extern double RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];
extern double RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max];

extern uint32_t RR_RARITY_COLORS[rr_rarity_id_max];
extern char const *RR_RARITY_NAMES[rr_rarity_id_max];
extern char const *RR_RARITY_SYMBOLS[rr_rarity_id_max];

struct rr_maze_grid
{
#ifdef RR_SERVER
    uint8_t (*spawn_function)();
    uint32_t spawn_timer;
    uint32_t player_count;
    uint32_t grid_points;
    float local_difficulty;
    float overload_factor;
#endif
    uint8_t value;
    float difficulty;
};

struct rr_spawn_zone
{
    float x;
    float y;
};

struct rr_checkpoint
{
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
    uint32_t spawn_x;
    uint32_t spawn_y;
    uint32_t min_level;
};

struct rr_maze_declaration
{
    uint32_t maze_dim;
    float grid_size;
    struct rr_maze_grid *maze;
    uint8_t checkpoint_count;
    struct rr_checkpoint checkpoints[16];
};

#define RR_DECLARE_MAZE(name, size)                                            \
    extern uint8_t RR_MAZE_TEMPLATE_##name[size / 2][size / 2];                \
    extern struct rr_maze_grid RR_MAZE_##name[size][size];

// RR_DECLARE_MAZE(HELL_CREEK, 54)
RR_DECLARE_MAZE(HELL_CREEK, 80)
RR_DECLARE_MAZE(BURROW, 4)
RR_DECLARE_MAZE(GARDEN, 80)
RR_DECLARE_MAZE(WAVE_HC, 10)
RR_DECLARE_MAZE(WAVE_GA, 10)
RR_DECLARE_MAZE(WAVE_OC, 10)
RR_DECLARE_MAZE(OCEAN, 80)
RR_DECLARE_MAZE(DESERT, 80)
RR_DECLARE_MAZE(HELL_CREEK_ANCIENT, 80)
RR_DECLARE_MAZE(HALLOWEEN, 80)

extern struct rr_maze_declaration RR_MAZES[rr_biome_id_max];
extern struct rr_maze_declaration RR_WAVE_MAZES[3];
extern struct rr_maze_declaration RR_ANCIENT_MAZES[3];

#define RR_WAVE_RADIUS_MIN (2048.0f)
#define RR_WAVE_RADIUS_GROWTH (256.0f)
#define RR_WAVE_RADIUS_MAX (5000.0f)

static inline float rr_wave_radius_for(uint32_t wave)
{
    float radius =
        RR_WAVE_RADIUS_MIN + (float)(wave - 1) * RR_WAVE_RADIUS_GROWTH;
    if (radius > RR_WAVE_RADIUS_MAX)
        radius = RR_WAVE_RADIUS_MAX;
    return radius;
}

static inline uint32_t rr_wave_outside_color(uint8_t biome)
{
    switch (biome)
    {
    case 0: return 0xff330f0b; // hell_creek
    case 1: return 0xff0d2313; // garden
    case 2: return 0xff0d1a2b; // ocean
    case 3: return 0xff3d2b1a; // desert
    case 4: return 0xff16141f; // halloween
    default: return 0xff101820;
    }
}

extern uint8_t RR_GLOBAL_BIOME;

extern double RR_BASE_CRAFT_CHANCES[rr_rarity_id_max - 1];
extern double RR_CRAFT_CHANCES[rr_rarity_id_max - 1];

#define RR_CRAFT_LUCK_PER_FAIL 0.05

void rr_static_data_init();

double xp_to_reach_level(uint32_t);
uint32_t level_from_xp(double);
