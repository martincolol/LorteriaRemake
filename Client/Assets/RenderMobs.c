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

#include <Client/Assets/RenderFunctions.h>

#include <math.h>
#include <stdlib.h>

#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/StaticData.h>
#include <Client/Assets/Mob/Rex.h>
#include <Client/Assets/Mob/Tarbosaurus.h>
#include <Client/Assets/Mob/Gravestone.h>
#include <Client/Assets/Mob/Ghost.h>
#include <Client/Assets/Mob/Fossil.h>
#include <Client/Assets/Mob/Elasmosaurus.h>
#include <Client/Assets/Mob/Diplodocus.h>
#include <Client/Assets/Mob/Pumpkin.h>
#include <Client/Assets/Mob/Dodo.h>
#include <Client/Assets/Mob/Mosasaurus.h>
#include <Client/Assets/Mob/Jack.h>
#include <Client/Assets/Mob/PumpkinCandyBucket.h>
#include <Client/Assets/Mob/HalloweenBat.h>
#include <Client/Assets/Mob/HalloweenSpider.h>

// head, body, legs, tail, IN THAT ORDER

static void rr_renderer_draw_sandstone_layer(struct rr_renderer *renderer,
                                              float cx, float cy,
                                              float radius, int sides,
                                              float roundness,
                                              uint32_t fill, uint32_t stroke)
{
    rr_renderer_set_fill(renderer, fill);
    rr_renderer_set_stroke(renderer, stroke);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_set_line_join(renderer, 1);
    rr_renderer_begin_path(renderer);

    if (sides > 16) sides = 16;

    float px[16], py[16];
    for (int i = 0; i < sides; ++i)
    {
        float angle = (float)i * 2.0f * (float)M_PI / (float)sides;
        px[i] = cx + radius * cosf(angle);
        py[i] = cy + radius * sinf(angle);
    }

    float t = roundness * 0.5f;

    int prev0 = sides - 1;
    float sx0 = px[0] + t * (px[prev0] - px[0]);
    float sy0 = py[0] + t * (py[prev0] - py[0]);
    rr_renderer_move_to(renderer, sx0, sy0);

    for (int i = 0; i < sides; ++i)
    {
        int prev = (i - 1 + sides) % sides;
        int next = (i + 1) % sides;

        float sx = px[i] + t * (px[prev] - px[i]);
        float sy = py[i] + t * (py[prev] - py[i]);
        float ex = px[i] + t * (px[next] - px[i]);
        float ey = py[i] + t * (py[next] - py[i]);

        float sx_next = px[next] + t * (px[i] - px[next]);
        float sy_next = py[next] + t * (py[i] - py[next]);

        rr_renderer_quadratic_curve_to(renderer, px[i], py[i], ex, ey);
        rr_renderer_line_to(renderer, sx_next, sy_next);
    }

    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

static void rr_renderer_draw_pinwheel_star_layer(struct rr_renderer *renderer,
                                                  uint32_t fill, uint8_t layer)
{
    rr_renderer_set_fill(renderer, fill);
    rr_renderer_begin_path(renderer);
    if (layer == 0)
    {
        rr_renderer_move_to(renderer, -59.0435, 111.1377);
        rr_renderer_bezier_curve_to(renderer, -64.8104, 119.5666, -69.8338, 130.6403, -81.4435, 128.0318);
        rr_renderer_bezier_curve_to(renderer, -93.8778, 118.2273, -100.0733, 103.2705, -105.2243, 88.6337);
        rr_renderer_bezier_curve_to(renderer, -111.3147, 71.2028, -115.9337, 53.7099, -120.4939, 35.8337);
        rr_renderer_bezier_curve_to(renderer, -122.2551, 25.8363, -123.9091, 14.6368, -127.0397, 5.1137);
        rr_renderer_bezier_curve_to(renderer, -133.8050, 4.3959, -139.8758, 3.7780, -146.4035, 1.8963);
        rr_renderer_bezier_curve_to(renderer, -148.0345, 0.1386, -149.4028, -1.3360, -151.1384, -3.2063);
        rr_renderer_bezier_curve_to(renderer, -153.4557, -18.2704, -141.1526, -31.6567, -132.6555, -43.2063);
        rr_renderer_bezier_curve_to(renderer, -112.7856, -66.5206, -89.9131, -86.1536, -67.8757, -106.8863);
        rr_renderer_bezier_curve_to(renderer, -71.0981, -113.1515, -73.3297, -119.3818, -75.1951, -126.4063);
        rr_renderer_bezier_curve_to(renderer, -74.9359, -127.6863, -74.6767, -128.9663, -74.4174, -130.2463);
        rr_renderer_bezier_curve_to(renderer, -72.7531, -131.7319, -70.6460, -133.6127, -68.9635, -135.1146);
        rr_renderer_bezier_curve_to(renderer, -59.4206, -137.3277, -51.0024, -137.8062, -41.1235, -136.8346);
        rr_renderer_bezier_curve_to(renderer, -16.8339, -136.2956, 8.9257, -127.7834, 32.4765, -120.3777);
        rr_renderer_bezier_curve_to(renderer, 41.6741, -117.5018, 51.1886, -114.0701, 60.1335, -111.3663);
        rr_renderer_bezier_curve_to(renderer, 64.4497, -118.3310, 67.8411, -125.1493, 75.6765, -128.6658);
        rr_renderer_bezier_curve_to(renderer, 78.2365, -128.1443, 80.7965, -127.6227, 83.3565, -127.1012);
        rr_renderer_bezier_curve_to(renderer, 92.5183, -118.6249, 98.0211, -107.2209, 102.3381, -95.6863);
        rr_renderer_bezier_curve_to(renderer, 109.4569, -76.8104, 114.3327, -57.6827, 119.8545, -38.4063);
        rr_renderer_bezier_curve_to(renderer, 122.1190, -27.2945, 123.8230, -15.8602, 126.8684, -5.1263);
        rr_renderer_bezier_curve_to(renderer, 136.9163, -3.8569, 144.9397, -4.7040, 151.5165, 3.8021);
        rr_renderer_bezier_curve_to(renderer, 151.6694, 5.4126, 151.8223, 7.0231, 151.9752, 8.6337);
        rr_renderer_bezier_curve_to(renderer, 146.8080, 25.3775, 136.4937, 38.1079, 125.1301, 51.5137);
        rr_renderer_bezier_curve_to(renderer, 107.0393, 71.1985, 87.9043, 89.1337, 67.8249, 106.8737);
        rr_renderer_bezier_curve_to(renderer, 71.5232, 115.8766, 77.0424, 122.9488, 72.7965, 132.7136);
        rr_renderer_bezier_curve_to(renderer, 63.8593, 138.7787, 54.0260, 137.6729, 43.6765, 137.1996);
        rr_renderer_bezier_curve_to(renderer, 18.3937, 134.9580, -7.0049, 128.0496, -32.0864, 119.9937);
        rr_renderer_bezier_curve_to(renderer, -41.1157, 117.2654, -50.1859, 114.0003, -59.0435, 111.1377);
        rr_renderer_line_to(renderer, -59.0435, 111.1377);
    }
    else if (layer == 1)
    {
        rr_renderer_move_to(renderer, -60.6428, 37.1137);
        rr_renderer_bezier_curve_to(renderer, -70.0917, 41.7682, -77.7663, 46.3703, -88.1635, 44.8508);
        rr_renderer_bezier_curve_to(renderer, -97.6234, 28.7748, -79.5562, 1.1175, -73.3526, -13.1263);
        rr_renderer_bezier_curve_to(renderer, -70.1422, -19.9530, -66.9318, -26.7796, -63.7214, -33.6063);
        rr_renderer_bezier_curve_to(renderer, -70.9675, -38.2505, -76.6088, -42.8697, -82.7802, -48.6463);
        rr_renderer_bezier_curve_to(renderer, -83.1233, -50.3530, -83.4664, -52.0596, -83.8094, -53.7663);
        rr_renderer_bezier_curve_to(renderer, -77.9089, -62.2017, -69.5754, -62.4815, -59.6835, -65.4123);
        rr_renderer_bezier_curve_to(renderer, -40.6363, -68.2341, -21.7203, -69.5423, -2.7235, -71.2029);
        rr_renderer_bezier_curve_to(renderer, -1.7467, -80.0733, -0.6402, -87.5444, 2.2594, -96.0063);
        rr_renderer_bezier_curve_to(renderer, 3.5851, -96.9016, 4.9108, -97.7969, 6.2365, -98.6922);
        rr_renderer_bezier_curve_to(renderer, 16.9897, -96.3106, 21.8036, -88.8666, 29.7338, -80.9663);
        rr_renderer_bezier_curve_to(renderer, 40.2271, -66.5873, 50.5771, -52.2821, 60.3165, -37.3656);
        rr_renderer_bezier_curve_to(renderer, 69.3426, -41.6019, 77.0966, -46.8468, 87.1965, -46.1150);
        rr_renderer_bezier_curve_to(renderer, 88.1728, -44.8254, 89.1491, -43.5359, 90.1254, -42.2463);
        rr_renderer_bezier_curve_to(renderer, 89.9092, -32.5610, 87.8476, -25.2530, 85.3314, -15.6863);
        rr_renderer_bezier_curve_to(renderer, 77.8509, 0.6355, 70.5515, 17.1249, 62.5565, 33.1093);
        rr_renderer_bezier_curve_to(renderer, 70.2214, 37.8843, 76.3173, 42.5105, 82.4784, 48.9537);
        rr_renderer_bezier_curve_to(renderer, 82.7888, 50.4470, 83.0993, 51.9404, 83.4097, 53.4337);
        rr_renderer_bezier_curve_to(renderer, 82.4320, 54.8661, 81.4543, 56.2986, 80.4765, 57.7310);
        rr_renderer_bezier_curve_to(renderer, 70.1622, 62.0869, 60.5641, 64.6355, 49.4365, 66.7477);
        rr_renderer_bezier_curve_to(renderer, 33.8602, 69.2058, 17.8872, 70.1762, 2.3888, 71.3537);
        rr_renderer_bezier_curve_to(renderer, 1.8245, 80.2758, 1.0936, 87.3833, -1.3841, 95.9937);
        rr_renderer_bezier_curve_to(renderer, -2.4706, 96.9697, -3.5570, 97.9456, -4.6435, 98.9216);
        rr_renderer_bezier_curve_to(renderer, -24.3584, 96.0691, -38.1511, 68.9954, -48.8639, 54.7137);
        rr_renderer_bezier_curve_to(renderer, -52.7902, 48.8470, -56.7165, 42.9804, -60.6428, 37.1137);
        rr_renderer_line_to(renderer, -60.6428, 37.1137);
    }
    else
    {
        rr_renderer_move_to(renderer, -16.8035, 31.4802);
        rr_renderer_bezier_curve_to(renderer, -21.4074, 39.3848, -26.2675, 53.7795, -36.0035, 56.0418);
        rr_renderer_bezier_curve_to(renderer, -41.2303, 50.3180, -39.3975, 43.2645, -39.3975, 35.5137);
        rr_renderer_bezier_curve_to(renderer, -38.5854, 24.1364, -37.2750, 12.9099, -35.9135, 1.5937);
        rr_renderer_bezier_curve_to(renderer, -44.6579, 1.4525, -60.9311, 4.0966, -67.1958, -3.5263);
        rr_renderer_bezier_curve_to(renderer, -62.1880, -12.0513, -53.4182, -14.6087, -44.6435, -19.2376);
        rr_renderer_bezier_curve_to(renderer, -36.8346, -22.5437, -27.7924, -26.6739, -19.7221, -30.0863);
        rr_renderer_bezier_curve_to(renderer, -24.4329, -38.8750, -29.8637, -47.4185, -31.6766, -57.2863);
        rr_renderer_bezier_curve_to(renderer, -31.0922, -58.1091, -30.5079, -58.9319, -29.9235, -59.7547);
        rr_renderer_bezier_curve_to(renderer, -24.6264, -59.5131, -21.0553, -57.1496, -16.1635, -54.7857);
        rr_renderer_bezier_curve_to(renderer, -5.5100, -47.3718, 5.1829, -39.9303, 15.8365, -32.5164);
        rr_renderer_bezier_curve_to(renderer, 16.2254, -32.5597, 16.6142, -32.6030, 17.0031, -32.6463);
        rr_renderer_bezier_curve_to(renderer, 23.2110, -42.3432, 26.5513, -50.2475, 35.6765, -56.4509);
        rr_renderer_bezier_curve_to(renderer, 40.3009, -51.7070, 39.3863, -47.0913, 39.3633, -40.3263);
        rr_renderer_bezier_curve_to(renderer, 38.7768, -27.3866, 36.9441, -14.5271, 35.5865, -1.6063);
        rr_renderer_bezier_curve_to(renderer, 44.7596, -1.4372, 58.7648, -3.4500, 66.4443, 2.5537);
        rr_renderer_bezier_curve_to(renderer, 64.9621, 9.6246, 57.5352, 11.8585, 51.6765, 15.3847);
        rr_renderer_bezier_curve_to(renderer, 40.8142, 20.2015, 29.8933, 25.3796, 19.0751, 30.0737);
        rr_renderer_bezier_curve_to(renderer, 23.7402, 38.2046, 33.4073, 49.5380, 31.3202, 59.5137);
        rr_renderer_bezier_curve_to(renderer, 22.5384, 60.8360, 17.1670, 54.9056, 9.4365, 50.6141);
        rr_renderer_bezier_curve_to(renderer, 3.3916, 46.2062, -10.9166, 35.7728, -16.8035, 31.4802);
        rr_renderer_line_to(renderer, -16.8035, 31.4802);
    }
    rr_renderer_fill(renderer);
}

void rr_whirlpool_outer_draw(struct rr_renderer *renderer)
{
    rr_renderer_draw_pinwheel_star_layer(renderer, 0xff6889ae, 0);
}
void rr_whirlpool_middle_draw(struct rr_renderer *renderer)
{
    rr_renderer_draw_pinwheel_star_layer(renderer, 0xff577aa0, 1);
}
void rr_whirlpool_inner_draw(struct rr_renderer *renderer)
{
    rr_renderer_draw_pinwheel_star_layer(renderer, 0xff466583, 2);
}

void rr_sandstone_outer_draw(struct rr_renderer *renderer)
{
    rr_renderer_draw_sandstone_layer(renderer, 0.0f, 0.0f, 190.0f, 6, 0.25f,
                                     0xffd5c7a6, 0xffd5c7a6);
}
void rr_sandstone_middle_draw(struct rr_renderer *renderer)
{
    rr_renderer_draw_sandstone_layer(renderer, 0.0f, 0.0f, 130.0f, 6, 0.25f,
                                     0xffbfb295, 0xffbfb295);
}
void rr_sandstone_inner_draw(struct rr_renderer *renderer)
{
    rr_renderer_draw_sandstone_layer(renderer, 0.0f, 0.0f, 66.0f, 6, 0.25f,
                                     0xffd6c9a0, 0xffd6c9a0);
}

struct rr_renderer_spritesheet mob_sprites[rr_mob_id_max];
struct rr_renderer_spritesheet friendly_mob_sprites[2];
void render_sprite(struct rr_renderer *renderer, uint8_t id, uint32_t pos,
                   uint8_t flags)
{
    if (flags & 1)
    {
        if (flags & 2)
        {
            if (id == rr_mob_id_trex)
                render_sprite_from_cache(renderer, &friendly_mob_sprites[0],
                                         pos);
            else if (id == rr_mob_id_meteor)
                render_sprite_from_cache(renderer, &friendly_mob_sprites[1],
                                         pos);
            else
                render_sprite_from_cache(renderer, &mob_sprites[id], pos);
        }
        else
            render_sprite_from_cache(renderer, &mob_sprites[id], pos);
    }
    else
        mob_sprites[id].sprites[pos].render(renderer);
}

static inline void render_sprite_2x(struct rr_renderer *renderer, uint8_t id,
                                   uint32_t pos, uint8_t flags)
{
    struct rr_renderer_context_state s;
    rr_renderer_context_state_init(renderer, &s);
    rr_renderer_scale(renderer, 0.5f);
    render_sprite(renderer, id, pos, flags);
    rr_renderer_context_state_free(renderer, &s);
}


void rr_renderer_draw_mob(struct rr_renderer *renderer, uint8_t id,
                          float raw_animation_tick, float turning_value,
                          uint8_t flags, float radius, uint8_t sting_state,
                          uint8_t sting_sway, uint32_t seed)
{
    float animation_tick = sinf(raw_animation_tick);
    struct rr_renderer_context_state original_state;
    struct rr_renderer_context_state state;

    rr_renderer_context_state_init(renderer, &original_state);
    // rr_renderer_rotate(renderer, M_PI / 2);
    /*
    function change(line) {
    const split = line.split("renderer,");
    if (split.length === 1)
        return line;
    let part = split[1].split(',').map(x => parseFloat(x));
    let final = [];
    for (let n = 0; n < part.length; n += 2)
        final.push(-part[n+1],part[n]);
    return split[0] + "renderer," + final.map(x=>x.toFixed(2)).join(',') + ");";
    }
    function convert(file) {
    console.log(file.split(";\n").map(x =>
    change(x)).join(";\n").replaceAll(";;",";"))}
    */
    switch (id)
    {
    case rr_mob_id_pachycephalosaurus:
        rr_renderer_scale(renderer, 0.75);
    case rr_mob_id_triceratops:
    case rr_mob_id_edmontosaurus:
        rr_renderer_scale(renderer, 0.2f);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, animation_tick * 10.0f, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, animation_tick * -10.0f, 0);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -75, 0);
        rr_renderer_rotate(renderer, turning_value);
        rr_renderer_translate(renderer, -80, 0);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);

        render_sprite(renderer, id, 1, flags);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 145, 0);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_fern:
        rr_renderer_scale(renderer, 0.3f);
    case rr_mob_id_tree:
    case rr_mob_id_meteor:
    case rr_mob_id_beehive:
        rr_renderer_scale(renderer, 0.4f);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_cactus:
    case rr_mob_id_rock:
    case rr_mob_id_boulder:
        if (flags & 1)
        {
            // preview/cache: giu sprite bake cu
            rr_renderer_scale(renderer, id == rr_mob_id_boulder ? 0.2f : 0.25f);
            render_sprite(renderer, id, 0, flags);
        }
        else
        {
            // live: ve extent = ban kinh that (= hitbox, da gom rarity scale).
            // RenderMob.c KHONG nhan render_scale cho 3 mob nay (tranh rarity
            // bi nhan doi). So canh/gai (radius/10 + 5) tinh tu radius that
            // nen hinh thay doi khi to.
            if (id == rr_mob_id_cactus)
                rr_cactus_draw_radius(renderer, radius);
            else if (id == rr_mob_id_rock)
                rr_rock_draw_radius(renderer, radius);
            else
                rr_boulder_draw_radius(renderer, radius);
        }
        break;
    case rr_mob_id_florr_hornet:
    {
        rr_renderer_scale(renderer, 0.25f);
        {
            float offset = 100.0f * sting_state / 255.0f;
            float sway_angle = 0.25f * ((int)sting_sway - 128) / 127.0f;
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, offset, 0);
            rr_renderer_translate(renderer, -100.0f, 0);
            rr_renderer_rotate(renderer, sway_angle);
            rr_renderer_translate(renderer, 100.0f, 0);
            rr_renderer_set_fill(renderer, 0xff333333);
            rr_renderer_set_stroke(renderer, 0xff333333);
            rr_renderer_set_line_width(renderer, 20.0f);
            rr_renderer_set_line_cap(renderer, 1);
            rr_renderer_set_line_join(renderer, 1);
            rr_renderer_begin_path(renderer);
            rr_renderer_move_to(renderer, -100.0f, -26.0f);
            rr_renderer_line_to(renderer, -200.0f, 0.0f);
            rr_renderer_line_to(renderer, -100.0f, 26.0f);
            rr_renderer_line_to(renderer, -100.0f, -26.0f);
            rr_renderer_fill(renderer);
            rr_renderer_stroke(renderer);
            rr_renderer_context_state_free(renderer, &state);
        }
        render_sprite(renderer, id, 0, flags);
        break;
    }
    case rr_mob_id_square:
    case rr_mob_id_florr_bee:
        rr_renderer_scale(renderer, 0.25f);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_pteranodon:
        rr_renderer_scale(renderer, 0.15f);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f);
        rr_renderer_translate(renderer, 0, 160);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.1f);
        rr_renderer_translate(renderer, 0, -160);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_dakotaraptor:
    case rr_mob_id_ornithomimus:
        rr_renderer_scale(renderer, 0.16f);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 0, -65);
        rr_renderer_rotate(renderer, animation_tick * 0.1f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 0, 65);
        rr_renderer_rotate(renderer, animation_tick * -0.1f);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -120, 0);
        rr_renderer_rotate(renderer, turning_value);
        rr_renderer_translate(renderer, -75, 0);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);

        render_sprite(renderer, id, 1, flags);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer,
                              id == rr_mob_id_ornithomimus ? 175 : 125, 0);

        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_ankylosaurus:
        rr_renderer_scale(renderer, 0.2f);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -155, 0);
        rr_renderer_rotate(renderer, turning_value);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        render_sprite(renderer, id, 1, flags);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 145, 0);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_quetzalcoatlus:
        rr_renderer_scale(renderer, 0.2f);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f);
        rr_renderer_translate(renderer, -75, 125);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.1f);
        rr_renderer_translate(renderer, -75, -125);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        render_sprite(renderer, id, 1, flags);

        rr_renderer_translate(renderer, 165, 0);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_worker_ant:
        rr_renderer_scale(renderer, 0.28f);
        rr_renderer_translate(renderer, -35, 0);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_translate(renderer, 70, 0);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_hornet:
    case rr_mob_id_honeybee:
        rr_renderer_scale(renderer, 0.2f);
        /*
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f - M_PI / 6);
        rr_renderer_translate(renderer, 0, 75);
        rr_renderer_rotate(renderer, M_PI / 2);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.1f);
        rr_renderer_translate(renderer, 0, 75);
        rr_renderer_rotate(renderer, M_PI / 2);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f + M_PI / 6);
        rr_renderer_translate(renderer, 0, 75);
        rr_renderer_rotate(renderer, M_PI / 2);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f - M_PI / 6 + M_PI);
        rr_renderer_translate(renderer, 0, 75);
        rr_renderer_rotate(renderer, M_PI / 2);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.1f + M_PI);
        rr_renderer_translate(renderer, 0, 75);
        rr_renderer_rotate(renderer, M_PI / 2);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f + M_PI / 6 + M_PI);
        rr_renderer_translate(renderer, 0, 75);
        rr_renderer_rotate(renderer, M_PI / 2);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        */

        rr_renderer_translate(renderer, -90, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_translate(renderer, 90, 0);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.2f + 2 * M_PI / 3);
        rr_renderer_translate(renderer, 100, 0);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.2f - 2 * M_PI / 3);
        rr_renderer_translate(renderer, 100, 0);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_translate(renderer, 80, 0);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_dragonfly:
        rr_renderer_scale(renderer, 0.2);
        rr_renderer_translate(renderer, -90, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_translate(renderer, 90, 0);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.2f);
        rr_renderer_translate(renderer, 0, -100);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_scale2(renderer, 1, -1);
        rr_renderer_rotate(renderer, animation_tick * -0.2f);
        rr_renderer_translate(renderer, 0, -100);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_translate(renderer, 90, 0);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_spider:
        rr_renderer_scale(renderer, 0.2);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.05f + M_PI / 4);
        rr_renderer_translate(renderer, 100, 0);
        rr_renderer_scale2(renderer, 1, -1);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.05f + 5 * M_PI / 12);
        rr_renderer_translate(renderer, 100, 0);
        rr_renderer_scale2(renderer, 1, -1);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.05f + 7 * M_PI / 12);
        rr_renderer_translate(renderer, 100, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.05f + 3 * M_PI / 4);
        rr_renderer_translate(renderer, 100, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.05f - M_PI / 4);
        rr_renderer_translate(renderer, 100, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.05f - 5 * M_PI / 12);
        rr_renderer_translate(renderer, 100, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.05f - 7 * M_PI / 12);
        rr_renderer_translate(renderer, 100, 0);
        rr_renderer_scale2(renderer, 1, -1);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.05f - 3 * M_PI / 4);
        rr_renderer_translate(renderer, 100, 0);
        rr_renderer_scale2(renderer, 1, -1);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        // rr_renderer_translate(renderer, -120, 0);
        // render_sprite(renderer, id, 1, flags);
        rr_renderer_translate(renderer, 10, 0);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_house_centipede:
        if (!(flags & 4))
        {
            rr_renderer_translate(renderer, 58.7, 0);
            render_sprite(renderer, id, 0, flags);
        }
        else
        {
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, animation_tick * 0.1f + M_PI / 2);
            rr_renderer_translate(renderer, 55, 0);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, animation_tick * 0.1f - M_PI / 2);
            rr_renderer_translate(renderer, 55, 0);
            rr_renderer_scale2(renderer, 1, -1);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);
            render_sprite(renderer, id, 1, flags);
        }
        break;
    case rr_mob_id_lanternfly:
        rr_renderer_scale(renderer, 0.2);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_translate(renderer, 60, 0);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_translate(renderer, 20, 0);
        render_sprite(renderer, id, 2, flags);
        break;
    case rr_mob_id_sandstorm:
        rr_renderer_scale(renderer, 0.2f);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, raw_animation_tick * 1.00f);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, raw_animation_tick * -1.00f);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, raw_animation_tick * 1.00f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_kelp:
        rr_renderer_scale(renderer, 0.3f);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_king_mackarel:
        rr_renderer_scale(renderer, 0.2f);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f);
        rr_renderer_translate(renderer, 0, 60);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.1f);
        rr_renderer_translate(renderer, 0, -60);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 180, 0);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -180, 0);
        rr_renderer_rotate(renderer, turning_value);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_seagull:
        rr_renderer_scale(renderer, 0.15f);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.15f);
        rr_renderer_translate(renderer, 0, 140);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.15f);
        rr_renderer_translate(renderer, 0, -140);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_sea_snail:
        rr_renderer_scale(renderer, 0.2f);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 100, 0);
        rr_renderer_rotate(renderer, turning_value);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_pectinodon:
        rr_renderer_scale(renderer, 0.16f);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * 0.1f);
        rr_renderer_translate(renderer, 0, 55);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, animation_tick * -0.1f);
        rr_renderer_translate(renderer, 0, -55);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -100, 0);
        rr_renderer_rotate(renderer, turning_value);
        rr_renderer_translate(renderer, -60, 0);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 120, 0);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_shonisaurus:
        rr_renderer_scale(renderer, 0.12f);

        // Pivot = torso composite offset trong Shonisaurus.c::rr_shonisaurus_draw().
        // Cong thuc: translate1 = pivot, translate2 = offset_that_cua_part - pivot.
        // => luc rotate=0: translate1+translate2 = offset_that, khop dung 100%
        // voi ban composite goc, khong con lech giua cac khop.
        //
        // fin3/fin4: KHONG dung goc nghi -0.3f/+0.3f (do la hack bu cho pivot
        // SAI truoc day). Voi pivot dung roi thi khong can nua. Bien do lac
        // dua ve 0.08f giong het fin1/fin2, dau dao dau xen ke (fin1 +,
        // fin2 -, fin3 +, fin4 -) de dong bo kieu vay tu nhien ca 4 vay.
        #define SHONI_PIVOT_X 65.1525f
        #define SHONI_PIVOT_Y -3.3304f

        // head (offset - pivot: 495.0099, 2.0058) - dung im, khong lac
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        rr_renderer_translate(renderer, 495.0099f, 2.0058f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        // fin1 (offset - pivot: 171.1501, -265.9204)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        rr_renderer_rotate(renderer, animation_tick * 0.08f);
        rr_renderer_translate(renderer, 171.1501f, -265.9204f);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);

        // fin2 (offset - pivot: -113.68, -166.4687)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        rr_renderer_rotate(renderer, animation_tick * -0.08f);
        rr_renderer_translate(renderer, -113.68f, -166.4687f);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);

        // fin3 (offset - pivot: -107.3188, 164.3121)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        rr_renderer_rotate(renderer, animation_tick * 0.08f);
        rr_renderer_translate(renderer, -107.3188f, 164.3121f);
        render_sprite(renderer, id, 5, flags);
        rr_renderer_context_state_free(renderer, &state);

        // fin4 (offset - pivot: 187.0531, 265.2372)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        rr_renderer_rotate(renderer, animation_tick * -0.08f);
        rr_renderer_translate(renderer, 187.0531f, 265.2372f);
        render_sprite(renderer, id, 6, flags);
        rr_renderer_context_state_free(renderer, &state);

        // tail (offset - pivot: -474.965, -8.1294). Chi xoay theo
        // turning_value (khong con animation_tick rieng), he so 0.35f lam
        // duoi phan ung cham/tre hon so voi turning_value thuc te cua ca
        // con -> hieu ung "keo theo sau" giong duoi ankylo.
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        rr_renderer_rotate(renderer, turning_value * 0.35f);
        rr_renderer_translate(renderer, -474.965f, -8.1294f);
        render_sprite(renderer, id, 7, flags);
        rr_renderer_context_state_free(renderer, &state);

        // torso - la pivot, ve thang tai vi tri composite goc, khong xoay
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, SHONI_PIVOT_X, SHONI_PIVOT_Y);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);

        // stripes - khong xoay, dung thang offset composite goc
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -76.8479f, 26.4309f);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);

        #undef SHONI_PIVOT_X
        #undef SHONI_PIVOT_Y
        break;
    case rr_mob_id_worker_fire_ant:
        rr_renderer_scale(renderer, 0.28f);
        // giong worker ant: chi hien thorax (-35) va head (+35),
        // an abdomen va leg, cung kich thuoc
        rr_renderer_translate(renderer, -35, 0);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_translate(renderer, 70, 0);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_soldier_ant:
        rr_renderer_scale(renderer, 0.3f);

        // body (art center -226.535, 106.31 -> ve tai goc)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -55.4062f, 2.1579f);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);

        // wing2
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -62.5241f, 24.3799f);
        rr_renderer_rotate(renderer, -sinf(animation_tick * 0.25f) * 0.2094f);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);

        // wing1
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -65.1692f, -19.4103f);
        rr_renderer_rotate(renderer, sinf(animation_tick * 0.25f) * 0.2094f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        // head
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 25.9413f, 0.0007f);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_soldier_fire_ant:
        rr_renderer_scale(renderer, 0.3f);

        // body (art center -643.68, -1.25 -> ve tai goc)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -55.9183f, 0.9172f);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);

        // wing1
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -65.6813f, -20.651f);
        rr_renderer_rotate(renderer, sinf(animation_tick * 0.25f) * 0.2094f);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);

        // wing2
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -63.0362f, 23.1392f);
        rr_renderer_rotate(renderer, -sinf(animation_tick * 0.25f) * 0.2094f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        // head
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 22.9074f, 0.0168f);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_queen_ant:
    case rr_mob_id_queen_fire_ant:
        rr_renderer_scale(renderer, 0.63f);

        // thorax (art center -278.53, 89.24 -> ve tai goc)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 3.2294f, -6.4253f);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);

        // abdomen
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -69.9754f, -8.7918f);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);

        // wing2
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -23.7676f, -48.0f);
        rr_renderer_rotate(renderer, -sinf(animation_tick * 0.25f) * 0.1222f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);

        // wing1
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -21.3739f, 36.0f);
        rr_renderer_rotate(renderer, sinf(animation_tick * 0.25f) * 0.1222f);
        render_sprite(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);

        // head
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 79.2813f, -3.0304f);
        render_sprite(renderer, id, 4, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_baby_ant:
    case rr_mob_id_baby_fire_ant:
        rr_renderer_scale(renderer, 0.22f);
        rr_renderer_translate(renderer, 15.73f, 1.07f);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_ant_hole:
    case rr_mob_id_ant_fire_hole:
        rr_renderer_scale(renderer, 0.365f);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_ant_egg:
    case rr_mob_id_ant_fire_egg:
        rr_renderer_scale(renderer, 0.33f);
        render_sprite(renderer, id, 0, flags);
        break;
    case rr_mob_id_whirlpool:
        rr_renderer_scale(renderer, 0.2f);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, raw_animation_tick * 0.6f);
        render_sprite(renderer, id, 0, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, raw_animation_tick * -0.8f);
        render_sprite(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, raw_animation_tick * 1.0f);
        render_sprite(renderer, id, 2, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
case rr_mob_id_beetle:
        // bake body x2, pincer x3 nen chia scale case (0.4 -> 0.2) de giu
        // nguyen kich thuoc man hinh. Offset 35 giu nguyen: bake + canvas
        // cung nhan k nen ty le tuong doi khong doi. Cang 2 da Y-mirror san
        // trong Beetle.c nen khong can scale2 o day.
        rr_renderer_scale(renderer, 0.17f);
        rr_renderer_translate(renderer, 170, 0);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, -0.1f * animation_tick);
        render_sprite(renderer, id, 0, flags); // gọng kìm trên (pincer1)
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, 0.1f * animation_tick);
        render_sprite(renderer, id, 1, flags); // gọng kìm dưới (pincer2)
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_translate(renderer, -170, 0);
        if (flags & 2)
        {
            // beetle PET (no ra tu Beetle Egg): than GOLDEN ve LIVE
            // (#734A8C -> #CFBB50, #905DB0 -> #FFE763), khong dung sprite
            // bake tim. Scale 5.0 giong mummy/king de bu bake 5x.
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_scale(renderer, 5.0f);
            rr_beetle_body_draw_colored(renderer, 0xffffe763, 0xffcfbb50);
            rr_renderer_context_state_free(renderer, &state);
        }
        else
            render_sprite(renderer, id, 2, flags); // thân đè lên trên
        break;
    case rr_mob_id_beetle_mummy:
    case rr_mob_id_beetle_king:
        // Càng và Thân render qua hệ thống 2x multi-part spritesheet cache siêu nét,
        // hỗ trợ 4 biến thể hoa văn băng gạc (seed % 4) cho mummy/king
        rr_renderer_scale(renderer, 0.17f);
        rr_renderer_translate(renderer, 170, 0);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, -0.1f * animation_tick);
        render_sprite_2x(renderer, id, 0, flags); // gọng kìm trên (pincer1)
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_rotate(renderer, 0.1f * animation_tick);
        render_sprite_2x(renderer, id, 1, flags); // gọng kìm dưới (pincer2)
        rr_renderer_context_state_free(renderer, &state);

        rr_renderer_translate(renderer, -170, 0);
        render_sprite_2x(renderer, id, 2 + (seed % 4), flags); // thân 2x cache (4 biến thể)
        break;
    case rr_mob_id_scorpion:
        // Layout moi: cang da bake san offset trong Scorpion.c
        // (SCORPION_CLAW_SHIFT 28, SCORPION_CLAW_GAP 3) nen case chi rotate,
        // khong translate. Cang ve DUOI than (than de goc cang). Leg bake
        // @ 0.7 rad nen rotate(0.7 - α); s/c tinh tu raw_animation_tick.
        {
            float s = sinf(raw_animation_tick) * 0.15f;
            float c = cosf(raw_animation_tick) * 0.15f;

            rr_renderer_scale(renderer, 0.25f);

            /* 8 chân — bake @ 0.7 rad nên rotate(0.7 - α) */
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, (float)M_PI - s);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, (float)M_PI + 0.467f - c);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, (float)M_PI + 0.933f - s);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, (float)M_PI + 1.4f + c);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, 1.4f + s);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, 0.933f - c);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, 0.467f + s);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, c);
            render_sprite(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            /* càng DƯỚI thân, offset đã bake trong Scorpion.c */
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, -0.05f * animation_tick);
            render_sprite(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_rotate(renderer, 0.05f * animation_tick);
            render_sprite(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            /* thân đè gốc càng */
            render_sprite(renderer, id, 3, flags);

            /* đuôi + nọc */
            render_sprite(renderer, id, 4, flags);
            break;
        }
    case rr_mob_id_elasmosaurus:
        rr_renderer_scale(renderer, 0.25f);
        {
            float w = raw_animation_tick * 2.4f;
            float flapF = 0.22f * sinf(w);
            float flapR = 0.18f * sinf(w - 1.3f);

            // 1. Rear flippers (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -79.0f, -14.0f);
            rr_renderer_scale2(renderer, 0.71f, -0.71f);
            rr_renderer_rotate(renderer, -0.401f - flapR);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -79.0f, 14.0f);
            rr_renderer_scale2(renderer, 0.71f, 0.71f);
            rr_renderer_rotate(renderer, 0.401f + flapR);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // 2. Front flippers (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 73.0f, -34.0f);
            rr_renderer_scale2(renderer, 0.84f, -0.84f);
            rr_renderer_rotate(renderer, -0.337f - flapF);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 73.0f, 34.0f);
            rr_renderer_scale2(renderer, 0.84f, 0.84f);
            rr_renderer_rotate(renderer, 0.337f + flapF);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // 3. Full solid unbroken body (pos 3) - centered at ELASMO_FULL_MID = 75.0f, renders over flippers
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 75.0f, 0.0f);
            render_sprite_2x(renderer, id, 3, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_diplodocus:
        rr_renderer_scale(renderer, 1.0f);
        {
            float t = raw_animation_tick / 2.25f;
            float const wFreq = 3.6f;
            float phaseA = t * wFreq;
            float phaseB = phaseA + (float)M_PI;
            float strideA = 4.2f * sinf(phaseA);
            float strideB = 4.2f * sinf(phaseB);
            float liftA = 1.0f + 0.06f * fmaxf(0.0f, cosf(phaseA));
            float liftB = 1.0f + 0.06f * fmaxf(0.0f, cosf(phaseB));

            // 4 Feet (pos 0) - exact quadruped stride, angles and lift from Diplodocus.html
            // Back Top foot (side: -1): cx: 141 - 164 = -23.0 + strideB, cy: -28.0, angle: -0.32 + strideB * 0.025
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -23.0f + strideB, -28.0f);
            rr_renderer_rotate(renderer, -0.32f + strideB * 0.025f);
            rr_renderer_scale2(renderer, liftB, -liftB);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Back Bottom foot (side: +1): cx: 141 - 164 = -23.0 + strideA, cy: +28.0, angle: 0.32 - strideA * 0.025
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -23.0f + strideA, 28.0f);
            rr_renderer_rotate(renderer, 0.32f - strideA * 0.025f);
            rr_renderer_scale2(renderer, liftA, liftA);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Front Top foot (side: -1): cx: 195 - 164 = +31.0 + strideA, cy: -23.0, angle: 0.38 + strideA * 0.025
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 31.0f + strideA, -23.0f);
            rr_renderer_rotate(renderer, 0.38f + strideA * 0.025f);
            rr_renderer_scale2(renderer, 0.92f * liftA, -0.92f * liftA);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Front Bottom foot (side: +1): cx: 195 - 164 = +31.0 + strideB, cy: +23.0, angle: -0.38 - strideB * 0.025
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 31.0f + strideB, 23.0f);
            rr_renderer_rotate(renderer, -0.38f - strideB * 0.025f);
            rr_renderer_scale2(renderer, 0.92f * liftB, 0.92f * liftB);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 1)
            render_sprite_2x(renderer, id, 1, flags);

            // Head (pos 2)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 122.2f, 0.0f);
            rr_renderer_rotate(renderer, 0.055f * sinf(raw_animation_tick * 1.3f));
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_pumpkin:
        rr_renderer_scale(renderer, 0.5f);
        render_sprite_2x(renderer, id, (uint8_t)(seed % 8), flags);
        break;
    case rr_mob_id_dodo:
        rr_renderer_scale(renderer, 0.40f);
        {
            float wingSway = 0.22f * sinf(raw_animation_tick * 3.0f);
            float headNod = 0.08f * sinf(raw_animation_tick * 2.0f);

            // Body (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 15.0f, 0.0f);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Left wing (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 20.0f, 40.0f);
            rr_renderer_rotate(renderer, wingSway);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Right wing (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 20.0f, -40.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, -wingSway);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Head (pos 2)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 55.0f, 0.0f);
            rr_renderer_rotate(renderer, headNod);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_mosasaurus:
        rr_renderer_scale(renderer, 0.28f);
        {
            float w = raw_animation_tick * 2.4f;
            float flapF = 0.24f * sinf(w);
            float flapR = 0.20f * sinf(w - 1.3f);

            // 1. Front flipper left (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 115.0f, 62.0f);
            rr_renderer_scale2(renderer, 1.30f, 1.30f);
            rr_renderer_rotate(renderer, 0.78f + flapF);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Front flipper right (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 115.0f, -62.0f);
            rr_renderer_scale2(renderer, 1.30f, -1.30f);
            rr_renderer_rotate(renderer, -0.78f - flapF);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // 2. Rear flipper left (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -175.0f, 50.0f);
            rr_renderer_scale2(renderer, 1.12f, 1.12f);
            rr_renderer_rotate(renderer, 0.70f + flapR);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Rear flipper right (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -175.0f, -50.0f);
            rr_renderer_scale2(renderer, 1.12f, -1.12f);
            rr_renderer_rotate(renderer, -0.70f - flapR);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // 3. Full solid unbroken body (pos 3) - centered at 20 + MOSA_FULL_MID = -90.0f, renders over flippers
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -90.0f, 0.0f);
            render_sprite_2x(renderer, id, 3, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_tarbosaurus:
        rr_renderer_scale(renderer, 0.18f);
        {
            float w = raw_animation_tick * 3.4f;

            // Tail (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -116.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.15f * sinf(w));
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Legs (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -26.0f + 15.0f * sinf(w), 0.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, 0.07f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -26.0f - 15.0f * sinf(w), 0.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, -0.07f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Arms (pos 2)
            float armSwing = sinf(w + 1.2f) * 0.15f;
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 26.0f, 29.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, 0.36f + armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 26.0f, -29.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, 0.36f - armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 3)
            render_sprite_2x(renderer, id, 3, flags);

            // Head (pos 4)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 100.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.07f * sinf(w * 0.5f + 0.8f));
            render_sprite_2x(renderer, id, 4, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_trex:
        rr_renderer_scale(renderer, 0.20f);
        {
            float w = raw_animation_tick * 3.4f;

            // Tail (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -116.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.15f * sinf(w));
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Legs (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -26.0f + 15.0f * sinf(w), 0.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, 0.07f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -26.0f - 15.0f * sinf(w), 0.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, -0.07f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Arms (pos 2)
            float armSwing = sinf(w + 1.2f) * 0.15f;
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 26.0f, 29.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, 0.36f + armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 26.0f, -29.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, 0.36f - armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 3)
            render_sprite_2x(renderer, id, 3, flags);

            // Head (pos 4)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 100.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.07f * sinf(w * 0.5f + 0.8f));
            render_sprite_2x(renderer, id, 4, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_gravestone:
        rr_renderer_scale(renderer, 0.72f);
        render_sprite_2x(renderer, id, (uint8_t)(seed % 3), flags);
        break;
    case rr_mob_id_ghost:
        rr_renderer_scale(renderer, 0.55f);
        {
            float anim = sinf(raw_animation_tick * 2.5f);

            // Arm Left (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -32.0f, -2.0f);
            rr_renderer_scale2(renderer, -1.0f, 1.0f);
            rr_renderer_rotate(renderer, anim * 0.15f);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Arm Right (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 32.0f, -2.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, anim * -0.15f);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 0.0f, anim * 5.0f);
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Wisps (pos 2)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 42.0f + anim * 4.0f, 28.0f);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -38.0f - anim * 4.0f, 34.0f);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_fossil:
        rr_renderer_scale(renderer, 0.46f);
        render_sprite_2x(renderer, id, (uint8_t)(seed % 2), flags);
        break;
    case rr_mob_id_jack:
        rr_renderer_scale(renderer, 0.5f);

        // pos 0: Áo choàng tím phía sau lưng (tĩnh, 2x spritesheet cache)
        render_sprite_2x(renderer, id, 0, flags);

        // pos 1: Tay dây leo trái (xoay quanh khớp vai trái (-64, 6), 2x spritesheet cache)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, -64.0f, 6.0f);
        rr_renderer_rotate(renderer, animation_tick * -0.12f);
        render_sprite_2x(renderer, id, 1, flags);
        rr_renderer_context_state_free(renderer, &state);

        // pos 2: Thân bí ngô + Khuôn mặt khắc + Mũ rơm bù nhìn (tĩnh, 2x spritesheet cache)
        render_sprite_2x(renderer, id, 2, flags);

        // pos 3: Tay dây leo phải + Đại liềm tử thần (xoay quanh khớp vai phải (66, 8), 2x spritesheet cache)
        rr_renderer_context_state_init(renderer, &state);
        rr_renderer_translate(renderer, 66.0f, 8.0f);
        rr_renderer_rotate(renderer, animation_tick * 0.12f);
        render_sprite_2x(renderer, id, 3, flags);
        rr_renderer_context_state_free(renderer, &state);
        break;
    case rr_mob_id_pumpkin_candy_bucket:
        rr_renderer_scale(renderer, 0.5f);
        render_sprite_2x(renderer, id, (uint8_t)(seed % 2), flags);
        break;
    case rr_mob_id_halloween_bat:
        rr_renderer_scale(renderer, 0.85f);
        {
            float wingFlap = sinf(raw_animation_tick * 7.5f) * 0.45f;

            // Wings (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 26.0f, 0.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, wingFlap);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -26.0f, 0.0f);
            rr_renderer_scale2(renderer, -1.0f, 1.0f);
            rr_renderer_rotate(renderer, -wingFlap);
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 1)
            render_sprite_2x(renderer, id, 1, flags);
        }
        break;
    case rr_mob_id_halloween_spider:
        rr_renderer_scale(renderer, 1.0f);
        {
            float s = sinf(raw_animation_tick * 7.5f) * 0.10f;
            float c = cosf(raw_animation_tick * 7.5f) * 0.10f;
            float leftOsc[4] = {s, c, -s, c};
            float rightOsc[4] = {-s, -c, -s, -c};
            float offsets[4] = {0.55f, 1.07f, 1.59f, 2.11f};

            // 1. 8 Chân nhện đối xứng chuẩn xác 100%
            // Phía Phải (side = +1)
            for (int i = 0; i < 4; ++i)
            {
                float angle = offsets[i] + rightOsc[i];
                uint32_t pos = (i < 2) ? 2 : 1; // 2 chân trước gập âm (pos 2), 2 chân sau gập dương (pos 1)
                rr_renderer_context_state_init(renderer, &state);
                rr_renderer_rotate(renderer, angle);
                render_sprite_2x(renderer, id, pos, flags);
                rr_renderer_context_state_free(renderer, &state);
            }

            // Phía Trái (side = -1)
            for (int i = 0; i < 4; ++i)
            {
                float angle = -offsets[i] + leftOsc[i];
                uint32_t pos = (i < 2) ? 1 : 2; // 2 chân trước gập dương (pos 1), 2 chân sau gập âm (pos 2)
                rr_renderer_context_state_init(renderer, &state);
                rr_renderer_rotate(renderer, angle);
                render_sprite_2x(renderer, id, pos, flags);
                rr_renderer_context_state_free(renderer, &state);
            }

            // 2. Thân nhện (pos 0) - miệng và đầu hướng thẳng phía trước (+x)
            render_sprite_2x(renderer, id, 0, flags);
        }
        break;
    case rr_mob_id_spinosaurus:
        rr_renderer_scale(renderer, 0.16f);
        {
            float w = raw_animation_tick * 3.4f;

            // Tail (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -123.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.12f * sinf(w * 0.5f));
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Legs (pos 1) - T-Rex style stride
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -87.0f + 15.0f * sinf(w), 76.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, 0.07f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -87.0f - 15.0f * sinf(w), -76.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, -0.07f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Arms (pos 2) - Đối xứng chuẩn xác 100%
            float armSwing = sinf(w + 1.2f) * 0.12f;
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 100.0f, 55.0f);
            rr_renderer_scale2(renderer, 1.0f, 1.0f);
            rr_renderer_rotate(renderer, armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 100.0f, -55.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, -armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 3)
            render_sprite_2x(renderer, id, 3, flags);

            // Head (pos 4)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 225.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.045f * sinf(w * 0.5f + 0.6f));
            render_sprite_2x(renderer, id, 4, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_velociraptor:
        rr_renderer_scale(renderer, 0.16f);
        {
            float w = raw_animation_tick * 4.0f;

            // Tail (pos 0)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -80.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.10f * sinf(w * 0.5f));
            render_sprite_2x(renderer, id, 0, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Legs (pos 1)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -46.0f + 14.0f * sinf(w), 34.0f);
            rr_renderer_rotate(renderer, 0.08f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, -46.0f - 14.0f * sinf(w), -34.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, -0.08f * sinf(w));
            render_sprite_2x(renderer, id, 1, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Arms (pos 2)
            float armSwing = sinf(w + 1.2f) * 0.15f;
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 56.0f, 26.0f);
            rr_renderer_rotate(renderer, 0.25f + armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 56.0f, -26.0f);
            rr_renderer_scale2(renderer, 1.0f, -1.0f);
            rr_renderer_rotate(renderer, 0.25f - armSwing);
            render_sprite_2x(renderer, id, 2, flags);
            rr_renderer_context_state_free(renderer, &state);

            // Body (pos 3)
            render_sprite_2x(renderer, id, 3, flags);

            // Head (pos 4)
            rr_renderer_context_state_init(renderer, &state);
            rr_renderer_translate(renderer, 120.0f, 0.0f);
            rr_renderer_rotate(renderer, 0.06f * sinf(w * 0.5f + 0.6f));
            render_sprite_2x(renderer, id, 4, flags);
            rr_renderer_context_state_free(renderer, &state);
        }
        break;
    case rr_mob_id_ice_dragon:
        rr_renderer_scale(renderer, 0.40f);
        if (flags & 1)
        {
            rr_renderer_translate(renderer, -75.0f, 0.0f);
            render_sprite(renderer, id, 0, flags);
            break;
        }
        rr_wyvern_dragon_draw(renderer, 1, raw_animation_tick);
        break;
    case rr_mob_id_fire_dragon:
        rr_renderer_scale(renderer, 0.40f);
        if (flags & 1)
        {
            rr_renderer_translate(renderer, -75.0f, 0.0f);
            render_sprite(renderer, id, 0, flags);
            break;
        }
        rr_wyvern_dragon_draw(renderer, 2, raw_animation_tick);
        break;
    case rr_mob_id_lightning_dragon:
        rr_renderer_scale(renderer, 0.40f);
        if (flags & 1)
        {
            rr_renderer_translate(renderer, -75.0f, 0.0f);
            render_sprite(renderer, id, 0, flags);
            break;
        }
        rr_wyvern_dragon_draw(renderer, 3, raw_animation_tick);
        break;
    case rr_mob_id_earth_dragon:
        rr_renderer_scale(renderer, 0.40f);
        if (flags & 1)
        {
            rr_renderer_translate(renderer, -75.0f, 0.0f);
            render_sprite(renderer, id, 0, flags);
            break;
        }
        rr_wyvern_dragon_draw(renderer, 4, raw_animation_tick);
        break;
    case rr_mob_id_rainbow_dragon:
        rr_renderer_scale(renderer, 0.55f);
        if (flags & 1)
        {
            rr_renderer_translate(renderer, -75.0f, 0.0f);
            render_sprite(renderer, id, 0, flags);
            break;
        }
        rr_wyvern_dragon_draw(renderer, 5, raw_animation_tick);
        break;
    case rr_mob_id_bubble:
        rr_bubble_draw(renderer);
        break;

    }

    rr_renderer_context_state_free(renderer, &original_state);
}

static void friendly_mask(struct rr_renderer *renderer)
{
    rr_renderer_add_color_filter(renderer, 0xffffff45, 0.3);
}

// Bake cac phan ant lon hon (scale quanh anchor cua tung phan) va
// tang canvas spritesheet tuong ung (xem rr_renderer_mob_cache_init).
#define RR_ANT_PART(wrapper, base, s)                                  \
    static void wrapper(struct rr_renderer *renderer)                  \
    {                                                                  \
        rr_renderer_scale(renderer, (s));                              \
        base(renderer);                                                \
    }

// worker ant: bake 1.1x
RR_ANT_PART(rr_ant_head_110, rr_ant_head_draw, 1.1f)
RR_ANT_PART(rr_ant_thorax_110, rr_ant_thorax_draw, 1.1f)
RR_ANT_PART(rr_ant_abdomen_110, rr_ant_abdomen_draw, 1.1f)
RR_ANT_PART(rr_ant_leg_110, rr_ant_leg_draw, 1.1f)

RR_ANT_PART(rr_workerfireant_head_110, rr_workerfireant_head_draw, 1.1f)
RR_ANT_PART(rr_workerfireant_thorax_110, rr_workerfireant_thorax_draw, 1.1f)
RR_ANT_PART(rr_workerfireant_abdomen_110, rr_workerfireant_abdomen_draw, 1.1f)
RR_ANT_PART(rr_workerfireant_leg_110, rr_workerfireant_leg_draw, 1.1f)

// con lai: bake 1.25x
// soldier: body nho di 1 nua, head nho di 1 nua, canh nho hon mot ti
RR_ANT_PART(rr_solier_ant_body_half, rr_solier_ant_body_draw, 0.625f)
RR_ANT_PART(rr_solier_ant_wing1_half, rr_solier_ant_wing1_draw, 0.5f)
RR_ANT_PART(rr_solier_ant_wing2_half, rr_solier_ant_wing2_draw, 0.5f)
RR_ANT_PART(rr_solier_ant_head_half, rr_solier_ant_head_draw, 0.65f)

RR_ANT_PART(rr_solierfireant_body_half, rr_solierfireant_body_draw, 0.625f)
RR_ANT_PART(rr_solierfireant_wing1_half, rr_solierfireant_wing1_draw, 0.5f)
RR_ANT_PART(rr_solierfireant_wing2_half, rr_solierfireant_wing2_draw, 0.5f)
RR_ANT_PART(rr_solierfireant_head_half, rr_solierfireant_head_draw, 0.65f)

RR_ANT_PART(rr_babyant_head_125, rr_babyant_head_draw, 1.25f)
RR_ANT_PART(rr_babyfireant_head_125, rr_babyfireant_head_draw, 1.25f)

RR_ANT_PART(rr_quenant_body_125, rr_quenant_body_draw, 1.25f)
RR_ANT_PART(rr_quenant_thorax_125, rr_quenant_thorax_draw, 1.25f)
RR_ANT_PART(rr_quenant_wing1_125, rr_quenant_wing1_draw, 1.25f)
RR_ANT_PART(rr_quenant_wing2_125, rr_quenant_wing2_draw, 1.25f)
RR_ANT_PART(rr_quenant_head_125, rr_quenant_head_draw, 1.25f)

RR_ANT_PART(rr_quenfireant_body_125, rr_quenfireant_body_draw, 1.25f)
RR_ANT_PART(rr_quenfireant_thorax_125, rr_quenfireant_thorax_draw, 1.25f)
RR_ANT_PART(rr_quenfireant_wing1_125, rr_quenfireant_wing1_draw, 1.25f)
RR_ANT_PART(rr_quenfireant_wing2_125, rr_quenfireant_wing2_draw, 1.25f)
RR_ANT_PART(rr_quenfireant_head_125, rr_quenfireant_head_draw, 1.25f)

// beetle: body bake x2 (canvas 384). Pincer bake 3x de cang nho lai so voi
// 5x (45 -> 135 don vi trong canvas 384 van vua) va van net 5px/unit.
RR_ANT_PART(rr_beetle_pincer1_300, rr_beetle_pincer1_draw, 5.0f)
RR_ANT_PART(rr_beetle_pincer2_300, rr_beetle_pincer2_draw, 5.0f)
RR_ANT_PART(rr_beetle_body_200, rr_beetle_body_draw, 5.0f)


// scorpion: bake deu 3x cho moi phan (giu nguyen ty le gardn scale radius/35),
// case scale 0.25 -> claw tip 45*3*0.25=33.75 (cang da rut ngan 50->45).
// ===== [ĐIỀU CHỈNH KÍCH THƯỚC NHANH — CÀNG & CHÂN] =====
// Hệ số bake: NHỎ hơn = phần đó NHỎ hơn, LỚN hơn = to hơn.
//   - Càng (2 dòng dưới): 3.0 -> 2.7 = càng nhỏ ~10%; KHÔNG nên < 2.6
//     (đầu càng sẽ bị thân, bake 3.0, che gần hết).
//   - Chân (dòng thứ 3): 3.0 -> 2.8 = chân ngắn ~7%.
// Thân & đuôi giữ 3.0 để đúng tỷ lệ gardn.
// Cách chỉnh tinh (hình dạng, độ dày): sửa số trong Scorpion.c
// (khối comment "ĐIỀU CHỈNH KÍCH THƯỚC CÀNG 1" và "ĐIỀU CHỈNH KÍCH THƯỚC CHÂN").
// =========================================================
RR_ANT_PART(rr_scorpion_claw1_300, rr_scorpion_claw1_draw, 3.0f) // [ĐIỀU CHỈNH CÀNG]
RR_ANT_PART(rr_scorpion_claw2_300, rr_scorpion_claw2_draw, 3.0f) // [ĐIỀU CHỈNH CÀNG]
RR_ANT_PART(rr_scorpion_leg_300, rr_scorpion_leg_draw, 3.0f) // [ĐIỀU CHỈNH CHÂN]
RR_ANT_PART(rr_scorpion_body_300, rr_scorpion_body_draw, 3.0f)
RR_ANT_PART(rr_scorpion_tail_300, rr_scorpion_tail_draw, 3.0f)

RR_ANT_PART(rr_anthole_anthole_125, rr_anthole_anthole_draw, 1.25f)
RR_ANT_PART(rr_fireanthole_anthole_125, rr_fireanthole_anthole_draw, 1.25f)

RR_ANT_PART(rr_antegg_antegg_125, rr_antegg_antegg_draw, 1.25f)
RR_ANT_PART(rr_fireantegg_fireantegg_125, rr_fireantegg_fireantegg_draw, 1.25f)

#undef RR_ANT_PART

// ============================================================================
// 2X SUPERSAMPLING (DOUBLE RESOLUTION) BAKING WRAPPERS
// T-Rex (ID 1) and Mobs 49-61 (except Jack 58):
// Each part is baked at 2.0x scale into doubled canvas dimensions,
// then drawn with render_sprite_2x (scale 0.5f) to ensure razor-sharp,
// anti-aliased Retina-quality rendering without any blurriness!
// ============================================================================

#define RR_2X_PART(wrapper, base)                                      \
    static void wrapper(struct rr_renderer *renderer)                  \
    {                                                                  \
        rr_renderer_scale(renderer, 2.0f);                             \
        base(renderer);                                                \
    }

// Mob 1: T-Rex (5 parts, 2x resolution)
RR_2X_PART(rr_trex_tail_2x, rr_trex_tail_draw)
RR_2X_PART(rr_trex_leg_2x, rr_trex_leg_draw)
RR_2X_PART(rr_trex_arm_2x, rr_trex_arm_draw)
RR_2X_PART(rr_trex_body_2x, rr_trex_body_draw)
RR_2X_PART(rr_trex_head_2x, rr_trex_head_draw)

// Mob 49: Elasmosaurus (5 parts, 2x resolution)
RR_2X_PART(rr_elasmo_front_flipper_2x, rr_elasmosaurus_front_flipper_draw)
RR_2X_PART(rr_elasmo_rear_flipper_2x, rr_elasmosaurus_rear_flipper_draw)
RR_2X_PART(rr_elasmo_tail_2x, rr_elasmosaurus_tail_draw)
RR_2X_PART(rr_elasmo_body_2x, rr_elasmosaurus_body_draw)
RR_2X_PART(rr_elasmo_neck_2x, rr_elasmosaurus_neck_draw)

// Mob 50: Diplodocus (3 parts, 2x resolution)
RR_2X_PART(rr_diplo_foot_2x, rr_diplodocus_foot_draw)
RR_2X_PART(rr_diplo_body_2x, rr_diplodocus_body_draw)
RR_2X_PART(rr_diplo_head_2x, rr_diplodocus_head_draw)

// Mob 51: Pumpkin (8 facial variants, 2x resolution)
static void pumpkin_var_0_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 0); }
static void pumpkin_var_1_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 1); }
static void pumpkin_var_2_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 2); }
static void pumpkin_var_3_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 3); }
static void pumpkin_var_4_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 4); }
static void pumpkin_var_5_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 5); }
static void pumpkin_var_6_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 6); }
static void pumpkin_var_7_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_draw(r, 0.0f, 7); }

// Mob 52: Dodo (3 parts, 2x resolution)
RR_2X_PART(rr_dodo_body_2x, rr_dodo_body_draw)
RR_2X_PART(rr_dodo_wing_2x, rr_dodo_wing_draw)
RR_2X_PART(rr_dodo_head_2x, rr_dodo_head_draw)

// Mob 53: Mosasaurus (4 parts, 2x resolution)
RR_2X_PART(rr_mosa_front_flipper_2x, rr_mosasaurus_front_flipper_draw)
RR_2X_PART(rr_mosa_rear_flipper_2x, rr_mosasaurus_rear_flipper_draw)
RR_2X_PART(rr_mosa_tail_2x, rr_mosasaurus_tail_draw)
RR_2X_PART(rr_mosa_body_2x, rr_mosasaurus_body_draw)

// Mob 54: Tarbosaurus (5 parts, 2x resolution)
RR_2X_PART(rr_tarbo_tail_2x, rr_tarbosaurus_tail_draw)
RR_2X_PART(rr_tarbo_leg_2x, rr_tarbosaurus_leg_draw)
RR_2X_PART(rr_tarbo_arm_2x, rr_tarbosaurus_arm_draw)
RR_2X_PART(rr_tarbo_body_2x, rr_tarbosaurus_body_draw)
RR_2X_PART(rr_tarbo_head_2x, rr_tarbosaurus_head_draw)

// Mob 55: Gravestone (3 stone variants, 2x resolution)
static void gravestone_var_0_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_gravestone_draw(r, 0.0f, 0); }
static void gravestone_var_1_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_gravestone_draw(r, 0.0f, 1); }
static void gravestone_var_2_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_gravestone_draw(r, 0.0f, 2); }

// Mob 56: Ghost (3 parts, 2x resolution)
RR_2X_PART(rr_ghost_arm_2x, rr_ghost_arm_draw)
RR_2X_PART(rr_ghost_body_2x, rr_ghost_body_draw)
RR_2X_PART(rr_ghost_wisp_2x, rr_ghost_wisp_draw)

// Mob 57: Fossil (2 skull variants, 2x resolution)
RR_2X_PART(rr_fossil_var0_2x, rr_fossil_var0_draw)
RR_2X_PART(rr_fossil_var1_2x, rr_fossil_var1_draw)

// Mob 58: Jack (4 parts, 2x resolution)
RR_2X_PART(rr_jack_cloak_2x, rr_jack_cloak_draw)
RR_2X_PART(rr_jack_left_arm_2x, rr_jack_left_arm_draw)
RR_2X_PART(rr_jack_body_2x, rr_jack_body_draw)
RR_2X_PART(rr_jack_right_arm_2x, rr_jack_right_arm_draw)

// Mob 59: Pumpkin Candy Bucket (2 variants, 2x resolution)
static void pumpkin_bucket_var_0_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_candy_bucket_draw(r, 0.0f, 1); }
static void pumpkin_bucket_var_1_2x(struct rr_renderer *r) { rr_renderer_scale(r, 2.0f); rr_pumpkin_candy_bucket_draw(r, 0.0f, 2); }

// Mob 47 & 48: Beetle Mummy & Beetle King (2x resolution, scale 10.0f)
static void rr_mummy_pincer1_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_mummy_pincer1_draw(r); }
static void rr_mummy_pincer2_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_mummy_pincer2_draw(r); }
static void rr_mummy_body_var0_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_mummy_body_draw(r, 11u); }
static void rr_mummy_body_var1_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_mummy_body_draw(r, 29u); }
static void rr_mummy_body_var2_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_mummy_body_draw(r, 47u); }
static void rr_mummy_body_var3_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_mummy_body_draw(r, 71u); }

static void rr_king_body_var0_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_king_body_draw(r, 11u); }
static void rr_king_body_var1_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_king_body_draw(r, 29u); }
static void rr_king_body_var2_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_king_body_draw(r, 47u); }
static void rr_king_body_var3_2x(struct rr_renderer *r) { rr_renderer_scale(r, 10.0f); rr_beetle_king_body_draw(r, 71u); }

// Mob 60: Halloween Bat (2 parts, 2x resolution)
RR_2X_PART(rr_bat_wing_2x, rr_halloween_bat_wing_draw)
RR_2X_PART(rr_bat_body_2x, rr_halloween_bat_body_draw)

// Mob 61: Halloween Spider (3 parts, 2x resolution)
static void rr_spider_body_2x(struct rr_renderer *renderer)
{
    rr_renderer_scale(renderer, 2.0f);
    rr_renderer_rotate(renderer, 0.745f); // xoay -SPIDER_HEAD_ANGLE để miệng và đầu hướng thẳng phía trước (+x)
    rr_halloween_spider_body_draw(renderer);
}
RR_2X_PART(rr_spider_leg_pos_2x, rr_halloween_spider_leg_pos_draw)
RR_2X_PART(rr_spider_leg_neg_2x, rr_halloween_spider_leg_neg_draw)

// Mob 62: Spinosaurus (5 parts, 2x resolution)
RR_2X_PART(rr_spino_tail_2x, rr_spinosaurus_tail_draw)
RR_2X_PART(rr_spino_leg_2x, rr_spinosaurus_leg_draw)
RR_2X_PART(rr_spino_arm_2x, rr_spinosaurus_arm_draw)
RR_2X_PART(rr_spino_body_2x, rr_spinosaurus_body_draw)
RR_2X_PART(rr_spino_head_2x, rr_spinosaurus_head_draw)

// Mob 63: Velociraptor (5 parts, 2x resolution)
RR_2X_PART(rr_velo_tail_2x, rr_velociraptor_tail_draw)
RR_2X_PART(rr_velo_leg_2x, rr_velociraptor_leg_draw)
RR_2X_PART(rr_velo_arm_2x, rr_velociraptor_arm_draw)
RR_2X_PART(rr_velo_body_2x, rr_velociraptor_body_draw)
RR_2X_PART(rr_velo_head_2x, rr_velociraptor_head_draw)

void rr_renderer_mob_cache_init()
{
    rr_renderer_spritesheet_init(
        &mob_sprites[0], NULL, 336, 192, rr_triceratops_head_draw, 336, 192,
        rr_triceratops_body_draw, 240, 240, rr_triceratops_leg1_draw, 240, 240,
        rr_triceratops_leg2_draw, 336, 192, rr_triceratops_tail_draw, 0);

    // T-Rex (pos 0: tail, pos 1: leg, pos 2: arm, pos 3: body, pos 4: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_trex], NULL,
        840, 280, rr_trex_tail_2x,
        400, 400, rr_trex_leg_2x,
        128, 128, rr_trex_arm_2x,
        640, 360, rr_trex_body_2x,
        640, 320, rr_trex_head_2x, 0);

    rr_renderer_spritesheet_init(
        &friendly_mob_sprites[0], friendly_mask,
        840, 280, rr_trex_tail_2x,
        400, 400, rr_trex_leg_2x,
        128, 128, rr_trex_arm_2x,
        640, 360, rr_trex_body_2x,
        640, 320, rr_trex_head_2x, 0);


    rr_renderer_spritesheet_init(&mob_sprites[2], NULL, 672, 672, rr_fern_draw,
                                 0);

    rr_renderer_spritesheet_init(&mob_sprites[3], NULL, 384, 384, rr_tree_draw,
                                 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[4], NULL, 336, 192, rr_pteranodon_body_draw, 288, 432,
        rr_pteranodon_wing1_draw, 288, 432, rr_pteranodon_wing2_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[5], NULL, 240, 144, rr_dakotaraptor_head_draw, 336, 192,
        rr_dakotaraptor_body_draw, 240, 144, rr_dakotaraptor_wing1_draw, 240,
        144, rr_dakotaraptor_wing2_draw, 336, 192, rr_dakotaraptor_tail_draw,
        0);

    rr_renderer_spritesheet_init(&mob_sprites[6], NULL, 240, 144,
                                 rr_pachycephalosaurus_head_draw, 336, 192,
                                 rr_pachycephalosaurus_body_draw, 240, 240,
                                 rr_pachycephalosaurus_leg1_draw, 240, 240,
                                 rr_pachycephalosaurus_leg2_draw, 336, 192,
                                 rr_pachycephalosaurus_tail_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[7], NULL, 240, 144, rr_ornithomimus_head_draw, 336, 192,
        rr_ornithomimus_body_draw, 240, 144, rr_ornithomimus_wing1_draw, 240,
        144, rr_ornithomimus_wing2_draw, 336, 192, rr_ornithomimus_tail_draw,
        0);

    rr_renderer_spritesheet_init(
        &mob_sprites[8], NULL, 144, 144, rr_ankylosaurus_head_draw, 336, 192,
        rr_ankylosaurus_body_draw, 336, 192, rr_ankylosaurus_tail_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[9], NULL, 240, 144,
                                 rr_meteor_draw, 0);

    rr_renderer_spritesheet_init(&friendly_mob_sprites[1], friendly_mask,
                                 240, 144, rr_meteor_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[10], NULL, 336, 192, rr_quetzalcoatlus_head_draw, 336, 192,
        rr_quetzalcoatlus_body_draw, 336, 192, rr_quetzalcoatlus_wing1_draw,
        336, 192, rr_quetzalcoatlus_wing2_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[11], NULL, 240, 144, rr_edmontosaurus_head_draw, 339, 192,
        rr_edmontosaurus_body_draw, 240, 240, rr_edmontosaurus_leg1_draw, 240,
        240, rr_edmontosaurus_leg2_draw, 336, 192, rr_edmontosaurus_tail_draw,
        0);
    // garden
    rr_renderer_spritesheet_init(&mob_sprites[12], NULL, 240, 240,
                                 rr_ant_head_110, 240, 240, rr_ant_thorax_110,
                                 240, 240, rr_ant_abdomen_110, 240, 240,
                                 rr_ant_leg_110, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[13], NULL, 192, 192, rr_hornet_head_draw, 192, 192,
        rr_hornet_thorax_draw, 192, 192, rr_hornet_abdomen_draw, 192, 192,
        rr_hornet_leg_draw, 192, 192, rr_hornet_wing_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[14], NULL, 192, 192, rr_dragonfly_head_draw, 192, 192,
        rr_dragonfly_thorax_draw, 192, 192, rr_dragonfly_abdomen_draw, 192, 192,
        rr_dragonfly_wing_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[15], NULL, 192, 192, rr_honeybee_head_draw, 192, 192,
        rr_honeybee_thorax_draw, 192, 192, rr_honeybee_abdomen_draw, 192, 192,
        rr_honeybee_leg_draw, 192, 192, rr_honeybee_wing_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[16], NULL, 384, 384,
                                 rr_beehive_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[17], NULL, 240, 240, rr_spider_head_draw, 240, 240,
        rr_spider_abdomen_draw, 240, 240, rr_spider_leg_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[18], NULL, 240, 240,
                                 rr_house_centipede_head_draw, 240, 240,
                                 rr_house_centipede_body_draw, 240, 240,
                                 rr_house_centipede_leg_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[19], NULL, 240, 240,
                                 rr_lanternfly_wing1_draw, 240, 240,
                                 rr_lanternfly_abdomen_draw, 240, 240,
                                 rr_lanternfly_leg_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[20], NULL,
                                  400, 400, rr_sandstone_outer_draw,
                                  280, 280, rr_sandstone_middle_draw,
                                  160, 160, rr_sandstone_inner_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[21], NULL, 400, 400, rr_kelp_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[22], NULL, 336, 192, rr_king_mackarel_body_draw,
        240, 240, rr_king_mackarel_fin_1_draw,
        240, 240, rr_king_mackarel_fin_2_draw,
        336, 192, rr_king_mackarel_head_draw,
        336, 192, rr_king_mackarel_tail_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[23], NULL, 336, 192, rr_seagull_body_draw,
        240, 300, rr_seagull_wing1_draw,
        240, 300, rr_seagull_wing2_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[24], NULL, 240, 240, rr_sea_snail_body_draw,
        200 , 200, rr_sea_snail_head_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[25], NULL, 336, 192, rr_pectinodon_body_draw,
        240, 144, rr_pectinodon_head_draw,
        336, 192, rr_pectinodon_tail_draw,
        500, 144, rr_pectinodon_wing1_draw,
        500, 144, rr_pectinodon_wing2_draw, 0);

    // Kich thuoc canvas bake sprite phai >= 2*max(|min|,|max|) cua bbox
    // path thuc te (vi canvas lay DOI XUNG quanh goc local (0,0)). Da tang
    // 1.5x hai lan lien tiep so voi ban goc, lam tron LEN de giu du le an
    // toan, tranh cat hinh o mep khi bake vao sprite cache.
    rr_renderer_spritesheet_init(
        &mob_sprites[26], NULL, 1575, 459, rr_shonisaurus_torso_draw,
        1350, 518, rr_shonisaurus_stripes_draw,
        561, 273, rr_shonisaurus_head_draw,
        206, 356, rr_shonisaurus_fin1_draw,
        192, 243, rr_shonisaurus_fin2_draw,
        176, 291, rr_shonisaurus_fin3_draw,
        189, 359, rr_shonisaurus_fin4_draw,
        495, 131, rr_shonisaurus_tail_draw, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[27], NULL, 240, 240, rr_workerfireant_head_110,
        240, 240, rr_workerfireant_thorax_110,
        240, 240, rr_workerfireant_abdomen_110,
        240, 240, rr_workerfireant_leg_110, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[28], NULL, 240, 240, rr_solier_ant_body_half,
        240, 240, rr_solier_ant_wing2_half,
        240, 240, rr_solier_ant_wing1_half,
        144, 144, rr_solier_ant_head_half, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[29], NULL, 240, 240, rr_solierfireant_body_half,
        240, 240, rr_solierfireant_wing1_half,
        240, 240, rr_solierfireant_wing2_half,
        144, 144, rr_solierfireant_head_half, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[30], NULL, 240, 240, rr_babyant_head_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[31], NULL, 240, 240, rr_babyfireant_head_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[32], NULL, 240, 240, rr_quenant_body_125,
        240, 240, rr_quenant_thorax_125,
        240, 240, rr_quenant_wing2_125,
        240, 240, rr_quenant_wing1_125,
        240, 240, rr_quenant_head_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[33], NULL, 240, 240, rr_quenfireant_body_125,
        240, 240, rr_quenfireant_thorax_125,
        240, 240, rr_quenfireant_wing2_125,
        240, 240, rr_quenfireant_wing1_125,
        240, 240, rr_quenfireant_head_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[34], NULL, 320, 320, rr_anthole_anthole_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[35], NULL, 320, 320, rr_fireanthole_anthole_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[36], NULL, 160, 160, rr_antegg_antegg_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[37], NULL, 160, 160, rr_fireantegg_fireantegg_125, 0);

    rr_renderer_spritesheet_init(
        &mob_sprites[38], NULL, 400, 400, rr_whirlpool_outer_draw,
        280, 280, rr_whirlpool_middle_draw,
        160, 160, rr_whirlpool_inner_draw, 0);

    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_beetle], NULL,
                                 390, 390, rr_beetle_pincer1_300,
                                 390, 390, rr_beetle_pincer2_300,
                                 440, 440, rr_beetle_body_200, 0);

    // 47: Beetle Mummy (pos 0: pincer1, pos 1: pincer2, pos 2..5: body 4 variants) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_beetle_mummy], NULL,
        800, 700, rr_mummy_pincer1_2x,
        800, 700, rr_mummy_pincer2_2x,
        1000, 800, rr_mummy_body_var0_2x,
        1000, 800, rr_mummy_body_var1_2x,
        1000, 800, rr_mummy_body_var2_2x,
        1000, 800, rr_mummy_body_var3_2x, 0);

    // 48: Beetle King (pos 0: pincer1, pos 1: pincer2, pos 2..5: body with crown & jewel rings 4 variants) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_beetle_king], NULL,
        800, 700, rr_mummy_pincer1_2x,
        800, 700, rr_mummy_pincer2_2x,
        1000, 800, rr_king_body_var0_2x,
        1000, 800, rr_king_body_var1_2x,
        1000, 800, rr_king_body_var2_2x,
        1000, 800, rr_king_body_var3_2x, 0);

    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_scorpion], NULL,
                                 336, 192, rr_scorpion_claw1_300,
                                 336, 192, rr_scorpion_claw2_300,
                                 240, 240, rr_scorpion_leg_300,
                                 288, 288, rr_scorpion_body_300,
                                 320, 128, rr_scorpion_tail_300, 0);

    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_cactus], NULL,
                                 192, 192, rr_cactus_draw, 0);
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_rock], NULL,
                                 144, 144, rr_rock_draw, 0);
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_boulder], NULL,
                                 240, 240, rr_boulder_draw, 0);
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_square], NULL,
                                 200, 200, rr_square_draw, 0);
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_florr_hornet], NULL,
                                 450, 200, rr_hornet_draw, 0);
    rr_renderer_spritesheet_init(&mob_sprites[rr_mob_id_florr_bee], NULL,
                                 450, 200, rr_bee_draw, 0);
    // 49: Elasmosaurus (pos 0: front flipper, pos 1: rear flipper, pos 2: dummy, pos 3: solid full body, pos 4: dummy) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_elasmosaurus], NULL,
        600, 1700, rr_elasmo_front_flipper_2x,
        600, 1700, rr_elasmo_rear_flipper_2x,
        100, 100, rr_elasmo_tail_2x,
        2200, 520, rr_elasmo_body_2x,
        100, 100, rr_elasmo_neck_2x, 0);

    // 50: Diplodocus (pos 0: foot, pos 1: body, pos 2: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_diplodocus], NULL,
        128, 128, rr_diplo_foot_2x,
        680, 240, rr_diplo_body_2x,
        160, 120, rr_diplo_head_2x, 0);

    // 51: Pumpkin (8 facial variants) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_pumpkin], NULL,
        400, 400, pumpkin_var_0_2x,
        400, 400, pumpkin_var_1_2x,
        400, 400, pumpkin_var_2_2x,
        400, 400, pumpkin_var_3_2x,
        400, 400, pumpkin_var_4_2x,
        400, 400, pumpkin_var_5_2x,
        400, 400, pumpkin_var_6_2x,
        400, 400, pumpkin_var_7_2x, 0);

    // 52: Dodo (pos 0: body, pos 1: wing, pos 2: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_dodo], NULL,
        560, 440, rr_dodo_body_2x,
        460, 320, rr_dodo_wing_2x,
        280, 160, rr_dodo_head_2x, 0);

    // 53: Mosasaurus (pos 0: front flipper, pos 1: rear flipper, pos 2: dummy, pos 3: solid full body) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_mosasaurus], NULL,
        300, 900, rr_mosa_front_flipper_2x,
        260, 700, rr_mosa_rear_flipper_2x,
        100, 100, rr_mosa_tail_2x,
        2500, 580, rr_mosa_body_2x, 0);

    // 54: Tarbosaurus (pos 0: tail, pos 1: leg, pos 2: arm, pos 3: body, pos 4: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_tarbosaurus], NULL,
        840, 280, rr_tarbo_tail_2x,
        400, 400, rr_tarbo_leg_2x,
        128, 128, rr_tarbo_arm_2x,
        640, 360, rr_tarbo_body_2x,
        640, 320, rr_tarbo_head_2x, 0);

    // 55: Gravestone (3 stone variants) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_gravestone], NULL,
        400, 400, gravestone_var_0_2x,
        400, 400, gravestone_var_1_2x,
        400, 400, gravestone_var_2_2x, 0);

    // 56: Ghost (pos 0: arm, pos 1: body, pos 2: wisp) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_ghost], NULL,
        200, 160, rr_ghost_arm_2x,
        320, 360, rr_ghost_body_2x,
        80, 80, rr_ghost_wisp_2x, 0);

    // 57: Fossil (pos 0: Theropod skull, pos 1: Triceratops skull) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_fossil], NULL,
        480, 480, rr_fossil_var0_2x,
        480, 480, rr_fossil_var1_2x, 0);

    // 58: Jack (pos 0: cloak, pos 1: left arm, pos 2: body, pos 3: right arm) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_jack], NULL,
        400, 400, rr_jack_cloak_2x,
        400, 300, rr_jack_left_arm_2x,
        400, 480, rr_jack_body_2x,
        680, 580, rr_jack_right_arm_2x, 0);

    // 59: Pumpkin Candy Bucket (2 variants) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_pumpkin_candy_bucket], NULL,
        400, 400, pumpkin_bucket_var_0_2x,
        400, 400, pumpkin_bucket_var_1_2x, 0);

    // 60: Halloween Bat (pos 0: wing, pos 1: body) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_halloween_bat], NULL,
        360, 240, rr_bat_wing_2x,
        240, 240, rr_bat_body_2x, 0);

    // 61: Halloween Spider (pos 0: body, pos 1: leg_pos, pos 2: leg_neg) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_halloween_spider], NULL,
        480, 480, rr_spider_body_2x,
        440, 280, rr_spider_leg_pos_2x,
        440, 280, rr_spider_leg_neg_2x, 0);

    // 62: Spinosaurus (pos 0: tail, pos 1: leg, pos 2: arm, pos 3: body, pos 4: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_spinosaurus], NULL,
        1440, 240, rr_spino_tail_2x,
        440, 300, rr_spino_leg_2x,
        360, 260, rr_spino_arm_2x,
        1000, 400, rr_spino_body_2x,
        900, 260, rr_spino_head_2x, 0);

    // 63: Velociraptor (pos 0: tail, pos 1: leg, pos 2: arm, pos 3: body, pos 4: head) - 2x resolution
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_velociraptor], NULL,
        1080, 160, rr_velo_tail_2x,
        360, 260, rr_velo_leg_2x,
        300, 200, rr_velo_arm_2x,
        600, 240, rr_velo_body_2x,
        540, 140, rr_velo_head_2x, 0);

    // 64: Ice Dragon
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_ice_dragon], NULL,
        560, 380, rr_ice_dragon_static_draw, 0);

    // 65: Fire Dragon
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_fire_dragon], NULL,
        560, 380, rr_fire_dragon_static_draw, 0);

    // 66: Lightning Dragon
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_lightning_dragon], NULL,
        560, 380, rr_lightning_dragon_static_draw, 0);

    // 67: Earth Dragon
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_earth_dragon], NULL,
        560, 380, rr_earth_dragon_static_draw, 0);

    // 68: Rainbow Dragon
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_rainbow_dragon], NULL,
        560, 380, rr_rainbow_dragon_static_draw, 0);

    // 69: Bubble
    rr_renderer_spritesheet_init(
        &mob_sprites[rr_mob_id_bubble], NULL,
        250, 250, rr_bubble_static_draw, 0);
}