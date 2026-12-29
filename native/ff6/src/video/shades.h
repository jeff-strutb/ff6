/* Shades between the steps of a gradient: what the original has in whole steps, line by line, is drawn smooth, at the
   window's own resolution. Only the drawing has them; the game's lines, tiles and colours stay in steps. */
#ifndef FF6_SHADES_H
#define FF6_SHADES_H

#include "nshvc/nshvc.h"
#include "system/types.h"

#include <stdbool.h>

enum { SHADE_PARTS = 3, SHADE_PART = 31 };      /* red, green and blue, and the most of each */

/* One part of a colour down `count` lines, which goes by whole steps, made smooth: `parts` values a line, each for the
   middle of its share of the line. */
void shade_between(const u8 *steps, int count, int parts, bool to_nothing, float *shade);

enum { SHADE_LINES_MOST = 256 };

/* The same for whole colours of 15 bits, SHADE_LINES_MOST lines at most. The shades of each part come one after the
   other, `parts` a line. */
void shades_between(const u16 *lines, int count, int parts, bool to_nothing, float *shades[SHADE_PARTS]);
u32 shade_colour(float red, float green, float blue);           /* 0xRRGGBB */

/* The layer's gradients drawn smooth, by a list in the layer's place on the lines that show them. */
void layer_shades_draw(unsigned number, nshvc_layer *to);

u32 haze_sprites_most(void);            /* how many sprites the haze is made of at most: 0 when there is none */
u32 haze_draw(nshvc_sprite *to);        /* gives how many it is; they come behind the game's own */

#endif
