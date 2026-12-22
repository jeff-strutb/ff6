/*
 * touch.h: the controls on a touch screen, which are player 1's: a cross at the lower left, the four buttons at the
 * lower right with the pad's own letters, and above them L, R, Pause and Start. They lie over the picture, inside what
 * the screen's corners and cameras leave free, in both ways to hold it.
 *
 * On a phone or a tablet they are there from the start, elsewhere from the first touch; a key or a controller's button
 * puts them away until the next one. What a finger holds as the pause screen closes does not count until it is lifted.
 */
#ifndef FF6_TOUCH_H
#define FF6_TOUCH_H

#include "input/controls.h"
#include "nshvc/nshvc.h"
#include "system/types.h"

/* Every control is a window of the game's, in dots of its own size. */
typedef struct TouchButton {
    Action action;
    int x, y;                           /* its upper left corner, from the screen's, in pixels */
    int wide, high;
} TouchButton;
enum { TOUCH_BUTTONS = ACTIONS };       /* in the order of Action */

/* Where they are now, and gives back how many pixels a dot of theirs has; 0: there is no room for any. */
int touch_places(TouchButton places[TOUCH_BUTTONS]);

void touch_read(const nshvc_input *input);              /* once an update */
void touch_let_go(void);
u16 touch_held(void);                                   /* a bit for each Action */
bool touch_shows(void);
void touch_put_away(void);                              /* another device is used */
/* Whether a finger has just come down, and where: a tap on the pause screen. */
bool touch_tapped(float *x, float *y);

void touch_draw(bool show);                             /* over the picture (touch_draw.c) */

#endif
