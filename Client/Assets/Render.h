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

struct rr_maze_grid;
struct rr_renderer;

void rr_triceratops_head_draw(struct rr_renderer *);
void rr_triceratops_body_draw(struct rr_renderer *);
void rr_triceratops_leg1_draw(struct rr_renderer *);
void rr_triceratops_leg2_draw(struct rr_renderer *);
void rr_triceratops_tail_draw(struct rr_renderer *);

void rr_pteranodon_wing1_draw(struct rr_renderer *);
void rr_pteranodon_wing2_draw(struct rr_renderer *);
void rr_pteranodon_body_draw(struct rr_renderer *);

void rr_t_rex_body_draw(struct rr_renderer *);
void rr_t_rex_leg1_draw(struct rr_renderer *);
void rr_t_rex_leg2_draw(struct rr_renderer *);
void rr_t_rex_head_draw(struct rr_renderer *);
void rr_t_rex_tail_draw(struct rr_renderer *);

void rr_dakotaraptor_body_draw(struct rr_renderer *);
void rr_dakotaraptor_wing1_draw(struct rr_renderer *);
void rr_dakotaraptor_wing2_draw(struct rr_renderer *);
void rr_dakotaraptor_head_draw(struct rr_renderer *);
void rr_dakotaraptor_tail_draw(struct rr_renderer *);

void rr_fern_draw(struct rr_renderer *);
void rr_tree_draw(struct rr_renderer *);
void rr_meteor_draw(struct rr_renderer *);
void rr_beehive_draw(struct rr_renderer *);
void rr_cactus_draw(struct rr_renderer *);
void rr_rock_draw(struct rr_renderer *);
void rr_boulder_draw(struct rr_renderer *);
void rr_cactus_draw_radius(struct rr_renderer *, float);
void rr_rock_draw_radius(struct rr_renderer *, float);
void rr_boulder_draw_radius(struct rr_renderer *, float);

void rr_pachycephalosaurus_head_draw(struct rr_renderer *);
void rr_pachycephalosaurus_body_draw(struct rr_renderer *);
void rr_pachycephalosaurus_leg1_draw(struct rr_renderer *);
void rr_pachycephalosaurus_leg2_draw(struct rr_renderer *);
void rr_pachycephalosaurus_tail_draw(struct rr_renderer *);

void rr_ornithomimus_body_draw(struct rr_renderer *);
void rr_ornithomimus_wing1_draw(struct rr_renderer *);
void rr_ornithomimus_wing2_draw(struct rr_renderer *);
void rr_ornithomimus_head_draw(struct rr_renderer *);
void rr_ornithomimus_tail_draw(struct rr_renderer *);

void rr_ankylosaurus_head_draw(struct rr_renderer *);
void rr_ankylosaurus_body_draw(struct rr_renderer *);
void rr_ankylosaurus_tail_draw(struct rr_renderer *);

void rr_quetzalcoatlus_body_draw(struct rr_renderer *);
void rr_quetzalcoatlus_head_draw(struct rr_renderer *);
void rr_quetzalcoatlus_wing1_draw(struct rr_renderer *);
void rr_quetzalcoatlus_wing2_draw(struct rr_renderer *);

void rr_edmontosaurus_body_draw(struct rr_renderer *);
void rr_edmontosaurus_leg1_draw(struct rr_renderer *);
void rr_edmontosaurus_leg2_draw(struct rr_renderer *);
void rr_edmontosaurus_head_draw(struct rr_renderer *);
void rr_edmontosaurus_tail_draw(struct rr_renderer *);

void rr_ant_abdomen_draw(struct rr_renderer *);
void rr_ant_head_draw(struct rr_renderer *);
void rr_ant_thorax_draw(struct rr_renderer *);
void rr_ant_leg_draw(struct rr_renderer *);

void rr_hornet_abdomen_draw(struct rr_renderer *);
void rr_hornet_head_draw(struct rr_renderer *);
void rr_hornet_thorax_draw(struct rr_renderer *);
void rr_hornet_leg_draw(struct rr_renderer *);
void rr_hornet_wing_draw(struct rr_renderer *);

void rr_dragonfly_abdomen_draw(struct rr_renderer *);
void rr_dragonfly_head_draw(struct rr_renderer *);
void rr_dragonfly_thorax_draw(struct rr_renderer *);
void rr_dragonfly_wing_draw(struct rr_renderer *);

void rr_honeybee_abdomen_draw(struct rr_renderer *);
void rr_honeybee_thorax_draw(struct rr_renderer *);
void rr_honeybee_head_draw(struct rr_renderer *);
void rr_honeybee_leg_draw(struct rr_renderer *);
void rr_honeybee_wing_draw(struct rr_renderer *);

void rr_spider_abdomen_draw(struct rr_renderer *);
void rr_spider_head_draw(struct rr_renderer *);
void rr_spider_leg_draw(struct rr_renderer *);

void rr_house_centipede_body_draw(struct rr_renderer *);
void rr_house_centipede_head_draw(struct rr_renderer *);
void rr_house_centipede_leg_draw(struct rr_renderer *);
void rr_lanternfly_wing1_draw(struct rr_renderer *);
void rr_lanternfly_abdomen_draw(struct rr_renderer *);
void rr_lanternfly_leg_draw(struct rr_renderer *);

void rr_sandstone_outer_draw(struct rr_renderer *);
void rr_sandstone_middle_draw(struct rr_renderer *);
void rr_sandstone_inner_draw(struct rr_renderer *);

void rr_whirlpool_outer_draw(struct rr_renderer *);
void rr_whirlpool_middle_draw(struct rr_renderer *);
void rr_whirlpool_inner_draw(struct rr_renderer *);

void rr_kelp_draw(struct rr_renderer *);
void rr_king_mackarel_body_draw(struct rr_renderer *);
void rr_king_mackarel_fin_1_draw(struct rr_renderer *);
void rr_king_mackarel_fin_2_draw(struct rr_renderer *);
void rr_king_mackarel_head_draw(struct rr_renderer *);
void rr_king_mackarel_tail_draw(struct rr_renderer *);
void rr_seagull_wing1_draw(struct rr_renderer *);
void rr_seagull_wing2_draw(struct rr_renderer *);
void rr_seagull_body_draw(struct rr_renderer *);
void rr_sea_snail_body_draw(struct rr_renderer *);
void rr_sea_snail_head_draw(struct rr_renderer *);
void rr_pectinodon_body_draw(struct rr_renderer *);
void rr_pectinodon_head_draw(struct rr_renderer *);
void rr_pectinodon_tail_draw(struct rr_renderer *);
void rr_pectinodon_wing1_draw(struct rr_renderer *);
void rr_pectinodon_wing2_draw(struct rr_renderer *);
void rr_shonisaurus_head_draw(struct rr_renderer *);
void rr_shonisaurus_fin1_draw(struct rr_renderer *);
void rr_shonisaurus_fin2_draw(struct rr_renderer *);
void rr_shonisaurus_fin3_draw(struct rr_renderer *);
void rr_shonisaurus_fin4_draw(struct rr_renderer *);
void rr_shonisaurus_tail_draw(struct rr_renderer *);
void rr_shonisaurus_torso_draw(struct rr_renderer *);
void rr_shonisaurus_stripes_draw(struct rr_renderer *);
void rr_shonisaurus_draw(struct rr_renderer *);

void rr_elasmosaurus_front_flipper_draw(struct rr_renderer *);
void rr_elasmosaurus_rear_flipper_draw(struct rr_renderer *);
void rr_elasmosaurus_body_draw(struct rr_renderer *);
void rr_elasmosaurus_draw(struct rr_renderer *, float);
void rr_elasmosaurus_static_draw(struct rr_renderer *);

void rr_diplodocus_foot_draw(struct rr_renderer *);
void rr_diplodocus_body_draw(struct rr_renderer *);
void rr_diplodocus_head_draw(struct rr_renderer *);
void rr_diplodocus_draw(struct rr_renderer *, float);
void rr_diplodocus_static_draw(struct rr_renderer *);

void rr_pumpkin_draw(struct rr_renderer *, float, uint8_t);
void rr_pumpkin_static_draw(struct rr_renderer *);

void rr_dodo_body_draw(struct rr_renderer *);
void rr_dodo_wing_draw(struct rr_renderer *);
void rr_dodo_head_draw(struct rr_renderer *);
void rr_dodo_draw(struct rr_renderer *, float);
void rr_dodo_static_draw(struct rr_renderer *);

void rr_mosasaurus_front_flipper_draw(struct rr_renderer *);
void rr_mosasaurus_rear_flipper_draw(struct rr_renderer *);
void rr_mosasaurus_body_draw(struct rr_renderer *);
void rr_mosasaurus_draw(struct rr_renderer *, float);
void rr_mosasaurus_static_draw(struct rr_renderer *);

void rr_tarbosaurus_tail_draw(struct rr_renderer *);
void rr_tarbosaurus_leg_draw(struct rr_renderer *);
void rr_tarbosaurus_arm_draw(struct rr_renderer *);
void rr_tarbosaurus_body_draw(struct rr_renderer *);
void rr_tarbosaurus_head_draw(struct rr_renderer *);
void rr_tarbosaurus_draw(struct rr_renderer *, float);
void rr_tarbosaurus_static_draw(struct rr_renderer *);

void rr_trex_tail_draw(struct rr_renderer *);
void rr_trex_leg_draw(struct rr_renderer *);
void rr_trex_arm_draw(struct rr_renderer *);
void rr_trex_body_draw(struct rr_renderer *);
void rr_trex_head_draw(struct rr_renderer *);
void rr_trex_draw(struct rr_renderer *, float);
void rr_trex_static_draw(struct rr_renderer *);


void rr_gravestone_draw(struct rr_renderer *, float, uint32_t);
void rr_gravestone_static_draw(struct rr_renderer *);

void rr_ghost_arm_draw(struct rr_renderer *);
void rr_ghost_body_draw(struct rr_renderer *);
void rr_ghost_wisp_draw(struct rr_renderer *);
void rr_ghost_draw(struct rr_renderer *, float);
void rr_ghost_static_draw(struct rr_renderer *);

void rr_fossil_var0_draw(struct rr_renderer *);
void rr_fossil_var1_draw(struct rr_renderer *);
void rr_fossil_draw(struct rr_renderer *, float, uint32_t);
void rr_fossil_static_draw(struct rr_renderer *);

void rr_jack_cloak_draw(struct rr_renderer *);
void rr_jack_left_arm_draw(struct rr_renderer *);
void rr_jack_body_draw(struct rr_renderer *);
void rr_jack_right_arm_draw(struct rr_renderer *);
void rr_jack_draw(struct rr_renderer *, float, uint8_t);
void rr_jack_static_draw(struct rr_renderer *);

void rr_pumpkin_candy_bucket_draw(struct rr_renderer *, float, uint8_t);
void rr_pumpkin_candy_bucket_static_draw(struct rr_renderer *);

void rr_halloween_bat_wing_draw(struct rr_renderer *);
void rr_halloween_bat_body_draw(struct rr_renderer *);
void rr_halloween_bat_draw(struct rr_renderer *, float);
void rr_halloween_bat_static_draw(struct rr_renderer *);

void rr_halloween_spider_body_draw(struct rr_renderer *);
void rr_halloween_spider_leg_pos_draw(struct rr_renderer *);
void rr_halloween_spider_leg_neg_draw(struct rr_renderer *);
void rr_halloween_spider_draw(struct rr_renderer *, float);
void rr_halloween_spider_static_draw(struct rr_renderer *);

void rr_spinosaurus_tail_draw(struct rr_renderer *);
void rr_spinosaurus_leg_draw(struct rr_renderer *);
void rr_spinosaurus_arm_draw(struct rr_renderer *);
void rr_spinosaurus_body_draw(struct rr_renderer *);
void rr_spinosaurus_head_draw(struct rr_renderer *);
void rr_spinosaurus_draw(struct rr_renderer *, float);
void rr_spinosaurus_static_draw(struct rr_renderer *);

void rr_velociraptor_tail_draw(struct rr_renderer *);
void rr_velociraptor_leg_draw(struct rr_renderer *);
void rr_velociraptor_arm_draw(struct rr_renderer *);
void rr_velociraptor_body_draw(struct rr_renderer *);
void rr_velociraptor_head_draw(struct rr_renderer *);
void rr_velociraptor_draw(struct rr_renderer *, float);
void rr_velociraptor_static_draw(struct rr_renderer *);

void rr_wyvern_dragon_draw(struct rr_renderer *, uint8_t, float);
void rr_ice_dragon_static_draw(struct rr_renderer *);
void rr_fire_dragon_static_draw(struct rr_renderer *);
void rr_lightning_dragon_static_draw(struct rr_renderer *);
void rr_earth_dragon_static_draw(struct rr_renderer *);
void rr_rainbow_dragon_static_draw(struct rr_renderer *);

void rr_bubble_draw(struct rr_renderer *);
void rr_bubble_static_draw(struct rr_renderer *);

void rr_workerfireant_thorax_draw(struct rr_renderer *);
void rr_workerfireant_abdomen_draw(struct rr_renderer *);
void rr_workerfireant_leg_draw(struct rr_renderer *);
void rr_workerfireant_head_draw(struct rr_renderer *);
void rr_solier_ant_body_draw(struct rr_renderer *);
void rr_solier_ant_wing1_draw(struct rr_renderer *);
void rr_solier_ant_wing2_draw(struct rr_renderer *);
void rr_solier_ant_head_draw(struct rr_renderer *);
void rr_solierfireant_body_draw(struct rr_renderer *);
void rr_solierfireant_wing1_draw(struct rr_renderer *);
void rr_solierfireant_wing2_draw(struct rr_renderer *);
void rr_solierfireant_head_draw(struct rr_renderer *);
void rr_babyant_head_draw(struct rr_renderer *);
void rr_babyfireant_head_draw(struct rr_renderer *);
void rr_quenant_body_draw(struct rr_renderer *);
void rr_quenant_thorax_draw(struct rr_renderer *);
void rr_quenant_wing1_draw(struct rr_renderer *);
void rr_quenant_wing2_draw(struct rr_renderer *);
void rr_quenant_head_draw(struct rr_renderer *);
void rr_quenfireant_body_draw(struct rr_renderer *);
void rr_quenfireant_thorax_draw(struct rr_renderer *);
void rr_quenfireant_wing1_draw(struct rr_renderer *);
void rr_quenfireant_wing2_draw(struct rr_renderer *);
void rr_quenfireant_head_draw(struct rr_renderer *);
void rr_anthole_anthole_draw(struct rr_renderer *);
void rr_fireanthole_anthole_draw(struct rr_renderer *);
void rr_antegg_antegg_draw(struct rr_renderer *);
void rr_fireantegg_fireantegg_draw(struct rr_renderer *);

void rr_beetle_body_draw(struct rr_renderer *);
void rr_beetle_body_draw_colored(struct rr_renderer *, uint32_t, uint32_t);
void rr_beetle_pincer1_draw(struct rr_renderer *);
void rr_beetle_pincer2_draw(struct rr_renderer *);

void rr_beetle_mummy_body_draw(struct rr_renderer *, uint32_t);
void rr_beetle_mummy_pincer1_draw(struct rr_renderer *);
void rr_beetle_mummy_pincer2_draw(struct rr_renderer *);

void rr_beetle_king_body_draw(struct rr_renderer *, uint32_t);
void rr_beetle_king_crown_draw(struct rr_renderer *);
void rr_beetle_king_jewel_rings_draw(struct rr_renderer *);

void rr_scorpion_claw1_draw(struct rr_renderer *);
void rr_scorpion_claw2_draw(struct rr_renderer *);
void rr_scorpion_leg_draw(struct rr_renderer *);
void rr_scorpion_body_draw(struct rr_renderer *);
void rr_scorpion_tail_draw(struct rr_renderer *);

void rr_petal_missile_draw(struct rr_renderer *);

void rr_square_draw(struct rr_renderer *);
void rr_hornet_draw(struct rr_renderer *);
void rr_bee_draw(struct rr_renderer *);

void rr_hc_tile_1_draw(struct rr_renderer *);
void rr_hc_tile_2_draw(struct rr_renderer *);
void rr_hc_tile_3_draw(struct rr_renderer *);

void rr_ga_tile_1_draw(struct rr_renderer *);
void rr_ga_tile_2_draw(struct rr_renderer *);
void rr_ga_tile_3_draw(struct rr_renderer *);

void rr_oc_tile_1_draw(struct rr_renderer *);
void rr_oc_tile_2_draw(struct rr_renderer *);
void rr_oc_tile_3_draw(struct rr_renderer *);

void rr_de_tile_1_draw(struct rr_renderer *);
void rr_de_tile_2_draw(struct rr_renderer *);
void rr_de_tile_3_draw(struct rr_renderer *);

void rr_prop_fern_draw(struct rr_renderer *);
void rr_prop_moss_draw(struct rr_renderer *);
void rr_prop_water_lettuce_draw(struct rr_renderer *);
void rr_prop_palm_tree_draw(struct rr_renderer *);
void rr_prop_beech_tree_draw(struct rr_renderer *);

// Crown petals
void rr_petal_crown_draw(struct rr_renderer *);
void rr_petal_crownhell_draw(struct rr_renderer *);

// Totem petal
void rr_petal_totem_draw(struct rr_renderer *);

// CustomWall.c prototypes
void render_custom_map(struct rr_renderer *r, uint8_t biome,
                       struct rr_maze_grid *grid, uint32_t maze_dim,
                       float grid_size, double leftX, double topY,
                       double rightX, double bottomY);
int  cw_biome_uses_custom(uint8_t biome);

// Halloween Bat & Spider
void rr_halloween_bat_draw(struct rr_renderer *, float);
void rr_halloween_bat_static_draw(struct rr_renderer *);
void rr_halloween_spider_draw(struct rr_renderer *, float);
void rr_halloween_spider_static_draw(struct rr_renderer *);

// Spinosaurus
void rr_spinosaurus_tail_draw(struct rr_renderer *);
void rr_spinosaurus_leg_draw(struct rr_renderer *);
void rr_spinosaurus_arm_draw(struct rr_renderer *);
void rr_spinosaurus_body_draw(struct rr_renderer *);
void rr_spinosaurus_head_draw(struct rr_renderer *);
void rr_spinosaurus_draw(struct rr_renderer *, float);
void rr_spinosaurus_static_draw(struct rr_renderer *);

// Velociraptor
void rr_velociraptor_tail_draw(struct rr_renderer *);
void rr_velociraptor_leg_draw(struct rr_renderer *);
void rr_velociraptor_arm_draw(struct rr_renderer *);
void rr_velociraptor_body_draw(struct rr_renderer *);
void rr_velociraptor_head_draw(struct rr_renderer *);
void rr_velociraptor_draw(struct rr_renderer *, float);
void rr_velociraptor_static_draw(struct rr_renderer *);



// Hell Creek wall art (HellCreekWall.c)
void rr_draw_hc_wall_center(struct rr_renderer *);
void rr_draw_hc_wall_top(struct rr_renderer *);
void rr_draw_hc_wall_bottom(struct rr_renderer *);
void rr_draw_hc_wall_left(struct rr_renderer *);
void rr_draw_hc_wall_right(struct rr_renderer *);
void rr_draw_hc_wall_top_left(struct rr_renderer *);
void rr_draw_hc_wall_top_right(struct rr_renderer *);
void rr_draw_hc_wall_bottom_left(struct rr_renderer *);
void rr_draw_hc_wall_bottom_right(struct rr_renderer *);
void rr_draw_hc_wall_top_left_inner(struct rr_renderer *);
void rr_draw_hc_wall_top_right_inner(struct rr_renderer *);
void rr_draw_hc_wall_bottom_left_inner(struct rr_renderer *);
void rr_draw_hc_wall_bottom_right_inner(struct rr_renderer *);
void rr_draw_hc_wall_isolated(struct rr_renderer *);

// Garden wall art (GardenWall.c)
void rr_draw_ga_wall_center(struct rr_renderer *);
void rr_draw_ga_wall_top(struct rr_renderer *);
void rr_draw_ga_wall_bottom(struct rr_renderer *);
void rr_draw_ga_wall_left(struct rr_renderer *);
void rr_draw_ga_wall_right(struct rr_renderer *);
void rr_draw_ga_wall_top_left(struct rr_renderer *);
void rr_draw_ga_wall_top_right(struct rr_renderer *);
void rr_draw_ga_wall_bottom_left(struct rr_renderer *);
void rr_draw_ga_wall_bottom_right(struct rr_renderer *);
void rr_draw_ga_wall_top_left_inner(struct rr_renderer *);
void rr_draw_ga_wall_top_right_inner(struct rr_renderer *);
void rr_draw_ga_wall_bottom_left_inner(struct rr_renderer *);
void rr_draw_ga_wall_bottom_right_inner(struct rr_renderer *);
void rr_draw_ga_wall_isolated(struct rr_renderer *);