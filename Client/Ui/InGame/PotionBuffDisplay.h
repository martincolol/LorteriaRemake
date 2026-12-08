#ifndef RR_UI_POTION_BUFF_DISPLAY_H
#define RR_UI_POTION_BUFF_DISPLAY_H

#include <Client/Ui/Ui.h>

struct rr_game;

struct rr_ui_element *rr_ui_potion_buff_display_init(void);
struct rr_ui_element *rr_ui_potion_confirm_modal_init(struct rr_game *game);

#endif // RR_UI_POTION_BUFF_DISPLAY_H
