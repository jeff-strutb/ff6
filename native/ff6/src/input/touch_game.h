/*
 * touch_game.h: what the game is doing, as far as the controls on a touch screen go by it (input/touch.h): which of
 * them there are, and what they can do now. Each area answers for itself (FieldTouchGame, WorldTouchGame,
 * MenuTouchGame).
 */
#ifndef FF6_TOUCH_GAME_H
#define FF6_TOUCH_GAME_H

#include "system/types.h"

typedef enum TouchLayout {
    TOUCH_WATCH,                        /* a scene goes on by itself: a touch anywhere is ACTION_CONFIRM */
    TOUCH_TALK,                         /* a dialogue: so it is here, and an answer is chosen by touching it */
    TOUCH_WALK,                         /* on foot: the stick, and a button for each thing that can be done */
    TOUCH_MENU,                         /* a menu: what is on the picture is touched itself, and beside it are buttons
                                           for what the picture has no place for */
    TOUCH_PAD                           /* all else: the cross and the pad's buttons */
} TouchLayout;

/* The buttons on foot and in the menus, each there only while it does something. The prompts are on the picture
   itself. */
typedef enum TouchSpot {
    SPOT_HAND,                          /* talk, look, open; in a menu: choose what the hand is at */
    SPOT_BOARD,                         /* the airship */
    SPOT_MENU,
    SPOT_SAVE,                          /* the saved games at once, on a save point */
    SPOT_PARTY,                         /* the next party */
    SPOT_MAP,                           /* brings the small map back; a touch on the map itself puts it away */
    SPOT_PAUSE,
    SPOT_TALK,                          /* the two prompts: beside a person, or a chest that is shut */
    SPOT_OPEN,
    SPOT_BACK,                          /* from here on the menus' */
    SPOT_DONE,
    SPOT_ERASE,
    SPOT_ALL,                           /* all members in place of one, and one again */
    SPOT_ONE,
    SPOT_COSTS,                         /* what the spells cost, or how far they are learnt */
    SPOT_LESS,
    SPOT_MORE,
    SPOT_LESS_TEN,
    SPOT_MORE_TEN,
    TOUCH_SPOTS
} TouchSpot;

/* The small map of the world, in the game's columns and lines. */
typedef struct TouchMap { bool shown; s16 x, y, side; } TouchMap;

/* Where a prompt is, in the game's columns and lines: its middle, and the line it stands on or hangs from. */
typedef struct TouchPrompt { s16 x, y; bool hangs; } TouchPrompt;

typedef struct TouchGame {
    TouchLayout layout;
    bool may_pass;                      /* it may be over in a few frames: the controls do not change for that */
    bool new_presses_only;              /* the menu and the airship ask for a button that has just gone down */
    bool choice;                        /* TOUCH_TALK: answers are there to choose from */
    bool done_confirms;                 /* TOUCH_MENU: SPOT_DONE is ACTION_CONFIRM, not the Start button */
    u32 spots;                          /* TOUCH_WALK, TOUCH_MENU: a bit for each TouchSpot there is a use for; the
                                           pause's is not asked */
    u8 party;                           /* the one that is moved, where they can be changed */
    TouchMap map;
    TouchPrompt prompt;                 /* of SPOT_TALK or SPOT_OPEN, of which one at most can be used */
} TouchGame;

TouchGame touch_game(void);

#endif
