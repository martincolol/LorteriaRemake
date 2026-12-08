#ifndef RR_CLIENT_UI_TITLESCREEN_EVENTMODAL_H
#define RR_CLIENT_UI_TITLESCREEN_EVENTMODAL_H

#include <Client/Ui/Ui.h>

struct rr_game;

struct rr_ui_element *rr_ui_event_button_init(void);
struct rr_ui_element *rr_ui_event_modal_init(struct rr_game *game);

#endif
