/* menu_parts.h: how the menus' pictures, texts and tables for the hand are taken from the cartridge; the ending has
 * pictures of the same kind. `stacked`: the screen has the layer's map 32 wide and 64 high (the game's menu.h, "what is
 * in the picture"). */
#ifndef CONVERT_MENU_PARTS_H
#define CONVERT_MENU_PARTS_H

#include "parts.h"

/* In place of a frame's length: they end a list. */
enum { FRAME_HOLD = 0xFE, FRAME_AGAIN = 0xFF };

/* A section's name with more behind it. */
const char *name_with(const char *name, const char *more);

/* The place that a table of 16-bit pointers into the bank it lies in names. */
uint32_t pointer(uint32_t table, uint32_t number);

/* ---- sprites' pictures (MenuPictures): lists of frames, each a picture in the list's own bank and its length ---- */

typedef struct Pictures {
    Bytes lists, frames, pictures, pieces;
    Found numbers;
} Pictures;

void add_pictures(Pictures *pictures, uint32_t list);
void add_pictures_named(Pictures *pictures, uint32_t table, uint32_t count);    /* by a table of pointers */
/* A list of one frame whose picture is in the cartridge's form: a count and four bytes a piece. */
void add_picture(Pictures *pictures, const uint8_t *picture, int length);
uint32_t picture_list_count(const Pictures *pictures);
void pack_pictures(const char *name, const Pictures *pictures);

/* ---- texts with their places (MenuTexts) ---- */

enum { TALL = 1, STACKED = 2 };         /* tall: two tiles a letter in the Japanese version */

typedef struct Texts {
    Bytes rows, letters;
} Texts;

void add_text(Texts *texts, uint32_t place, int how);
void add_texts(Texts *texts, uint32_t table, uint32_t count, int how);          /* by a table of pointers */
void pack_texts(const char *name, const Texts *texts);

/* ---- places, windows, the hand, lines ---- */

void put_map_place(Bytes *bytes, int address, bool stacked);            /* MenuPlace: layer, column, row */
void put_rom_places(Bytes *bytes, uint32_t place, uint32_t count);
void put_boxes(Bytes *bytes, uint32_t place, uint32_t count);           /* MenuBox */
void put_hand_layout(Bytes *bytes, uint32_t place);                     /* HandLayout */

/* A layout, and behind it its places. */
typedef struct Hand {
    uint32_t place, count;
} Hand;

void pack_hands(const char *layouts, const char *places, const Hand *hands, size_t count);

void pack_line_runs(const char *name, uint32_t place);                  /* LineRun, with the 0 at its end */
void pack_mask_lines(const char *name, uint32_t place);

#endif
