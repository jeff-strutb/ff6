/*
 * touch.h: the controls on a touch screen, which are player 1's. They lie over the picture, inside what the screen's
 * corners and cameras leave free, and which there are goes by what the game is doing (input/touch_game.h). When the
 * screen takes another size they are at once where that has them, and what a finger held meanwhile does not count until
 * it is lifted:
 *
 *   on foot       a stick for the left thumb, and at the right a button for each thing that can be done just then;
 *                 over somebody to speak to a bubble, and over a shut chest a hand, which are buttons too
 *   a dialogue    an arrow under the right thumb while the text waits to be read, which goes on; so does a touch
 *                 anywhere else, and an answer is chosen by touching it
 *   a scene       none, and a touch is the A button too
 *   a menu        what is on the picture is touched itself (menu/menu_touch.c); at the left Back and at the right what
 *                 else there is just then, as Done, or more and less of a number
 *   a battle      the same (btlgfx/battle_touch.c): a command, what a list has, and whoever is aimed at are touched
 *                 themselves; beside the windows, or above them where there is no room, are Run, Row, Def. and what
 *                 else there is just then, and the arrow of a dialogue when a message waits
 *   a ride        the stick, and buttons for what the airship or the chocobo can do there
 *   left or right the half of the picture that is touched
 *
 * None of them is a button of a pad, and none is called by one's letter. Each shows what it does in the game's own
 * pictures (touch_art.h), with a word under it only where the picture alone might leave a doubt.
 *
 * The stick begins wherever the thumb comes down on its side, and comes along when the thumb goes further than it
 * reaches. The party goes four ways, so it points one of four, and changes only when another is clearly meant. On a
 * ride it points two at once, to turn and to climb.
 *
 * A button on foot is kept in mind for a moment after a tap, as the party answers only when it stands square on a
 * tile; for the menu, the saved games, the airship and another party it stops there meanwhile. Dash works for as long
 * as it is held, and like the stick it stays held through a door or a scene.
 *
 * On a phone or a tablet they are there from the start, elsewhere from the first touch; a key or a controller's button
 * puts them away until the next one. What a finger holds as the pause screen closes does not count until it is lifted.
 *
 * What the controls do they do whatever the player's own button layout is: input/pads.h keeps them apart.
 */
#ifndef FF6_TOUCH_H
#define FF6_TOUCH_H

#include "input/controls.h"
#include "input/touch_game.h"
#include "nshvc/nshvc.h"
#include "system/types.h"

/* A place on the screen, in pixels from its upper left corner. */
typedef struct TouchPlace { int x, y, wide, high; } TouchPlace;

/* ---- the stick and the buttons ---- */

/* Sizes in dots: the stick, the ball on it that goes with the thumb, and the prompts, which have no window. */
enum { TOUCH_STICK = 88, TOUCH_KNOB = 40, TOUCH_PROMPT = 24 };
/* A button's window, and whether its word stands under it. */
typedef struct TouchShape { u8 wide, high; bool captioned; } TouchShape;
TouchShape touch_spot_shape(TouchSpot spot);
/* The room it takes with its word, which reaches a little below the window and may be wider. */
int touch_spot_wide(TouchSpot spot);
int touch_spot_high(TouchSpot spot);

typedef struct TouchStick {
    bool there;
    bool held;
    u16 ways;                           /* where it points: a bit for each Action */
    float x, y;                         /* its middle */
    float knob_x, knob_y;               /* and that of the ball */
} TouchStick;

/* What a button says; NULL: its picture is enough. */
const char *touch_spot_word(TouchSpot spot);
unsigned touch_word_letters(TouchSpot spot);

/* Where they are now, and gives back how many pixels a dot of theirs has; 0: there is no room for any. A button that is
   not there has no width. In a scene only the pause's is. */
int touch_spot_places(TouchPlace places[TOUCH_SPOTS], TouchStick *stick);
bool touch_spot_held(TouchSpot spot);
/* How many of the picture's rows, from its top, lie beside the pause's button or higher. They are the same whether the
   controls are shown or not. */
int touch_rows_to_pause_end(void);
int touch_rows_over_windows(void);      /* and how many a battle's buttons take above its windows */
/* The last tap on a button of a battle, which looks itself what each does: another number for each. */
typedef struct TouchTap { u8 number; TouchSpot spot; } TouchTap;
TouchTap touch_tap(void);

/* ---- all of them ---- */

TouchLayout touch_layout(void);
const TouchGame *touch_doing(void);      /* what the controls go by now */

void touch_read(const nshvc_input *input);              /* once an update */
void touch_let_go(void);
u16 touch_held(void);                                   /* a bit for each Action */
bool touch_wants_saves(void);                           /* SPOT_SAVE, which no button of the pad does */
bool touch_shows(void);
void touch_put_away(void);                              /* another device is used */
/* Whether a finger has just come down, and where: a tap on the pause screen. */
bool touch_tapped(float *x, float *y);
/* The finger that is on the picture of a menu or a battle, or was last, on the game's dots; of two the later one. */
typedef struct TouchPoint {
    u8 number;                          /* another one for each finger that comes down */
    bool held;
    bool given_up;                      /* what it was on is gone: it was not lifted there */
    s16 column, line;                   /* where it is, or was lifted */
    s16 moved;                          /* lines further down than where it came down */
} TouchPoint;
TouchPoint touch_point(void);

/* Whether one has just come down on the picture itself in a dialogue or a scene, and on which of the game's dots. */
bool touch_tapped_picture(int *column, int *line);

void touch_draw(bool show);                             /* over the picture (touch_draw.c) */

#endif
