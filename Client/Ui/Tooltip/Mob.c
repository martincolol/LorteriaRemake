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

#include <Client/Ui/Ui.h>

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#include <Shared/StaticData.h>
#include <Shared/Utilities.h>

static struct rr_ui_element *mob_description_init(char const *desc)
{
    if (desc == NULL || *desc == '\0')
        return rr_ui_static_space_init(0);

    struct rr_ui_element *v_box =
        rr_ui_v_container_init(rr_ui_container_init(), 0, 3, NULL);

    char const *p = desc;
    while (*p)
    {
        struct rr_ui_element *h_line =
            rr_ui_h_container_init(rr_ui_container_init(), 0, 0, NULL);

        uint32_t cur_color = 0xffffffff;
        char buf[256];
        int bi = 0;

        while (*p && *p != '\n')
        {
            if (*p == '[')
            {
                if (*(p + 1) == '#' && isxdigit((unsigned char)*(p + 2)) &&
                    isxdigit((unsigned char)*(p + 3)) &&
                    isxdigit((unsigned char)*(p + 4)) &&
                    isxdigit((unsigned char)*(p + 5)) &&
                    isxdigit((unsigned char)*(p + 6)) &&
                    isxdigit((unsigned char)*(p + 7)) && *(p + 8) == ']')
                {
                    if (bi > 0)
                    {
                        buf[bi] = '\0';
                        char *text_copy = strdup(buf);
                        rr_ui_container_add_element(
                            h_line, rr_ui_text_init(text_copy, 12, cur_color));
                        bi = 0;
                    }
                    char hex[7];
                    memcpy(hex, p + 2, 6);
                    hex[6] = '\0';
                    cur_color = 0xff000000 | (uint32_t)strtoul(hex, NULL, 16);
                    p += 9;
                    continue;
                }
                else if (*(p + 1) == ']' || (*(p + 1) == '/' && *(p + 2) == ']'))
                {
                    if (bi > 0)
                    {
                        buf[bi] = '\0';
                        char *text_copy = strdup(buf);
                        rr_ui_container_add_element(
                            h_line, rr_ui_text_init(text_copy, 12, cur_color));
                        bi = 0;
                    }
                    cur_color = 0xffffffff;
                    p += (*(p + 1) == '/') ? 3 : 2;
                    continue;
                }
            }
            if (bi < (int)sizeof(buf) - 1)
                buf[bi++] = *p;
            p++;
        }

        if (bi > 0)
        {
            buf[bi] = '\0';
            char *text_copy = strdup(buf);
            rr_ui_container_add_element(
                h_line, rr_ui_text_init(text_copy, 12, cur_color));
        }

        rr_ui_h_container_set(h_line);
        h_line->width = h_line->abs_width;
        h_line->height = h_line->abs_height;
        rr_ui_container_add_element(v_box, rr_ui_set_justify(h_line, -1, 0));

        if (*p == '\n')
            p++;
    }

    rr_ui_v_container_set(v_box);
    v_box->width = v_box->abs_width;
    v_box->height = v_box->abs_height;
    return v_box;
}

static void get_count(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_dynamic_text_metadata *data = this->data;
    struct rr_ui_tooltip_metadata *tooltip_data = data->data;
    if (tooltip_data->count)
        sprintf(data->text, "x%u", tooltip_data->count);
    else
        data->text[0] = 0;
}

static void inventory_button_on_render(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    struct rr_id_rarity_pair *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    rr_renderer_scale(renderer, renderer->scale * this->width / 60);
    rr_renderer_draw_background(renderer, data->rarity, 1);
    rr_renderer_draw_petal_with_name(renderer, data->id, data->rarity);
}

static struct rr_ui_element *tooltip_petal_icon_init(uint8_t id, uint8_t rarity)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct rr_id_rarity_pair *data = malloc(sizeof *data);
    data->id = id;
    data->rarity = rarity;
    this->data = data;
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_render = inventory_button_on_render;
    return this;
}

struct rr_ui_element *rr_ui_mob_tooltip_init(uint8_t id, uint8_t rarity)
{
    char *hp = malloc((sizeof *hp) * 16);
    rr_sprintf(hp,
               RR_MOB_DATA[id].health * RR_MOB_RARITY_SCALING[rarity].health);
    char *dmg = malloc((sizeof *dmg) * 16);
    rr_sprintf(dmg, RR_MOB_DATA[id].damage * RR_MOB_RARITY_SCALING[rarity].damage /
                        2);
    char *kill_xp = malloc((sizeof *kill_xp) * 16);
    static double const KILL_XP_BY_RARITY[rr_rarity_id_max] = {
        10, 20, 40, 120, 6000, 16000, 32000, 38400, 192000, 1000000};
    rr_sprintf(kill_xp, (rarity < rr_rarity_id_max) ? KILL_XP_BY_RARITY[rarity] : 0);

    struct rr_ui_tooltip_metadata *tooltip_data = malloc(sizeof *tooltip_data);
    tooltip_data->id = id;
    tooltip_data->rarity = rarity;
    struct rr_ui_element *count = rr_ui_dynamic_text_init(16, 0xffffffff,
                                                          get_count);
    struct rr_ui_dynamic_text_metadata *d_data = count->data;
    d_data->data = tooltip_data;
    struct rr_ui_element *this = rr_ui_set_background(
        rr_ui_v_container_init(
            rr_ui_tooltip_container_init(), 10, 5,
            rr_ui_set_justify(
                rr_ui_h_container_init(rr_ui_container_init(), 0, 10,
                    rr_ui_text_init(RR_MOB_NAMES[id], 24, 0xffffffff),
                    count,
                    NULL
                ),
            -1, -1),
            rr_ui_set_justify(rr_ui_text_init(RR_RARITY_NAMES[rarity], 16,
                                              RR_RARITY_COLORS[rarity]),
                              -1, -1),
            rr_ui_static_space_init(4),
            rr_ui_set_justify(mob_description_init(RR_MOB_DESCRIPTIONS[id]),
                              -1, -1),
            rr_ui_static_space_init(8),
            rr_ui_set_justify(rr_ui_h_container_init(
                                  rr_ui_container_init(), 0, 0,
                                  rr_ui_text_init("Health: ", 12, 0xff44ff44),
                                  rr_ui_text_init(hp, 12, 0xffffffff), NULL),
                              -1, 0),
            rr_ui_set_justify(rr_ui_h_container_init(
                                  rr_ui_container_init(), 0, 0,
                                  rr_ui_text_init("Damage: ", 12, 0xffff4444),
                                  rr_ui_text_init(dmg, 12, 0xffffffff), NULL),
                              -1, 0),
            rr_ui_set_justify(rr_ui_h_container_init(
                                  rr_ui_container_init(), 0, 0,
                                  rr_ui_text_init("Kill XP: ", 12, 0xffe07422),
                                  rr_ui_text_init(kill_xp, 12, 0xffffffff), NULL),
                              -1, 0),
            NULL),
        0x80000000);
    struct rr_ui_container_metadata *data = this->data;
    data->data = tooltip_data;

    if (id == rr_mob_id_pteranodon)
    {
        char *extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 5 * RR_MOB_RARITY_SCALING[rarity].health);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Shell health: ", 12, 0xff44ff44),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
        extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 10 * RR_MOB_RARITY_SCALING[rarity].damage);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Shell damage: ", 12, 0xffff4444),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
    }
    else if (id == rr_mob_id_hornet || id == rr_mob_id_florr_hornet)
    {
        char *extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 5 * RR_MOB_RARITY_SCALING[rarity].health);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Missile health: ", 12, 0xff44ff44),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
        extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, RR_PETAL_DATA[rr_petal_id_missle].damage *
                              RR_MOB_RARITY_SCALING[rarity].damage);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Missile damage: ", 12, 0xffff4444),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
    }
    else if (id == rr_mob_id_edmontosaurus)
    {
        char *extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 10 * RR_MOB_RARITY_SCALING[rarity].damage);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Damage reduction: ", 12, 0xff666666),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
    }
    rr_ui_container_add_element(this, rr_ui_static_space_init(10));
    for (uint8_t i = 0; i < 4; ++i)
    {
        if (RR_MOB_DATA[id].loot[i].id == 0)
            break;
        uint8_t p_id = RR_MOB_DATA[id].loot[i].id;
        float seed = RR_MOB_DATA[id].loot[i].seed;
        uint8_t mob_r = rarity;
        uint8_t min_rar = RR_PETAL_DATA[p_id].min_rarity;
        struct rr_ui_element *temp =
            rr_ui_h_container_init(rr_ui_container_init(), 0, 10, NULL);

        double merged[rr_rarity_id_max] = {0};
        uint32_t merged_qty[rr_rarity_id_max];
        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
            merged_qty[r] = 1;

        // 1. Tinh drop constant n = min(seed, 1.0f)
        float n = seed > 1.0f ? 1.0f : seed;

        // 2. Tinh quantity tu seed
        uint32_t qty = (seed > 1.0f) ? (uint32_t)seed : 1;
        if (mob_r >= rr_rarity_id_omega)
            qty *= 2;
        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
            merged_qty[r] = qty;

        // 3. Tinh xac suat roi cho cac tier theo mob
        double chances[rr_rarity_id_max];
        rr_calculate_drop_probabilities(n, mob_r, chances);

        for (uint8_t d = 0; d < rr_rarity_id_max; ++d)
        {
            merged[d] = chances[d];
        }

        // Moon petal: chi rot tu mob Ancient tro len
        if (p_id == rr_petal_id_moon && mob_r < rr_rarity_id_ancient)
        {
            for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
                merged[r] = 0;
        }

        // Tich luy phan duoi min_rarity thanh miss
        double miss = 0;
        for (uint8_t r = 0; r < min_rar; ++r)
        {
            miss += merged[r];
            merged[r] = 0;
        }
        if (p_id == rr_petal_id_moon && mob_r < rr_rarity_id_ancient)
        {
            miss = 1.0;
        }

        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
        {
            if (merged[r] < 0.000001)
                continue;
            char *d = malloc(32);
            float pct = (float)(merged[r] * 100);
            char pct_str[16];
            if (pct >= 1.0f)
                sprintf(pct_str, "%.1f%%", pct);
            else if (pct >= 0.1f)
                sprintf(pct_str, "%.2f%%", pct);
            else if (pct >= 0.01f)
                sprintf(pct_str, "%.3f%%", pct);
            else
                sprintf(pct_str, "%.4f%%", pct);
            if (merged_qty[r] > 1)
                sprintf(d, "%s x%u", pct_str, merged_qty[r]);
            else
                sprintf(d, "%s", pct_str);
            rr_ui_container_add_element(
                temp, rr_ui_v_container_init(
                          rr_ui_container_init(), 0, 5,
                          tooltip_petal_icon_init(p_id, r),
                          rr_ui_text_init(d, 11, 0xffffffff), NULL));
        }
        if (miss > 0.00001)
        {
            char *d = malloc(32);
            float pct = (float)(miss * 100);
            if (pct >= 1.0f)
                sprintf(d, "Miss %.1f%%", pct);
            else if (pct >= 0.1f)
                sprintf(d, "Miss %.2f%%", pct);
            else if (pct >= 0.01f)
                sprintf(d, "Miss %.3f%%", pct);
            else
                sprintf(d, "Miss %.4f%%", pct);
            rr_ui_container_add_element(
                temp, rr_ui_set_justify(
                          rr_ui_text_init(d, 11, 0xff888888), -1, -1));
        }
        rr_ui_h_container_set(temp);
        temp->width = temp->abs_width;
        temp->height = temp->abs_height;
        rr_ui_container_add_element(this, rr_ui_set_justify(temp, -1, -1));
    }
    if (id == rr_mob_id_gravestone && (rarity == rr_rarity_id_hyper || rarity == rr_rarity_id_omega))
    {
        struct rr_ui_element *ss_row =
            rr_ui_h_container_init(rr_ui_container_init(), 0, 10, NULL);
        char ss_str[32];
        if (rarity == rr_rarity_id_omega)
            sprintf(ss_str, "0.100%%");
        else
            sprintf(ss_str, "0.0166%%");
        char *d = strdup(ss_str);
        rr_ui_container_add_element(
            ss_row, rr_ui_v_container_init(
                        rr_ui_container_init(), 0, 5,
                        tooltip_petal_icon_init(rr_petal_id_soul_splitter, rr_rarity_id_ancient),
                        rr_ui_text_init(d, 11, 0xffffffff), NULL));
        rr_ui_h_container_set(ss_row);
        ss_row->width = ss_row->abs_width;
        ss_row->height = ss_row->abs_height;
        rr_ui_container_add_element(this, rr_ui_set_justify(ss_row, -1, -1));
    }
    rr_ui_set_justify(this, -1, -1);
    rr_ui_v_container_set(this);
    return this;
}