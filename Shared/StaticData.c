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

#include <Shared/StaticData.h>

#include <math.h>
#include <stdio.h>

#include <Shared/Utilities.h>

// clang-format off
struct rr_petal_base_stat_scale const offensive[rr_rarity_id_max] = {
    {4.0, 1.0},
    {6.8, 2.0},
    {11.6, 4.0},
    {20.0, 8.0},
    {34.0, 16.0},
    {58.0, 48.0},
    {120.0, 200.0},
    {320.0, 1000.0},
    {1200.0, 6000.0},
    {4800.0, 24000.0},
};

float const RR_SHOVEL_COOLDOWN[rr_rarity_id_max] = {
    15.0f, 13.1f, 11.8f, 10.1f, 8.5f, 6.9f, 5.0f, 3.2f, 1.5f, 1.0f,
};

float const RR_SHOVEL_DURATION[rr_rarity_id_max] = {
    2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.5f, 3.5f, 6.0f, 8.0f,
};

float const RR_LENTIL_RANGE[rr_rarity_id_max] = {
    20.0f, 32.5f, 47.5f, 67.5f, 92.5f, 125.0f, 165.0f, 220.0f, 285.0f, 360.0f,
};

float const RR_PINCER_POISON_DAMAGE[rr_rarity_id_max] = {
    0, 45, 135, 405, 1215, 3645, 12000, 45000, 180000, 720000,
};

uint8_t const RR_PINCER_POISON_DURATION[rr_rarity_id_max] = {
    0, 10, 15, 20, 25, 30, 30, 35, 45, 50, // in 0.1 seconds
};

struct rr_petal_base_stat_scale const defensive[rr_rarity_id_max] = {
    {4.0, 1.0},
    {8.0, 1.7},
    {16.0, 2.9},
    {32.0, 5.0},
    {64.0, 8.5},
    {192.0, 14.5},
    {800.0, 35.0},
    {3200.0, 90.0},
    {16000.0, 300.0},
    {64000.0, 1200.0},
};

struct rr_petal_data RR_PETAL_DATA[rr_petal_id_max] = {
//   id                     min_rarity              scale        dmg      hp   clump   cd 2cd  count
    {rr_petal_id_none,      rr_rarity_id_common,    offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0,0,0}},
    {rr_petal_id_basic,     rr_rarity_id_common,    offensive, 10.0f,  15.0f,   0.0f,  50,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_pellet,    rr_rarity_id_common,    offensive,  8.0f,   5.0f,   0.0f,  13,  0, {1,2,2,3,3,5,6,6,7,7}},
    {rr_petal_id_fossil,    rr_rarity_id_common,    offensive,  5.0f, 150.0f,   0.0f, 100,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_stinger,   rr_rarity_id_common,    offensive, 70.0f,   3.0f,  10.0f, 150,  0, {1,1,1,1,1,3,5,5,6,6}},
    {rr_petal_id_berry,     rr_rarity_id_common,    offensive,  5.0f,   5.0f,  12.0f,  13,  0, {1,1,1,1,1,2,3,3,4,4}},
    {rr_petal_id_shell,     rr_rarity_id_common,    offensive, 10.0f,  16.0f,   0.0f,  50, 13, {1,1,1,1,1,2,3,3,4,4}},
    {rr_petal_id_peas,      rr_rarity_id_common,    offensive, 22.0f,  12.0f,   8.0f,  13, 12, {4,4,4,4,4,4,5,5,6,6}},
    {rr_petal_id_leaf,      rr_rarity_id_common,    offensive,  9.0f,   8.0f,   8.0f,  38,  0, {1,1,1,1,1,2,2,2,3,3}},
    {rr_petal_id_egg,       rr_rarity_id_common,    defensive,  1.0f,  25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_magnet,    rr_rarity_id_common,    defensive,  2.0f,  25.0f,   0.0f,  38,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_uranium,   rr_rarity_id_common,    offensive,  3.0f,  40.0f,   0.0f,  25, 25, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_feather,   rr_rarity_id_common,    defensive,  1.0f,   3.0f,   0.0f,  25,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_azalea,    rr_rarity_id_common,    defensive,  5.0f,  15.0f,  10.0f,  25, 50, {1,1,1,1,1,1,3,3,3,3}},
    {rr_petal_id_bone,      rr_rarity_id_common,    defensive,  2.5f,  25.0f,   0.0f,  68,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_web,       rr_rarity_id_common,    defensive,  5.0f,   5.0f,   0.0f,  50, 13, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_seed,      rr_rarity_id_legendary, defensive,  1.0f,  75.0f,   0.0f,  63, 13, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_gravel,    rr_rarity_id_common,    offensive,  9.0f,  20.0f,   0.0f,  20, 10, {1,2,2,2,3,3,4,4,5,5}},
    {rr_petal_id_club,      rr_rarity_id_common,    offensive,  2.0f,1200.0f,   0.0f, 200,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_crest,     rr_rarity_id_common,    offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0,0,0}},
    {rr_petal_id_droplet,   rr_rarity_id_common,    offensive, 15.0f,   5.0f,   0.0f,  37,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_beak,      rr_rarity_id_common,    defensive,  5.0f,   5.0f,   0.0f,  55,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_lightning, rr_rarity_id_common,    offensive,  7.0f,   1.0f,   0.0f,  63,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_third_eye, rr_rarity_id_legendary, offensive,  0.0f,   0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0,0,0}},
    {rr_petal_id_nest,      rr_rarity_id_legendary, defensive,  5.0f,  25.0f,   0.0f, 250, 13, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_fireball,  rr_rarity_id_common,    offensive,260.0f,   1.0f,   0.0f, 600,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_meat,      rr_rarity_id_common,    offensive,  0.0f,1600.0f,   0.0f, 188, 13, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_bubble,    rr_rarity_id_common,    defensive,  1.0f,  25.0f,   0.0f,  50,  3, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_meteor,    rr_rarity_id_common,    defensive,  0.0f,   0.0f,   0.0f,  75,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_mandible,  rr_rarity_id_common,    offensive,  5.0f,  10.0f,   0.0f,  75,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_wax,       rr_rarity_id_common,    offensive, 10.0f,  10.0f,  10.0f,  38,  0, {2,2,2,2,2,2,2,2,2,2}},
    {rr_petal_id_sand,      rr_rarity_id_common,    offensive, 15.0f,  10.0f,  10.0f,  37,  0, {4,4,4,4,4,4,4,4,4,4}},
    {rr_petal_id_mint,        rr_rarity_id_common,  offensive, 5.0f,  10.0f,  10.0f,  50, 25, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_hornet_egg,  rr_rarity_id_common,  offensive, 3.0f,  25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_honeybee_egg,rr_rarity_id_common,  defensive, 1.0f,  25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_sawblade,    rr_rarity_id_ancient, offensive,22.0f,  30.0f,   0.0f,  63,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_rock,        rr_rarity_id_common,  offensive,9.0f,  100.0f,   0.0f, 100,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_stick,       rr_rarity_id_common,  defensive, 1.0f,  10.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_mjolnir,     rr_rarity_id_omega,   offensive,35.0f,  1020.5f,   0.0f,  125,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_moon,        rr_rarity_id_ancient, offensive,2.0f,  3200.0f,   0.0f,  900,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_cactus,        rr_rarity_id_common,   defensive, 1.0f,  15.0f,   0.0f,  50,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_cactus_golden, rr_rarity_id_common,   defensive, 2.0f,  25.0f,   0.0f,  50,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_fangs,         rr_rarity_id_common,   offensive,20.0f,  15.0f,  10.0f,  60,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_sponge,        rr_rarity_id_common,   defensive, 5.0f,  25.0f,   0.0f,  60,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_cotton,        rr_rarity_id_common,   defensive, 1.0f,  30.0f,   0.0f,  50,  0, {1,1,1,1,1,1,1,1,2,2}},
    {rr_petal_id_missle,        rr_rarity_id_common,   offensive, 10.0f, 16.0f,   0.0f,  50, 13, {1,1,1,1,1,2,3,3,4,4}},
    {rr_petal_id_staff,         rr_rarity_id_common,   defensive, 1.0f,  20.0f,  12.0f,  50,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_hell_star,     rr_rarity_id_legendary, offensive, 10.0f, 15.0f,   0.0f,  15,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_crown,         rr_rarity_id_common,   defensive,  0.0f, 25.0f,   0.0f, 150,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_totem,         rr_rarity_id_mythic,   defensive,  1.0f, 15.0f,   0.0f,   0,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_soil,          rr_rarity_id_common,   defensive, 10.0f, 15.0f,   0.0f,  50,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_shovel,        rr_rarity_id_common,   defensive,  2.0f, 15.0f,   0.0f, 375,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_corn,          rr_rarity_id_common,   offensive,  5.0f,100.0f,   0.0f, 100,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_rice,          rr_rarity_id_common,   offensive,  6.0f, 15.0f,   0.0f,   2,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_chitin,        rr_rarity_id_common,   defensive,  5.0f, 15.0f,  10.0f,  25, 50, {1,1,1,1,1,1,3,3,3,3}},
    {rr_petal_id_beetle_egg,    rr_rarity_id_common,   defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_crown_pharaoh, rr_rarity_id_common,   offensive,  0.0f,  0.0f,   0.0f,   0,  0, {0,0,0,0,0,0,0,0,0,0}},
    {rr_petal_id_pincer,        rr_rarity_id_common,   offensive, 15.0f, 22.5f,  10.0f,  50,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_iris,          rr_rarity_id_common,   offensive,  7.0f, 10.5f,  10.0f,  50,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_ant_egg,       rr_rarity_id_common,   defensive,  1.0f, 25.0f,  10.0f,  25,100, {4,4,4,4,4,4,5,5,6,6}},
    {rr_petal_id_antfire_egg,   rr_rarity_id_common,   defensive,  1.0f, 25.0f,  10.0f,  25,100, {4,4,4,4,4,4,5,5,6,6}},
    {rr_petal_id_candy_h,       rr_rarity_id_common,   offensive, 19.5f, 10.0f,  10.0f,  37,  0, {4,4,4,4,4,4,4,4,4,4}},
    {rr_petal_id_scythe,        rr_rarity_id_common,   offensive,140.0f,  3.0f,  10.0f, 120,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_spinosaurus_egg,rr_rarity_id_common,  defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_mimic,         rr_rarity_id_exotic,   offensive,  1.0f,  1.0f,  10.0f,  25,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_lentil,        rr_rarity_id_common,   offensive,  5.0f, 12.0f,  10.0f,  40,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_soul_splitter, rr_rarity_id_ancient,  defensive,  0.0f, 100.0f, 10.0f,  25,  0, {0,0,0,0,0,0,0,0,0,0}},
    {rr_petal_id_snowflake,     rr_rarity_id_common,   offensive, 18.0f, 22.5f,  10.0f,  50,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_boulder,       rr_rarity_id_common,   defensive, 45.0f, 45.0f,  10.0f,  25,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_elemental,     rr_rarity_id_common,   defensive, 30.0f, 30.0f,  10.0f,  25,  0, {1,1,1,1,1,1,1,1,1,1}},
    {rr_petal_id_ice_dragon_egg,       rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_fire_dragon_egg,      rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_lightning_dragon_egg, rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_earth_dragon_egg,     rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_rainbow_dragon_egg,   rr_rarity_id_common, defensive,  1.0f, 35.0f,  12.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_mosasaurus_egg,       rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_elasmosaurus_egg,     rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_shonisaurus_egg,      rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
    {rr_petal_id_tarbosaurus_egg,      rr_rarity_id_common, defensive,  1.0f, 25.0f,  10.0f,  25,100, {3,3,3,2,2,2,1,1,1,1}},
};    

char const *RR_PETAL_NAMES[rr_petal_id_max] = {
    "Secret",   "Petal",     "Pellet",    "Fossil", "Stinger",  "Berry",   "Shell",
    "Peas",     "Leaf",      "T-Rex Egg", "Magnet", "Uranium",  "Feather", "Azalea",
    "Bone",     "Web",       "Seed",      "Gravel", "Club",     "Crest",   "Droplet",
    "Beak",     "Lightning", "Third Eye", "Nest",   "Fireball", "Meat",    "Bubble",
    "Meteor",   "Mandible",  "Wax",       "Sand",   "Mint",
    "Hornet Egg", "Honeybee Egg",
    "Sawblade",
    "Rock",
    "Stick",
    "Mjolnir",
    "Moon",
    "Cactus",
    "Cactus Golden",
    "Fangs",
    "Sponge",
    "Cotton",
    "Missle",
    "Staff",
    "HellStar",
    "Crown",
    "Totem",
    "Soil",
    "Shovel",
    "Corn",
    "Rice",
    "Chitin",
    "Beetle Egg",
    "Crown Pharaoh",
    "Pincer",
    "Iris",
    "Ant Egg",
    "Fire Ant Egg",
    "CandyH",
    "Scythe",
    "Spinosaurus Egg",
    "Mimic",
    "Lentil",
    "Soul Splitter",
    "Snowflake",
    "Boulder",
    "Elemental",
    "Ice Dragon Egg",
    "Fire Dragon Egg",
    "Lightning Dragon Egg",
    "Earth Dragon Egg",
    "Rainbow Dragon Egg",
    "Mosasaurus Egg",
    "Elasmosaurus Egg",
    "Shonisaurus Egg",
    "Tarbosaurus Egg",
};
    
char const *RR_PETAL_DESCRIPTIONS[rr_petal_id_max] = {
    0,
    "It's just a petal",
    "Low damage, but there's lots",
    "It came from a dino",
    "Ow that hurts",
    "Gives your other petals more energy",
    "Poor snail",
    "Splits in 4. Or maybe 5 if you're a pro",
    "Heals you gradually",
    "Spawns a pet dinosaur to protect you",
    "Increases loot pickup radius. Stacks diminishingly",
    "Does damage to the owner and enemies in a large range",
    "It's so light it increases your movement speed. Stacks diminishingly",
    "It heals you",
    "Gives the player armor. Stacks diminishingly",
    "It slows everything down",
    "What does this one do",
    "Tiny rocks that stay on the ground and trip dinos",
    "Heavy and sturdy",
    "Increases your maximum vision range. Stacks diminishingly",
    "This mysterious petal reverses your petal rotation",
    "Stuns mobs and prevents them from moving",
    "A stunning display",
    "Your petals hate it and want to move further away. Stacks diminishingly",
    "Home sweet home",
    "Nice ball bro",
    "Meat meta",
    "Pop and you're gone. Does not stack",
    "Spawns a pet meteor to protect you",
    "Does more damage if target hp is below 50%",
    "Made by the bees",
    "Very fine",
    "Remember to feed your pets",
    "Spawns a pet hornet to protect you",
    "Spawns a pet honeybee to protect you",
    "Spinning disc of teeth",
    "Heavy and blunt",
    "Pointy and fast",
    "The hammer of thunder",
    "Mysterious and pale",
    "Spiky and defensive",
    "Spiky and golden",
    "Heals based on damage dealt by this petal",
    "Spreads damage taken by the flower over a period of time.\nIf destroyed, deals remaining damage all at once.",
    "Absorbs damage taken by the flower",
    "A homing missile",
    "Buffs your pets' speed and damage.\nRight-click to call them back.",
    "You will no longer be yourself.",
    "The crown shields the noble flower.\nIncreases the reload speed and movement speed of nearby allies,\ngranting each of them an extra basic petal.\nHell form crown extends to the whole squad.",
    "Grants health regeneration for 15 seconds each time you kill a mob. Each stack has its own timer.\nKilling multiple mobs stacks the regeneration, up to 10 stacks.",
    "Increases your flower size. Stacks",
    "Dig in! Turns you invisible, ignored by mobs and able to pass through everything for a short time.",
    "It's corny, but tough as a rock and sharp as a fossil.",
    "Tiny, quick, and relentless. Always back for more.",
    "Heals half as much as azalea, but the other half lingers as a fading shell.",
    "Spawns a pet beetle to protect you",
    "The crown of the beetle king.\nWear it proudly on your flower.",
    "A scorpion's claw. Poisons prey and pins it down.",
    "A toxic bloom that drips with deadly venom.",
    "Spawns a pet soldier ant to protect you. The egg is guarded by the nest.",
    "Spawns a pet soldier fire ant to protect you. The egg is guarded by the nest.",
    "Sweet and festive Halloween candy that packs a punch.",
    "A razor-sharp reaper's scythe with extended reach.",
    "Spawns a pet Spinosaurus to protect you.",
    "Copies the petal to its left in your loadout.",
    "Increases petal attraction range towards enemies.",
    "Splits your soul into two controllable bodies.",
    "A crystalline snowflake petal. Deals 20% more damage than pincer and freezes enemies with intense slow.",
    "A heavy earth dragon boulder. Infuses the earth's mantle with 50% more durability and strength than fossil.",
    "The legendary 4-elemental star. Burns, poisons, heals, increases speed, and zaps nearby foes with chain lightning.",
    "Spawns a loyal Ice Wyvern pet to protect you.",
    "Spawns a loyal Fire Wyvern pet to protect you.",
    "Spawns a loyal Lightning Wyvern pet to protect you.",
    "Spawns a loyal Earth Wyvern pet to protect you.",
    "Spawns the almighty Rainbow Wyvern pet with radiant white aura to protect you.",
    "Spawns a pet Mosasaurus to protect you.",
    "Spawns a pet Elasmosaurus to protect you.",
    "Spawns a pet Shonisaurus to protect you.",
    "Spawns a pet Tarbosaurus to protect you.",
};

struct rr_mob_data RR_MOB_DATA[rr_mob_id_max] = {
//   id                                     min_rarity  max_rarity              hp dmg    rad  ai_passive_rarity    ai_neutral_rarity    ai_aggro_rarity       loot
    {rr_mob_id_triceratops,        rr_rarity_id_common, rr_rarity_id_max - 1,  45, 15, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_leaf,    RR_DROP_RATE_RARE},{rr_petal_id_fossil,    RR_DROP_RATE_EPIC}}},
    {rr_mob_id_trex,               rr_rarity_id_common, rr_rarity_id_max - 1,  40, 25, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_stinger, RR_DROP_RATE_LEGENDARY},{rr_petal_id_egg,       RR_DROP_RATE_EPIC},{rr_petal_id_meat, RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_fern,               rr_rarity_id_common, rr_rarity_id_max - 1,  10,  5, 24.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_leaf,     RR_DROP_RATE_RARE},{rr_petal_id_azalea,    RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_tree,               rr_rarity_id_common, rr_rarity_id_max - 1, 100,  5, 64.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_leaf,     2.5},{rr_petal_id_peas,      2.5},{rr_petal_id_seed,      RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_pteranodon,         rr_rarity_id_common, rr_rarity_id_max - 1,  40, 15, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_rare,    {{rr_petal_id_shell,   RR_DROP_RATE_EPIC},{rr_petal_id_beak,      RR_DROP_RATE_RARE},{rr_petal_id_nest,      RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_dakotaraptor,       rr_rarity_id_common, rr_rarity_id_max - 1,  35, 10, 25.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_epic,    {{rr_petal_id_crest,    RR_DROP_RATE_RARE},{rr_petal_id_feather,    RR_DROP_RATE_RARE},{rr_petal_id_pellet,    RR_DROP_RATE_EPIC}}},
    {rr_mob_id_pachycephalosaurus, rr_rarity_id_common, rr_rarity_id_max - 1,  35, 20, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_fossil,   RR_DROP_RATE_RARE},{rr_petal_id_berry,      RR_DROP_RATE_RARE},{rr_petal_id_web,       RR_DROP_RATE_EPIC}}},
    {rr_mob_id_ornithomimus,       rr_rarity_id_common, rr_rarity_id_max - 1,  25, 10, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_feather,  RR_DROP_RATE_RARE},{rr_petal_id_droplet,   RR_DROP_RATE_EPIC},{rr_petal_id_pellet,     RR_DROP_RATE_RARE}}},
    {rr_mob_id_ankylosaurus,       rr_rarity_id_common, rr_rarity_id_max - 1,  50, 10, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_club,    RR_DROP_RATE_RARE},{rr_petal_id_gravel,     RR_DROP_RATE_EPIC},{rr_petal_id_bubble,     RR_DROP_RATE_RARE}}},
    {rr_mob_id_meteor,             rr_rarity_id_common, rr_rarity_id_max - 1, 100, 10, 32.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_magnet,   RR_DROP_RATE_COMMON},{rr_petal_id_uranium,   RR_DROP_RATE_EPIC},{rr_petal_id_fireball,   1.0},{rr_petal_id_meteor, 2.0}}},
    {rr_mob_id_quetzalcoatlus,     rr_rarity_id_common, rr_rarity_id_max - 1,  65, 20, 28.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,  {{rr_petal_id_beak,    RR_DROP_RATE_EPIC},{rr_petal_id_fossil,     RR_DROP_RATE_RARE},{rr_petal_id_lightning, RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_edmontosaurus,      rr_rarity_id_common, rr_rarity_id_max - 1,  50, 15, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_bone,    RR_DROP_RATE_MYTHIC},{rr_petal_id_fossil,     RR_DROP_RATE_RARE},{rr_petal_id_third_eye, RR_DROP_RATE_EPIC}}},
    {rr_mob_id_worker_ant,         rr_rarity_id_common, rr_rarity_id_max - 1,  10, 10, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_corn,   RR_DROP_RATE_RARE},{rr_petal_id_leaf,       RR_DROP_RATE_RARE}}},
    {rr_mob_id_hornet,             rr_rarity_id_common, rr_rarity_id_max - 1,  28, 25, 25.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_common,   {{rr_petal_id_stinger,  RR_DROP_RATE_EPIC},{rr_petal_id_crest,     RR_DROP_RATE_EPIC}}},
    {rr_mob_id_dragonfly,          rr_rarity_id_common, rr_rarity_id_max - 1,  20, 10, 25.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_pellet,   RR_DROP_RATE_RARE},{rr_petal_id_magnet, RR_DROP_RATE_EPIC}}},
    {rr_mob_id_honeybee,           rr_rarity_id_common, rr_rarity_id_max - 1,  12, 25, 22.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_wax,     RR_DROP_RATE_EPIC},{rr_petal_id_stinger,   RR_DROP_RATE_EPIC}}},
    {rr_mob_id_beehive,            rr_rarity_id_common, rr_rarity_id_max - 1,   0,  0, 30.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_wax,     RR_DROP_RATE_EPIC},{rr_petal_id_azalea,    RR_DROP_RATE_EPIC}}},
    {rr_mob_id_spider,             rr_rarity_id_common, rr_rarity_id_max - 1,  20, 25, 25.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_web,      RR_DROP_RATE_RARE},{rr_petal_id_third_eye,    RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_house_centipede,    rr_rarity_id_common, rr_rarity_id_max - 1,  25, 10, 23.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_peas,     RR_DROP_RATE_RARE},{rr_petal_id_sand,      RR_DROP_RATE_EPIC}}},
    {rr_mob_id_lanternfly,         rr_rarity_id_common, rr_rarity_id_max - 1,  20, 10, 25.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_mint,     RR_DROP_RATE_RARE},{rr_petal_id_sand,      RR_DROP_RATE_EPIC}}},
    {rr_mob_id_sandstorm,          rr_rarity_id_common, rr_rarity_id_max - 1,  60, 37.5f, 40.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_rock,    RR_DROP_RATE_RARE},{rr_petal_id_sand,      RR_DROP_RATE_RARE},{rr_petal_id_stick,   RR_DROP_RATE_EPIC}}},
    {rr_mob_id_kelp,               rr_rarity_id_common, rr_rarity_id_max - 1,  10,  5, 24.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_leaf,     RR_DROP_RATE_RARE},{rr_petal_id_azalea,    RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_king_mackarel,      rr_rarity_id_common, rr_rarity_id_max - 1,  35, 15, 28.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_shell,   RR_DROP_RATE_EPIC},{rr_petal_id_bubble,    RR_DROP_RATE_RARE},{rr_petal_id_meat,     RR_DROP_RATE_LEGENDARY}}},
    {rr_mob_id_seagull,            rr_rarity_id_common, rr_rarity_id_max - 1,  20, 10, 22.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_feather,  RR_DROP_RATE_RARE},{rr_petal_id_beak,      RR_DROP_RATE_RARE},{rr_petal_id_nest,     RR_DROP_RATE_LEGENDARY}}},
    {rr_mob_id_sea_snail,          rr_rarity_id_common, rr_rarity_id_max - 1,  50,  8, 30.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_shell,    RR_DROP_RATE_RARE},{rr_petal_id_bubble,    RR_DROP_RATE_EPIC}}},
    {rr_mob_id_pectinodon,         rr_rarity_id_common, rr_rarity_id_max - 1,  30, 12, 25.0f, rr_rarity_id_common, rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_fossil,   RR_DROP_RATE_RARE},{rr_petal_id_berry,     RR_DROP_RATE_RARE},{rr_petal_id_web,      RR_DROP_RATE_EPIC}}},
    {rr_mob_id_shonisaurus,        rr_rarity_id_common, rr_rarity_id_max - 1,  40, 25, 40.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_droplet, RR_DROP_RATE_COMMON},{rr_petal_id_fangs, RR_DROP_RATE_UNCOMMON},{rr_petal_id_stinger, RR_DROP_RATE_UNCOMMON},{rr_petal_id_shonisaurus_egg, RR_DROP_RATE_RARE}}},
    {rr_mob_id_worker_fire_ant,    rr_rarity_id_common, rr_rarity_id_max - 1,  10, 20, 20.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_corn,   RR_DROP_RATE_RARE},{rr_petal_id_mandible,  RR_DROP_RATE_EPIC}}},
    {rr_mob_id_soldier_ant,        rr_rarity_id_common, rr_rarity_id_max - 1,  15, 15, 20.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_common,  {{rr_petal_id_pellet,   RR_DROP_RATE_RARE},{rr_petal_id_mandible,  RR_DROP_RATE_RARE},{rr_petal_id_leaf,     RR_DROP_RATE_EPIC}}},
    {rr_mob_id_soldier_fire_ant,   rr_rarity_id_common, rr_rarity_id_max - 1,  15, 30, 20.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_common,  {{rr_petal_id_pellet,   RR_DROP_RATE_RARE},{rr_petal_id_mandible,  RR_DROP_RATE_RARE},{rr_petal_id_leaf,     RR_DROP_RATE_EPIC}}},
    {rr_mob_id_baby_ant,           rr_rarity_id_common, rr_rarity_id_max - 1,   7,  5, 18.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_rice,    RR_DROP_RATE_EPIC},{rr_petal_id_chitin,  RR_DROP_RATE_EPIC},{rr_petal_id_leaf,    RR_DROP_RATE_RARE},{rr_petal_id_pellet,  RR_DROP_RATE_EPIC}}},
    {rr_mob_id_baby_fire_ant,      rr_rarity_id_common, rr_rarity_id_max - 1,   7, 10, 18.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_rice,    RR_DROP_RATE_EPIC},{rr_petal_id_chitin,  RR_DROP_RATE_EPIC},{rr_petal_id_mandible, RR_DROP_RATE_EPIC},{rr_petal_id_pellet,  RR_DROP_RATE_EPIC}}},
    {rr_mob_id_queen_ant,          rr_rarity_id_common, rr_rarity_id_max - 1,  45, 15, 59.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_common,  {{rr_petal_id_leaf,      RR_DROP_RATE_UNCOMMON},{rr_petal_id_ant_egg, RR_DROP_RATE_RARE}}},
    {rr_mob_id_queen_fire_ant,     rr_rarity_id_common, rr_rarity_id_max - 1,  45, 30, 59.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_common,  {{rr_petal_id_mandible, RR_DROP_RATE_UNCOMMON},{rr_petal_id_antfire_egg, RR_DROP_RATE_RARE}}},
    {rr_mob_id_ant_hole,           rr_rarity_id_common, rr_rarity_id_max - 1, 120,  5, 52.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_mandible,  RR_DROP_RATE_UNCOMMON},{rr_petal_id_soil,  RR_DROP_RATE_RARE},{rr_petal_id_shovel,  RR_DROP_RATE_RARE}}},
    {rr_mob_id_ant_fire_hole,      rr_rarity_id_common, rr_rarity_id_max - 1, 120, 10, 52.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_mandible,  RR_DROP_RATE_UNCOMMON},{rr_petal_id_soil,  RR_DROP_RATE_RARE},{rr_petal_id_shovel,  RR_DROP_RATE_RARE}}},
    {rr_mob_id_ant_egg,            rr_rarity_id_common, rr_rarity_id_max - 1,   7,  2, 22.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_chitin,  RR_DROP_RATE_RARE},{rr_petal_id_ant_egg, RR_DROP_RATE_RARE}}},
    {rr_mob_id_ant_fire_egg,       rr_rarity_id_common, rr_rarity_id_max - 1,   7,  3, 22.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_chitin,  RR_DROP_RATE_RARE},{rr_petal_id_antfire_egg, RR_DROP_RATE_RARE}}},
    {rr_mob_id_whirlpool,          rr_rarity_id_common, rr_rarity_id_max - 1,  54, 18, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_sand,    RR_DROP_RATE_RARE},{rr_petal_id_stick,   RR_DROP_RATE_EPIC},{rr_petal_id_droplet, RR_DROP_RATE_UNCOMMON},{rr_petal_id_sponge, RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_beetle,             rr_rarity_id_common, rr_rarity_id_max - 1,  40, 25, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_beetle_egg, RR_DROP_RATE_RARE}}},
    {rr_mob_id_scorpion,           rr_rarity_id_common, rr_rarity_id_max - 1,  40, 25, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_stinger, RR_DROP_RATE_EPIC},{rr_petal_id_sand, RR_DROP_RATE_EPIC},{rr_petal_id_pincer, RR_DROP_RATE_EPIC},{rr_petal_id_iris, RR_DROP_RATE_EPIC}}},
    {rr_mob_id_cactus,             rr_rarity_id_common, rr_rarity_id_max - 1, 37.5f, 25, 30.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_cactus,  RR_DROP_RATE_RARE},{rr_petal_id_stinger, RR_DROP_RATE_EPIC},{rr_petal_id_sand, RR_DROP_RATE_EPIC}}, 56.3f, 60.0f},
    {rr_mob_id_rock,               rr_rarity_id_common, rr_rarity_id_max - 1, 50.0f,  8, 20.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_rock,    RR_DROP_RATE_UNCOMMON},{rr_petal_id_moon,    RR_DROP_RATE_MYTHIC}}, 101.0f, 25.0f},
    {rr_mob_id_boulder,            rr_rarity_id_common, rr_rarity_id_max - 1, 50.0f,  8, 50.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_rock,    RR_DROP_RATE_COMMON},{rr_petal_id_moon,    RR_DROP_RATE_LEGENDARY}}, 101.0f, 75.0f},
    {rr_mob_id_square,             rr_rarity_id_common, rr_rarity_id_max - 1, 37.5f,  5, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{0, 0}}, 56.3f, 0.0f},
    {rr_mob_id_florr_hornet,       rr_rarity_id_common, rr_rarity_id_max - 1, 37.5f, 25, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_rare,   {{rr_petal_id_stinger, RR_DROP_RATE_EPIC},{rr_petal_id_crest, RR_DROP_RATE_EPIC}}, 56.3f, 0.0f},
    {rr_mob_id_florr_bee,          rr_rarity_id_common, rr_rarity_id_max - 1, 37.5f, 25, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{rr_petal_id_wax, RR_DROP_RATE_EPIC},{rr_petal_id_stinger, RR_DROP_RATE_EPIC}}, 56.3f, 0.0f},
    {rr_mob_id_beetle_mummy,      rr_rarity_id_common, rr_rarity_id_max - 1,  56, 20, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_beetle_egg, RR_DROP_RATE_RARE},{rr_petal_id_lentil, RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_beetle_king,       rr_rarity_id_common, rr_rarity_id_max - 1,  80, 37.5f, 36.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_beetle_egg, RR_DROP_RATE_UNCOMMON},{rr_petal_id_crown_pharaoh, RR_DROP_RATE_RARE}}},
    {rr_mob_id_elasmosaurus,      rr_rarity_id_common, rr_rarity_id_max - 1,  46, 28.75f, 34.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_droplet, RR_DROP_RATE_UNCOMMON},{rr_petal_id_fangs, RR_DROP_RATE_RARE},{rr_petal_id_stinger, RR_DROP_RATE_RARE},{rr_petal_id_elasmosaurus_egg, RR_DROP_RATE_EPIC}}},
    {rr_mob_id_diplodocus,        rr_rarity_id_common, rr_rarity_id_max - 1, 120, 25.0f,  48.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
    {rr_mob_id_pumpkin,           rr_rarity_id_common, rr_rarity_id_max - 1, 120,  5.0f,  32.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_lentil, RR_DROP_RATE_RARE}}},
    {rr_mob_id_dodo,              rr_rarity_id_common, rr_rarity_id_max - 1,  15,  7.5f,  22.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_max,     {{0, 0}}},
    {rr_mob_id_mosasaurus,        rr_rarity_id_common, rr_rarity_id_max - 1,  53, 33.0f,  50.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_droplet, RR_DROP_RATE_UNCOMMON},{rr_petal_id_fangs, RR_DROP_RATE_RARE},{rr_petal_id_stinger, RR_DROP_RATE_RARE},{rr_petal_id_mosasaurus_egg, RR_DROP_RATE_EPIC}}},
    {rr_mob_id_tarbosaurus,       rr_rarity_id_common, rr_rarity_id_max - 1,  34, 25.0f,  27.36f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_stinger, RR_DROP_RATE_LEGENDARY},{rr_petal_id_tarbosaurus_egg, RR_DROP_RATE_EPIC},{rr_petal_id_meat, RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_gravestone,        rr_rarity_id_common, rr_rarity_id_max - 1, 120, 10.0f,  38.4f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_rock, RR_DROP_RATE_COMMON},{rr_petal_id_sand, RR_DROP_RATE_COMMON},{rr_petal_id_candy_h, RR_DROP_RATE_COMMON},{rr_petal_id_mimic, RR_DROP_RATE_RARE}}},
    {rr_mob_id_ghost,             rr_rarity_id_common, rr_rarity_id_max - 1,  75,  2.5f,  31.2f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{0, 0}}},
    {rr_mob_id_fossil,            rr_rarity_id_common, rr_rarity_id_max - 1,  65, 20.0f,  28.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_fossil, RR_DROP_RATE_UNCOMMON},{rr_petal_id_bone, RR_DROP_RATE_RARE}}},
    {rr_mob_id_jack,                 rr_rarity_id_common, rr_rarity_id_max - 1, 120, 32.5f, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_candy_h, RR_DROP_RATE_COMMON},{rr_petal_id_scythe, RR_DROP_RATE_EPIC},{rr_petal_id_mimic, RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_pumpkin_candy_bucket, rr_rarity_id_common, rr_rarity_id_max - 1, 120,  5.0f, 32.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_candy_h, RR_DROP_RATE_COMMON},{rr_petal_id_lentil, RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_halloween_bat,        rr_rarity_id_common, rr_rarity_id_max - 1,  32, 25.0f, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_fangs, RR_DROP_RATE_RARE},{rr_petal_id_candy_h, RR_DROP_RATE_UNCOMMON},{rr_petal_id_lentil, RR_DROP_RATE_COMMON}}},
    {rr_mob_id_halloween_spider,     rr_rarity_id_common, rr_rarity_id_max - 1,  32, 25.0f, 30.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_web, RR_DROP_RATE_RARE},{rr_petal_id_berry, RR_DROP_RATE_EPIC},{rr_petal_id_candy_h, RR_DROP_RATE_UNCOMMON}}},
    {rr_mob_id_spinosaurus,          rr_rarity_id_common, rr_rarity_id_max - 1,  48, 30.0f, 32.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_stinger, RR_DROP_RATE_LEGENDARY},{rr_petal_id_spinosaurus_egg, RR_DROP_RATE_EPIC},{rr_petal_id_meat, RR_DROP_RATE_MYTHIC}}},
    {rr_mob_id_velociraptor,         rr_rarity_id_common, rr_rarity_id_max - 1,  30, 18.75f, 14.4f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_epic,    {{rr_petal_id_crest, RR_DROP_RATE_RARE * 1.2f},{rr_petal_id_feather, RR_DROP_RATE_RARE * 1.2f},{rr_petal_id_pellet, RR_DROP_RATE_EPIC * 1.2f}}},
    {rr_mob_id_ice_dragon,          rr_rarity_id_common, rr_rarity_id_max - 1, 120, 75.0f, 40.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_snowflake, RR_DROP_RATE_COMMON},{rr_petal_id_ice_dragon_egg, RR_DROP_RATE_EPIC},{rr_petal_id_bubble, RR_DROP_RATE_RARE}}},
    {rr_mob_id_fire_dragon,         rr_rarity_id_common, rr_rarity_id_max - 1, 120, 75.0f, 40.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_fireball, RR_DROP_RATE_COMMON},{rr_petal_id_fire_dragon_egg, RR_DROP_RATE_EPIC},{rr_petal_id_meat, RR_DROP_RATE_RARE}}},
    {rr_mob_id_lightning_dragon,    rr_rarity_id_common, rr_rarity_id_max - 1, 120, 75.0f, 40.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_lightning, RR_DROP_RATE_COMMON},{rr_petal_id_lightning_dragon_egg, RR_DROP_RATE_EPIC},{rr_petal_id_third_eye, RR_DROP_RATE_RARE}}},
    {rr_mob_id_earth_dragon,        rr_rarity_id_common, rr_rarity_id_max - 1, 120, 75.0f, 40.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_boulder, RR_DROP_RATE_COMMON},{rr_petal_id_earth_dragon_egg, RR_DROP_RATE_EPIC},{rr_petal_id_rock, RR_DROP_RATE_RARE}}},
    {rr_mob_id_rainbow_dragon,      rr_rarity_id_common, rr_rarity_id_max - 1, 480, 300.0f, 56.0f, rr_rarity_id_common, rr_rarity_id_common, rr_rarity_id_unusual, {{rr_petal_id_elemental, RR_DROP_RATE_RARE},{rr_petal_id_ice_dragon_egg, RR_DROP_RATE_COMMON},{rr_petal_id_rainbow_dragon_egg, RR_DROP_RATE_MYTHIC},{rr_petal_id_fire_dragon_egg, RR_DROP_RATE_COMMON}}},
    {rr_mob_id_bubble,              rr_rarity_id_common, rr_rarity_id_max - 1,  7.0f,  5.0f, 72.0f, rr_rarity_id_max,    rr_rarity_id_max,    rr_rarity_id_max,     {{rr_petal_id_droplet, RR_DROP_RATE_UNCOMMON},{rr_petal_id_bubble, RR_DROP_RATE_RARE}}},
};

char const *RR_MOB_NAMES[rr_mob_id_max] = {
"Triceratops","T-Rex","Fern","Tree","Pteranodon","Dakotaraptor",
"Pachycephalosaurus","Ornithomimus","Ankylosaurus","Meteor",
"Quetzalcoatlus","Edmontosaurus","Worker Ant","Hornet","Dragonfly",
"Honeybee","Beehive","Spider","House Centipede","Lanternfly","Sandstorm",
"Kelp","King Mackarel","Seagull","Sea Snail","Pectinodon","Shonisaurus",
"Fire Worker Ant","Soldier Ant","Fire Soldier Ant","Baby Ant","Fire Baby Ant",
"Queen Ant","Fire Queen Ant","Ant Hole","Fire Ant Hole","Ant Egg","Fire Ant Egg",
"Whirlpool","Beetle","Scorpion","Cactus","Rock","Boulder",
"Square","Florr Hornet","Florr Bee","Beetle Mummy","Beetle King Egypt",
"Elasmosaurus","Diplodocus","Pumpkin","Dodo","Mosasaurus","Tarbosaurus",
"Gravestone","Ghost","Fossil","Jack-o'-Lantern","Pumpkin Candy Bucket",
"Halloween Bat","Halloween Spider",
"Spinosaurus","Velociraptor",
"Ice Dragon","Fire Dragon","Lightning Dragon","Earth Dragon","Rainbow Dragon",
"Bubble"
};

char const *RR_MOB_DESCRIPTIONS[rr_mob_id_max] = {
    // 0: Triceratops
    "Thick armored frill and [#ffd700]three lethal horns[] to repel predators.\n"
    "Charges forward when provoked.",

    // 1: T-Rex
    "[#ff5555]Apex predator[] of Hell Creek with bone-crushing jaws.\n"
    "Fast, aggressive, and relentless.",

    // 2: Fern
    "A prehistoric plant harboring [#55ff55]nutritious green petals[].\n"
    "Spreads peacefully across ancient soil.",

    // 3: Tree
    "Towering prehistoric tree providing shade and [#55ff55]vital foliage[].\n"
    "Sturdy trunk with high durability.",

    // 4: Pteranodon
    "Glides through the sky and dives with a [#4fd1ff]sharp beak[].\n"
    "Defended by durable shell plating.",

    // 5: Dakotaraptor
    "Swift and cunning pack hunter with [#ff5555]deadly sickle claws[].\n"
    "Strikes with burst agility.",

    // 6: Pachycephalosaurus
    "A thick-skulled herbivore built for [#ff9f43]bone-shattering headbutts[].\n"
    "Deals heavy knockback upon impact.",

    // 7: Ornithomimus
    "One of the [#4fd1ff]fastest runners[] of the prehistoric world.\n"
    "Flees quickly when threatened.",

    // 8: Ankylosaurus
    "A living fortress with dense bone plates and a [#a4b0be]crushing tail club[].\n"
    "High defense against attacks.",

    // 9: Meteor
    "A fiery cosmic fragment burning with [#ff9f43]destructive heat[].\n"
    "Emits blazing ember particles.",

    // 10: Quetzalcoatlus
    "Colossal pterosaur with a massive wingspan.\n"
    "Dominates the airspace with [#ffd700]sheer aerial presence[].",

    // 11: Edmontosaurus
    "A giant duck-billed herbivore with [#a4b0be]natural damage reduction[].\n"
    "Travels in resilient herds.",

    // 12: Worker Ant
    "Hardworking gatherer of the colony.\n"
    "Carries [#55ff55]soil and seeds[] back to the nest.",

    // 13: Hornet
    "Fierce and hostile flier that launches [#ff5555]guided stinger missiles[].\n"
    "Attacks intruders on sight.",

    // 14: Dragonfly
    "Master of aerial maneuverability with rapid-flapping wings.\n"
    "Hovers and [#4fd1ff]darts with extreme speed[].",

    // 15: Honeybee
    "A peaceful pollinator gathering pollen across the garden.\n"
    "Defends its hive with [#ffd700]golden honey wax[].",

    // 16: Beehive
    "A bustling nest of bees bursting with [#ffd700]sweet honey and wax[].\n"
    "Spawns defenders when struck.",

    // 17: Spider
    "Lurks patiently in shadows, spinning [#a4b0be]sticky webs[] to ensnare prey.\n"
    "Delivers a sudden pounce.",

    // 18: House Centipede
    "A multi-legged predator crawling with [#c571d2]unsettling agility[].\n"
    "Weaves around threats effortlessly.",

    // 19: Lanternfly
    "Basks in forest glades with patterned wings.\n"
    "Flashes vibrant colors and drops [#ffd700]rare petals[].",

    // 20: Sandstorm
    "A swirling vortex of choking dust and [#ff9f43]cutting sand crystals[].\n"
    "Blinds and batters everything nearby.",

    // 21: Kelp
    "Dense marine algae swaying gently in ocean currents.\n"
    "Provides [#4fd1ff]aquatic shelter and bubbles[].",

    // 22: King Mackarel
    "A sleek, streamlined oceanic predator.\n"
    "Swims at [#4fd1ff]blistering speeds[] to hunt smaller prey.",

    // 23: Seagull
    "An opportunistic coastal bird soaring above waves.\n"
    "Dives down to snatch [#ffd700]unattended petals[].",

    // 24: Sea Snail
    "A slow-moving mollusk protected by a [#a4b0be]spiral shell[].\n"
    "Resistant to direct impact.",

    // 25: Pectinodon
    "A small nocturnal troodontid with [#ffd700]keen vision[].\n"
    "Darting bites with quick recovery.",

    // 26: Shonisaurus
    "Gigantic prehistoric ichthyosaur cruising the deep ocean.\n"
    "Powered by [#4fd1ff]four synchronized flippers[].",

    // 27: Fire Worker Ant
    "An aggressive worker burning with [#ff9f43]fiery temperament[].\n"
    "Works tirelessly in volcanic heat.",

    // 28: Soldier Ant
    "The frontline defender of the garden colony.\n"
    "Wields [#ff5555]powerful mandibles[] to crush foes.",

    // 29: Fire Soldier Ant
    "Armored shock trooper of the fire ant nest.\n"
    "Attacks with [#ff5555]scorching mandibular bites[].",

    // 30: Baby Ant
    "A tiny newborn ant scurrying close to home.\n"
    "[#ffd700]Fragile and curious[], protected by the colony.",

    // 31: Fire Baby Ant
    "A fiery newborn ant glowing with ember energy.\n"
    "Follows worker patrols [#ff9f43]near nest entrances[].",

    // 32: Queen Ant
    "[#ffd700]Royalty of the garden ant mound[].\n"
    "Commands her brood and spawns waves of loyal protectors.",

    // 33: Fire Queen Ant
    "[#ff5555]Blazing sovereign[] of the fire ant underground.\n"
    "Commands burning swarms with terrifying fury.",

    // 34: Ant Hole
    "Subterranean entrance to the sprawling garden ant nest.\n"
    "[#ffd700]Constantly deploys[] reinforcing ant defenders.",

    // 35: Fire Ant Hole
    "Volcanic tunnel spewing smoke and ash.\n"
    "Unleashes aggressive [#ff9f43]fire ant reinforcements[].",

    // 36: Ant Egg
    "A delicate translucent egg containing ant larvae.\n"
    "Nurtured carefully within [#55ff55]deep chambers[].",

    // 37: Fire Ant Egg
    "A warm, glowing egg pulsing with heat.\n"
    "Hatches into [#ff9f43]ferocious fire ant young[].",

    // 38: Whirlpool
    "A spinning tidal vortex creating powerful currents.\n"
    "Pulls nearby entities toward its [#4fd1ff]churning center[].",

    // 39: Beetle
    "Heavily armored insect sporting [#a4b0be]sturdy pincers[].\n"
    "Can withstand heavy punishment.",

    // 40: Scorpion
    "A deadly desert hunter with [#ff5555]crushing claws[] and a venomous tail.\n"
    "Strikes with toxic force.",

    // 41: Cactus
    "Hardy desert succulent covered in [#55ff55]sharp defensive thorns[].\n"
    "Reflects pain to attackers.",

    // 42: Rock
    "A solid mineral deposit resting under the blazing sun.\n"
    "Drops [#a4b0be]stone and gravel petals[].",

    // 43: Boulder
    "A massive weathered sandstone rock.\n"
    "Requires concentrated attacks to [#a4b0be]break apart[].",

    // 44: Square
    "An enigmatic geometric anomaly drifting through space.\n"
    "Emits [#ffd700]peculiar energy pulses[].",

    // 45: Florr Hornet
    "A classic Florr hornet buzzing with aggressive intent.\n"
    "Fires [#ff5555]piercing needle projectiles[].",

    // 46: Florr Bee
    "A loyal Florr bee guarding its honey reserves.\n"
    "Strikes intruders with [#ffd700]sharp stings[].",

    // 47: Beetle Mummy
    "An ancient beetle preserved by [#c571d2]sacred funerary rites[].\n"
    "Infused with enduring desert curses.",

    // 48: Beetle King Egypt
    "[#ffd700]Pharaoh of the desert sands[], crowned in regal gold.\n"
    "Commands sacred beetles and yields royal treasures.",

    // 49: Elasmosaurus
    "A majestic marine reptile with an [#4fd1ff]extremely long neck[] and four sweeping paddles.\n"
    "Swims gracefully through prehistoric waters.",

    // 50: Diplodocus
    "A colossal long-necked sauropod with [#ffd700]immense vitality[] and a whipping tail.\n"
    "Dominates prehistoric landscapes with sheer size.",

    // 51: Pumpkin
    "A supernatural carved pumpkin brought to life by [#fa8136]festive ember[].\n"
    "Stands peacefully in the mist with animated playful and spooky expressions.",

    // 52: Dodo
    "A flightless, curious bird with [#ffd700]gentle temperament[].\n"
    "Passive and wanders peacefully unless disturbed.",

    // 53: Mosasaurus
    "A titanic apex marine predator of the late Cretaceous.\n"
    "Swims with [#2e6db4]crushing jaws[] and four powerful hydrofoil flippers.",

    // 54: Tarbosaurus
    "A swift, lethal Asian tyrannosaurid with [#c4493d]narrow jaws[] and lacrimal crests.\n"
    "Agile and relentless in hunting prey.",

    // 55: Gravestone
    "Ancient weathered stone binding restless spirits.\n"
    "Drops [#a4b0be]rock, sand and candy[], and rarely [#ffa500]Soul Splitter[].",

    // 56: Ghost
    "An ethereal, floating apparition with [#ffe767]spectral wisps[].\n"
    "Phases freely through flowers, haunting all who disturb its resting place.",

    // 57: Fossil
    "Ancient petrified dinosaur skulls buried deep within prehistoric earth.\n"
    "Stationary and durable, its jagged fossil teeth punish those who collide with it.",

    // 58: Jack-o'-Lantern
    "The terrifying reaper of Halloween night, brandishing a hooked scythe.",

    // 59: Pumpkin Candy Bucket
    "A hollowed-out pumpkin overflowing with festive Halloween candies.",

    // 60: Halloween Bat
    "A nocturnal pumpkin-bucket bat fluttering with [#292929]leathery wings[].\n"
    "Swift and elusive, swoops in to drop sharp fangs and sweet candies.",

    // 61: Halloween Spider
    "A creeping Halloween arachnid wrapped in [#ad1717]blood-red thorny vines[].\n"
    "Moves 10% faster than a T-Rex with snapping crimson teeth and spinning webs.",

    // 62: Spinosaurus
    "A colossal semi-aquatic predator with a towering [#bf7a36]dorsal sail[].\n"
    "1.2x stronger and tougher than the T-Rex with devastating bite force.",

    // 63: Velociraptor
    "A pack hunter with [#6e857b]razor-sharp speed[] and deadly sickle claws.\n"
    "Runs 20% faster than the T-Rex, swarming enemies with rapid strikes.",

    // 64: Ice Dragon
    "An aerial Ice Wyvern with freezing breath and razor-sharp crystal talons.\n"
    "Possesses 3x the health and damage of a T-Rex with equal hunting speed.",

    // 65: Fire Dragon
    "An infernal Fire Wyvern wreathed in ash and scorching flame.\n"
    "3x tougher and deadlier than a T-Rex, soaring at relentless pace.",

    // 66: Lightning Dragon
    "A celestial storm wyvern charged with high-voltage lightning energy.\n"
    "Channels thunderbolts with 3x T-Rex durability and ferocity.",

    // 67: Earth Dragon
    "A titanic Boulder Wyvern clad in tectonic bedrock plating.\n"
    "Unleashes seismic force with 3x T-Rex health and damage.",

    // 68: Rainbow Dragon
    "The legendary 4-Elemental Rainbow Dragon bordered in [#ffffff]radiant white purity[].\n"
    "Massive apex sovereign boasting 4x the power of other dragons (12x T-Rex).",

    // 69: Bubble
    "A translucent aquatic sphere drifting along ocean tides.\n"
    "Bursts violently upon defeat, creating an explosive radial bubble thrust."
};

uint32_t RR_MOB_DIFFICULTY_COEFFICIENTS[rr_mob_id_max] = {
    3, //tric
    4, //trex
    1, //fern
    2, //tree
    5, //pter
    5, //dako
    3, //pachy
    2, //ornith
    4, //anky
    1, //meteor
    5, //quetz
    3, //edmo
    1, //worker_ant
    3, //hornet
    2, //dragonfly
    1, //honeybee
    3, //beehive
    3, //spider
    1, //house centipede
    2, //lanternfly
    2, //sandstone
    1, //kelp
    3, //king mackarel
    2, //seagull
    1, //sea snail
     3, //pectinodon
     4, //shonisaurus
     2, //worker_fire_ant
     2, //soldier_ant
     1, //soldier_fire_ant
     5, //baby_ant
     3, //baby_fire_ant
     0, //queen_ant
     0, //queen_fire_ant
     1, //ant_hole
     1, //ant_fire_hole
0, //ant_egg
       0, //ant_fire_egg
       3, //whirlpool
        4, //beetle
        4, //scorpion
        1, //cactus
        1, //rock
        2, //boulder
        1, //square
         2, //florr_hornet
         2, //florr_bee
         3, //beetle_mummy
         6, //beetle_king
         5, //elasmosaurus
         6, //diplodocus
         2, //pumpkin
         2, //dodo
         5, //mosasaurus
         4, //tarbosaurus
         4, //gravestone
         2, //ghost
         4, //fossil
         5, //jack
         2, //pumpkin_candy_bucket
          3, //halloween_bat
          3, //halloween_spider
          5, //spinosaurus
          3, //velociraptor
          5, //ice_dragon
          5, //fire_dragon
          5, //lightning_dragon
          5, //earth_dragon
          6, //rainbow_dragon
          1, //bubble
};

double RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    [rr_mob_id_triceratops] = 50.0,
    [rr_mob_id_trex] = 100.0,
    [rr_mob_id_fern] = 15.0,
    [rr_mob_id_tree] = 0.25,
    [rr_mob_id_pteranodon] = 75.0,
    [rr_mob_id_dakotaraptor] = 50.0,
    [rr_mob_id_pachycephalosaurus] = 25.0,
    [rr_mob_id_ornithomimus] = 40.0,
    [rr_mob_id_ankylosaurus] = 25.0,
    [rr_mob_id_meteor] = 1.0,
    [rr_mob_id_quetzalcoatlus] = 75.0,
    [rr_mob_id_edmontosaurus] = 25.0,
    [rr_mob_id_fossil] = 20.0,
    [rr_mob_id_diplodocus] = 10.0,
    [rr_mob_id_spinosaurus] = 33.42,
    [rr_mob_id_velociraptor] = 133.67,
    [rr_mob_id_ice_dragon] = 5.0,
    [rr_mob_id_fire_dragon] = 5.0,
    [rr_mob_id_lightning_dragon] = 5.0,
    [rr_mob_id_earth_dragon] = 5.0,
    [rr_mob_id_rainbow_dragon] = 1.0,
    [rr_mob_id_tarbosaurus] = 85.0,
};
double RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 2, 1, 0.5, 3, 1, 2, 0, 0, 0, 0, 0, 0, 0,
    2, 2, 1, 5, 3, 0, 0, 0.5, 0.5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

double RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    [rr_mob_id_kelp] = 41.58,
    [rr_mob_id_king_mackarel] = 124.75,
    [rr_mob_id_seagull] = 83.17,
    [rr_mob_id_sea_snail] = 41.58,
    [rr_mob_id_pectinodon] = 124.75,
    [rr_mob_id_whirlpool] = 83.17,
    [rr_mob_id_mosasaurus] = 50.0,
    [rr_mob_id_elasmosaurus] = 50.0,
    [rr_mob_id_shonisaurus] = 1.0,
    [rr_mob_id_bubble] = 400.0,
};
double RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
double RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max] = {
    [rr_mob_id_pumpkin] = 50.0,
    [rr_mob_id_fossil] = 50.0,
    [rr_mob_id_halloween_spider] = 25.0,
    [rr_mob_id_halloween_bat] = 25.0,
    [rr_mob_id_ghost] = 20.0,
    [rr_mob_id_gravestone] = 6.0,
    [rr_mob_id_pumpkin_candy_bucket] = 6.0,
    [rr_mob_id_jack] = 1.5,
};
struct rr_petal_rarity_scale RR_PETAL_RARITY_SCALE[rr_rarity_id_max] = {
    {1,    240, 45 }, // Common
    {1.8,  120, 60 }, // Unusual
    {3.5,  60,  75 }, // Rare
    {6.8,  30,  100}, // Epic
    {12.5, 15,  125}, // Legendary
    {24.5, 7.5, 150}, // Mythic
    {60,   2.5, 200}, // Exotic
    {180,  0.5, 250}, // Ancient
    {540,  0.1, 300}, // Hyper
    {2160, 0.02, 350}, // Omega
};

float const RR_TOTEM_REGEN_RATES[rr_rarity_id_max] = {
    1.0f,     // common
    3.0f,     // unusual
    9.0f,     // rare
    27.0f,    // epic
    81.0f,    // legendary
    243.0f,   // mythic
    729.0f,   // exotic
    2187.0f,  // ancient
    6561.0f,  // hyper
    26244.0f, // omega
};

struct rr_mob_rarity_scale RR_MOB_RARITY_SCALING[rr_rarity_id_max] = {
    {1,        2.5,    1   }, // Common
    {2.4,      4.25,   1.2 }, // Unusual
    {6,        7.25,   1.5 }, // Rare
    {14.4,     12.5,   2   }, // Epic
    {40,       21.25,  2.8 }, // Legendary
    {192,      36.25,  4   }, // Mythic
    {2560,     61.5,   5.5 }, // Exotic
    {38400,    105,    7   }, // Ancient
    {576000,   840,    10.4}, // Hyper (Dame x4: 210 * 4 = 840; Hitbox +30%: 8 * 1.30 = 10.4)
    {8640000,  2100,   11.7}, // Omega (Dame x4: 525 * 4 = 2100; Hitbox +30%: 9 * 1.30 = 11.7)
};
// clang-format on

uint32_t RR_RARITY_COLORS[rr_rarity_id_max] = {
    0xff7eef6d, // Common
    0xffffe65d, // Unusual
    0xff4d52e3, // Rare
    0xff861fde, // Epic
    0xffde1f1f, // Legendary
    0xff1fdbde, // Mythic
    0xffff2b75, // Exotic (#FF2B75)
    0xff2bffa3, // Ancient (#2BFFA3)
    0xff5c74b0, // Hyper (#5C74B0)
    0xfff329d9  // Omega (#F329D9)
};

char const *RR_RARITY_NAMES[rr_rarity_id_max] = {
    "Common",    "Unusual", "Rare",   "Epic",
    "Legendary", "Mythic",  "Exotic", "Ancient",
    "Hyper",     "Omega"};

char const *RR_RARITY_SYMBOLS[rr_rarity_id_max] = {
    "", "", "", "", "", "", "", "", "H", "Ω"
};

double RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_max + 1] = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

double RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_max] = {
    0, 1, 1.05, 1.1025, 1.1576, 1.2155, 1.2763, 1.3401, 1.4071, 1.4775};
double RR_MOB_LOOT_RARITY_COEFFICIENTS[rr_rarity_id_max] = {
    1, 1.1, 1.2, 1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9};

#define RR_MOB_DROP_TIER_MAX 3

struct rr_mob_drop_bracket
{
    uint8_t tier_count;
    uint8_t tiers[RR_MOB_DROP_TIER_MAX];
    double base_weights[RR_MOB_DROP_TIER_MAX];
};

static struct rr_mob_drop_bracket const RR_MOB_DROP_BRACKETS[rr_rarity_id_max] = {
    // 0: Common mob -> chỉ drop 2 rarity: Common (85%), Uncommon (15%)
    {2, {rr_rarity_id_common, rr_rarity_id_unusual, 0}, {85.0, 15.0, 0.0}},

    // 1: Uncommon mob -> chỉ drop 2 rarity: Common (45%), Uncommon (55%)
    {2, {rr_rarity_id_common, rr_rarity_id_unusual, 0}, {45.0, 55.0, 0.0}},

    // 2: Rare mob -> 3 rarity (max Rare): Common (25%), Uncommon (60%), Rare (15%)
    {3, {rr_rarity_id_common, rr_rarity_id_unusual, rr_rarity_id_rare}, {25.0, 60.0, 15.0}},

    // 3: Epic mob -> 3 rarity (max Epic): Uncommon (25%), Rare (60%), Epic (15%)
    {3, {rr_rarity_id_unusual, rr_rarity_id_rare, rr_rarity_id_epic}, {25.0, 60.0, 15.0}},

    // 4: Legendary mob -> 3 rarity (max Legendary): Rare (30%), Epic (55%), Legendary (15%)
    {3, {rr_rarity_id_rare, rr_rarity_id_epic, rr_rarity_id_legendary}, {30.0, 55.0, 15.0}},

    // 5: Mythic mob -> 3 rarity (max Mythic): Epic (35%), Legendary (55%), Mythic (10%)
    {3, {rr_rarity_id_epic, rr_rarity_id_legendary, rr_rarity_id_mythic}, {35.0, 55.0, 10.0}},

    // 6: Exotic mob -> 3 rarity (max Exotic): Legendary (54.5%), Mythic (45.0%), Exotic (0.5%)
    {3, {rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic}, {54.5, 45.0, 0.5}},

    // 7: Ancient mob -> 3 rarity (max Exotic - KHÔNG drop Ancient): Legendary (10.0%), Mythic (70.0%), Exotic (20.0%)
    {3, {rr_rarity_id_legendary, rr_rarity_id_mythic, rr_rarity_id_exotic}, {10.0, 70.0, 20.0}},

    // 8: Hyper mob -> 3 rarity (max Ancient): Mythic (18.0%), Exotic (81.6%), Ancient (0.4% - Tier 6: Mythic drop rate)
    {3, {rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient}, {18.0, 81.6, 0.4}},

    // 9: Omega mob -> 3 rarity (max Ancient): Mythic (20.0%), Exotic (78.5%), Ancient (1.5% - Tier 5: Legendary drop rate)
    {3, {rr_rarity_id_mythic, rr_rarity_id_exotic, rr_rarity_id_ancient}, {20.0, 78.5, 1.5}},
};

void rr_calculate_drop_probabilities(float drop_constant, uint8_t mob_rarity,
                                     double out_chances[rr_rarity_id_max])
{
    for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
        out_chances[r] = 0.0;

    if (mob_rarity >= rr_rarity_id_max)
        mob_rarity = rr_rarity_id_max - 1;

    double s = (double)drop_constant;
    if (s < 0.0001) s = 0.0001;
    if (s > 1.0) s = 1.0;

    double factor = sqrt(s / 0.1);
    if (factor < 0.2) factor = 0.2;
    if (factor > 2.5) factor = 2.5;

    struct rr_mob_drop_bracket const *b = &RR_MOB_DROP_BRACKETS[mob_rarity];
    uint8_t count = b->tier_count;
    if (count > RR_MOB_DROP_TIER_MAX) count = RR_MOB_DROP_TIER_MAX;

    double weights[RR_MOB_DROP_TIER_MAX];
    double total_weight = 0.0;

    for (uint8_t k = 0; k < count; ++k)
    {
        double w = b->base_weights[k];
        if (k > 0)
        {
            w *= pow(factor, (double)k * 0.6);
        }
        weights[k] = w;
        total_weight += w;
    }

    if (total_weight <= 0.0)
    {
        total_weight = 1.0;
        weights[0] = 1.0;
    }

    for (uint8_t k = 0; k < count; ++k)
    {
        uint8_t tier = b->tiers[k];
        if (tier < rr_rarity_id_max)
        {
            out_chances[tier] += (weights[k] / total_weight);
        }
    }
}

static void init_game_coefficients()
{
    double sum = 1;
    double sum2 = 1;
    for (uint64_t a = 1; a < rr_rarity_id_max; ++a)
        RR_MOB_LOOT_RARITY_COEFFICIENTS[a] *=
            RR_MOB_LOOT_RARITY_COEFFICIENTS[a - 1];
    for (uint64_t a = 1; a < rr_rarity_id_max - 1; ++a)
    {
        sum += (RR_DROP_RARITY_COEFFICIENTS[a + 1] =
                    RR_DROP_RARITY_COEFFICIENTS[a] /
                    RR_DROP_RARITY_COEFFICIENTS[a + 1]);
    }
    for (uint64_t a = 1; a < rr_rarity_id_max; ++a)
    {
        RR_DROP_RARITY_COEFFICIENTS[a] = RR_DROP_RARITY_COEFFICIENTS[a] / sum +
                                         RR_DROP_RARITY_COEFFICIENTS[a - 1];
    }
    RR_DROP_RARITY_COEFFICIENTS[rr_rarity_id_max - 1] = 1;
    for (uint64_t a = 1; a < rr_rarity_id_max - 1; ++a)
    {
        sum2 += (RR_MOB_WAVE_RARITY_COEFFICIENTS[a + 1] =
                     RR_MOB_WAVE_RARITY_COEFFICIENTS[a] /
                     RR_MOB_WAVE_RARITY_COEFFICIENTS[a + 1]);
    }
    for (uint64_t a = 1; a < rr_rarity_id_max; ++a)
    {
        RR_MOB_WAVE_RARITY_COEFFICIENTS[a] =
            RR_MOB_WAVE_RARITY_COEFFICIENTS[a] / sum2 +
            RR_MOB_WAVE_RARITY_COEFFICIENTS[a - 1];
    }
    RR_MOB_WAVE_RARITY_COEFFICIENTS[rr_rarity_id_max - 1] = 1;
    for (uint64_t mob = 1; mob < rr_mob_id_max; ++mob)
    {
        RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
        RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[mob] +=
            RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[mob - 1];
    }
    double hell_total =
        RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
    if (hell_total > 0)
        for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
            RR_HELL_CREEK_MOB_ID_RARITY_COEFFICIENTS[mob] /= hell_total;
    double garden_total =
        RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
    if (garden_total > 0)
        for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
            RR_GARDEN_MOB_ID_RARITY_COEFFICIENTS[mob] /= garden_total;
    if (RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1] > 0)
        for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
            RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[mob] /=
                RR_OCEAN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
    if (RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1] > 0)
        for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
            RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[mob] /=
                RR_DESERT_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
    if (RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1] > 0)
        for (uint64_t mob = 0; mob < rr_mob_id_max; ++mob)
            RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[mob] /=
                RR_HALLOWEEN_MOB_ID_RARITY_COEFFICIENTS[rr_mob_id_max - 1];
}

#define offset(a, b)                                                           \
    ((x + a < 0 || y + b < 0 || x + a >= size / 2 || y + b >= size / 2)        \
         ? 0                                                                   \
         : template[(y + b) * size / 2 + x + a])
#define maze_grid(x, y) maze[(y)*size + (x)]

static void init_maze(uint32_t size, uint8_t *template,
                      struct rr_maze_grid *maze)
{
    for (int32_t y = 0; y < size / 2; ++y)
    {
        for (int32_t x = 0; x < size / 2; ++x)
        {
            uint8_t this_tile = offset(0, 0);
            maze_grid(x * 2, y * 2).difficulty = this_tile;
            maze_grid(x * 2 + 1, y * 2).difficulty = this_tile;
            maze_grid(x * 2, y * 2 + 1).difficulty = this_tile;
            maze_grid(x * 2 + 1, y * 2 + 1).difficulty = this_tile;
            this_tile = this_tile != 0;
            // top left
            uint8_t top = offset(0, -1);
            uint8_t bottom = offset(0, 1);
            if (this_tile)
            {
                if (top == 0)
                {
                    if (offset(-1, 0) == 0)
                        maze_grid(x * 2, y * 2).value = 7;
                    else
                        maze_grid(x * 2, y * 2).value = this_tile;
                    if (offset(1, 0) == 0)
                        maze_grid(x * 2 + 1, y * 2).value = 5;
                    else
                        maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                if (bottom == 0)
                {
                    if (offset(-1, 0) == 0)
                        maze_grid(x * 2, y * 2 + 1).value = 6;
                    else
                        maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    if (offset(1, 0) == 0)
                        maze_grid(x * 2 + 1, y * 2 + 1).value = 4;
                    else
                        maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
            }
            else
            {
                if (top)
                {
                    if (offset(-1, 0) && offset(-1, -1))
                        maze_grid(x * 2, y * 2).value = 15;
                    else
                        maze_grid(x * 2, y * 2).value = this_tile;
                    if (offset(1, 0) && offset(1, -1))
                        maze_grid(x * 2 + 1, y * 2).value = 13;
                    else
                        maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2).value = this_tile;
                }
                if (bottom)
                {
                    if (offset(-1, 0) && offset(-1, 1))
                        maze_grid(x * 2, y * 2 + 1).value = 14;
                    else
                        maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    if (offset(1, 0) && offset(1, 1))
                        maze_grid(x * 2 + 1, y * 2 + 1).value = 12;
                    else
                        maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
                else
                {
                    maze_grid(x * 2, y * 2 + 1).value = this_tile;
                    maze_grid(x * 2 + 1, y * 2 + 1).value = this_tile;
                }
            }
        }
    }
}

static void print_chances(float difficulty)
{
    printf("-----Chances for %.0f-----\n", difficulty);
    uint32_t rarity_cap = rr_rarity_id_common + (difficulty + 7) / 8;
    if (rarity_cap >= rr_rarity_id_max - 1)
        rarity_cap = rr_rarity_id_max - 1;
    uint32_t rarity = rarity_cap >= 2 ? rarity_cap - 2 : 0;
    for (; rarity <= rarity_cap; ++rarity)
    {
        float start =
            rarity == 0
                ? 0
                : pow(1 - (1 - RR_MOB_WAVE_RARITY_COEFFICIENTS[rarity]) * 0.3,
                      pow(1.5, difficulty));
        float end =
            rarity == rarity_cap
                ? 1
                : pow(1 - (1 - RR_MOB_WAVE_RARITY_COEFFICIENTS[rarity + 1]) *
                              0.3,
                      pow(1.5, difficulty));
        printf("%s: %.9f (1 per %.4f)\n", RR_RARITY_NAMES[rarity], end - start,
               1 / (end - start));
    }
}

double RR_BASE_CRAFT_CHANCES[rr_rarity_id_max - 1] = {
    0.84, 0.32, 0.16, 0.08,
    0.04, 0.02, 0.0075, 0.0025, 0.0};
double RR_CRAFT_CHANCES[rr_rarity_id_max - 1];

#define init(MAZE)                                                             \
    init_maze(sizeof(RR_MAZE_##MAZE[0]) / sizeof(struct rr_maze_grid),         \
              &RR_MAZE_TEMPLATE_##MAZE[0][0], &RR_MAZE_##MAZE[0][0]);

void rr_static_data_init()
{
    for (uint32_t r = 0; r < rr_rarity_id_max - 1; ++r)
        RR_CRAFT_CHANCES[r] = RR_BASE_CRAFT_CHANCES[r];
    init_game_coefficients();
    init(HELL_CREEK);
    init(GARDEN);
    init(BURROW);
    init(WAVE_HC);
    init(WAVE_GA);
    init(WAVE_OC);
    init(OCEAN);
    init(DESERT);
    init(HELL_CREEK_ANCIENT);
    init(HALLOWEEN);

#ifdef RR_SERVER
    print_chances(1);  // c
    print_chances(4);  // C
    print_chances(8);  // u
    print_chances(12); // U
    print_chances(16); // r
    print_chances(20); // R
    print_chances(24); // e
    print_chances(28); // E
    print_chances(32); // l
    print_chances(36); // L
    print_chances(40); // m
    print_chances(44); // M
    print_chances(48); // x
    print_chances(52); // X
    print_chances(57); // a
    print_chances(60); // A
    print_chances(65); // t  (eternal)
    print_chances(68); // T  (eternal)
    print_chances(73); // q  (unique)
    print_chances(76); // Q  (unique)
    print_chances(81); // g  (unique)
    print_chances(84); // G  (celestial)
    print_chances(97); // s  (supernova)
    print_chances(100); // S  (supernova)
#endif
}

double xp_to_reach_level(uint32_t level)
{
    double base = 200.0 * level * level;
    if (level >= 200)
        base *= 12.0;
    return base;
}

uint32_t level_from_xp(double xp)
{
    uint32_t level = 1;
    while (level < 500 && xp >= xp_to_reach_level(level + 1))
        xp -= xp_to_reach_level(++level);
    return level;
}

#define _ 0
#define c 1
#define C 4
#define u 8
#define U 12
#define r 16
#define R 20
#define e 24
#define E 28
#define l 32
#define L 36
#define m 40
#define M 44
#define x 48
#define X 52
#define a 57
#define A 60
#define t 65
#define T 68
#define q 73
#define Q 76
#define g 81
#define G 84
#define s 97
#define S 100

#define RR_DEFINE_MAZE(name, size)                                             \
    struct rr_maze_grid RR_MAZE_##name[size][size];                            \
    uint8_t RR_MAZE_TEMPLATE_##name[size / 2][size / 2]
// clang-format off
RR_DEFINE_MAZE(HELL_CREEK, 80) = {
//                     11  13  15  17  19  21  23  25  27  29  31  33  35  37  39
// 1 2 3 4 5 6 7 8 9 10  12  14  16  18  20  22  24  26  28  30  32  34  36  38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,A,A,A,A,A,_,_,X,X,X,X,x,x,x,x,x,x,x,x,x,x,x,M,M,M,M,M,M,M,M,M,M,M,M,M,M,x,x,_}, // 1
{_,A,A,A,_,_,_,X,X,X,X,_,_,x,x,x,_,_,_,x,_,x,x,_,_,_,_,_,_,M,_,_,M,M,M,x,_,_,x,_}, // 2
{_,A,A,a,a,_,_,X,X,X,_,_,X,X,x,_,_,x,x,x,x,x,_,_,M,M,M,M,_,M,M,_,_,_,x,x,x,_,_,_}, // 3
{_,A,_,a,a,a,_,_,X,_,_,X,X,X,_,_,x,x,x,x,_,x,_,M,M,M,_,M,M,M,M,M,_,x,x,x,x,x,_,_}, // 4
{_,A,_,_,a,a,a,_,_,_,X,X,X,_,_,X,x,x,_,x,x,x,_,M,M,_,_,_,_,M,M,_,_,x,x,x,x,x,_,_}, // 5
{_,_,_,_,_,a,a,_,_,X,X,X,_,_,X,X,X,_,_,x,_,x,_,M,M,_,M,M,_,_,m,_,_,_,x,x,x,_,_,_}, // 6
{_,_,_,_,a,a,_,_,X,X,X,_,_,X,X,X,_,_,x,x,x,x,_,M,M,M,M,M,M,_,m,_,m,_,_,x,_,_,m,_}, // 7
{_,_,_,a,a,_,_,a,X,X,_,_,_,_,X,X,X,_,_,_,x,x,_,M,M,_,M,M,M,_,m,_,m,m,_,_,_,m,m,_}, // 8
{_,_,X,X,_,_,a,a,a,_,_,x,_,_,X,X,X,X,X,_,x,x,_,_,M,_,_,M,M,_,m,_,m,m,m,m,_,_,L,_}, // 9
{_,X,X,_,_,a,a,a,_,_,x,x,_,X,X,_,_,_,X,_,x,X,X,_,M,M,_,_,_,_,m,_,_,m,m,m,m,_,L,_}, // 10
{_,X,X,_,a,a,a,_,_,x,x,x,_,X,X,_,a,X,X,_,X,X,X,_,_,m,m,m,m,m,m,m,m,m,m,m,L,L,L,_}, // 11
{_,X,X,_,_,a,a,_,x,x,x,x,_,X,X,_,_,_,X,_,X,_,_,_,_,_,m,m,m,m,_,_,_,_,_,_,L,L,L,_}, // 12
{_,_,X,X,_,_,_,_,x,x,_,x,_,X,X,_,a,_,a,_,X,_,A,A,a,_,_,_,_,_,_,A,A,A,A,_,_,_,L,_}, // 13
{_,_,_,X,X,_,_,x,x,_,_,M,_,_,X,a,a,a,a,_,X,_,_,a,a,a,a,a,a,a,a,a,A,A,A,A,_,_,L,_}, // 14
{_,m,_,_,X,X,x,x,_,_,M,M,_,_,_,a,a,a,_,_,X,X,_,_,a,_,_,a,_,_,_,_,A,A,A,A,A,_,L,_}, // 15
{_,m,m,_,_,X,X,_,_,M,M,M,_,a,_,_,_,_,_,X,X,X,X,_,_,_,a,a,_,_,E,_,_,_,_,_,_,_,L,_}, // 16
{_,m,m,m,_,_,_,_,_,_,_,M,_,a,a,a,a,X,X,X,X,X,X,X,a,a,a,_,_,E,E,l,_,_,l,l,l,_,L,_}, // 17
{_,m,m,m,_,M,M,M,_,M,M,M,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,E,E,_,l,l,_,l,_,l,_,L,_}, // 18
{_,m,_,m,m,m,_,M,M,M,M,M,_,e,e,e,e,e,e,e,e,_,E,E,E,E,E,E,E,_,_,_,l,l,l,_,l,L,L,_}, // 19
{_,m,_,_,_,_,_,_,_,_,_,_,_,e,e,e,e,e,_,_,e,E,E,_,_,_,_,_,E,E,_,l,l,_,_,_,_,_,_,_}, // 20
{_,m,m,m,L,L,L,_,l,l,l,l,_,_,_,_,e,e,e,_,_,_,_,_,R,R,R,_,_,E,E,l,_,_,U,U,U,U,U,_}, // 21
{_,_,_,_,_,_,L,_,l,l,l,l,l,l,l,_,_,e,e,e,e,e,R,R,R,R,R,R,_,_,E,_,_,_,U,U,_,_,U,_}, // 22
{_,L,L,_,L,L,L,_,_,_,_,l,l,_,l,l,_,_,_,e,_,_,_,_,_,R,R,R,R,_,_,_,r,_,_,r,r,_,U,_}, // 23
{_,_,L,_,_,L,_,_,l,l,_,_,l,l,l,l,l,_,e,e,e,_,c,c,_,_,R,R,R,R,R,R,r,r,_,r,r,_,U,_}, // 24
{_,_,L,L,L,L,_,l,l,l,l,_,l,_,l,_,l,_,e,e,e,_,c,c,c,_,_,_,_,_,_,_,r,r,_,_,r,_,U,_}, // 25
{_,l,L,_,_,_,_,l,l,l,l,_,l,l,l,l,l,_,_,e,_,_,_,c,_,_,C,_,C,C,u,_,_,r,r,r,r,_,U,_}, // 26
{_,l,_,_,l,l,_,_,_,l,_,_,l,_,l,l,_,_,e,e,_,_,_,C,C,_,C,C,C,_,u,u,_,_,_,_,_,_,U,_}, // 27
{_,l,_,_,l,l,l,l,l,l,l,l,l,l,l,_,_,e,e,_,_,M,_,_,C,C,C,_,C,u,u,u,u,u,u,u,u,u,u,_}, // 28
{_,l,l,_,_,_,_,_,_,l,_,E,l,l,_,_,E,e,_,_,M,M,x,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 29
{_,_,l,l,l,l,l,l,l,l,E,E,E,_,_,E,E,_,_,M,M,_,x,x,_,_,A,A,_,_,a,a,a,a,a,a,a,a,a,_}, // 30
{_,l,l,_,_,_,_,_,_,l,_,E,_,_,E,E,_,_,M,M,_,_,_,x,x,_,_,A,A,A,a,a,_,_,_,_,_,_,a,_}, // 31
{_,l,_,_,l,l,l,_,_,l,_,E,E,E,E,_,_,M,M,_,_,_,_,_,x,x,_,_,A,A,A,_,_,a,a,a,a,a,a,_}, // 32
{_,l,_,l,l,_,l,l,_,l,_,_,_,_,_,_,M,M,_,_,M,_,M,_,_,x,x,_,_,A,A,_,_,a,_,_,_,_,X,_}, // 33
{_,l,_,l,_,_,_,l,l,l,l,l,l,_,_,m,M,_,_,M,M,M,M,M,_,_,x,x,_,_,A,A,_,a,_,A,A,_,X,_}, // 34
{_,L,_,l,l,_,l,l,_,_,_,l,_,_,m,m,M,M,M,M,_,M,_,M,M,M,M,x,x,_,_,A,_,a,_,_,A,_,X,_}, // 35
{_,L,_,_,l,l,l,_,_,m,_,_,_,m,m,_,M,M,_,M,M,M,M,M,_,M,M,_,x,x,_,_,_,a,a,a,A,_,X,_}, // 36
{_,L,L,_,_,_,_,_,L,m,m,_,m,m,_,_,M,M,M,M,_,M,_,M,M,M,M,_,_,x,x,_,_,_,_,_,_,_,X,_}, // 37
{_,L,L,L,L,L,L,L,L,_,m,m,m,_,_,_,M,_,_,M,M,M,M,M,_,_,M,_,_,_,x,x,x,x,X,X,X,X,X,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
// clang-format on
RR_DEFINE_MAZE(GARDEN, 80) = {
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,_,C,C,C,_,c,c,c,c,c,c,c,c,c,c,c,c,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,A,A,A,A,_}, // 1
{_,_,C,_,C,_,c,c,_,_,_,_,_,_,_,_,_,_,_,_,_,X,X,X,X,X,X,X,X,x,x,x,x,x,_,_,A,A,A,_}, // 2
{_,C,C,_,C,_,c,_,_,_,_,_,_,_,_,_,_,_,_,a,a,X,X,X,X,X,X,X,_,_,_,_,_,a,a,a,A,A,A,_}, // 3
{_,C,_,_,C,c,c,_,_,_,a,a,a,a,a,a,a,a,a,a,a,X,X,X,X,X,X,X,X,X,X,X,_,_,a,a,a,_,A,_}, // 4
{_,C,_,_,_,_,_,_,_,A,A,a,a,_,_,_,_,_,_,_,_,_,_,_,_,_,_,X,X,_,_,_,_,_,_,a,a,_,_,_}, // 5
{_,C,_,_,_,_,_,A,A,A,A,A,_,_,_,r,r,r,R,R,R,R,R,R,R,_,_,_,x,x,x,_,_,_,_,_,a,x,x,_}, // 6
{_,C,_,_,u,_,A,A,A,A,A,_,_,_,r,r,r,r,R,R,R,_,_,R,R,R,_,_,_,_,x,x,x,x,_,_,_,x,x,_}, // 7
{_,C,_,C,u,_,A,A,A,A,A,_,_,r,r,_,_,_,_,_,_,_,_,_,_,R,R,R,_,_,_,x,x,x,x,x,_,x,x,_}, // 8
{_,C,C,C,u,u,_,A,A,A,_,_,_,r,r,_,_,_,_,_,_,_,_,_,_,_,_,R,R,_,_,_,x,x,x,x,_,_,x,_}, // 9
{_,C,C,C,u,u,_,A,A,A,_,_,_,r,_,_,_,_,_,_,L,L,L,L,_,_,_,R,R,_,_,_,_,_,x,x,_,_,x,_}, // 10
{_,_,C,C,u,u,_,_,_,_,_,_,U,U,_,r,_,_,L,L,L,L,L,L,L,_,_,_,R,R,R,_,_,_,x,x,_,_,x,_}, // 11
{_,_,_,C,_,u,u,u,u,_,_,_,U,U,r,r,r,_,L,L,L,L,_,_,L,L,_,_,_,R,R,_,_,_,M,M,_,_,x,_}, // 12
{_,_,_,u,_,_,_,_,u,u,U,U,U,_,_,r,_,_,l,_,L,L,_,_,L,L,L,_,_,_,e,e,_,_,M,M,_,_,x,_}, // 13
{_,_,u,u,_,_,_,_,_,_,U,U,_,_,_,_,_,_,l,_,_,L,L,_,_,L,L,_,_,_,e,e,_,_,_,M,_,M,M,_}, // 14
{_,_,u,_,_,_,r,r,_,_,_,U,_,_,_,_,l,l,l,_,_,_,L,L,_,L,m,m,_,_,e,e,_,_,_,M,_,M,M,_}, // 15
{_,_,u,u,_,_,r,r,r,_,_,_,_,_,l,l,l,l,l,l,_,_,_,L,_,L,m,m,_,_,e,e,_,_,_,M,_,M,M,_}, // 16
{_,_,u,u,U,U,U,_,_,_,_,_,_,_,l,l,l,_,l,l,l,_,_,_,_,_,m,m,_,_,e,e,_,_,_,M,_,M,M,_}, // 17
{_,_,_,_,_,U,U,U,_,r,r,_,_,l,l,l,_,_,_,l,l,l,_,_,_,_,_,_,_,e,e,e,_,_,_,M,_,M,M,_}, // 18
{_,M,_,_,_,_,r,r,r,r,_,_,_,l,l,l,_,_,_,_,l,l,l,_,_,_,_,_,E,E,E,_,_,_,_,M,_,M,M,_}, // 19
{_,m,m,_,_,_,_,_,_,_,_,_,l,l,l,_,_,a,a,_,_,l,l,E,E,E,E,E,E,E,E,E,_,_,M,M,_,M,M,_}, // 20
{_,m,m,m,L,_,_,_,_,_,_,L,L,L,L,_,X,X,X,X,_,_,l,_,_,_,_,E,E,_,_,E,E,_,M,_,_,M,M,_}, // 21
{_,_,m,m,L,L,L,_,_,_,_,L,L,L,_,_,X,X,X,X,X,_,_,_,E,E,E,E,E,_,E,E,_,_,M,_,_,M,M,_}, // 22
{_,_,_,_,L,L,L,L,L,L,L,L,L,_,_,_,_,_,x,x,x,x,_,_,_,E,E,_,E,E,E,_,_,M,M,_,_,M,M,_}, // 23
{_,_,_,m,L,_,_,L,L,_,_,_,_,_,x,x,x,x,x,x,_,_,_,_,E,E,_,_,_,_,_,M,M,M,M,M,M,M,_,_}, // 24
{_,_,m,m,_,_,L,L,L,_,_,_,_,_,x,x,x,x,x,_,_,_,_,_,E,E,_,_,_,_,_,M,M,M,M,M,M,M,_,_}, // 25
{_,m,m,_,_,L,L,L,_,_,_,_,M,M,M,_,_,_,_,_,_,_,_,l,l,_,_,m,m,m,M,M,M,M,M,M,M,_,_,_}, // 26
{_,m,m,_,L,L,L,_,_,_,_,M,M,M,_,_,_,_,_,_,_,l,l,l,l,_,m,m,m,m,m,M,M,_,_,M,M,_,a,_}, // 27
{_,M,_,_,L,L,_,_,_,M,M,M,_,_,_,L,L,_,_,_,l,l,l,_,_,_,m,m,m,m,m,_,_,_,M,M,_,_,X,_}, // 28
{_,_,_,L,L,_,_,_,_,_,M,M,M,_,_,L,L,L,L,_,l,l,l,_,_,_,_,_,m,m,_,_,_,_,_,M,M,_,X,_}, // 29
{_,_,L,L,L,L,_,_,_,_,_,M,M,_,_,L,L,L,l,l,l,l,_,_,_,_,_,_,m,m,_,_,_,M,M,M,_,_,X,_}, // 30
{_,m,m,_,m,m,m,m,_,_,_,M,_,_,_,_,L,l,l,l,l,_,_,_,_,_,_,m,m,m,_,_,m,m,m,_,_,_,X,_}, // 31
{_,m,m,_,_,m,m,m,m,m,m,m,m,m,_,_,_,_,_,_,l,L,_,_,_,_,_,m,m,m,_,m,m,m,m,_,_,_,X,_}, // 32
{_,_,m,m,_,_,_,_,_,_,m,m,m,m,m,_,_,_,_,_,l,L,L,_,_,L,L,m,m,m,m,m,m,m,M,_,_,_,X,_}, // 33
{_,_,m,m,M,M,M,M,M,_,_,_,_,_,m,m,_,_,_,_,_,L,L,L,L,L,L,m,m,m,m,m,m,M,M,M,_,_,X,_}, // 34
{_,_,_,_,M,M,M,M,M,x,x,x,x,_,_,m,X,X,_,X,_,_,_,_,_,_,_,m,m,m,m,m,_,_,M,M,M,x,X,_}, // 35
{_,_,_,_,_,_,_,_,_,x,x,x,x,X,_,_,X,X,X,X,X,_,_,X,X,X,_,_,_,_,_,_,_,_,_,M,M,x,X,_}, // 36
{_,_,_,_,_,_,_,_,_,_,x,x,x,X,X,_,_,X,X,X,X,X,X,X,X,X,a,a,_,_,_,_,_,_,_,x,x,x,X,_}, // 37
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,a,X,X,X,X,X,X,X,X,X,X,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};

RR_DEFINE_MAZE(DESERT, 80) = {
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,_,e,e,e,e,_,_,_,_,_,_,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,e,e,e,e,e,_,_,_,_,E,E,_}, // 1
{_,E,e,e,e,e,_,_,_,_,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,R,e,e,e,e,e,e,_,_,_,E,E,_}, // 2
{_,E,E,e,_,_,_,_,_,_,R,R,R,r,_,_,_,_,R,R,R,R,R,_,_,_,_,_,_,_,_,_,e,e,e,_,_,E,l,_}, // 3
{_,E,E,E,_,_,_,_,R,R,R,R,r,_,_,_,_,_,_,R,R,R,_,_,_,_,_,_,_,_,_,_,e,e,e,_,_,_,l,_}, // 4
{_,E,E,_,_,_,_,_,R,R,R,r,_,_,_,_,_,_,_,r,r,R,_,_,_,_,_,_,_,_,_,_,_,e,e,_,_,_,l,_}, // 5
{_,l,E,_,_,_,_,R,R,R,_,_,_,_,_,_,_,_,_,_,r,R,_,_,_,E,E,E,e,_,_,_,_,e,E,_,_,_,E,_}, // 6
{_,l,l,_,_,_,_,R,R,R,_,_,_,_,_,_,_,_,_,_,r,r,_,_,_,E,E,E,e,e,_,_,e,E,E,_,_,_,E,_}, // 7
{_,l,l,_,_,_,e,R,R,_,_,_,_,_,_,_,_,_,_,r,r,_,_,_,e,e,e,e,e,e,_,_,E,E,E,_,_,_,E,_}, // 8
{_,l,_,_,_,_,e,R,R,_,_,_,_,_,_,_,_,_,_,r,r,_,_,_,e,e,_,_,e,e,_,_,E,E,E,_,_,E,E,_}, // 9
{_,E,_,_,_,e,e,R,R,R,_,_,_,_,_,_,_,_,r,r,r,_,_,_,e,e,_,_,e,e,e,E,E,E,E,E,E,E,E,_}, // 10
{_,E,_,_,e,e,e,e,R,R,_,_,_,_,_,_,_,_,r,r,r,R,_,_,e,e,_,_,e,e,E,E,E,E,E,E,E,E,E,_}, // 11
{_,E,_,_,e,e,e,e,R,R,R,_,_,_,_,_,_,_,_,r,r,R,_,_,e,e,_,_,_,_,E,E,E,E,E,_,_,E,E,_}, // 12
{_,E,e,e,e,e,e,e,R,R,R,R,_,_,_,_,_,_,_,r,r,R,_,_,e,E,E,_,_,_,E,E,E,_,_,_,_,_,E,_}, // 13
{_,e,e,e,e,e,e,R,R,R,R,R,R,r,r,_,_,_,_,U,r,r,_,_,E,E,E,_,_,_,_,E,E,_,_,_,_,_,E,_}, // 14
{_,e,e,e,e,e,R,R,R,R,R,R,R,r,r,_,_,_,_,U,U,_,_,_,_,l,l,l,_,_,_,_,_,_,_,_,_,_,E,_}, // 15
{_,e,e,e,e,R,R,R,R,R,R,R,R,R,r,_,_,_,U,U,r,_,_,_,_,L,l,l,_,_,_,_,_,_,_,E,_,_,E,_}, // 16
{_,e,e,e,e,R,R,R,R,R,R,R,R,R,r,_,_,_,_,r,r,R,_,_,_,_,l,l,E,_,_,_,_,E,E,E,E,_,E,_}, // 17
{_,e,e,e,e,R,R,R,R,R,R,R,R,R,r,r,_,_,_,U,U,r,R,_,_,_,l,l,E,E,E,E,E,E,E,E,E,E,E,_}, // 18
{_,e,e,e,e,R,R,R,R,R,R,R,R,R,r,_,_,_,_,u,U,r,R,e,_,_,l,l,l,l,l,l,l,l,l,l,l,l,l,_}, // 19
{_,e,e,e,e,R,R,R,R,R,R,R,R,R,_,_,_,_,_,u,U,r,R,e,_,_,l,l,l,l,_,_,_,_,l,l,l,l,l,_}, // 20
{_,e,e,e,e,e,e,R,R,R,R,R,R,R,_,_,_,_,_,U,U,r,R,_,_,_,L,L,l,_,_,_,_,_,_,_,_,_,_,_}, // 21
{_,_,e,e,e,e,e,e,e,e,e,R,R,_,_,_,_,_,_,U,U,r,R,_,_,_,m,L,L,_,_,_,_,_,_,_,_,_,_,_}, // 22
{_,_,E,E,E,e,e,e,e,e,e,e,R,_,_,_,_,_,_,U,U,r,R,_,_,_,m,L,_,_,_,_,_,_,_,_,_,_,_,_}, // 23
{_,_,_,E,E,E,E,E,E,e,e,e,_,_,_,_,_,_,_,u,u,r,_,_,_,_,L,L,_,_,_,_,_,_,_,L,L,L,l,_}, // 24
{_,_,_,_,E,E,E,E,E,E,E,E,_,_,_,_,_,_,_,_,U,r,_,_,_,_,l,l,_,_,_,_,_,_,m,m,L,L,L,_}, // 25
{_,_,_,_,_,_,l,E,_,_,l,E,_,_,_,_,_,_,_,_,U,U,_,_,_,E,l,l,_,_,_,_,_,M,m,m,m,L,L,_}, // 26
{_,_,_,_,_,_,l,l,_,_,l,l,_,_,_,_,_,_,_,_,u,U,_,_,_,E,l,L,_,_,_,_,_,M,M,m,m,m,L,_}, // 27
{_,_,_,l,l,l,l,_,_,_,l,E,_,_,_,_,_,_,_,_,C,U,r,_,_,_,l,L,_,_,_,_,_,x,M,M,m,m,L,_}, // 28
{_,_,l,l,l,l,_,_,_,_,E,E,_,_,_,_,_,_,_,_,C,u,r,_,_,_,l,L,m,_,_,_,X,x,x,M,m,m,L,_}, // 29
{_,l,l,l,_,_,_,_,_,_,E,E,e,R,_,_,_,_,_,C,c,C,r,_,_,_,l,L,m,x,X,X,X,X,x,M,m,m,L,_}, // 30
{_,l,l,_,_,_,_,_,_,_,_,e,e,R,r,U,_,_,_,c,c,C,r,_,_,_,L,m,m,M,x,X,X,x,x,M,m,m,L,_}, // 31
{_,l,_,_,_,_,_,_,_,_,_,_,_,R,r,r,_,_,_,c,c,u,r,_,_,_,m,m,m,_,_,_,x,x,M,m,m,L,L,_}, // 32
{_,L,_,_,_,_,_,_,_,_,_,_,_,_,R,r,_,_,_,_,u,U,_,_,_,_,M,m,m,_,_,_,M,M,m,m,L,L,l,_}, // 33
{_,L,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,M,m,_,_,_,_,m,m,m,L,l,l,E,_}, // 34
{_,m,m,_,_,_,_,L,l,l,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,m,m,_,_,_,_,m,L,L,l,E,e,e,_}, // 35
{_,m,m,m,_,_,m,L,L,l,E,E,_,_,_,_,_,_,_,_,_,_,_,_,_,m,m,L,_,_,_,L,L,l,l,E,e,R,R,_}, // 36
{_,m,m,m,M,M,M,m,L,l,l,E,E,_,_,e,e,e,E,_,_,_,_,M,m,L,L,_,_,_,L,L,l,l,E,e,r,U,U,_}, // 37
{_,_,m,m,M,M,M,_,_,_,l,E,E,E,e,e,E,E,l,L,m,x,x,M,m,L,L,_,_,_,l,l,l,E,e,R,U,u,C,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};

RR_DEFINE_MAZE(WAVE_HC, 10) = {
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c}
};
RR_DEFINE_MAZE(WAVE_GA, 10) = {
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c}
};
RR_DEFINE_MAZE(WAVE_OC, 10) = {
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c},
    {c,c,c,c,c}
};
RR_DEFINE_MAZE(BURROW, 4) = {{1, 1}, {0, 1}};

RR_DEFINE_MAZE(OCEAN, 80) = {
// clang-format off
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,_,a,a,a,a,a,a,_,_,a,a,a,a,a,a,a,_,X,X,X,x,x,x,x,x,x,x,X,X,X,X,X,X,X,X,X,X,X,_}, // 1
{_,a,a,a,a,a,a,a,a,_,_,a,a,a,_,_,a,_,X,_,_,x,_,_,x,_,_,_,_,_,_,_,_,_,_,_,_,_,X,_}, // 2
{_,a,a,a,a,a,a,a,a,a,_,_,a,_,_,a,a,_,X,X,_,_,_,x,x,_,A,A,A,a,a,_,a,a,a,_,X,_,X,_}, // 3
{_,a,a,_,_,_,a,a,a,a,_,_,a,_,_,a,_,_,X,X,X,_,_,x,x,_,A,A,A,_,a,_,a,_,a,_,X,X,X,_}, // 4
{_,a,_,_,A,_,_,a,a,a,_,_,a,a,_,a,_,_,X,X,X,a,_,x,x,_,A,A,A,_,a,a,a,_,a,a,a,_,_,_}, // 5
{_,a,_,A,A,A,_,a,a,a,_,_,_,a,_,a,a,_,_,_,_,_,_,_,x,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 6
{_,a,_,A,A,_,_,a,a,_,_,a,a,a,_,_,A,A,A,_,_,x,x,M,M,M,M,M,M,M,M,m,m,m,m,_,m,m,m,_}, // 7
{_,a,_,A,A,_,a,a,a,_,a,a,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,m,m,m,_,L,_}, // 8
{_,a,a,A,_,_,a,a,a,a,a,_,_,l,l,l,l,l,l,l,l,_,_,_,l,L,L,L,L,L,L,L,L,_,_,_,_,_,L,_}, // 9
{_,a,a,_,_,a,a,a,_,X,_,_,l,l,l,l,l,_,_,_,l,l,l,l,l,_,_,_,_,_,_,_,L,L,L,_,_,_,L,_}, // 10
{_,a,a,a,a,a,a,_,_,X,_,_,l,l,_,_,_,_,_,_,_,_,_,_,_,_,_,E,E,l,l,_,_,_,L,L,L,L,L,_}, // 11
{_,a,a,a,a,a,_,_,X,X,_,_,l,l,E,E,E,E,_,_,_,E,E,E,E,E,E,E,E,l,l,l,l,_,_,_,_,L,_,_}, // 12
{_,a,a,a,a,_,_,X,X,_,_,_,l,l,_,_,_,E,E,E,E,E,_,_,E,E,E,E,E,l,l,l,l,l,l,l,_,_,_,_}, // 13
{_,a,a,a,_,_,X,X,_,_,_,_,_,_,_,_,_,_,_,_,_,E,E,_,_,_,_,E,E,_,_,l,l,l,l,l,l,_,_,_}, // 14
{_,a,a,_,_,X,X,_,_,C,C,C,C,C,C,C,C,C,C,c,_,_,E,_,_,_,E,E,E,_,_,_,_,_,_,l,l,l,_,_}, // 15
{_,a,_,_,x,x,x,_,u,u,_,_,_,_,_,C,C,C,C,c,c,_,E,E,_,E,E,E,E,l,l,l,l,l,_,_,l,l,L,_}, // 16
{_,A,A,_,x,x,_,_,u,_,_,c,c,c,_,_,C,C,C,_,c,_,E,E,_,_,E,E,_,_,_,l,l,l,l,_,_,l,L,_}, // 17
{_,A,A,_,x,x,_,u,u,_,c,c,c,c,c,_,_,_,_,_,c,_,E,E,e,_,_,_,_,e,_,_,_,_,l,l,_,_,L,_}, // 18
{_,A,A,_,x,x,_,u,u,_,c,c,c,c,c,c,c,c,c,c,c,_,E,E,e,e,_,e,e,e,e,e,e,_,_,l,l,_,L,_}, // 19
{_,A,A,_,x,x,_,u,u,_,c,c,c,c,c,_,_,_,_,_,_,_,_,_,e,e,e,e,e,e,e,e,e,e,_,l,l,_,L,_}, // 20
{_,A,A,_,x,x,_,u,u,_,_,c,c,c,_,_,U,U,U,U,r,r,r,_,_,e,e,e,e,_,_,_,R,R,_,l,l,_,L,_}, // 21
{_,A,A,_,x,x,_,u,u,u,_,_,_,_,_,U,U,U,U,U,r,r,r,r,_,_,e,_,_,_,_,R,R,R,_,l,_,_,L,_}, // 22
{_,_,_,_,x,x,_,_,u,u,u,U,U,U,U,U,U,U,_,_,_,r,r,r,r,_,_,_,R,R,R,R,R,_,_,l,_,L,L,_}, // 23
{_,a,a,_,x,x,x,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,r,r,r,R,R,R,R,R,R,_,_,l,l,_,L,L,_}, // 24
{_,a,a,_,_,x,x,x,x,x,_,_,_,x,x,x,x,M,M,M,M,M,_,_,r,r,R,R,_,_,_,_,_,l,l,_,_,L,L,_}, // 25
{_,a,a,_,_,_,x,x,x,x,x,x,x,x,x,x,M,M,M,M,M,M,M,_,_,r,R,_,_,L,L,L,L,L,l,_,L,L,L,_}, // 26
{_,a,a,a,_,_,_,_,_,x,x,x,x,x,_,_,_,_,_,_,M,M,M,M,_,_,_,_,L,L,L,L,L,_,_,_,L,L,L,_}, // 27
{_,a,_,a,a,_,_,_,_,_,_,_,_,_,_,_,x,x,_,_,_,M,M,M,_,L,L,L,L,L,_,_,_,_,_,_,_,m,m,_}, // 28
{_,a,_,_,a,a,_,_,_,x,x,x,x,_,_,x,x,x,x,_,_,M,M,_,_,m,m,m,m,_,_,x,x,x,x,_,_,m,m,_}, // 29
{_,X,_,_,_,a,a,_,_,x,x,x,x,x,x,x,x,x,x,_,_,M,M,_,m,m,m,_,_,_,x,x,x,x,x,x,_,m,m,_}, // 30
{_,X,_,_,a,a,a,a,_,x,x,_,_,_,x,x,x,x,_,_,M,M,_,_,m,m,_,_,x,_,_,x,x,x,x,x,_,m,m,_}, // 31
{_,X,_,A,A,A,A,A,_,x,x,x,_,_,_,M,_,_,_,M,M,_,_,m,m,_,_,x,x,_,_,_,x,x,x,_,_,m,m,_}, // 32
{_,X,_,A,A,_,A,A,_,_,x,x,x,_,_,M,M,_,_,M,M,_,m,m,M,M,M,x,_,_,M,_,x,x,x,_,_,m,m,_}, // 33
{_,X,_,A,_,_,_,A,A,_,_,x,x,x,_,M,M,_,M,M,M,M,M,M,M,M,_,_,_,M,M,M,M,M,_,_,_,_,m,_}, // 34
{_,X,_,A,A,_,A,A,A,A,_,x,x,x,_,_,M,_,M,M,M,M,M,M,M,_,_,M,M,M,M,M,M,M,_,_,_,_,m,_}, // 35
{_,X,_,A,A,A,A,A,A,A,_,_,x,x,x,_,M,_,_,M,M,M,_,_,_,_,M,M,M,M,_,_,M,M,M,_,_,M,m,_}, // 36
{_,X,_,_,_,_,_,_,_,_,_,X,X,x,x,_,M,M,_,_,_,_,_,M,M,M,M,M,M,_,_,_,M,M,M,M,M,M,_,_}, // 37
{_,X,X,X,X,X,X,X,X,X,X,X,X,X,_,_,M,M,M,M,M,M,M,M,M,M,M,_,_,_,_,_,_,M,M,M,M,_,_,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
RR_DEFINE_MAZE(HELL_CREEK_ANCIENT, 80) = {
//                     11  13  15  17  19  21  23  25  27  29  31  33  35  37  39
// 1 2 3 4 5 6 7 8 9 10  12  14  16  18  20  22  24  26  28  30  32  34  36  38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,S,S,S,S,S,_,_,_,_,s,s,s,_,_,s,s,s,s,_,_,s,s,s,G,G,G,G,G,G,G,G,G,G,G,G,G,s,s,_}, // 1
{_,S,S,S,_,_,_,_,s,s,s,_,s,_,s,s,_,_,s,_,s,s,_,_,_,_,_,_,_,G,G,_,_,_,_,_,_,s,s,_}, // 2
{_,S,S,S,s,_,_,s,s,_,_,_,s,_,s,_,_,S,S,_,s,_,_,_,g,g,g,g,_,_,G,G,G,G,_,_,_,_,_,_}, // 3
{_,S,_,s,s,s,_,_,s,s,_,_,s,_,s,_,S,S,S,_,s,_,_,_,g,_,_,g,g,_,G,G,_,_,_,g,g,g,g,_}, // 4
{_,S,_,_,s,s,_,_,_,s,s,_,s,_,s,_,_,S,_,_,s,_,_,G,G,G,_,_,g,_,_,g,g,g,g,g,g,_,g,_}, // 5
{_,_,_,_,s,s,_,S,S,s,s,_,G,_,s,s,_,_,_,s,s,_,G,G,G,G,G,_,g,_,g,g,g,g,_,_,_,_,g,_}, // 6
{_,_,G,G,G,_,_,S,S,s,_,_,G,_,_,s,s,s,s,s,_,_,G,G,G,G,G,_,g,_,g,g,g,_,_,g,g,g,g,_}, // 7
{_,G,G,G,G,_,_,S,S,_,_,G,G,_,_,_,_,_,_,_,_,_,_,G,G,G,_,_,g,_,_,_,_,_,Q,Q,_,_,_,_}, // 8
{_,G,G,_,_,_,_,_,_,_,G,G,_,_,s,s,s,s,s,s,s,_,_,_,_,_,_,g,g,g,g,Q,Q,Q,Q,_,_,g,g,_}, // 9
{_,g,G,_,g,g,_,_,g,g,G,_,_,S,S,s,s,s,s,s,s,s,_,_,_,G,g,g,_,_,_,_,Q,Q,Q,_,Q,g,g,_}, // 10
{_,g,g,g,g,g,g,g,g,g,_,_,S,S,S,_,_,_,_,s,s,s,s,_,_,_,_,_,_,q,_,_,_,Q,Q,_,Q,_,g,_}, // 11
{_,g,_,_,_,_,g,g,g,_,_,_,_,_,_,_,G,G,G,G,G,G,G,_,_,_,_,q,q,q,q,_,_,_,Q,Q,Q,_,_,_}, // 12
{_,g,g,g,g,_,_,_,_,_,g,g,g,g,g,G,G,G,G,_,_,_,_,_,_,_,q,q,_,_,q,q,q,_,_,Q,Q,Q,_,_}, // 13
{_,g,_,g,g,g,g,g,g,g,g,g,g,g,g,G,G,_,_,_,g,g,_,G,G,_,_,q,q,_,_,q,q,q,_,_,_,Q,Q,_}, // 14
{_,g,_,_,_,_,g,g,g,_,_,_,_,_,g,G,_,_,G,g,g,g,g,G,G,G,_,_,q,q,_,_,_,q,q,Q,_,_,Q,_}, // 15
{_,q,q,q,Q,_,_,g,g,_,G,g,g,_,_,_,_,G,G,_,_,g,_,_,G,G,G,_,_,T,T,T,_,_,q,Q,Q,Q,Q,_}, // 16
{_,q,_,_,Q,Q,_,_,_,_,_,_,g,g,g,_,_,G,G,G,_,g,g,_,_,G,G,G,_,_,_,T,T,_,_,_,Q,Q,Q,_}, // 17
{_,q,_,_,_,Q,_,_,Q,Q,Q,_,_,_,g,Q,_,_,G,G,_,g,g,g,_,G,G,G,s,s,_,_,T,T,T,_,_,_,Q,_}, // 18
{_,q,_,_,Q,Q,_,Q,Q,Q,Q,Q,Q,_,_,Q,Q,_,_,_,_,_,g,g,_,G,G,G,s,s,s,_,_,_,T,T,T,_,_,_}, // 19
{_,q,_,Q,Q,Q,_,_,_,_,_,_,q,q,_,_,Q,Q,Q,g,g,g,g,_,_,_,G,G,s,s,s,_,_,_,_,_,T,t,t,_}, // 20
{_,T,_,Q,g,g,g,g,g,g,G,_,q,q,q,_,Q,_,_,g,g,g,_,_,_,_,_,_,_,_,_,_,g,g,g,_,_,_,t,_}, // 21
{_,T,_,_,_,_,_,_,g,g,_,_,_,_,q,_,Q,_,_,_,_,_,_,_,_,_,_,_,g,g,g,g,g,g,g,G,G,_,t,_}, // 22
{_,T,_,_,t,t,t,_,_,_,_,T,T,T,q,_,Q,Q,_,_,_,_,Q,g,g,g,g,g,g,g,_,_,_,_,_,_,_,_,t,_}, // 23
{_,T,_,_,t,_,t,_,_,_,T,T,_,q,q,_,Q,Q,Q,Q,Q,Q,Q,_,_,_,_,_,_,_,_,_,_,_,t,t,t,t,t,_}, // 24
{_,T,_,t,t,_,t,T,_,T,T,T,_,q,q,_,Q,_,Q,Q,Q,_,_,_,q,q,q,q,q,_,q,Q,_,t,t,_,_,_,_,_}, // 25
{_,T,_,t,t,_,_,T,T,T,_,_,_,_,q,_,Q,_,_,_,_,_,q,q,q,_,_,_,q,q,q,Q,_,t,_,_,A,A,A,_}, // 26
{_,T,_,t,_,_,_,_,T,_,_,T,T,_,_,_,Q,Q,Q,Q,Q,Q,q,_,_,_,q,q,q,_,q,Q,_,t,t,t,t,_,A,_}, // 27
{_,t,_,t,_,A,_,_,_,_,T,T,T,T,T,_,_,_,_,_,_,_,_,_,q,q,q,_,_,_,_,_,_,_,_,_,_,_,A,_}, // 28
{_,t,_,t,_,A,A,A,_,_,T,T,_,T,T,T,T,T,T,T,T,q,q,q,q,q,_,_,A,A,A,A,A,A,A,_,_,_,A,_}, // 29
{_,t,_,A,_,A,_,A,A,_,t,t,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,a,a,A,_,_,_,_,A,A,A,A,A,_}, // 30
{_,t,_,A,_,A,_,A,A,_,_,t,t,_,_,_,_,a,a,a,a,a,a,a,a,_,_,a,a,_,_,_,_,_,_,_,_,_,_,_}, // 31
{_,t,_,A,_,A,_,_,t,t,_,_,t,_,_,_,a,a,_,a,a,a,a,a,a,a,_,a,a,_,_,x,x,x,x,x,x,x,x,_}, // 32
{_,t,_,A,_,A,A,_,_,t,t,_,t,_,_,a,a,_,_,_,a,a,_,_,_,a,_,_,a,_,x,x,x,_,_,_,_,_,x,_}, // 33
{_,t,_,A,_,_,A,A,_,_,t,t,t,_,a,a,_,_,_,_,a,_,_,a,a,a,a,_,a,_,x,x,_,_,_,_,_,x,x,_}, // 34
{_,t,_,A,A,_,_,A,A,_,_,t,t,_,a,_,_,_,_,a,a,_,_,_,_,_,a,a,a,_,x,x,_,x,x,x,x,x,_,_}, // 35
{_,A,_,_,A,A,_,_,A,A,_,t,t,_,a,_,a,a,a,a,_,_,_,X,X,_,_,a,a,_,x,x,_,x,_,_,_,_,_,_}, // 36
{_,A,A,_,_,A,A,_,_,A,_,_,_,_,a,_,a,_,_,_,_,_,_,_,X,X,_,_,_,_,x,x,_,x,x,x,_,_,_,_}, // 37
{_,A,A,A,A,A,A,A,A,A,a,a,a,a,a,_,X,X,X,X,X,X,X,X,X,X,X,X,X,X,X,_,_,_,_,x,x,x,x,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
RR_DEFINE_MAZE(HALLOWEEN, 80) = {
//                     11  13  15  17  19  21  23  25  27  29  31  33  35  37  39
// 1 2 3 4 5 6 7 8 9 10  12  14  16  18  20  22  24  26  28  30  32  34  36  38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 0
{_,L,L,L,L,L,_,_,l,l,l,l,l,l,_,_,m,m,m,m,m,m,m,m,_,_,l,l,l,l,l,l,_,_,L,L,L,L,L,_}, // 1
{_,L,L,L,L,L,_,l,l,l,_,_,l,l,l,m,m,m,M,M,M,M,m,m,m,l,l,l,_,_,l,l,l,_,L,L,L,L,L,_}, // 2
{_,L,L,L,L,L,l,l,_,_,_,_,_,l,l,m,m,M,M,M,M,M,M,m,m,l,l,_,_,_,_,_,l,l,L,L,L,L,L,_}, // 3
{_,L,_,L,l,l,l,_,_,l,l,l,_,_,l,m,M,M,M,x,x,M,M,M,m,l,_,_,l,l,l,_,_,l,L,l,L,_,L,_}, // 4
{_,L,_,l,l,l,_,_,l,l,l,l,l,_,_,_,M,M,_,x,x,_,M,M,_,_,_,l,l,l,l,l,_,_,L,l,l,_,L,_}, // 5
{_,_,_,l,l,l,_,l,l,l,_,l,l,l,_,_,M,M,_,x,x,_,M,M,_,_,l,l,l,_,l,l,l,_,L,l,l,_,_,_}, // 6
{_,l,l,l,_,e,l,l,l,_,_,_,l,l,l,_,_,_,_,x,x,_,_,_,_,l,l,l,_,_,_,l,l,l,e,_,l,l,l,_}, // 7
{_,l,l,_,_,e,e,e,_,_,e,_,_,l,l,l,l,_,x,x,x,x,_,l,l,l,l,_,_,e,_,_,e,e,e,_,_,l,l,_}, // 8
{_,l,_,_,e,e,e,e,e,_,e,e,_,_,l,l,_,_,x,x,x,x,_,_,l,l,_,_,e,e,_,e,e,e,e,e,_,_,l,_}, // 9
{_,_,_,e,e,e,_,e,e,_,_,e,e,_,_,_,_,x,x,x,x,x,x,_,_,_,_,e,e,_,_,e,e,_,e,e,e,_,_,_}, // 10
{_,e,e,e,_,e,_,_,e,e,e,e,e,e,_,_,x,x,x,x,x,x,x,x,_,_,e,e,e,e,e,e,_,_,e,_,e,e,e,_}, // 11
{_,e,e,_,_,r,r,_,_,e,e,_,_,e,_,x,x,x,a,a,a,a,x,x,x,_,e,_,_,e,e,_,_,r,r,_,_,e,e,_}, // 12
{_,e,_,_,r,r,r,r,_,_,e,e,_,_,_,x,x,a,a,a,a,a,a,x,x,_,_,_,e,e,_,_,r,r,r,r,_,_,e,_}, // 13
{_,_,_,r,r,r,r,r,r,_,_,e,e,_,x,x,a,a,t,t,t,t,a,a,x,x,_,e,e,_,_,r,r,r,r,r,r,_,_,_}, // 14
{_,r,r,r,_,r,_,r,r,r,_,_,e,_,x,a,a,t,t,t,t,t,t,a,a,x,_,e,_,_,r,r,r,_,r,_,r,r,r,_}, // 15
{_,r,r,_,_,r,_,_,r,r,r,_,_,_,x,a,t,t,T,s,s,T,t,t,a,x,_,_,_,r,r,r,_,_,r,_,_,r,r,_}, // 16
{_,r,_,_,u,u,u,_,_,r,r,r,_,_,x,a,t,T,S,S,S,S,T,t,a,x,_,_,r,r,r,_,_,u,u,u,_,_,r,_}, // 17
{_,_,_,u,u,u,u,u,_,_,r,r,_,_,x,a,t,T,S,S,S,S,T,t,a,x,_,_,r,r,_,_,u,u,u,u,u,_,_,_}, // 18
{_,u,u,u,_,u,_,u,u,_,_,r,_,_,x,a,t,t,T,s,s,T,t,t,a,x,_,_,r,_,_,u,u,_,u,_,u,u,u,_}, // 19
{_,u,u,_,_,u,_,_,u,u,_,_,_,_,x,a,a,t,t,t,t,t,t,a,a,x,_,_,_,_,u,u,_,_,u,_,_,u,u,_}, // 20
{_,u,_,_,C,C,C,_,_,u,u,_,_,_,x,x,a,a,t,t,t,t,a,a,x,x,_,_,_,u,u,_,_,C,C,C,_,_,u,_}, // 21
{_,_,_,C,C,C,C,C,_,_,u,u,_,_,_,x,x,a,a,a,a,a,a,x,x,_,_,_,u,u,_,_,C,C,C,C,C,_,_,_}, // 22
{_,C,C,C,_,C,_,C,C,_,_,u,u,_,_,x,x,x,a,a,a,a,x,x,x,_,_,u,u,_,_,C,C,_,c,_,C,C,C,_}, // 23
{_,C,C,_,_,C,_,_,C,C,_,_,u,u,_,_,x,x,x,x,x,x,x,x,_,_,u,u,_,_,C,C,_,_,c,_,_,C,C,_}, // 24
{_,C,_,_,c,c,c,_,_,C,C,_,_,u,u,_,_,_,x,x,x,x,_,_,_,u,u,_,_,C,C,_,_,c,c,c,_,_,C,_}, // 25
{_,_,_,c,c,c,c,c,_,_,C,C,_,_,u,u,_,_,_,_,_,_,_,_,u,u,_,_,C,C,_,_,c,c,c,c,c,_,_,_}, // 26
{_,c,c,C,C,c,C,C,c,_,_,C,C,_,_,u,u,_,_,_,_,_,_,u,u,_,_,C,C,_,_,c,C,C,c,C,C,c,c,_}, // 27
{_,c,C,C,_,C,_,C,C,c,_,_,C,C,_,_,u,u,u,_,_,u,u,u,_,_,C,C,_,_,c,C,C,_,c,_,C,C,c,_}, // 28
{_,c,C,_,_,C,_,_,C,C,c,_,_,C,C,_,_,u,u,_,_,u,u,_,_,C,C,_,_,c,C,C,_,_,c,_,_,C,c,_}, // 29
{_,_,_,_,_,c,_,_,_,C,C,c,_,_,C,C,_,_,_,_,_,_,_,_,C,C,_,_,c,C,C,_,_,_,c,_,_,_,_,_}, // 30
{_,L,L,_,L,L,L,_,_,_,C,C,c,_,_,C,C,C,_,_,_,_,C,C,C,_,_,c,C,C,_,_,_,L,L,L,_,L,L,_}, // 31
{_,L,L,L,L,_,L,L,L,_,_,C,C,c,_,_,C,C,C,C,C,C,C,C,_,_,c,C,C,_,_,L,L,L,_,L,L,L,L,_}, // 32
{_,_,_,L,_,_,_,L,L,L,_,_,C,C,c,_,_,C,C,C,C,C,C,_,_,c,C,C,_,_,L,L,L,_,_,L,L,_,_,_}, // 33
{_,L,_,_,_,L,_,_,L,L,L,_,_,C,C,c,c,_,_,c,c,_,_,c,c,C,C,_,_,L,L,L,L,L,L,_,_,_,L,_}, // 34
{_,L,L,_,L,L,L,L,L,L,L,L,_,_,C,C,C,c,_,c,c,_,c,C,C,C,_,_,L,L,L,_,_,L,L,L,_,L,L,_}, // 35
{_,L,L,L,L,L,L,L,_,_,L,L,L,_,_,C,C,C,c,c,c,c,C,C,C,_,_,L,L,L,_,_,L,L,L,L,L,L,L,_}, // 36
{_,_,_,L,L,L,_,_,_,_,_,L,L,L,_,_,C,C,C,C,C,C,C,C,_,_,L,L,L,_,_,_,_,_,L,L,L,_,_,_}, // 37
{_,_,_,_,_,_,_,_,L,L,L,L,L,L,L,_,_,C,C,C,C,C,C,_,_,L,L,L,L,L,L,L,_,_,_,_,_,_,_,_}, // 38
{_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_,_}, // 39
};
// clang-format on

#define MAZE_ENTRY(MAZE, GRID_SIZE)                                            \
    (sizeof(RR_MAZE_##MAZE[0]) / sizeof(struct rr_maze_grid)), GRID_SIZE,      \
        &RR_MAZE_##MAZE[0][0]

struct rr_maze_declaration RR_MAZES[rr_biome_id_max] = {
    {MAZE_ENTRY(HELL_CREEK, 1024), 10, {
        {22, 24, 3, 3, 23, 25, 1},   // 0
        {34, 28, 3, 1, 35, 28, 20},  // 1
        {34, 25, 3, 2, 35, 26, 40},  // 2
        {18, 21, 3, 3, 19, 22, 60},  // 3
        {26, 18, 3, 3, 27, 19, 80},  // 4
        {9,  28, 4, 4, 11, 30, 80},  // 5
        {38, 13, 1, 3, 38, 14, 100}, // 6
        {1,  37, 2, 2, 1,  38, 100}, // 7
        {4,  24, 2, 2, 5,  25, 100}, // 8
        {23, 1,  1, 1, 23, 1,  120}, // 9
    }},
    {MAZE_ENTRY(GARDEN, 1024), 10, {
        {17, 1,  1, 1, 17, 1,  1},   // 0
        {4,  10, 2, 2, 4,  10, 20},  // 1
        {30, 13, 2, 2, 30, 13, 40},  // 2
        {16, 15, 2, 2, 16, 15, 60},  // 3
        {21, 28, 2, 2, 21, 28, 60},  // 4
        {7,  23, 2, 2, 7,  23, 80},  // 5
        {25, 33, 2, 2, 25, 33, 80},  // 6
        {10, 32, 2, 2, 10, 32, 100}, // 7
        {31, 26, 2, 2, 31, 26, 100}, // 8
        {34, 12, 2, 2, 34, 12, 120}, // 9
    }},
    {MAZE_ENTRY(OCEAN, 1024), 15, {
        {26, 3, 3, 3, 27, 4, 1},   // 0
        {18, 21, 2, 2, 18, 21, 20},  // 1
        {25, 20, 2, 2, 25, 20, 40},  // 2
        {15, 9, 2, 2, 15, 9, 60},    // 3
        {31, 13, 2, 2, 31, 13, 60},  // 4
        {35, 20, 2, 2, 35, 20, 60},  // 5
        {25, 29, 2, 2, 25, 29, 80},  // 6
        {38, 7, 1, 1, 38, 7, 80},    // 7
        {37, 27, 2, 2, 37, 27, 80},  // 8
        {23, 37, 2, 2, 23, 37, 100}, // 9
        {24, 7, 1, 1, 24, 7, 100},   // 10
        {17, 25, 2, 2, 17, 25, 100}, // 11
        {15, 32, 1, 1, 15, 32, 120}, // 12
        {24, 1, 1, 1, 24, 1, 120},   // 13
        {6, 16, 1, 1, 6, 16, 120},   // 14
    }},
    {MAZE_ENTRY(DESERT, 1024), 16, {
        {19, 30, 2, 2, 19, 30, 1},   // 0: Common Start
        {20, 26, 2, 2, 20, 26, 15},  // 1: Unusual Chokepoint
        {18, 10, 2, 2, 18, 10, 30},  // 2: Rare Valley
        {18, 1,  2, 2, 18, 1,  45},  // 3: Rare Dunes North
        {28, 1,  2, 2, 28, 1,  55},  // 4: Epic Plateau North
        {25, 6,  2, 2, 25, 6,  65},  // 5: Epic Canyon East
        {34, 10, 2, 2, 34, 10, 75},  // 6: Epic Stronghold East
        {28, 19, 2, 2, 28, 19, 85},  // 7: Legendary Highway East
        {3,  16, 2, 2, 3,  16, 65},  // 8: Epic Basin West
        {8,  13, 2, 2, 8,  13, 50},  // 9: Rare Ridge North West
        {2,  29, 2, 2, 2,  29, 85},  // 10: Legendary Pass West
        {2,  36, 2, 2, 2,  36, 105}, // 11: Mythic Cavern South West
        {15, 37, 2, 2, 15, 37, 120}, // 12: Deep Underground Passage
        {34, 36, 2, 2, 34, 36, 95},  // 13: Legendary Ascent South East
        {34, 26, 2, 2, 34, 26, 135}, // 14: Mythic Basin East
        {29, 30, 2, 2, 29, 30, 150}, // 15: Ultra Sanctuary Deep Desert
    }},
    {MAZE_ENTRY(HALLOWEEN, 1024), 12, {
        {20, 36, 2, 2, 20, 36, 1},   // 0: Common Start (South Mire)
        {20, 30, 2, 2, 20, 30, 15},  // 1: Unusual Mire Chokepoint
        {10, 28, 2, 2, 10, 28, 30},  // 2: Rare Swamp West
        {30, 28, 2, 2, 30, 28, 30},  // 3: Rare Swamp East
        {8,  18, 2, 2, 8,  18, 50},  // 4: Epic Forest West
        {32, 18, 2, 2, 32, 18, 50},  // 5: Epic Forest East
        {14, 10, 2, 2, 14, 10, 70},  // 6: Legendary Graveyard North-West
        {26, 10, 2, 2, 26, 10, 70},  // 7: Legendary Graveyard North-East
        {20, 10, 2, 2, 20, 10, 90},  // 8: Mythic Crypt Entrance
        {15, 20, 2, 2, 15, 20, 120}, // 9: Ancient Catacombs West
        {25, 20, 2, 2, 25, 20, 140}, // 10: Hyper Chamber East
        {20, 20, 2, 2, 20, 20, 180}, // 11: Omega Pumpkin Sanctum
    }},
};

struct rr_maze_declaration RR_WAVE_MAZES[3] = {
    {MAZE_ENTRY(WAVE_HC, 1024), 1, {{2, 2, 5, 5, 2, 2, 1}}},
    {MAZE_ENTRY(WAVE_GA, 1024), 1, {{2, 2, 5, 5, 2, 2, 1}}},
    {MAZE_ENTRY(WAVE_OC, 1024), 1, {{2, 2, 5, 5, 2, 2, 1}}},
};

struct rr_maze_declaration RR_ANCIENT_MAZES[3] = {
    {MAZE_ENTRY(HELL_CREEK_ANCIENT, 1024), 10, {
        {38, 38, 1, 1, 38, 38, 1},   // 0
        {20, 31, 2, 2, 20, 31, 120}, // 1
        {1, 37, 2, 2, 1, 37, 160},   // 2
        {38, 20, 1, 1, 38, 20, 160}, // 3
        {1, 16, 1, 1, 1, 16, 200},   // 4
        {33, 9, 2, 2, 33, 9, 200},   // 5
        {12, 31, 1, 1, 12, 31, 160}, // 6
        {6, 25, 1, 1, 6, 25, 160},   // 7
        {16, 24, 1, 1, 16, 24, 200}, // 8
        {12, 23, 1, 1, 12, 23, 180}, // 9
    }},
    {MAZE_ENTRY(GARDEN, 1024), 10, {
        {17, 1,  1, 1, 17, 1,  1},   // 0
        {4,  10, 2, 2, 4,  10, 20},  // 1
        {30, 13, 2, 2, 30, 13, 40},  // 2
        {16, 15, 2, 2, 16, 15, 60},  // 3
        {21, 28, 2, 2, 21, 28, 60},  // 4
        {7,  23, 2, 2, 7,  23, 80},  // 5
        {25, 33, 2, 2, 25, 33, 80},  // 6
        {10, 32, 2, 2, 10, 32, 100}, // 7
        {31, 26, 2, 2, 31, 26, 100}, // 8
        {34, 12, 2, 2, 34, 12, 120}, // 9
    }},
    {MAZE_ENTRY(OCEAN, 1024), 15, {
        {26, 3, 3, 3, 27, 4, 1},   // 0
        {18, 21, 2, 2, 18, 21, 20},  // 1
        {25, 20, 2, 2, 25, 20, 40},  // 2
        {15, 9, 2, 2, 15, 9, 60},    // 3
        {31, 13, 2, 2, 31, 13, 60},  // 4
        {35, 20, 2, 2, 35, 20, 60},  // 5
        {25, 29, 2, 2, 25, 29, 80},  // 6
        {38, 7, 1, 1, 38, 7, 80},    // 7
        {37, 27, 2, 2, 37, 27, 80},  // 8
        {23, 37, 2, 2, 23, 37, 100}, // 9
        {24, 7, 1, 1, 24, 7, 100},   // 10
        {17, 25, 2, 2, 17, 25, 100}, // 11
        {15, 32, 1, 1, 15, 32, 120}, // 12
        {24, 1, 1, 1, 24, 1, 120},   // 13
        {6, 16, 1, 1, 6, 16, 120},   // 14
    }},
};

uint8_t RR_GLOBAL_BIOME = rr_biome_id_hell_creek;
#undef _
#undef c
#undef C
#undef u
#undef U
#undef r
#undef R
#undef e
#undef E
#undef l
#undef L
#undef m
#undef M
#undef x
#undef X
#undef a
#undef A
#undef t
#undef T
#undef q
#undef Q
#undef g
#undef G
#undef s
#undef S