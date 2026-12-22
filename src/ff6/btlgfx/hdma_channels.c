/* The battle's HDMA channels: scrolling, windows and colour, line by line. */
#include "ff6.h"

enum {
    SETUP_SIZE = 5,       /* mode, register, table address, table bank */
    TABLES_BANK = 0x7E,
    ALREADY_SET = 0x80
};

/* A channel's first five registers from a ROM entry. `i` starts at 0. */
static void load_channel(u32 channel, u32 setup, u16 i)
{
    while (i != SETUP_SIZE) {
        wr8(channel + i, rd8(setup));
        i++;
        setup++;
    }
}

/*
 * @routine C1:02FA BattleGfxLoadHdma3And5
 * WHAT IT DOES: Gives HDMA channels 3 and 5 new tables when that was asked for.
 * HOW: $7B95 asks for channel 3, with 1 for its one entry and anything else for the
 * other; $7B96 asks for channel 5. The entries are in the list at C2:D368.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the first index. Exit: $7E or 0.
 */
u16 BattleGfxLoadHdma3And5(u16 a)
{
    u8 asked = rd8(hdma3_asked);
    u16 entry;

    if (asked != 0) {
        entry = asked == 1 ? 0x23 : 0x0F;
        wr8(hdma3_asked, 0);
        load_channel(DMAP3, battle_hdma_setups + entry, W(HI(a), 0));
        wr8(DASB3, TABLES_BANK);
    }
    if (rd8(hdma5_asked) == 0) {
        return W(HI(a), 0);
    }
    wr8(hdma5_asked, 0);
    load_channel(DMAP5, battle_hdma_setups + 50, 0);
    wr8(DASB5, TABLES_BANK);
    return TABLES_BANK;
}

/*
 * @routine C1:0347 BattleGfxLoadHdma7
 * WHAT IT DOES: Sets HDMA channel 7 up again and marks it to run.
 * HOW: Channel 7 also does the ordinary transfers of the vertical blank, so this comes
 * each frame after them.
 * WAITS: no.
 * Entry: nothing. Exit: the channels that run.
 */
u16 BattleGfxLoadHdma7(void)
{
    u8 channels;

    wr16(DMAP7, rd16(battle_hdma_setups + 45));
    wr16(A1T7L, rd16(battle_hdma_setups + 47));
    wr8(A1B7, rd8(battle_hdma_setups + 49));
    wr8(DASB7, TABLES_BANK);
    channels = rd8(battle_hdma_channels) | 0x80;
    wr8(battle_hdma_channels, channels);
    return channels;
}

/*
 * @routine C1:0373 BattleGfxLoadHdma6
 * WHAT IT DOES: Gives HDMA channel 6 a new table when that was asked for.
 * HOW: $7B97 asks, with 1 for one entry of the list at C2:D368 and anything else for
 * the other.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: nothing.
 */
void BattleGfxLoadHdma6(u16 a)
{
    u8 asked = rd8(hdma6_asked);
    u16 entry;

    if (asked == 0) {
        return;
    }
    entry = asked == 1 ? 0x28 : 0x1E;
    wr8(hdma6_asked, 0);
    load_channel(DMAP6, battle_hdma_setups + entry, W(HI(a), 0));
    wr8(DASB6, TABLES_BANK);
}

/*
 * @routine C1:03A2 BattleGfxStartHdma
 * WHAT IT DOES: Sets up HDMA channels 0 to 6 for the start of a battle and marks them to
 * run.
 * HOW: Seven entries of five bytes from C2:D368, the registers 16 bytes apart. The three
 * scroll layers take tables 3, 4 and 5; the background may then change the second.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartHdma(void)
{
    enum { ENTRIES_END = 7 * SETUP_SIZE };
    u16 from = 0;
    u16 to = 0;

    while (from != ENTRIES_END) {
        wr8(display_scratch_1, SETUP_SIZE);
        do {
            wr8(DMAP0 + to, rd8(battle_hdma_setups + from));
            from++;
            to++;
        } while (dec8(display_scratch_1) != 0);
        wr8(A1T0L + to, TABLES_BANK);
        to = (u8)(to + 0x10 - SETUP_SIZE);
    }
    wr8(scroll_table_choice, 3);
    wr8(scroll_table_choice + 1, 4);
    wr8(scroll_table_choice + 2, 5);
    BattleGfxPickScrollTables(5);
    wr8(battle_hdma_channels, 0x7F);
    BattleGfxPickBackgroundScroll();
}

/*
 * @routine C1:03E2 BattleGfxPickBackgroundScroll
 * WHAT IT DOES: Picks the second layer's scroll table for the three backgrounds that
 * need their own.
 * HOW: Backgrounds $0F and $2C take table $0A, $2E takes $0B; the others change nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPickBackgroundScroll(void)
{
    switch (rd8(battle_background_shown)) {
    case 0x0F:
    case 0x2C:
        wr8(scroll_table_choice + 1, 0x0A);
        break;
    case 0x2E:
        wr8(scroll_table_choice + 1, 0x0B);
        break;
    default:
        break;
    }
}

/* The address of scroll table number `index / 2` into a channel. */
static void set_table(u32 low, u32 high, u16 index)
{
    wr8(low, rd8(scroll_table_addresses + index));
    wr8(high, rd8(scroll_table_addresses + 1 + index));
}

/*
 * @routine C1:03FB BattleGfxPickScrollTables
 * WHAT IT DOES: Points HDMA channels 0, 1 and 2, the three layers' scrolling, at new
 * tables where one was picked, and switches the HDMA on for the frame.
 * HOW: $800C, $800D and $800E hold a table's number; bit 7, set here, says that it is
 * already in the channel. The third's number has $7B8A added. The addresses are the
 * words at C2:D150.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the indexes. Exit: nothing.
 */
void BattleGfxPickScrollTables(u16 a)
{
    u8 table = rd8(scroll_table_choice);

    if ((table & ALREADY_SET) == 0) {
        wr8(scroll_table_choice, table | ALREADY_SET);
        set_table(A1T0L, A1T0H, W(HI(a), table << 1));
    }
    table = rd8(scroll_table_choice + 1);
    if ((table & ALREADY_SET) == 0) {
        wr8(scroll_table_choice + 1, table | ALREADY_SET);
        set_table(A1T1L, A1T1H, W(HI(a), table << 1));
    }
    table = rd8(scroll_table_choice + 2);
    if ((table & ALREADY_SET) == 0) {
        wr8(scroll_table_choice + 2, table | ALREADY_SET);
        table = (table + rd8(layer3_scroll_table_add)) & 0x7F;
        set_table(A1T2L, A1T2H, W(HI(a), table << 1));
    }
    wr8(HDMAEN, rd8(battle_hdma_channels));
}
