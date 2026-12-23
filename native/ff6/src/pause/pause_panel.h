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
    ITEM_SAVE, ITEM_LOAD,               /* the quick save (system/quick_save.h) */
    ITEM_WINDOW,                        /* full screen, or a window */
    ITEM_LANGUAGE,                      /* English or Japanese */
    ITEM_TITLE, ITEM_QUIT,
    ITEM_PLAYER_1, ITEM_PLAYER_2,       /* whose controls are shown */
    ITEM_YES, ITEM_NO,                  /* the answers on the quick save's page */
    ITEMS, ITEM_NONE = ITEMS
} PauseItem;

/* The pages. The first has the controls where there are any to change (controls_can_change), and is short without them.
   The others show the quick save as the game's menu shows a saved game that it asks about. */
typedef enum PausePage {
    PAGE_CONTROLS,
    PAGE_SAVE,                          /* asks whether it may be written over */
    PAGE_LOAD,                          /* asks whether it is to be loaded */
    PAGE_SAVED                          /* it was just made */
} PausePage;

/* What the first page says in place of the players or its heading, until something else is done. */
typedef enum PauseWord {
    SAYS_NOTHING, SAYS_NO_QUICK_SAVE,
    SAYS_OTHER_VERSION,                 /* another build made the quick save, where only that one can go on */
    SAYS_NOT_WRITTEN, SAYS_NOT_LOADED
} PauseWord;

/* What the screen shows. */
typedef struct PauseShows {
    PausePage page;
    PauseWord says;
    unsigned player;                    /* whose controls */
    PauseItem chosen;
    bool asks_for_key;                  /* the chosen row waits for its new key or button */
    PauseItem asks_again;               /* ITEM_TITLE or ITEM_QUIT was chosen once, and does it when chosen again */
} PauseShows;

bool panel_offers(PausePage page, PauseItem item);
/* The items stand in lines, some of them empty. Gives back how many a line has, from left to right. */
enum { PANEL_LINES = 1 + ACTIONS + 5, PANEL_LINE_ITEMS = 2 };
unsigned panel_line(PausePage page, unsigned line, PauseItem items[PANEL_LINE_ITEMS]);
int panel_left(PauseItem item);                         /* how far right an item begins, in dots */
PauseItem panel_item_at(PausePage page, float x, float y);      /* at a place in the window; ITEM_NONE */

void panel_show(const PauseShows *shows);
void panel_hide(void);

#endif
