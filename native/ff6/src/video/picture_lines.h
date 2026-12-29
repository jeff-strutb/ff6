/* picture_lines.h: what changes from line to line, as picture.c keeps it for picture_draw.c. The game has picture.h. */
#ifndef FF6_PICTURE_LINES_H
#define FF6_PICTURE_LINES_H

#include "video/picture.h"

/* every field a program of the game changes by line but the palette's, which has a place for each colour */
enum { LINE_FIELDS = NSHVC_LINE_PALETTE + 256 };

/* The rows that every field has room for. A field's values are kept from the first of them on; the screen's line 0
   comes MARGIN_ROWS_MOST later. */
enum { LINES_KEPT = LINES_LAST - LINES_FIRST + 1 };

extern s32 *line_values[LINE_FIELDS];
extern bool line_on[LINE_FIELDS];
extern s32 *beside_values[LINE_FIELDS];
extern bool beside_on[LINE_FIELDS];     /* only of a field whose line_on is set */
extern bool tall_on[LINE_FIELDS];       /* the rows above and below the screen have values of their own; the same */

/* the lines from the first up to the end whose shade is drawn smooth; none when equal */
extern s16 smooth_first, smooth_end;

s32 line_present_value(nshvc_line_field field);         /* the picture's own, that lines stand in place of */

/* What a field is on every line of the picture as it is drawn, in the screen's middle and beside it: LINES_KEPT of each */
void picture_lines_seen(nshvc_line_field field, s32 *middle, s32 *sides);

#endif
