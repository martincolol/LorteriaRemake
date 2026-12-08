#pragma once

#include <stdint.h>
#include <Shared/SimulationCommon.h>
#include <Shared/Entity.h>
#include <Client/Ui/Ui.h>

#define RR_MAX_SAVED_LOADOUTS 20

struct rr_game;

struct rr_saved_loadout_entry
{
    uint8_t is_saved;
    struct rr_id_rarity_pair slots[RR_MAX_SLOT_COUNT * 2]; // 0..11 primary, 12..23 secondary
};

struct rr_saved_loadout_data
{
    uint8_t loaded;
    struct rr_saved_loadout_entry entries[RR_MAX_SAVED_LOADOUTS];
    float scroll_y;
    float scroll_target;
    uint8_t is_dragging_scrollbar;
    float drag_start_mouse_y;
    float drag_start_scroll_y;
};

void rr_saved_loadouts_init(struct rr_game *game);
void rr_saved_loadouts_save_storage(void);
void rr_saved_loadouts_load_storage(void);

void rr_saved_loadouts_apply(struct rr_game *game, uint8_t preset_index);
void rr_saved_loadouts_save(struct rr_game *game, uint8_t preset_index);
void rr_saved_loadouts_clear(struct rr_game *game, uint8_t preset_index);

struct rr_ui_element *rr_ui_saved_loadouts_toggle_button_init(void);
struct rr_ui_element *rr_ui_saved_loadouts_panel_init(void);
