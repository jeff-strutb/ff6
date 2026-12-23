/*
 * btlgfx_anim_screen_tables.h: the lines each layer's scroll is taken from,
 * waves of coloured light, angles and distances, sines, and the colours of
 * animations and of the enemies' pictures. Made by
 * tools/convert/btlgfx_anim_screen.py.
 */
#ifndef FF6_BTLGFX_ANIM_SCREEN_TABLES_H
#define FF6_BTLGFX_ANIM_SCREEN_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- scrolls by line ---- */

/* For each row of the screen the line of the layer's own table that it takes: several patterns repeat a few of the
   first lines. The windows' rows, from BATTLE_PICTURE_LINES on, always take their own. scroll_choice has a pattern a
   layer. */
enum {
    SCROLL_1_ALL_LINES, SCROLL_2_ALL_LINES, SCROLL_3_ALL_LINES,         /* each row its own */
    SCROLL_1_ONE_LINE,                  /* the first line for all: the usual one of layer 1 */
    SCROLL_2_32_LINES,                  /* the first 32 over and over: the background's usual one */
    SCROLL_3_ONE_LINE,                  /* the usual one of layer 3 */
    SCROLL_1_32_LINES, SCROLL_3_32_LINES, SCROLL_1_64_LINES,
    SCROLL_1_IN_BLOCKS,                 /* the first 19, each for eight rows */
    SCROLL_2_LOWER_PART_A,              /* the background's upper rows as usual, those from 87 on by the lines from 64
                                           on, so that they can scroll apart (backgrounds 0x0F and 0x2C) */
    SCROLL_2_LOWER_PART_B,              /* the same from row 80 on (0x2E) */
    SCROLL_PATTERNS
};
extern const u8 (*scroll_patterns)[SCREEN_LINES];       /* SCROLL_PATTERNS */

/* For how many rows each line of a bent picture is held: few at the edges, five in the middle. */
enum { BEND_STEPS = 54 };
extern const u8 *bend_line_counts;

/* ---- light laid over the lines ---- */

enum { LIGHT_WAVE_LINES = 32, LIGHT_COLOURS = 8 };
extern const u8 *colour_wave_strengths;         /* LIGHT_WAVE_LINES: one wave, 0 to 15 and back */
typedef struct LightParts { bool red, green, blue; } LightParts;
_Static_assert(sizeof(LightParts) == 3, "LightParts");
extern const LightParts (*colour_wave_colours)[LIGHT_COLOURS];  /* [0 many colours, 1 two by turns]: one a wave */

/* ---- angles and distances ---- */

enum { MEASURE_STEPS = 32 };            /* of eight dots */
extern const u8 (*line_angles)[MEASURE_STEPS];          /* [down][across]: within a quarter turn, 256 to the circle */
extern const u16 (*line_distances)[MEASURE_STEPS];      /* [down][across]: in dots */
extern const s16 *sine_words;           /* 256 to a turn, 32767 the largest */

/* ---- colours ---- */

enum { RANDOM_PALETTES = 8 };
extern const u8 *random_anim_palettes;  /* RANDOM_PALETTES: sets of animation_colours, one is picked by chance */
extern const u8 *random_palette_numbers;        /* the same for the command that picks one every eighth frame */

enum { ANIMATION_COLOUR_SETS = 256, ENEMY_COLOUR_SETS = 845, COLOURS_A_SET = 8 };
extern const u16 (*animation_colours)[COLOURS_A_SET];           /* ANIMATION_COLOUR_SETS */
extern const u16 (*enemy_palette_colours)[COLOURS_A_SET];       /* ENEMY_COLOUR_SETS: two in a row to a picture */

enum { RUNNING_PALETTES = 5 };
extern const u16 (*running_enemy_palettes)[16];         /* RUNNING_PALETTES: the same colours, moved on each time */

#endif
