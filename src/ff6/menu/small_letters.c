/* Text in small letters of their own width: the picture it is drawn into and the tiles that show it. */
#include "ff6.h"

enum { NAME_LETTERS = 6, PICTURE_BYTES = 0x0240, LINE_BYTES = 0x0120 };

/* The map in work RAM the next rows of tiles go to. */
static void set_map(u16 map)
{
    wr16(menu_scratch_address_2, map);
    wr8(menu_scratch_bank_2, 0x7E);
}

/* One row of every second tile, from one place in the map up to another. */
static bool tile_row(u16 from, u16 end, u16 first_tile)
{
    wr16(menu_scratch_address_1, end);
    wr16(menu_scratch_byte_1, first_tile);
    return MenuTileRow(from);
}

#if JP
/*
 * @routine_jp C3:AE09 MenuSmallSwordTechTiles
 * WHAT IT DOES: Puts the tiles in the map that show the eight names of the sword techniques.
 * HOW: Sixteen rows from a list in ROM, two for each name: end, beginning and first tile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSmallSwordTechTiles(void)
{
    enum { LIST_BYTES = 0x60 };
    u16 at;

    set_map(0x8049);
    at = rd16(zero_word);
    do {
        u16 end = rd16(small_technique_tile_rows + at);
        u16 from, tile;

        wr16(menu_scratch_address_1, end);
        from = rd16(small_technique_tile_rows + at + 2);
        tile = rd16(small_technique_tile_rows + at + 4);
        wr16(menu_scratch_byte_1, tile);
        at = (u16)(at + 6);
        MenuTileRow(from);
    } while (at != LIST_BYTES);
}

/*
 * @routine_jp C3:AE9A MenuSmallSwordTechNames
 * WHAT IT DOES: Draws the names of the eight sword techniques and sends them to video memory.
 * HOW: Each name is drawn into the same picture and sent at once, $90 words further on each time.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void MenuSmallSwordTechNames(void)
{
    enum { TECHNIQUES = 8, FIRST_PLACE = 0x6C00, WORDS_EACH = LINE_BYTES / 2 };
    u16 name = rd16(zero_word);
    int i;

    for (i = 0; i < TECHNIQUES; i++) {
        if (i != 0) {
            name = (u16)(i * NAME_LETTERS);
        }
        MenuSmallSwordTechName((u8)(1 << i), name);
        MenuSmallTextSendNow((u16)(FIRST_PLACE + i * WORDS_EACH));
    }
    MenuAskAlsoReset();
}
#endif

/*
 * @routine C3:A5DE MenuSmallTextWipe
 * WHAT IT DOES: Wipes the part of the small letters' picture that one name takes.
 * HOW: $240 bytes of zeros at $A271.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSmallTextWipe(void)
{
    u16 at;

    for (at = 0; at != PICTURE_BYTES; at = (u16)(at + 2)) {
        wr16(menu_letter_strip + at, 0);
    }
}

#if JP
/*
 * @routine_jp C3:AF24 MenuSmallSwordTechName
 * WHAT IT DOES: Draws one sword technique's name in small letters, if it is known.
 * HOW: Six letters from the saved game at $1CF8, where the player may have changed them; the bit
 * in $1CF7 says that the technique is known. Else the picture stays empty.
 * WAITS: no.
 * Entry: A is the technique's bit, X where its name begins. Exit: nothing.
 */
void MenuSmallSwordTechName(u8 a, u16 x)
{
    u8 known;

    wr8(menu_scratch_byte_1, a);
    MenuSmallTextWipe();
    known = rd8(sword_techniques_known);
    if (known & rd8(menu_scratch_byte_1)) {
        wr8(menu_letter_pen, 0);
        wr8(menu_scratch_bank_2, 0);
        wr8(menu_scratch_bank_2 + 1, 0);
        wr8(menu_scratch_word_1, NAME_LETTERS);
        do {
            u8 letter = rd8(sword_technique_names + x);

            wr16(menu_scratch_address_2, 0x3F40);
            MenuLetterJoin(letter);
            x++;
        } while (dec8(menu_scratch_word_1) != 0);
    }
    set8(menu_mode_flags, 0x01);
}
#endif

/*
 * @routine C3:A5F6 MenuSmallTextSendNow
 * WHAT IT DOES: Sends the first line of the small letters' picture to video memory at once.
 * HOW: Makes it the second block of the sending and has that done right away; bit 0 of $45 is
 * cleared.
 * WAITS: no; the screen is off.
 * Entry: Y is the place in video memory. Exit: nothing.
 */
void MenuSmallTextSendNow(u16 y)
{
    MenuSmallTextSend(y);
    clear8(menu_mode_flags, 0x01);
    MenuSendVideoSecond();
}

/*
 * @routine C3:A600 MenuSmallTextSend
 * WHAT IT DOES: Makes the first line of the small letters' picture the second block to be sent at
 * the vertical blank.
 * HOW: $120 bytes from $7E:A271.
 * WAITS: no.
 * Entry: Y is the place in video memory. Exit: nothing.
 */
void MenuSmallTextSend(u16 y)
{
    wr16(menu_send_second_to, y);
    wr16(menu_send_second_from, PTR(menu_letter_strip));
    wr16(menu_send_second_size, LINE_BYTES);
    wr8(menu_send_second_from + 2, BANK(menu_letter_strip));
}

/*
 * @routine C3:A611 MenuSmallNameTiles
 * WHAT IT DOES: Puts the tiles in the map that show a character's name in small letters.
 * HOW: Two rows of tiles, a line apart, in the map at $7849.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSmallNameTiles(void)
{
    set_map(0x7849);
    tile_row(VER(0x0580, 0x059A), VER(0x0598, 0x05A6), 0x2410);
    tile_row(VER(0x05C0, 0x05DA), VER(0x05D8, 0x05E6), 0x2411);
}

/*
 * @routine C3:A63B MenuSmallName
 * WHAT IT DOES: Draws a character's name in small letters.
 * HOW: Six letters from $9E89. The US letters have widths of their own; the Japanese are all 8
 * wide, set at $B6, and come from a further part of the letters' pictures.
 * WAITS: no; it is sent at the next vertical blank.
 * Entry: the name at $9E89. Exit: nothing.
 */
void MenuSmallName(void)
{
    u16 at;

    MenuSmallTextWipe();
#if JP
    wr8(menu_letter_width, 8);
#endif
    wr8(menu_letter_pen, 0);
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
    wr8(menu_scratch_word_1, NAME_LETTERS);
    at = rd16(zero_word);
    do {
        u8 letter = rd8(menu_built_text + at);

#if JP
        wr16(menu_scratch_address_2, 0x5540);
#else
        letter = MenuLetterNumber(letter);
#endif
        MenuLetterJoin(letter);
        at++;
    } while (dec8(menu_scratch_word_1) != 0);
    MenuSmallTextSend(0x2080);
}

/*
 * @routine C3:A662 MenuSkillDescriptionTiles
 * WHAT IT DOES: Puts the tiles in the map that show the description on the skills screen.
 * HOW: In the map at $8049, two rows for each line of text: two lines in the US version, one in the
 * Japanese.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillDescriptionTiles(void)
{
    set_map(0x8049);
#if JP
    tile_row(0x0094, 0x00BC, 0x3500);
    tile_row(0x00D4, 0x00FC, 0x3501);
#else
    tile_row(0x0084, 0x00BC, 0x3500);
    tile_row(0x00C4, 0x00FC, 0x3501);
    tile_row(0x0104, 0x013C, 0x3538);
    tile_row(0x0144, 0x017C, 0x3539);
#endif
}

/* Two lines of text over the window's width, two rows of tiles each. */
static bool two_lines(u16 place)
{
    enum { WIDTH = 0x38, NEXT_ROW = 0x40 };
    static const u16 first_tile[4] = { 0x3500, 0x3501, 0x3538, 0x3539 };
    bool carry = false;
    int row;

    set_map(0x7849);
    for (row = 0; row < 4; row++) {
        carry = tile_row(place, (u16)(place + WIDTH), first_tile[row]);
        place = (u16)(place + NEXT_ROW);
    }
    return carry;
}

/*
 * @routine C3:A6AB MenuRelicDescriptionTiles
 * WHAT IT DOES: Puts the tiles in the map that show the description on the relic screen.
 * HOW: Four rows from place $0184 of the map at $7849.
 * WAITS: no.
 * Entry: nothing. Exit: true.
 */
bool MenuRelicDescriptionTiles(void)
{
    return two_lines(0x0184);
}

/*
 * @routine C3:A6F4 MenuShopDescriptionTiles
 * WHAT IT DOES: Puts the tiles in the map that show the description lower on the screen, in the shop.
 * HOW: Four rows from place $0484 of the map at $7849.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShopDescriptionTiles(void)
{
    two_lines(0x0484);
}

/*
 * @routine C3:A73D MenuItemDescriptionTiles
 * WHAT IT DOES: Puts the tiles in the map that show the description on the item screens.
 * HOW: The same four rows as on the relic screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemDescriptionTiles(void)
{
    two_lines(0x0184);
}

/*
 * @routine C3:A783 MenuTileRow
 * WHAT IT DOES: Writes a row of tiles for the small letters into a map.
 * HOW: The tile number goes up by two each time: the letters are two tiles high, and the tile
 * below has the number after.
 * WAITS: no.
 * Entry: Y is the place to begin, $E7 the end, $EB the map's 24-bit address, $E0 the first tile.
 * Exit: true.
 */
bool MenuTileRow(u16 y)
{
    do {
        u16 tile = rd16(menu_scratch_byte_1);

        wr16(rd24(menu_scratch_address_2) + y, tile);
        (void)inc16(menu_scratch_byte_1);
        (void)inc16(menu_scratch_byte_1);
        y = (u16)(y + 2);
    } while (y != rd16(menu_scratch_address_1));
    return true;
}
