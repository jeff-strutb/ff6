/* The skill lists of eight: SwdTech, Blitz with its buttons, and Dance. */
#include "ff6.h"

enum { TEXT_USABLE = 0x20, TEXT_HEADING = 0x2C, BLANK = 0xFF, NOT_KNOWN = 0xFF };

/* Finds the place of the entry being written; hands back the entry's content. */
static u8 begin_entry(u16 column)
{
    u16 entry;
    u8 row = rd8(menu_scratch_row);

    wr16(menu_built_text, MenuMapPlace(row, column));
    entry = rd8(menu_scratch_entry);
    return rd8(menu_list_entries + entry);
}

/* Blanks the place of an entry the member does not have. */
static void write_blank(int letters)
{
    wr16(WMADDL, 0x9E8B);
    for (; letters != 0; letters--) {
        wr8(WMDATA, BLANK);
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText(true);
}

/* These lists have a line in every fourth row of the map, which goes round after 32. */
static void next_line(void)
{
    wr8(menu_scratch_row, (rd8(menu_scratch_row) + 4) & 0x1F);
}

/* The list's heading, and the second map of layer 3 for the next vertical blank. */
static void write_heading(u16 text)
{
    wr8(menu_text_attribute, TEXT_HEADING);
#if JP
    (void)MenuFrameTilesOrText(text, false);     /* a carry coming in is lost at the first letter */
#else
    (void)MenuTextHere(text);
#endif
    MenuStatusPortraitStart();
    MenuAskLayer3Second();
}

/*
 * @routine C3:52D7 MenuSwordTechDraw
 * WHAT IT DOES: Draws the list of sword skills with its heading.
 * HOW: The US version writes the names from ROM; the Japanese one, where the player names them
 * himself, has a routine of its own for that.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuSwordTechDraw(bool c)
{
    MenuClearLayer1();
    MenuSwordTechList(c);
#if JP
    MenuSmallSwordTechTiles();
#else
    wr8(menu_text_attribute, TEXT_USABLE);
    MenuSwordTechLines();
#endif
    write_heading(VER(0x5CB8, 0x631B));
}

#if !JP
/*
 * @routine C3:52F4 MenuSwordTechLines
 * WHAT IT DOES: Writes the four lines of the list of sword skills.
 * HOW: The list does not scroll, so the entries begin at 0.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordTechLines(void)
{
    int left;

    MenuListFirstRow();
    (void)inc8(menu_scratch_row);
    wr8(menu_scratch_entry, 0);
    for (left = 4; left != 0; left--) {
        MenuSwordTechLine();
        next_line();
    }
}

/*
 * @routine C3:5311 MenuSwordTechLine
 * WHAT IT DOES: Writes one line of the list: two sword skills.
 * HOW: The names' table is set before each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuSwordTechLine(void)
{
    MenuSwordTechNames();
    MenuSwordTechEntry(0x03);
    (void)inc8(menu_scratch_entry);
    MenuSwordTechNames();
    MenuSwordTechEntry(0x11);
    (void)inc8(menu_scratch_entry);
}

/*
 * @routine C3:5328 MenuSwordTechNames
 * WHAT IT DOES: Chooses the table of the sword skills' names for the name writer.
 * HOW: Twelve letters to a name at $EB, the table CF:3C40 at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordTechNames(void)
{
    wr16(menu_scratch_address_2, 12);
    wr16(menu_scratch_address_3, 0x3C40);
    wr8(menu_scratch_word_1, 0xCF);
}

/*
 * @routine C3:5337 MenuSwordTechEntry
 * WHAT IT DOES: Writes one sword skill's name, or blanks if it is not known.
 * HOW: The entry is the number of the name.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuSwordTechEntry(u16 x)
{
    u8 skill = begin_entry(x);

    if (skill == NOT_KNOWN) {
        write_blank(12);
        return;
    }
    MenuBuildName(skill);
    (void)MenuBuiltText(false);
}
#endif

/*
 * @routine C3:536E MenuSwordTechList
 * WHAT IT DOES: Lists the sword skills that are known.
 * HOW: The eight bits of $1CF7 become eight entries at $7E:9D89, the number or $FF.
 * WAITS: no.
 * Entry: carry, which is only turned into the byte and lost. Exit: nothing.
 */
void MenuSwordTechList(bool c)
{
    int bit;
    u8 known;

    (void)c;
    wr16(WMADDL, PTR(menu_list_entries));
    wr8(menu_scratch_byte_1, 0);
    known = rd8(sword_techniques_known);
    for (bit = 0; bit < 8; bit++) {
        wr8(WMDATA, known & 1 << bit ? rd8(menu_scratch_byte_1) : NOT_KNOWN);
        (void)inc8(menu_scratch_byte_1);
    }
}

/*
 * @routine C3:55D4 MenuBlitzDraw
 * WHAT IT DOES: Draws the list of blitzes, as buttons to press, with its heading.
 * HOW: Clears layer 1's first map, writes the lines, then the heading.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuBlitzDraw(bool c)
{
    MenuClearLayer1();
    MenuBlitzLines(c);
    write_heading(VER(0x5CB0, 0x6312));
}

/*
 * @routine C3:55EA MenuBlitzLines
 * WHAT IT DOES: Writes the four lines of the list of blitzes.
 * HOW: The first is one row down, Japanese three.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuBlitzLines(bool c)
{
    int left;

    MenuBlitzList(c);
    MenuListFirstRow();
    wr8(menu_scratch_entry, 0);
    (void)inc8(menu_scratch_row);
#if JP
    (void)inc8(menu_scratch_row);
    (void)inc8(menu_scratch_row);
#endif
    for (left = 4; left != 0; left--) {
        MenuBlitzLine();
        next_line();
    }
}

/*
 * @routine C3:560A MenuBlitzLine
 * WHAT IT DOES: Writes one line of the list: two blitzes.
 * HOW: The entry's number goes on after each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuBlitzLine(void)
{
    MenuBlitzEntry(VER(0x04, 0x05));
    (void)inc8(menu_scratch_entry);
    MenuBlitzEntry(VER(0x12, 0x13));
    (void)inc8(menu_scratch_entry);
}

/*
 * @routine C3:561B MenuBlitzList
 * WHAT IT DOES: Lists the blitzes that are known.
 * HOW: The eight bits of $1D28, by the common part.
 * WAITS: no.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuBlitzList(bool c)
{
    MenuListOfEight(rd8(blitzes_known), c);
}

/*
 * @routine C3:5620 MenuDanceList
 * WHAT IT DOES: Lists the dances that are known.
 * HOW: The eight bits of $1D4C, by the common part.
 * WAITS: no.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuDanceList(bool c)
{
    MenuListOfEight(rd8(dances_known), c);
}

/*
 * @routine C3:5623 MenuListOfEight
 * WHAT IT DOES: Lists which of eight skills are known.
 * HOW: Each bit becomes an entry at $7E:9D89, its number or $FF.
 * WAITS: no.
 * Entry: A is the bits; carry, which is only turned through them and lost. Exit: nothing.
 */
void MenuListOfEight(u8 a, bool c)
{
    u16 skill;
    int bit;

    (void)c;
    wr16(WMADDL, PTR(menu_list_entries));
    skill = rd16(zero_word);
    for (bit = 0; bit < 8; bit++) {
        wr8(WMDATA, a & 1 << bit ? (u8)skill : NOT_KNOWN);
        skill++;
    }
}

/*
 * @routine C3:5643 MenuBlitzEntry
 * WHAT IT DOES: Writes the buttons of one blitz, or blanks if it is not known.
 * HOW: The buttons are whole tiles with attributes of their own, so they have their own writer.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuBlitzEntry(u16 x)
{
    u8 blitz = begin_entry(x);

    if (blitz == NOT_KNOWN) {
        write_blank(8);
        return;
    }
    MenuBlitzButtons(blitz);
    wr16(menu_scratch_address_1, PTR(menu_built_text));
    wr8(menu_scratch_bank_1, 0x7E);
    MenuTilesWrite();
}

/*
 * @routine C3:5683 MenuBlitzButtons
 * WHAT IT DOES: Puts the buttons of a blitz together as tiles.
 * HOW: Twelve bytes to a blitz at C4:7A40; the first ten are codes, each with a tile word in the
 * list C3:5C1C, 0 for nothing. A zero word ends the row at $7E:9E8B.
 * WAITS: no.
 * Entry: A is the blitz, its high byte 0. Exit: nothing.
 */
void MenuBlitzButtons(u16 a)
{
    enum { CODES = 10 };
    u16 code_at, tile_at;
    u8 blitz = (u8)a;
    int left;

    wr8(menu_scratch_byte_1, (u8)(blitz << 3));
    code_at = W(HI(a), (blitz << 2) + rd8(menu_scratch_byte_1));
    wr16(WMADDL, 0x9E8B);
    for (left = CODES; left != 0; left--) {
        tile_at = W(HI(a), rd8(blitz_codes + code_at) << 1);
        wr8(WMDATA, rd8(blitz_button_tiles + tile_at));
        tile_at++;
        wr8(WMDATA, rd8(blitz_button_tiles + tile_at));
        code_at++;
    }
    wr8(WMDATA, 0);
    wr8(WMDATA, 0);
}

/*
 * @routine C3:56BC MenuTilesWrite
 * WHAT IT DOES: Writes a row of tiles, with their attributes, into a tile map.
 * HOW: Like the text writer, but whole words: the place in bank $7E first, then the tiles, ended
 * by a word of 0.
 * WAITS: no.
 * Entry: the 24-bit pointer at $E7; it is left behind the place. Exit: nothing.
 */
void MenuTilesWrite(void)
{
    u16 at = rd16(zero_word);
    u16 tile;

    wr16(menu_scratch_address_2, rd16(rd24(menu_scratch_address_1)));
    (void)inc16(menu_scratch_address_1);
    (void)inc16(menu_scratch_address_1);
    wr8(menu_scratch_bank_2, 0x7E);
    for (;;) {
        tile = rd16(rd24(menu_scratch_address_1) + at);
        if (tile == 0) {
            break;
        }
        wr16(rd24(menu_scratch_address_2) + at, tile);
        at = (u16)(at + 2);
    }
}

/*
 * @routine C3:5774 MenuDanceDraw
 * WHAT IT DOES: Draws the list of dances with its heading.
 * HOW: Clears layer 1's first map, writes the lines, then the heading.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuDanceDraw(bool c)
{
    MenuClearLayer1();
    MenuDanceLines(c);
    write_heading(VER(0x5C9F, 0x6300));
}

/*
 * @routine C3:578A MenuDanceLines
 * WHAT IT DOES: Writes the four lines of the list of dances.
 * HOW: The first is one row down, Japanese two.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuDanceLines(bool c)
{
    int left;

    MenuDanceList(c);
    MenuListFirstRow();
    (void)inc8(menu_scratch_row);
#if JP
    (void)inc8(menu_scratch_row);
#endif
    wr8(menu_scratch_entry, 0);
    for (left = 4; left != 0; left--) {
        MenuDanceLine();
        next_line();
    }
}

/*
 * @routine C3:57AA MenuDanceLine
 * WHAT IT DOES: Writes one line of the list: two dances.
 * HOW: The names' table is set before each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuDanceLine(void)
{
    MenuDanceNames();
    MenuDanceEntry(VER(0x03, 0x05));
    (void)inc8(menu_scratch_entry);
    MenuDanceNames();
    MenuDanceEntry(VER(0x11, 0x13));
    (void)inc8(menu_scratch_entry);
}

/*
 * @routine C3:57C1 MenuDanceNames
 * WHAT IT DOES: Chooses the table of dance names for the name writer.
 * HOW: Letters to a name at $EB, the table's pointer at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDanceNames(void)
{
    wr16(menu_scratch_address_2, VER(12, 8));
    wr16(menu_scratch_address_3, VER(0xFF9D, 0x7C51));
    wr8(menu_scratch_word_1, VER(0xE6, 0xED));
}

/*
 * @routine C3:57D0 MenuDanceEntry
 * WHAT IT DOES: Writes one dance's name, or blanks if it is not known.
 * HOW: The entry is the number of the name.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuDanceEntry(u16 x)
{
    u8 dance = begin_entry(x);

    if (dance == NOT_KNOWN) {
        write_blank(VER(12, 8));
        return;
    }
    MenuBuildName(dance);
    (void)MenuBuiltText(false);
}
