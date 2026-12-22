/*
 * pause_panel.h: the pause screen's items, where each of them is, and showing them over the picture. What is chosen and
 * what choosing does is pause.c's.
 */
#ifndef FF6_PAUSE_PANEL_H
#define FF6_PAUSE_PANEL_H

#include "input/controls.h"
#include "system/types.h"

/* The first ACTIONS items are the rows of what a player can do, by Action. */
typedef enum PauseItem {
    ITEM_RESUME = ACTIONS, ITEM_DEFAULTS,
    ITEM_WINDOW,                        /* full screen, or a window */
    ITEM_TITLE, ITEM_QUIT,
    ITEM_PLAYER_1, ITEM_PLAYER_2,       /* whose controls are shown */
    ITEMS, ITEM_NONE = ITEMS
} PauseItem;

/* What the screen shows. */
typedef struct PauseShows {
    unsigned player;                    /* whose controls */
    PauseItem chosen;
    bool asks_for_key;                  /* the chosen row waits for its new key or button */
    PauseItem asks_again;               /* ITEM_TITLE or ITEM_QUIT was chosen once, and does it when chosen again */
} PauseShows;

bool panel_offers(PauseItem item);
/* The items stand in lines, some of them empty. Gives back how many a line has, from left to right. */
enum { PANEL_LINES = 1 + ACTIONS + 3, PANEL_LINE_ITEMS = 2 };
unsigned panel_line(unsigned line, PauseItem items[PANEL_LINE_ITEMS]);
int panel_left(PauseItem item);                         /* how far right an item begins, in dots */
PauseItem panel_item_at(float x, float y);              /* at a place in the window; ITEM_NONE */

void panel_show(const PauseShows *shows);
void panel_hide(void);

#endif
