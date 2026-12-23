/* big_letters.c: letters of their own width, drawn dot by dot into a strip of tiles, with a shadow. */
#include "data/field_events_tables.h"
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "system/state.h"

LetterPen menu_pen;
STATE_LINK(menu_pen.tiles);

void MenuLettersBegin(TileSet *tiles, u16 first)
{
    menu_pen = (LetterPen){ .tiles = tiles, .first = first, .across = 0, .width = 12 };
}

/* Adds to a dot of the strip: columns of two tiles, one above the other. What runs over the set's end is not drawn. */
static void add_to_dot(unsigned x, unsigned y, u8 bit)
{
    unsigned tile = menu_pen.first + x / 8 * 2 + y / 8;

    if (tile < menu_pen.tiles->count) {
        tile_at(menu_pen.tiles, tile)->dots[y % 8][x % 8] |= bit;
        tiles_changed(menu_pen.tiles, tile, 1);
    }
}

/*
 * @routine C3:A8B1 MenuLetterJoin
 * WHAT IT DOES: Joins one letter, with its shadow a dot to the right and down, onto the strip and moves the pen on by
 * its width. True when the pen has passed 255 dots.
 */
bool MenuLetterJoin(u16 letter)
{
    enum { TOP = 4, STRIP_DOTS = 256 };
    enum { LETTER = 1, SHADOW = 2 };    /* bits of a dot's colour; where they meet it is 3 */
    const DialogLetter *shape = &dialog_font[letter];

    for (unsigned y = 0; y < DIALOG_LETTER_ROWS; y++) {
        for (unsigned x = 0; x < DIALOG_LETTER_COLUMNS; x++) {
            if (shape->dots[y][x] != 0) {
                add_to_dot(menu_pen.across + x, TOP + y, LETTER);
                add_to_dot(menu_pen.across + x + 1, TOP + y + 1, SHADOW);
            }
        }
    }
    menu_pen.across += VER(letter_widths[letter], menu_pen.width);
    if (menu_pen.across < STRIP_DOTS) {
        return false;
    }
    menu_pen.across -= STRIP_DOTS;
    return true;
}

/*
 * @routine C3:B437 MenuLetterStripClear
 * WHAT IT DOES: Clears tiles that letters are drawn into.
 */
void MenuLettersClear(TileSet *tiles, u16 first, u16 count)
{
    tiles_clear(tiles, first, count);
}

/*
 * @routine C3:A9A9 MenuOwnedLettersSend
 * @routine C3:A9E5 MenuLetterAlone
 * WHAT IT DOES: Draws the signs of the eight elements, for the page about an item: each alone in four tiles.
 */
void MenuOwnedLettersSend(void)
{
    enum { SIGN_TILES = 4 };
    const u8 *letters = owned_word;

    for (unsigned n = 0; *letters != 0; n++) {
        u16 first = (u16)(LETTERS_3_SMALL + n * SIGN_TILES);

        MenuLettersClear(&menu_letters_3, first, SIGN_TILES);
        MenuLettersBegin(&menu_letters_3, first);
        MenuLetterJoin(MenuLetterNext(&letters));
    }
}
