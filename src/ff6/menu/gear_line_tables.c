/* The tables sent line by line on the screens for equipment and relics: lines set further apart. */
#include "ff6.h"

/* The picture chip's scroll registers, as a table channel names them. */
enum { LAYER1_ACROSS = 0x0D, LAYER1_DOWN = 0x0E, LAYER3_DOWN = 0x12 };

/* The table in ROM that gives letters twelve lines to a row. */
enum { SPACING_TABLE = VER(0xC395D8, 0xC39DC7) };

/* Sets a channel up to send a table of one register, written twice for each entry. */
static void table_channel(u32 mode, u32 target, u32 from, u32 from_bank, u32 data_bank, u8 scroll, u32 table)
{
    enum { ONE_REGISTER_TWICE = 0x02 };

    wr8(mode, ONE_REGISTER_TWICE);
    wr8(target, scroll);
    wr16(from, PTR(table));
    wr8(from_bank, BANK(table));
    wr8(data_bank, BANK(table));
}

/*
 * @routine C3:9497 MenuGearOfAllLineSpacing
 * WHAT IT DOES: Spaces the rows of letters twelve lines apart on the screen with everyone's gear.
 * HOW: Channel 5 scrolls the first layer down by four more lines after every twelve.
 * WAITS: no.
 * Entry: nothing. Exit: channel 5 marked at $43.
 */
void MenuGearOfAllLineSpacing(void)
{
    table_channel(DMAP5, BBAD5, A1T5L, A1B5, DASB5, LAYER1_DOWN, SPACING_TABLE);
    set8(menu_table_channels, 0x20);
}

/*
 * @routine C3:94B6 MenuGearLineSpacing
 * WHAT IT DOES: Spaces the rows of letters twelve lines apart on the screens for equipment and relics,
 * and lets the list of things to put on scroll below the lines that stay.
 * HOW: Channel 5 does the third layer from ROM. Channel 7 does the first one with a table in work RAM,
 * made from the list's place, and channel 6 moves that layer sideways for some of the lines.
 * WAITS: no.
 * Entry: the list's first line at $49. Exit: channels 5 to 7 marked at $43.
 */
void MenuGearLineSpacing(void)
{
    enum { ACROSS_BYTES = 0x0D };
    u16 at;

    table_channel(DMAP5, BBAD5, A1T5L, A1B5, DASB5, LAYER3_DOWN, SPACING_TABLE);
    set8(menu_table_channels, 0x20);
    MenuGearListLines();
    at = rd16(zero_word);
    do {
        wr8(menu_line_scroll_table + at, rd8(menu_gear_across_lines + at));
        at++;
    } while (at != ACROSS_BYTES);
    table_channel(DMAP6, BBAD6, A1T6L, A1B6, DASB6, LAYER1_ACROSS, menu_line_scroll_table);
    table_channel(DMAP7, BBAD7, A1T7L, A1B7, DASB7, LAYER1_DOWN, menu_list_scroll_table);
    set8(menu_table_channels, 0xC0);
}

/*
 * @routine C3:9520 MenuGearListLines
 * WHAT IT DOES: Makes the table that spaces the rows and scrolls the list of things to put on.
 * HOW: Copies the one in ROM and adds 16 lines for each row the list has moved on to the entries in its
 * middle, those of the list's window.
 * WAITS: no.
 * Entry: the list's first line at $49. Exit: the table at $7E:9849.
 */
void MenuGearListLines(void)
{
    enum { LIST_FROM = 0x12, LIST_END = 0x63, TABLE_END = 0x67 };
    u16 at = rd16(zero_word);

    do {
        wr8(menu_list_scroll_table + at, rd8(menu_gear_list_lines + at));
        at++;
    } while (at != LIST_FROM);
    do {
        u16 down;

        wr8(menu_list_scroll_table + at, rd8(menu_gear_list_lines + at));
        at++;
        down = (u8)(rd8(menu_list_map_row) << 4);
        down = (u16)(down + rd16(menu_gear_list_lines + at));
        wr16(menu_list_scroll_table + at, down);
        at = (u16)(at + 2);
    } while (at != LIST_END);
    do {
        wr8(menu_list_scroll_table + at, rd8(menu_gear_list_lines + at));
        at++;
    } while (at != TABLE_END);
}
