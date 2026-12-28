/* Fault memory board: the six groups of units as tiles, full screen (LVGL of the CFW app host). */
#ifndef BD_BOARD_H
#define BD_BOARD_H
#include "app.h"
#include <cicfw/app.h>
enum { BD_BOARD_NONE, BD_BOARD_LIST };            /* bd_board_key: stay, or show the BMW list */
int bd_board_open(BdApp *a, int width, int height); /* 0 = drawn */
void bd_board_update(BdApp *a);                      /* cheap: repaints only what changed */
int bd_board_key(BdApp *a, unsigned key, unsigned pressed);
void bd_board_language(BdApp *a, int shown);         /* texts again in the language now chosen */
#endif
