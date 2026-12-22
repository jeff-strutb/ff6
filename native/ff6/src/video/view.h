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
 * A window narrower than 4:3 shows the picture of a 4:3 one, with black above and below.
 */
#ifndef FF6_VIEW_H
#define FF6_VIEW_H

#include "system/types.h"

typedef struct View {
    s16 margin;                         /* columns on each side of the middle, as many as the window has room for */
    float shape;                        /* the picture's, width over height; 0: as its dots are */
} View;
extern View view;

void view_follow_window(void);          /* at the start of each update */

#endif
