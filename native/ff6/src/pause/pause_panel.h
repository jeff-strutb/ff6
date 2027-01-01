/*
 * pause_panel.h: the pause screen's items, where each of them is, and showing them over the picture. What is chosen and
 * what choosing does is pause.c's.
 */
#ifndef FF6_PAUSE_PANEL_H
#define FF6_PAUSE_PANEL_H

#include "input/controls.h"
#include "system/types.h"

/* The first ACTIONS items are the rows of what a player can do, by Action. The usual ones stand below them, and whose
   they are above. The others are in the list's order. */
typedef enum PauseItem {
    ITEM_DEFAULTS = ACTIONS,            /* the usual controls */
    ITEM_PLAYER,                        /* whose controls are shown */
    ITEM_RESUME,
    ITEM_SAVE, ITEM_LOAD,               /* the quick save (system/quick_save.h) */
    ITEM_GUIDE,                         /* the guide to the game (pause_guide.h); not on the title */
    ITEM_WINDOW,                        /* full screen, or a window */
    ITEM_LANGUAGE,                      /* English or Japanese */
    ITEM_FILTER,                        /* the picture as on a cathode ray tube, or off */
    ITEM_MOVIES,                        /* whether the movies play, and how they are drawn (movie/movie.h) */
    ITEM_FILES,                         /* files that the game has not been given (data/own_files.h) */
    ITEM_TITLE, ITEM_QUIT,
    ITEM_YES, ITEM_NO,                  /* the answers on the quick save's page */
    ITEMS, ITEM_NONE = ITEMS
} PauseItem;

/* The pages. The first has the controls where there are any to change (controls_can_change), and is one short list
   without them. The guide has a choice and places of its own (pause_guide.h). The others show the quick save as the
   game's menu shows a saved game that it asks about. */
typedef enum PausePage {
    PAGE_CONTROLS,
    PAGE_GUIDE,
    PAGE_SAVE,                          /* asks whether it may be written over */
    PAGE_LOAD,                          /* asks whether it is to be loaded */
    PAGE_SAVED                          /* it was just made */
} PausePage;

/* What the line at the foot says in place of what the chosen item is, until something else is done. */
typedef enum PauseWord {
    SAYS_NOTHING, SAYS_NO_QUICK_SAVE,
    SAYS_OTHER_VERSION,                 /* another build made the quick save, where only that one can go on */
    SAYS_NOT_WRITTEN, SAYS_NOT_LOADED,
    SAYS_NEXT_START                     /* the files are asked for then */
} PauseWord;

/* What the screen shows. */
typedef struct PauseShows {
    PausePage page;
    PauseWord says;
    unsigned player;                    /* whose controls */
    PauseItem chosen;
    bool asks_for_key;                  /* the chosen row waits for its new key or button */
    PauseItem asks_again;               /* ITEM_TITLE or ITEM_QUIT was chosen once, and does it when chosen again */
    u8 too_slow;                        /* updates that Beam Scan still stands there, with a window that says what it needs */
} PauseShows;

bool panel_offers(PausePage page, PauseItem item);
/* Where the hand goes from an item in one of the PAUSE_ directions: up and down go round their list, left and right go
   over to the other list, to what is nearest there. */
PauseItem panel_next(PausePage page, PauseItem from, u8 way);
PauseItem panel_item_at(PausePage page, float x, float y);      /* at a place in the window; ITEM_NONE */
/* Which of the screen's 256 by 224 dots is at a place in the window; false: the window has no size. It may lie beside
   the screen. */
bool panel_dot_at(float x, float y, int *across, int *down);

void panel_show(const PauseShows *shows);
void panel_hide(void);

#endif
