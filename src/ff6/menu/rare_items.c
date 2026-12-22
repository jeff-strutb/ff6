/* The list of rare items, those kept as bits and not in the bag. */
#include "ff6.h"

enum { TEXT = 0x20, NOTHING = 0xFF };

/*
 * @routine C3:838B MenuRareListShow
 * WHAT IT DOES: Makes the list of rare items and draws it.
 * HOW: Wipes the first tile map, turns the bits into a list of numbers, draws ten rows.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry as the caller has it. Exit: nothing.
 */
void MenuRareListShow(bool c)
{
    MenuClearLayer1();
    MenuRareListMake(c);
    MenuRareListDraw();
}

/*
 * @routine C3:8394 MenuRareListMake
 * WHAT IT DOES: Lists the numbers of the rare items the party has.
 * HOW: One bit for each item in the four bytes at $1EBA, lowest first; the numbers go to $7E:9D89, $FF
 * behind them. The US version has 20 such items and drops the last byte: it masks it as if to
 * keep four bits, but stores 0. The Japanese version keeps 30.
 * WAITS: no.
 * Entry: carry as the caller has it, which changes nothing. Exit: nothing.
 */
void MenuRareListMake(bool c)
{
    enum { LIST_BYTES = VER(0x14, 0x21), FLAG_BYTES = 4 };
    u16 left, byte_at;
    u8 last_flags;

    (void)c;
    wr16(WMADDL, PTR(menu_list_entries));
    for (left = LIST_BYTES; left != 0; left--) {
        wr8(WMDATA, NOTHING);
    }
    wr16(WMADDL, PTR(menu_list_entries));
    wr16(menu_scratch_address_3, rd16(rare_items_held));
    wr8(menu_scratch_word_1, rd8(rare_items_held + 2));
    last_flags = rd8(rare_items_held + 3);
#if JP
    wr8(menu_scratch_word_1 + 1, last_flags & 0x3F);
#else
    (void)last_flags;
    wr8(menu_scratch_word_1 + 1, 0);
#endif

    wr8(menu_scratch_byte_1, 0);
    wr8(menu_scratch_byte_2, FLAG_BYTES);
    byte_at = 0;
    do {
        u8 flags = rd8(DP(menu_scratch_address_3, byte_at));
        u8 bit;

        for (bit = 0; bit < 8; bit++) {
            if ((flags & 1) != 0) {
                wr8(WMDATA, rd8(menu_scratch_byte_1));
            }
            (void)inc8(menu_scratch_byte_1);
            flags >>= 1;
        }
        byte_at++;
    } while (dec8(menu_scratch_byte_2) != 0);
}

/*
 * @routine C3:83DE MenuRareListDraw
 * WHAT IT DOES: Draws the ten rows of the list of rare items.
 * HOW: The first line comes from the common routine, the entries begin at 0.
 * WAITS: for the part of a line outside the picture.
 * Entry: the list at $7E:9D89. Exit: nothing.
 */
void MenuRareListDraw(void)
{
    enum { ROWS = 10 };
    u16 left;

    MenuListFirstRow();
    wr8(menu_scratch_entry, 0);
    for (left = ROWS; left != 0; left--) {
        MenuRareListRow();
        wr8(menu_scratch_row, (u8)(rd8(menu_scratch_row) + 2) & 0x1F);
    }
}

/* One name of a row, then on to the next entry. */
static void draw_name(u16 column)
{
    MenuRareNamesTable();
    MenuRareNameDraw(column);
    (void)inc8(menu_scratch_entry);
}

/*
 * @routine C3:841B MenuRareListRow
 * WHAT IT DOES: Draws one row of rare items: two names, in the Japanese version three.
 * HOW: Each name at its own column; the entry number at $E5 goes on by one each time.
 * WAITS: for the part of a line outside the picture.
 * Entry: $E5 is the first entry, $E6 the line. Exit: nothing.
 */
void MenuRareListRow(void)
{
    wr8(menu_text_attribute, TEXT);
    draw_name(0x0003);
    draw_name(VER(0x0011, 0x000C));
#if JP
    draw_name(0x0015);
#endif
}

/*
 * @routine C3:8436 MenuRareNamesTable
 * WHAT IT DOES: Points at the names of the rare items.
 * HOW: The length of a name at $EB, the table's address at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRareNamesTable(void)
{
    enum { NAMES = 0xCEFBA0, NAME_LETTERS = VER(0x000D, 0x0008) };

    wr16(menu_scratch_address_2, NAME_LETTERS);
    wr16(menu_scratch_address_3, PTR(NAMES));
    wr8(menu_scratch_word_1, BANK(NAMES));
}

/*
 * @routine C3:8445 MenuRareNameDraw
 * WHAT IT DOES: Draws the name of one entry of the list of rare items, or nothing at its end.
 * HOW: Finds the place in the tile map, builds the text at $7E:9E89 and writes it.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; $E5 the entry, $E6 the line. Exit: nothing.
 */
void MenuRareNameDraw(u16 x)
{
    u16 column = x;
    u8 map_row = rd8(menu_scratch_row);
    u8 item;

#if !JP
    map_row++;
#endif
    wr16(menu_built_text, MenuMapPlace(map_row, column));
    item = rd8(menu_list_entries + rd8(menu_scratch_entry));
    if (item == NOTHING) {
        return;
    }
    MenuBuildName(item);
    (void)MenuBuiltText(false);
}

/*
 * @routine C3:8467 MenuBuildName
 * WHAT IT DOES: Takes a name out of a table of names of one length, as text to be written.
 * HOW: Number times length gives the place; the letters go behind the place word at $7E:9E89, with a 0
 * at the end.
 * WAITS: for the part of a line outside the picture.
 * Entry: A is the number; $EB the length, $EF the table's address. Exit: nothing.
 */
void MenuBuildName(u8 a)
{
    u16 letter, left;
    u8 length;

    wr16(WMADDL, PTR(menu_built_text + 2));
    while ((rd8(HVBJOY) & 0x40) == 0) {
    }
    wr8(M7A, a);
    wr8(M7A, 0);
    length = rd8(menu_scratch_address_2);
    wr8(M7B, length);
    wr8(M7B, length);
    letter = rd16(MPYL);
    left = rd16(menu_scratch_address_2);
    do {
        wr8(WMDATA, rd8(rd24(menu_scratch_address_3) + letter));
        letter++;
        left--;
    } while (left != 0);
    wr8(WMDATA, 0);
}
