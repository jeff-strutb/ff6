/* What each menu needs in video memory and in the palette before it is shown. */
#include "ff6.h"

/* Colours from ROM into the palette, from one entry on, and into its copy in work RAM. */
static void load_colours(u8 first, u32 from, u32 copy, u16 bytes)
{
    u16 at = rd16(zero_word);

    wr8(CGADD, first);
    do {
        u16 colour = rd16(from + at);

        wr16(copy + at, colour);
        wr8(CGDATA, LO(colour));
        wr8(CGDATA, HI(colour));
        at = (u16)(at + 2);
    } while (at != bytes);
}

/*
 * @routine C3:6A66 MenuLoadColosseumMatch
 * WHAT IT DOES: Loads the tiles and colours for the screen that shows a colosseum match: who fights
 * and what monster comes.
 * HOW: The routines for each part in turn, then the monster's picture by its number at $0206 and the
 * background. Used by one menu step only.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadColosseumMatch(void)
{
    MenuClearEmptyPortrait();
    MenuLoadLetters();
    MenuLoadTextColours();
    (void)MenuPartyPortraitColours();
    (void)MenuSendSpriteTiles();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSendPortraits();
    (void)MenuLoadFigures();
    MenuMonsterSend();
    MenuArenaBackdrop();
}

/*
 * @routine C3:6A87 MenuLoadForMode
 * WHAT IT DOES: Loads the tiles and colours the menu asked for will need.
 * HOW: Jump table by the mode at $0200.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadForMode(void)
{
    MenuLoadModeTable((u8)(rd8(menu_request) << 1));
}

/*
 * @routine C3:6AA4 MenuLoadModeSix
 * WHAT IT DOES: Loads tiles and colours for mode 6.
 * HOW: Letters and windows, colours, the menu's own sprites.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadModeSix(void)
{
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    (void)MenuSendSpriteTiles();
    MenuLoadHandColours();
}

/*
 * @routine C3:6AB0 MenuLoadModeParty
 * WHAT IT DOES: Loads tiles and colours for the menus with characters to choose from: modes 4, 5, 8
 * and 9.
 * HOW: Everything, and the map figures of all characters.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadModeParty(void)
{
    MenuClearEmptyPortrait();
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    (void)MenuPartyPortraitColours();
    (void)MenuSendSpriteTiles();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSendPortraits();
    (void)MenuLoadFigures();
}

/*
 * @routine C3:6ACE MenuLoadModeShop
 * WHAT IT DOES: Loads tiles and colours for a shop, mode 3.
 * HOW: Everything, and the map figures of the characters in two poses.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadModeShop(void)
{
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    (void)MenuPartyPortraitColours();
    (void)MenuSendSpriteTiles();
    MenuLoadFigureColours();
    MenuLoadHandColours();
    MenuSendPortraits();
    MenuLoadShopFigures();
}

/*
 * @routine C3:6AE9 MenuLoadModeMain
 * WHAT IT DOES: Loads tiles and colours for the main menu, the choice of a saved game and the
 * colosseum: modes 0, 2 and 7.
 * HOW: Everything, the map figures, and a second set of sprite colours.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadModeMain(void)
{
    u16 y;

    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    (void)MenuSendSpriteTiles();
    MenuSendPortraits();
    (void)MenuPartyPortraitColours();
    y = MenuLoadFigures();
    MenuLoadHandColours();
    MenuLoadSecondSpriteColours(y);
}

/*
 * @routine C3:6B04 MenuLoadModeName
 * WHAT IT DOES: Loads tiles and colours for the naming of a character, mode 1.
 * HOW: Letters and windows, colours, the menu's own sprites; the portrait is loaded by the step itself.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadModeName(void)
{
    MenuLoadLetters();
    MenuLoadLettersAndWindows();
    MenuLoadTextColours();
    (void)MenuSendSpriteTiles();
    MenuLoadHandColours();
}

/*
 * @routine C3:6B13 MenuLoadLetters
 * WHAT IT DOES: Sends the letters for layer 3 to video memory, word address $6000.
 * HOW: $800 words from C4:7FC0. Behind them the last word is written $400 times more: the count goes
 * by one there and nothing new is read.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadLetters(void)
{
    enum { LETTER_BYTES = 0x1000, FILL_END = 0x1400 };
    u16 at, row;

    wr16(VMADDL, 0x6000);
    at = rd16(zero_word);
    do {
        row = rd16(menu_letter_tiles + at);
        wr16(VMDATAL, row);
        at = (u16)(at + 2);
    } while (at != LETTER_BYTES);
    do {
        wr16(VMDATAL, row);
        at++;
    } while (at != FILL_END);
}

/*
 * @routine C3:6B37 MenuLoadLettersAndWindows
 * WHAT IT DOES: Sends the letters for layers 1 and 2 to video memory at word address $5000, and the
 * window patterns to $7800.
 * HOW: These layers have 16 colours. First eight plain tiles, each half of one word eight times over;
 * then the letters, each tile's eight words with eight words of 0 behind them.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadLettersAndWindows(void)
{
    enum { HALVES_BYTES = 0x20, LETTER_BYTES = 0x0F80, PATTERN_BYTES = 0x1000 };
    u16 at;
    int i;

    wr16(VMADDL, 0x5000);
    for (at = 0; at != HALVES_BYTES; at = (u16)(at + 2)) {
        for (i = 0; i < 8; i++) {
            wr16(VMDATAL, rd16(menu_plain_tile_rows + at));
        }
    }
    at = rd16(zero_word);
    do {
        for (i = 0; i < 8; i++) {
            wr16(VMDATAL, rd16(menu_letter_tiles + 128 + at));
            at = (u16)(at + 2);
        }
        for (i = 0; i < 8; i++) {
            wr16(VMDATAL, 0);
        }
    } while (at != LETTER_BYTES);

    wr16(VMADDL, 0x7800);
    at = rd16(zero_word);
    do {
        wr16(VMDATAL, rd16(window_graphics + at));
        at = (u16)(at + 2);
    } while (at != PATTERN_BYTES);
}

/*
 * @routine C3:6BBC MenuWindowColoursFromRom
 * WHAT IT DOES: Gives the eight window designs their first colours.
 * HOW: Seven colours of each design's palette of 16, without the first one, go to $1D57, where the
 * player's own are kept.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowColoursFromRom(void)
{
    enum { DESIGNS = 8, OWN_COLOURS = 7, PALETTE_BYTES = 32 };
    u16 from = 0;
    u16 to = 0;

    wr16(menu_scratch_address_1, DESIGNS);
    do {
        wr16(menu_scratch_bank_1, OWN_COLOURS);
        do {
            wr16(window_colours_own + to, rd16(starting_window_colours + from));
            from = (u16)(from + 2);
            to = (u16)(to + 2);
        } while (dec16(menu_scratch_bank_1) != 0);
        from = (u16)(from + PALETTE_BYTES - 2 * OWN_COLOURS);
    } while (dec16(menu_scratch_address_1) != 0);
}

/*
 * @routine C3:6BE8 MenuLoadTextColours
 * WHAT IT DOES: Loads the first 80 colours, those of the letters and windows.
 * HOW: Into the palette and into its copy at $7E:3049.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadTextColours(void)
{
    load_colours(LO(rd16(zero_word)), menu_text_colours, menu_colours, 0xA0);
}

/*
 * @routine C3:6C60 MenuLoadSecondSpriteColours
 * WHAT IT DOES: Loads 16 colours into the second sprite palette.
 * HOW: Palette entries $90 to $9F, and their copy at $7E:3169. The original counts Y along for nothing.
 * WAITS: no; the screen is off.
 * Entry: Y as the caller has it, unused. Exit: nothing.
 */
void MenuLoadSecondSpriteColours(u16 y)
{
    (void)y;
    load_colours(0x90, menu_second_sprite_colours, menu_colours + 288, 0x20);
}

/*
 * @routine C3:6C84 MenuLoadHandColours
 * WHAT IT DOES: Loads the colours of the menu's own small sprites, the hand among them.
 * HOW: Four at the end of the seventh sprite palette, entry $EC, and four at the end of the eighth,
 * entry $FC, with their copies at $7E:3221 and $7E:3241.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadHandColours(void)
{
    load_colours(0xEC, menu_hand_colours, menu_colours + 472, 8);
    load_colours(0xFC, menu_last_sprite_colours, menu_colours + 504, 8);
}

/*
 * @routine C3:6CC7 MenuLoadFigureColours
 * WHAT IT DOES: Loads the colours of the characters' map figures.
 * HOW: Six sprite palettes from entry $A0 on, and their copy at $7E:3189.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadFigureColours(void)
{
    load_colours(0xA0, look_colours, menu_colours + 320, 0xC0);
}
