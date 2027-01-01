/*
 * pause_art.h: drawing the pause screen as the game draws its own menus: windows of the player's design and colours,
 * light at the top of the screen and dark at its foot, the menus' letters and their hand. All of it is made of the
 * game's own tiles, dot for dot, on a screen of 256 by 224 that is see-through where nothing is drawn.
 *
 * It has a screen of its own, and changes nothing of the picture that stands under it.
 */
#ifndef FF6_PAUSE_ART_H
#define FF6_PAUSE_ART_H

#include "menu/menu.h"
#include "system/types.h"
#include "video/picture.h"

typedef struct ArtScreen { u32 dots[SCREEN_LINES][SCREEN_WIDTH]; } ArtScreen;      /* 0xAARRGGBB */

enum { LETTER_DOTS = 8 };

void art_clear(ArtScreen *screen);
/* One dot in a 15-bit colour, and a tile in sixteen of them; what is outside the screen is left out. */
void art_dot(ArtScreen *screen, int x, int y, u16 colour);
void art_tile(ArtScreen *screen, int x, int y, const Tile *tile, const u16 *colours, bool mirrored);
/* Whose window design, window colours and letters what is drawn from now on has; NULL: the player's own. */
void art_look_of(const Settings *settings);
/* In tiles, as MenuWindow has it, and so many dots further down. */
void art_window(ArtScreen *screen, const MenuBox *box, int down);
/* A text by its upper left dot, in a colour of layer 1's letters (LETTERS_WHITE, LETTERS_1_...). It is given in UTF-8:
   Latin letters, figures, and in Japanese kana, whose marks stand above the line. */
void art_text(ArtScreen *screen, int x, int y, const char *text, u8 colour);
/* A text of the game's own letters, up to a 0. `tall`: one that in Japanese has a second row for its marks, which
   stands above the line. */
void art_letters(ArtScreen *screen, int x, int y, const u8 *letters, bool tall, u8 colour);
/* A name of the game's tables, of so many letters, as a text for art_text: without the blanks at its end and without
   the little pictures among the letters. `room`: bytes, of which a letter takes up to three, and one more the end. */
void art_name(char *text, size_t room, const u8 *name, unsigned letters);
bool art_has_letters(const char *text);                 /* whether the language's letters can write it */
void art_hand(ArtScreen *screen, int x, int y);         /* pointing at a text whose upper left dot this is */
void art_portrait(ArtScreen *screen, int x, int y, u8 portrait);        /* 40 dots square; by menu_portrait_of */
void art_ailment(ArtScreen *screen, int x, int y, unsigned sign);       /* by GEAR_PICTURES_AILMENTS: 0 to 6 */
/* Two upright bars as large as a letter, in the letters' white. */
void art_pause(ArtScreen *screen, int x, int y);

#endif
