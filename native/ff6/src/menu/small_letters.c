/* small_letters.c: names in letters of their own width, and the cells that show these and the descriptions. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"

/*
 * @routine C3:A783 MenuTileRow
 * WHAT IT DOES: Writes a row of cells for letters of their own width into layer 3's map.
 */
void MenuTileRow(u8 x, u8 y, u8 count, u16 first, u8 palette)
{
    for (unsigned i = 0; i < count; i++) {
        map_put(&menu_maps[LAYER_3], x + i, y,
                (Cell){ .tile = (u16)(first + i * 2), .palette = palette, .priority = 1 });
    }
}

/*
 * @routine_jp C3:AE09 MenuSmallSwordTechTiles
 * WHAT IT DOES: Puts the cells in the map that show the eight names of the sword techniques.
 */
void MenuSmallSwordTechTiles(void)
{
    for (unsigned i = 0; i < TECHNIQUE_TILE_ROWS; i++) {
        const TilesInRow *row = &small_technique_tile_rows[i];

        MenuTileRow(row->x, row->y, row->count, row->tile, row->palette);
    }
}

/*
 * @routine_jp C3:AF24 MenuSmallSwordTechName
 * WHAT IT DOES: Draws one sword technique's name in small letters.
 */
static void MenuSmallSwordTechName(u16 first, const u8 letters[NAME_LETTERS])
{
    MenuLettersBegin(&menu_letters_3, first);
    for (unsigned i = 0; i < NAME_LETTERS; i++) {
        MenuLetterJoin(LETTER_SET_3 + letters[i]);
    }
}

/*
 * @routine_jp C3:AE9A MenuSmallSwordTechNames
 * WHAT IT DOES: Draws the names of the sword techniques that are known.
 */
void MenuSmallSwordTechNames(void)
{
    enum { TECHNIQUES = 8, TILES_EACH = 18 };

    for (unsigned technique = 0; technique < TECHNIQUES; technique++) {
        u16 first = (u16)(LETTERS_3_SMALL + technique * TILES_EACH);

        MenuLettersClear(&menu_letters_3, first, TILES_EACH);
        if (game.swordtechs & 1 << technique) {
            MenuSmallSwordTechName(first, game.swordtech_names[technique]);
        }
    }
}

/* The ending's names: where they are drawn, and how many tiles their cells show at most. */
enum { NAME_FIRST_TILE = 0x10, NAME_TILES = 24 };

/*
 * @routine C3:A611 MenuSmallNameTiles
 * WHAT IT DOES: Puts the cells in the map that show a character's name in small letters.
 */
void MenuSmallNameTiles(void)
{
    enum { Y = 22, PALETTE = 1 };
    const int X = VER(0, 13);
    const int COUNT = VER(12, 6);

    MenuTileRow(X, Y, COUNT, NAME_FIRST_TILE, PALETTE);
    MenuTileRow(X, Y + 1, COUNT, NAME_FIRST_TILE + 1, PALETTE);
}

/*
 * @routine C3:A63B MenuSmallName
 * @routine C3:A5DE MenuSmallTextWipe
 * WHAT IT DOES: Draws a character's name in small letters.
 */
void MenuSmallName(TileSet *tiles, const u8 letters[NAME_LETTERS])
{
    const u8 *next = letters;

    MenuLettersClear(tiles, NAME_FIRST_TILE, NAME_TILES);
    MenuLettersBegin(tiles, NAME_FIRST_TILE);
    menu_pen.width = 8;
    while (next < letters + NAME_LETTERS) {
        MenuLetterJoin(JP ? LETTER_SET_4 + *next++ : MenuLetterNext(&next));
    }
}

enum { DESCRIPTION_PALETTE = 5 };

/* The cells of a line of description, two rows of them. */
static void description_line(u8 x, u8 y, u8 count, u16 first)
{
    MenuTileRow(x, y, count, first, DESCRIPTION_PALETTE);
    MenuTileRow(x, y + 1, count, first + 1, DESCRIPTION_PALETTE);
}

/*
 * @routine C3:A662 MenuSkillDescriptionTiles
 * WHAT IT DOES: Puts the cells in the map that show the description on the skills' screen: two lines, in the Japanese
 * version one.
 */
void MenuSkillDescriptionTiles(void)
{
    if (JP) {
        description_line(42, 2, 20, LETTERS_3_STRIP);
    } else {
        description_line(34, 2, 28, LETTERS_3_STRIP);
        description_line(34, 4, 28, LETTERS_3_STRIP + DESCRIPTION_LINE_TILES);
    }
}

/* Two lines of text over the window's width. */
static void two_lines(u8 y)
{
    enum { X = 2, WIDTH = 28 };

    description_line(X, y, WIDTH, LETTERS_3_STRIP);
    description_line(X, y + 2, WIDTH, LETTERS_3_STRIP + DESCRIPTION_LINE_TILES);
}

/*
 * @routine C3:A6AB MenuRelicDescriptionTiles
 * WHAT IT DOES: Puts the cells in the map that show the description on the relic screen.
 */
void MenuRelicDescriptionTiles(void)
{
    two_lines(6);
}

/*
 * @routine C3:A6F4 MenuShopDescriptionTiles
 * WHAT IT DOES: The same lower on the screen, in the shop.
 */
void MenuShopDescriptionTiles(void)
{
    two_lines(18);
}

/*
 * @routine C3:A73D MenuItemDescriptionTiles
 * WHAT IT DOES: The same on the item screens.
 */
void MenuItemDescriptionTiles(void)
{
    two_lines(6);
}
