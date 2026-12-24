/*
 * view.h: how much of the game the window shows.
 *
 * The game places everything on a screen of 256 by 224 dots, as its tables and
 * scripts have it. That screen stands in the middle of the picture. A window
 * that is wider than 4:3 has room for more columns beside it, as many on the
 * left as on the right; the dots keep their shape and their size. Columns keep
 * the game's own numbers: the middle's are 0 to 255, those on the left are
 * below 0, those on the right go on from 256.
 *
 * A window narrower than 4:3 has room for more rows instead, as many above the
 * screen as below it. Rows count the same way: the middle's are 0 to 223. No
 * window has room for both.
 *
 * The narrowest picture is 8:7, with 19 rows more above and below. In a window
 * narrower than that it stands in the middle, with black above and below it. The
 * game is not made to be held upright: phones and tablets show it on their side.
 *
 * The window may change its shape between any two updates, and the next picture
 * has the new one. So nobody keeps what they have worked out from the view for
 * longer than a frame.
 */
#ifndef FF6_VIEW_H
#define FF6_VIEW_H

#include "system/types.h"

/* Places are counted in 16 bits: that is a window 86 times as wide as it is high. */
enum { MARGIN_MOST = 0x2000 };

typedef struct View {
    s16 margin;                         /* columns on each side of the middle, as many as the window has room for */
    s16 margin_rows;                    /* rows above the middle, and as many below it */
    float shape;                        /* the picture's, width over height; 0: as its dots are */
    s32 top, high;                      /* where the picture is in the window, in pixels; it is as wide as that */
} View;
extern View view;

int view_rows_of(float pixels);          /* how many of the picture's rows so many of the window's pixels take, rounded up */
bool view_follow_window(void);          /* at the start of each update; true: it is another view than before */

#endif
