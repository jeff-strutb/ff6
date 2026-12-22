/* The ending's tables that change the screen's registers from line to line. */
#include "ff6.h"

/* $43 collects the channels to run; the vertical blank wait puts it into HDMAEN. */
enum { TABLES_BANK = 0xC3 };

/*
 * @routine C3:D34B EndingSplitTable
 * WHAT IT DOES: Splits the picture: the backdrop in the usual way above, the turning ground below.
 * HOW: Sets up the four matrix channels, then channel 1 for BGMODE: 71 lines of mode 1, then mode 7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSplitTable(void)
{
    enum { ONE_BYTE = 0, TO_BGMODE = 0x05, CHANNEL_1 = 0x02 };

    EndingGroundWholeChannels();
    wr8(DMAP1, ONE_BYTE);
    wr8(BBAD1, TO_BGMODE);
    wr16(A1T1L, VER(0xD36A, 0xE315));
    wr8(A1B1, TABLES_BANK);
    wr8(DASB1, TABLES_BANK);
    set8(menu_table_channels, CHANNEL_1);
}

/*
 * @routine C3:D36F EndingHazeLayersTable
 * WHAT IT DOES: Lets the haze lie on the ground but not on the backdrop.
 * HOW: Channel 3 writes the pair CGWSEL and CGADSUB: one setting for the first 71 lines, another below.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingHazeLayersTable(void)
{
    enum { TWO_BYTES = 1, TO_CGWSEL = 0x30, CHANNEL_3 = 0x08 };

    wr8(DMAP3, TWO_BYTES);
    wr8(BBAD3, TO_CGWSEL);
    wr16(A1T3L, VER(0xD3A7, 0xE352));
    wr8(A1B3, TABLES_BANK);
    wr8(DASB3, TABLES_BANK);
    set8(menu_table_channels, CHANNEL_3);
}

/*
 * @routine C3:D38C EndingHazeTable
 * WHAT IT DOES: Makes a haze that is thickest at the horizon and thins out towards the front.
 * HOW: Channel 2 writes COLDATA: nothing for 71 lines, then a grey that starts at 13 of 31 and falls to 0 in
 * steps that grow longer.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingHazeTable(void)
{
    enum { ONE_BYTE = 0, TO_COLDATA = 0x32, CHANNEL_2 = 0x04 };

    wr8(DMAP2, ONE_BYTE);
    wr8(BBAD2, TO_COLDATA);
    wr16(A1T2L, VER(0xD3AE, 0xE359));
    wr8(A1B2, TABLES_BANK);
    wr8(DASB2, TABLES_BANK);
    set8(menu_table_channels, CHANNEL_2);
}
