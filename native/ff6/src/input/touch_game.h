/*
 * touch_game.h: what the game is doing, as far as the controls on a touch screen go by it (input/touch.h): which of
 * them there are, and what they can do now. Each area answers for itself (FieldTouchGame, WorldTouchGame,
 * RideTouchGame, MenuTouchGame, BattleTouchGame).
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
    TOUCH_BATTLE,                       /* a battle: the commands, the lists and whoever is aimed at are touched
                                           themselves, and beside the windows are buttons as in a menu */
    TOUCH_RIDE,                         /* the airship or a chocobo: the stick steers, and may point two ways at once */
    TOUCH_SIDES                         /* left or right is asked for: the half of the picture that is touched */
} TouchLayout;

/* The buttons, each there only while it does something. The prompts are on the picture itself. */
typedef enum TouchSpot {
    SPOT_HAND,                          /* talk, look, open */
    SPOT_BOARD,                         /* the airship */
    SPOT_MENU,
    SPOT_SAVE,                          /* the saved games at once, on a save point */
    SPOT_PARTY,                         /* the next party */
    SPOT_DASH,                          /* held: the party goes twice as fast, on a map but not on the world */
    SPOT_MAP,                           /* brings the small map back; a touch on the map itself puts it away */
    SPOT_PAUSE,
    SPOT_TALK,                          /* the two prompts: beside a person, or a chest that is shut */
    SPOT_OPEN,
    SPOT_NEXT,                          /* a text waits to be read: on to the next one. An arrow; a dialogue, a battle's
                                           message and a menu's notice have it */
    SPOT_BACK,                          /* from here on the menus' */
    SPOT_DONE,
    SPOT_ERASE,
    SPOT_TYPE,                          /* the system's keyboard, for a name; and away with it */
    SPOT_ALL,                           /* all members in place of one, and one again */
    SPOT_ONE,
    SPOT_COSTS,                         /* what the spells cost, or how far they are learnt */
    SPOT_LESS,
    SPOT_MORE,
    SPOT_LESS_TEN,
    SPOT_MORE_TEN,
    SPOT_RUN,                           /* from here on a battle's, which has some of the menus' too */
    SPOT_ROW,
    SPOT_DEFEND,
    SPOT_ESPER,                         /* the esper above the spells, and the two hands above the items */
    SPOT_HANDS,
    SPOT_STRIKE,                        /* the sword technique the bar has reached */
    SPOT_STOP,                          /* the next reel, or the hand that goes round */
    SPOT_FLY,                           /* and the rides' */
    SPOT_SLIDE,
    SPOT_LAND,
    SPOT_DECK,
    SPOT_RIDE,
    SPOT_GET_OFF,
    TOUCH_SPOTS
} TouchSpot;
#define SPOT_BIT(spot) ((u64)1 << (spot))

/* The small map of the world, in the game's columns and lines. */
typedef struct TouchMap { bool shown; s16 x, y, side; } TouchMap;

/* Where a prompt is, in the game's columns and lines: its middle, and the line it stands on or hangs from. */
typedef struct TouchPrompt { s16 x, y; bool hangs; } TouchPrompt;

/* Somebody as he is to be seen on a button: in the maps' pictures (object_picture_sets, object_colour_sets, poses). */
typedef struct TouchFigure { bool there; u8 pictures, colours, pose; } TouchFigure;

typedef struct TouchGame {
    TouchLayout layout;
    bool may_pass;                      /* it may be over in a few frames: the controls do not change for that */
    bool new_presses_only;              /* the menu and the airship ask for a button that has just gone down */
    bool choice;                        /* TOUCH_TALK: answers are there to choose from */
    bool done_confirms;                 /* TOUCH_MENU: SPOT_DONE is ACTION_CONFIRM, not the Start button */
    u64 spots;                          /* a bit for each TouchSpot there is a use for; the pause's is not asked */
    u8 party;                           /* the one that is moved, where they can be changed */
    TouchMap map;
    TouchPrompt prompt;                 /* of SPOT_TALK or SPOT_OPEN, of which one at most can be used */
    TouchFigure leader;                 /* who leads the party; in a battle whose menu is open */
    TouchFigure next_leader;            /* with SPOT_PARTY: who leads the party it changes to */
    TouchFigure faced;                  /* with SPOT_TALK: who can be spoken to */
    u8 world;                           /* on the world: which */
    bool reels;                         /* SPOT_STOP is for the reels */
} TouchGame;

_Static_assert(TOUCH_SPOTS <= 64, "a bit for each");

TouchGame touch_game(void);

#endif
