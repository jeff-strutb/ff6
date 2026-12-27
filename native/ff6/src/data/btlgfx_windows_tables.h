/*
 * btlgfx_windows_tables.h: the looks, letters and frames of the battle's
 * windows, how they open and close, and the battle's messages. Made by
 * tools/convert/btlgfx_windows.py.
 */
#ifndef FF6_BTLGFX_WINDOWS_TABLES_H
#define FF6_BTLGFX_WINDOWS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- names ----
 *
 * Letters as they are stored, 0xFF in the places behind a shorter name; ATTACK_NAME_LETTERS
 * (btlgfx_targets_tables.h) of them.
 */
enum { LORE_NAMES = 24, MAGITEK_NAMES = 8, ENEMY_ATTACK_NAMES = 510 };
extern const u8 (*lore_names)[10];      /* LORE_NAMES */
extern const u8 (*magitek_names)[10];   /* MAGITEK_NAMES */
extern const u8 (*enemy_attack_names)[10];      /* ENEMY_ATTACK_NAMES: of each monster's own attack */

/* ---- messages: letters and codes, each ended by 0 ---- */
enum { MESSAGES = 256, ENEMY_TEXTS = 536 };
extern BlockSet battle_messages;        /* MESSAGES: what the battle itself says */
extern BlockSet enemy_texts;            /* ENEMY_TEXTS: what the monsters' scripts say */
extern BlockSet scene_texts;            /* MESSAGES: the scenes' */
extern const u8 *message_frames;        /* 8: how long a message stays, by the message speed */

/* ---- looks ---- */
enum { WINDOW_LOOKS = 8, WINDOW_LOOK_TILES = 28, WINDOW_SIGN_TILES = 64, WINDOW_LETTERS = 21 };
extern const Tile (*window_look_tiles)[WINDOW_LOOK_TILES];      /* WINDOW_LOOKS: the ground, then the frame */
extern const Tile *window_sign_tiles;   /* WINDOW_SIGN_TILES */
extern const Tile *window_letter_tiles; /* WINDOW_LETTERS: letters for layers of 16 colours: the figures and more */
extern const u16 *letter_colours;       /* 16: palettes 0 to 3 of layer 3 as a battle begins */
extern const u16 *text_block_colours;   /* 12: those from COLOURS_TEXT_BLOCK on */

/* ---- motion ---- */

/* A window's lines on layer 1 or 2: from which line of the screen on, how many steps of eight lines, and the scroll
   they get. ScrollMotionNumber (btlgfx_windows.h) has the rows' names. */
typedef struct ScrollMotion {
    u8 first_line, steps;
    s16 x, y;
} ScrollMotion;
_Static_assert(sizeof(ScrollMotion) == 6, "ScrollMotion");
enum { SCROLL_MOTIONS = 28 };
extern const ScrollMotion *scroll_motions;

void data_bind_btlgfx_windows(void);

#endif
