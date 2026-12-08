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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#include <Shared/Utilities.h>

static uint8_t changelog_container_should_show(struct rr_ui_element *this,
                                               struct rr_game *game)
{
    return game->menu_open == rr_game_menu_changelog;
}

static void changelog_container_animate(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    this->width = this->abs_width;
    this->height = this->abs_height;
    rr_renderer_translate(
        game->renderer, -(this->x + this->abs_width / 2) * 2 * this->animation,
        0);
}

static void inventory_toggle_on_render(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    if (game->focused == this)
        renderer->state.filter.amount = 0.2;
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, this->fill);
    renderer->state.filter.amount += 0.2;
    rr_renderer_set_stroke(renderer, 0xff2a7a2a);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->width / 2, -this->height / 2,
                           this->width, this->height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    // Icon danh sach 3 gach trang
    rr_renderer_set_stroke(renderer, 0xffffffff);
    rr_renderer_set_line_width(renderer, 4);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -12, -8);
    rr_renderer_line_to(renderer, 12, -8);
    rr_renderer_move_to(renderer, -12, 0);
    rr_renderer_line_to(renderer, 12, 0);
    rr_renderer_move_to(renderer, -12, 8);
    rr_renderer_line_to(renderer, 12, 8);
    rr_renderer_stroke(renderer);
}

static void changelog_toggle_button_on_event(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        if (game->menu_open == rr_game_menu_changelog)
            game->menu_open = rr_game_menu_none;
        else
            game->menu_open = rr_game_menu_changelog;
    }
    rr_ui_render_tooltip_below(this, game->changelog_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

static void changelog_divider_on_render(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    if (this->container->resizeable)
    {
        struct rr_ui_container_metadata *data = this->container->data;
        if (this->abs_width <
            this->container->abs_width - data->outer_spacing * 2)
            this->abs_width =
                this->container->abs_width - data->outer_spacing * 2;
    }
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_stroke(renderer, this->fill);
    rr_renderer_set_line_width(renderer, this->abs_height / 2);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -this->abs_width / 2, 0);
    rr_renderer_line_to(renderer, this->abs_width / 2, 0);
    rr_renderer_stroke(renderer);
}

static struct rr_ui_element *changelog_divider_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    this->abs_height = this->height = 10;
    this->abs_width = this->width = 100;
    rr_ui_set_background(this, 0x40000000);
    this->on_render = changelog_divider_on_render;
    return this;
}

static uint8_t changelog_button_should_show(struct rr_ui_element *this,
                                            struct rr_game *game)
{
    return 1;
}

struct rr_ui_element *rr_ui_changelog_toggle_button_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0xE644cc44);
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_event = changelog_toggle_button_on_event;
    this->on_render = inventory_toggle_on_render;
    this->should_show = changelog_button_should_show;
    return this;
}

struct rr_ui_element *rr_ui_changelog_container_init()
{
    struct rr_ui_element *inner = rr_ui_justify_all(
        rr_ui_v_container_init(
            rr_ui_container_init(), 24, 8,
            rr_ui_text_init("12/10/2026", 24, 0xffffffff),
            rr_ui_static_space_init(10),
            rr_ui_text_init("Mesozoic Sea Overhaul: Prehistoric barrier reef",
                            16, 0xffffffff),
            rr_ui_text_init("walls (Ammonites, Belemnites, Crinoids, Sea Fans)",
                            16, 0xffffffff),
            rr_ui_text_init("& ancient ocean floor background with caustics",
                            16, 0xffffffff),
            rr_ui_text_init("New Mob: Elasmosaurus (summon-only marine",
                            16, 0xffffffff),
            rr_ui_text_init("reptile with animated neck & 4 flippers)",
                            16, 0xffffffff),
            rr_ui_text_init("Mob Descriptions: Detailed lore & traits for",
                            16, 0xffffffff),
            rr_ui_text_init("all 50 mobs placed beneath rarity with highlights",
                            16, 0xffffffff),
            rr_ui_text_init("Loadout Panel: Fixed button hitbox, matching size,",
                            16, 0xffffffff),
            rr_ui_text_init("custom palette & hotkeys L + [1..0, -, =]",
                            16, 0xffffffff),
            changelog_divider_init(),
            rr_ui_text_init("04/10/2026", 24, 0xffffffff),
            rr_ui_static_space_init(10),
            rr_ui_text_init("Triassic Pools: Max 3x3 size with bold reeds,",
                            16, 0xffffffff),
            rr_ui_text_init("river stones & blossoming water lilies",
                            16, 0xffffffff),
            rr_ui_text_init("Triassic Ecology: +30% Cactus mob spawn",
                            16, 0xffffffff),
            rr_ui_text_init("rate in vicinity of water pools",
                            16, 0xffffffff),
            rr_ui_text_init("Triassic Ground: Natural clean sandstone terrain",
                            16, 0xffffffff),
            rr_ui_text_init("with zero repetitive clutter or seams",
                            16, 0xffffffff),
            rr_ui_text_init("Oasis Effect: Heals +5% max HP/s,",
                            16, 0xffffffff),
            rr_ui_text_init("slows movement speed by 30%",
                            16, 0xffffffff),
            rr_ui_text_init("Triassic Wall Strata: Enriched with red rock",
                            16, 0xffffffff),
            rr_ui_text_init("veins, bedrock nodules & iron bands",
                            16, 0xffffffff),
            rr_ui_text_init("Desert Checkpoints: 16 clean progression",
                            16, 0xffffffff),
            rr_ui_text_init("checkpoints across all zones",
                            16, 0xffffffff),
            rr_ui_text_init("Minimap Layering: Center expanded mode",
                            16, 0xffffffff),
            rr_ui_text_init("now renders above player loadout",
                            16, 0xffffffff),
            rr_ui_text_init("Minimap: 3 modes (Local, Overview, Center)",
                            16, 0xffffffff),
            rr_ui_text_init("with smooth animation & 10% alpha",
                            16, 0xffffffff),
            rr_ui_text_init("Minimap: Press [J] to toggle zone",
                            16, 0xffffffff),
            rr_ui_text_init("rarity colors on minimap paths",
                            16, 0xffffffff),
            changelog_divider_init(),
            rr_ui_text_init("03/10/2026", 24,
                            0xffffffff),
            rr_ui_static_space_init(10),
            rr_ui_text_init("Chat keeps last 100 "
                            "messages (oldest removed "
                            "first)",
                            16, 0xffffffff),
            rr_ui_text_init("Drops stack: same petal "
                            "becomes xN, magnet "
                            "vacuums everything in "
                            "range",
                            16, 0xffffffff),
            rr_ui_text_init("Craft Supernova: flat "
                            "50%, 1 per type per "
                            "account",
                            16, 0xffffffff),
            rr_ui_text_init("New UI colors + borders, "
                            "changelog button, more "
                            "account info",
                            16, 0xffffffff),
            changelog_divider_init(),
            rr_ui_text_init("29/09/2026", 24,
                            0xffffffff),
            rr_ui_static_space_init(10),
            rr_ui_text_init("New zones g/G/s/S with "
                            "Celestial and Supernova "
                            "drops",
                            16, 0xffffffff),
            rr_ui_text_init("Celestial/Supernova mobs "
                            "drop double quantity",
                            16, 0xffffffff),
            rr_ui_text_init("Supernova mobs can drop "
                            "Celestial petals",
                            16, 0xffffffff),
            changelog_divider_init(),
            rr_ui_text_init("20/09/2026", 24,
                            0xffffffff),
            rr_ui_static_space_init(10),
            rr_ui_text_init("Kill XP by rarity, "
                            "Sandstorm buffed to "
                            "1.5x Beetle",
                            16, 0xffffffff),
            rr_ui_text_init("Mob Gallery shows kill "
                            "XP, inventory/grid panels "
                            "run at 60 FPS",
                            16, 0xffffffff),
            NULL),
        -1);

    struct rr_ui_element *scroll = rr_ui_scroll_container_init(inner, 320);
    scroll->resizeable = 0;
    scroll->abs_width = scroll->width = 560;
    scroll->abs_height = scroll->height = 320;

    struct rr_ui_element *main_v = rr_ui_v_container_init(
        rr_ui_container_init(), 12, 10,
        rr_ui_text_init("Changelog", 36, 0xffffffff),
        scroll,
        NULL);

    struct rr_ui_element *this = rr_ui_pad(
        rr_ui_set_fill_stroke(
            rr_ui_v_pad(
                rr_ui_set_justify(main_v, -1, -1),
                80),
            0xf0123524, 0xff237042),
        10);
    this->stroke_width = 3;
    this->animate = changelog_container_animate;
    this->should_show = changelog_container_should_show;
    return this;
}
