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
/* Whose window design, window colours and letters what is drawn from now on has; NULL: the player's own. */
void art_look_of(const Settings *settings);
/* In tiles, as MenuWindow has it, and so many dots further down. */
void art_window(ArtScreen *screen, const MenuBox *box, int down);
/* A text by its upper left dot, in a colour of layer 1's letters (LETTERS_WHITE, LETTERS_1_...). It is given in UTF-8:
   Latin letters, figures, and in the Japanese version kana, whose marks stand above the line. */
void art_text(ArtScreen *screen, int x, int y, const char *text, u8 colour);
/* A text of the game's own letters, up to a 0. `tall`: one that in the Japanese version has a second row for its marks,
   which stands above the line. */
void art_letters(ArtScreen *screen, int x, int y, const u8 *letters, bool tall, u8 colour);
bool art_has_letters(const char *text);                 /* whether the version's letters can write it */
void art_hand(ArtScreen *screen, int x, int y);         /* pointing at a text whose upper left dot this is */
void art_portrait(ArtScreen *screen, int x, int y, u8 portrait);        /* 40 dots square; by menu_portrait_of */
void art_ailment(ArtScreen *screen, int x, int y, unsigned sign);       /* by GEAR_PICTURES_AILMENTS: 0 to 6 */
/* An arrow as large as a letter, in the letters' white, for a direction of the touch controls. */
typedef enum ArtWay { WAY_UP, WAY_DOWN, WAY_LEFT, WAY_RIGHT } ArtWay;
void art_arrow(ArtScreen *screen, int x, int y, ArtWay way);
void art_pause(ArtScreen *screen, int x, int y);        /* as large and as white: two upright bars */

/* An arrow that points down, two letters wide and high: a text goes on. */
void art_next(ArtScreen *screen, int x, int y);

#endif
