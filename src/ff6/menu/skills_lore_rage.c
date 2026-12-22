/* The lists of lores and rages on the skills screen. */
#include "ff6.h"

enum { TEXT_USABLE = 0x20, TEXT_HEADING = 0x2C };
enum { BLANK = 0xFF, NOT_KNOWN = 0xFF, DOTS = 0xC7 };

/* Lists what a run of bits says is known: its number for each bit set, $FF for each clear one. */
static void list_known(u32 bits, u16 bytes)
{
    u16 byte;
    int bit;

    wr16(WMADDL, PTR(menu_list_entries));
    byte = rd16(zero_word);
    wr8(menu_scratch_byte_1, 0);
    do {
        u8 known = rd8(bits + byte);

        for (bit = 0; bit < 8; bit++) {
            if (known & 1 << bit) {
                wr8(WMDATA, rd8(menu_scratch_byte_1));
            } else {
                wr8(WMDATA, NOT_KNOWN);
            }
            (void)inc8(menu_scratch_byte_1);
        }
        byte++;
    } while (byte != bytes);
}

/* Finds the place of the entry being written; hands back the entry's content. */
static u8 begin_entry(u16 column)
{
    u16 entry;
    u8 row = rd8(menu_scratch_row);

#if !JP
    row++;
#endif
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

/* One line of the list is two rows of the map, which goes round after 32. */
static void next_line(void)
{
    wr8(menu_scratch_row, (rd8(menu_scratch_row) + 2) & 0x1F);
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
 * @routine C3:51F9 MenuLoreDraw
 * WHAT IT DOES: Draws the list of lores with its heading.
 * HOW: Clears layer 1's first map, writes the lines, then the heading.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuLoreDraw(bool c)
{
    MenuClearLayer1();
    MenuLoreLines(c);
    write_heading(VER(0x5C91, 0x62EE));
}

/*
 * @routine C3:520F MenuLoreList
 * WHAT IT DOES: Lists the lores the party knows.
 * HOW: 24 bits from $1D29 become 24 entries at $7E:9D89, the lore's number or $FF.
 * WAITS: no.
 * Entry: carry, which is only turned through the bytes and lost. Exit: nothing.
 */
void MenuLoreList(bool c)
{
    (void)c;
    list_known(lores_known, 3);
}

/*
 * @routine C3:523C MenuLoreLines
 * WHAT IT DOES: Writes the lines of the lore list that are on the screen.
 * HOW: Eight lines, Japanese nine.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect; the first row at $4A. Exit: nothing.
 */
void MenuLoreLines(bool c)
{
    int left;

    MenuLoreList(c);
    MenuListFirstRow();
    for (left = VER(8, 9); left != 0; left--) {
        MenuLoreLine();
        next_line();
    }
}

/*
 * @routine C3:5256 MenuLoreLine
 * WHAT IT DOES: Writes one line of the lore list: one lore, Japanese two.
 * HOW: White, with the names' table set before each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuLoreLine(void)
{
    wr8(menu_text_attribute, TEXT_USABLE);
    MenuLoreNames();
    MenuLoreEntry(0x03);
    (void)inc8(menu_scratch_entry);
#if JP
    MenuLoreNames();
    MenuLoreEntry(0x11);
    (void)inc8(menu_scratch_entry);
#endif
}

/*
 * @routine C3:5266 MenuLoreNames
 * WHAT IT DOES: Chooses the table of lore names for the name writer.
 * HOW: Letters to a name at $EB, the table's pointer at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoreNames(void)
{
    wr16(menu_scratch_address_2, VER(10, 8));
    wr16(menu_scratch_address_3, VER(0xF9FD, 0x77B6));
    wr8(menu_scratch_word_1, VER(0xE6, 0xED));
}

/*
 * @routine C3:5275 MenuLoreEntry
 * WHAT IT DOES: Writes one lore with what it costs, or blanks if it is not known.
 * HOW: The lores are the attacks from $8B on. Name, dots and three digits are put together at
 * $7E:9E89.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuLoreEntry(u16 x)
{
    enum { FIRST_LORE = 0x8B };
    bool c;

    if (begin_entry(x) == NOT_KNOWN) {
        write_blank(VER(14, 12));
        return;
    }
    MenuBuildName(rd8(menu_scratch_entry));
    wr16(WMADDL, VER(0x9E95, 0x9E93));
    wr8(WMDATA, DOTS);
    c = MenuNumberByte(MenuAttackCost((u8)(rd8(menu_scratch_entry) + FIRST_LORE)).a);
    wr8(WMDATA, rd8(menu_digits));
    wr8(WMDATA, rd8(menu_digits + 1));
    wr8(WMDATA, rd8(menu_digits + 2));
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}

/*
 * @routine C3:5391 MenuRageDraw
 * WHAT IT DOES: Draws the list of rages with its heading.
 * HOW: As MenuLoreDraw.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuRageDraw(bool c)
{
    MenuClearLayer1();
    MenuRageLines(c);
    write_heading(VER(0x5C98, 0x62F7));
}

/*
 * @routine C3:53A7 MenuRageLines
 * WHAT IT DOES: Writes the lines of the rage list that are on the screen.
 * HOW: Nine lines in both versions, though only eight show in the US one.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect; the first row at $4A. Exit: nothing.
 */
void MenuRageLines(bool c)
{
    enum { LINES = 9 };
    int left;

    MenuRageList(c);
    MenuListFirstRow();
    for (left = LINES; left != 0; left--) {
        MenuRageLine();
        next_line();
    }
}

/*
 * @routine C3:53C1 MenuRageList
 * WHAT IT DOES: Lists the rages that are known.
 * HOW: 256 bits from $1D2C become 256 entries at $7E:9D89. Rage 255 cannot be told from a gap.
 * WAITS: no.
 * Entry: carry, which is only turned through the bytes and lost. Exit: nothing.
 */
void MenuRageList(bool c)
{
    (void)c;
    list_known(rages_known, 32);
}

/*
 * @routine C3:53EE MenuRageLine
 * WHAT IT DOES: Writes one line of the rage list: two of them.
 * HOW: White, with the names' table set before each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuRageLine(void)
{
    wr8(menu_text_attribute, TEXT_USABLE);
    MenuMonsterNames();
    MenuRageEntry(0x05);
    (void)inc8(menu_scratch_entry);
    MenuMonsterNames();
    MenuRageEntry(0x13);
    (void)inc8(menu_scratch_entry);
}

/*
 * @routine C3:5409 MenuMonsterNames
 * WHAT IT DOES: Chooses the table of monster names for the name writer.
 * HOW: Letters to a name at $EB, the table's pointer at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMonsterNames(void)
{
    wr16(menu_scratch_address_2, VER(10, 8));
    wr16(menu_scratch_address_3, VER(0xC050, 0xC800));
    wr8(menu_scratch_word_1, 0xCF);
}

/*
 * @routine C3:5418 MenuRageEntry
 * WHAT IT DOES: Writes one rage, which has its monster's name, or blanks if it is not known.
 * HOW: The entry's number is the monster's.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: nothing.
 */
void MenuRageEntry(u16 x)
{
    if (begin_entry(x) == NOT_KNOWN) {
        write_blank(VER(10, 8));
        return;
    }
    MenuBuildName(rd8(menu_scratch_entry));
    (void)MenuBuiltText(false);
}
