/* menu_tiles_load.c: what each menu needs in its tiles and colours before it is shown. */
#include <string.h>

#include "data/btlgfx_effects_tables.h"
#include "data/menu_core_tables.h"
#include "data/menu_party_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_shops.h"

static void load_colours(unsigned first, const u16 *from, unsigned count)
{
    memcpy(&picture.colours[first], from, count * sizeof *from);
}

/*
 * @routine C3:6B13 MenuLoadLetters
 * WHAT IT DOES: Loads the letters of layer 3; the tiles behind them, for letters of their own width, are empty.
 */
static void MenuLoadLetters(void)
{
    enum { EMPTY_BEHIND = 128 };

    tiles_write(&menu_letters_3, 0, menu_letter_tiles, MENU_LETTERS);
    tiles_clear(&menu_letters_3, MENU_LETTERS, EMPTY_BEHIND);
}

/*
 * @routine C3:6B37 MenuLoadLettersAndWindows
 * WHAT IT DOES: Loads the letters of layer 1, with eight plain tiles in front. The windows' tiles come with the design.
 */
static void MenuLoadLettersAndWindows(void)
{
    tiles_write(&menu_letters_1, 0, menu_plain_tiles, MENU_PLAIN_TILES);
    tiles_write(&menu_letters_1, MENU_PLAIN_TILES, &menu_letter_tiles[MENU_PLAIN_TILES],
                MENU_LETTERS - MENU_PLAIN_TILES);
}

/*
 * @routine C3:6BBC MenuWindowColoursFromRom
 * WHAT IT DOES: Gives the eight window designs their first colours.
 */
void MenuWindowColoursFromRom(void)
{
    memcpy(game.settings.window_colours, window_first_colours, sizeof game.settings.window_colours);
}

/*
 * @routine C3:6BE8 MenuLoadTextColours
 * WHAT IT DOES: Loads the first 80 colours, those of the letters and windows.
 */
static void MenuLoadTextColours(void)
{
    load_colours(0, menu_text_colours, MENU_TEXT_COLOURS);
}

/*
 * @routine C3:6C60 MenuLoadSecondSpriteColours
 * WHAT IT DOES: Loads 16 colours into the second sprite palette.
 */
void MenuLoadSecondSpriteColours(void)
{
    load_colours(COLOURS_SECOND, menu_second_sprite_colours, 16);
}

/*
 * @routine C3:6C84 MenuLoadHandColours
 * WHAT IT DOES: Loads the colours of the menu's own small sprites, the hand among them.
 */
void MenuLoadHandColours(void)
{
    load_colours(COLOURS_HAND, menu_hand_colours, 4);
    load_colours(COLOURS_LAST, menu_last_sprite_colours, 4);
}

/*
 * @routine C3:6CC7 MenuLoadFigureColours
 * WHAT IT DOES: Loads the colours of the characters' map figures.
 */
void MenuLoadFigureColours(void)
{
    load_colours(COLOURS_FIGURES, look_colours[0], LOOK_COLOUR_SETS * 16);
}

/*
 * @routine C3:6A66 MenuLoadColosseumMatch
 * WHAT IT DOES: Loads the tiles and colours for the screen that shows a colosseum match: who fights and what monster
 * comes.
 */
void MenuLoadColosseumMatch(void)
{
    MenuLoadLetters();
    MenuLoadTextColours();
    MenuPartyPortraitColours();
    MenuSendSpriteTiles();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSendPortraits();
    MenuLoadFigures();
    MenuMonsterSend();
    MenuArenaBackdrop();
}

/*
 * @routine C3:6AA4 MenuLoadModeSix
 * WHAT IT DOES: Loads tiles and colours for the naming of a sword technique.
 */
static void MenuLoadModeSix(void)
{
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    MenuSendSpriteTiles();
    MenuLoadHandColours();
}

/*
 * @routine C3:6AB0 MenuLoadModeParty
 * WHAT IT DOES: Loads tiles and colours for the menus with characters to choose from.
 */
static void MenuLoadModeParty(void)
{
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    MenuPartyPortraitColours();
    MenuSendSpriteTiles();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSendPortraits();
    MenuLoadFigures();
}

/*
 * @routine C3:6ACE MenuLoadModeShop
 * WHAT IT DOES: Loads tiles and colours for a shop.
 */
static void MenuLoadModeShop(void)
{
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    MenuPartyPortraitColours();
    MenuSendSpriteTiles();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSendPortraits();
    MenuLoadShopFigures();
}

/*
 * @routine C3:6AE9 MenuLoadModeMain
 * WHAT IT DOES: Loads tiles and colours for the main menu, the choice of a saved game and the colosseum.
 */
static void MenuLoadModeMain(void)
{
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    MenuSendSpriteTiles();
    MenuSendPortraits();
    MenuPartyPortraitColours();
    MenuLoadFigures();
    MenuLoadHandColours();
    MenuLoadSecondSpriteColours();
}

/*
 * @routine C3:6B04 MenuLoadModeName
 * WHAT IT DOES: Loads tiles and colours for the naming of a character.
 */
static void MenuLoadModeName(void)
{
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    MenuSendSpriteTiles();
    MenuLoadHandColours();
}

/*
 * @routine C3:6A87 MenuLoadForMode
 * WHAT IT DOES: Loads the tiles and colours the menu asked for will need.
 */
void MenuLoadForMode(void)
{
    tiles_clear(&menu_letters_3, LETTERS_3_SMALL, menu_letters_3.count - (u32)LETTERS_3_SMALL);
    switch ((MenuMode)menu_request.which) {
    case MENU_MODE_MAIN:
    case MENU_MODE_LOAD:
    case MENU_MODE_COLOSSEUM:
        MenuLoadModeMain();
        break;
    case MENU_MODE_NAME:
        MenuLoadModeName();
        break;
    case MENU_MODE_SHOP:
        MenuLoadModeShop();
        break;
    case MENU_MODE_SWORD_NAME:
        MenuLoadModeSix();
        break;
    case MENU_MODE_PARTIES:
    case MENU_MODE_PORTRAIT:
    case MENU_MODE_LAST_BATTLE:
    case MENU_MODE_9:
        MenuLoadModeParty();
        break;
    }
}
