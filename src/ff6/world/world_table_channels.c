/* The channels that feed the picture chip line by line on the world map, and what else the
   tilted view stands on: the slope table, the tilt of the sky and the empty layers. */
#include "ff6.h"

enum {
    UPPER_LINES = 0xFC, /* 124 lines, each with its own value */
    LOWER_LINES = 0xE4, /* the other 100 */
    TWO_BYTES_BY_POINTER = 0x42,
    FOUR_BYTES_BY_POINTER = 0x44,
    WORK_RAM = 0x7E
};

/* Channels 2 to 7, and channel 1 as well when the sky's layer moves line by line. */
static void set_up_channels(bool sky_moves)
{
    wr8(world_matrix_a_table, UPPER_LINES);
    wr8(world_matrix_b_table, UPPER_LINES);
    wr8(world_matrix_c_table, UPPER_LINES);
    wr8(world_matrix_d_table, UPPER_LINES);
    wr8(world_shade_table, UPPER_LINES);
    wr8(world_window_table, UPPER_LINES);
    wr8(world_matrix_a_table + 3, LOWER_LINES);
    wr8(world_matrix_b_table + 3, LOWER_LINES);
    wr8(world_matrix_c_table + 3, LOWER_LINES);
    wr8(world_matrix_d_table + 3, LOWER_LINES);
    wr8(world_shade_table + 3, LOWER_LINES);
    wr8(world_window_table + 3, LOWER_LINES);
    wr8(world_matrix_a_table + 6, 0);
    wr8(world_matrix_b_table + 6, 0);
    wr8(world_matrix_c_table + 6, 0);
    wr8(world_matrix_d_table + 6, 0);
    wr8(world_shade_table + 6, 0);
    wr8(world_window_table + 6, 0);

    wr16(A1T4L, PTR(world_matrix_a_table));
    wr16(A1T5L, PTR(world_matrix_b_table));
    wr16(A1T6L, PTR(world_matrix_c_table));
    wr16(A1T7L, PTR(world_matrix_d_table));
    if (sky_moves) {
        wr16(A1T1L, 0x00BB);
    }
    wr16(A1T2L, PTR(world_shade_table));
    wr16(A1T3L, PTR(world_window_table));
    wr16(world_shade_table + 1, 0x6007);
    wr16(world_shade_table + 4, 0x60FF);
    wr16(world_window_table + 1, 0x620E);
    wr16(world_window_table + 4, 0x63FE);

    /* the turned layer's four factors */
    wr8(DMAP4, TWO_BYTES_BY_POINTER);
    wr8(DMAP5, TWO_BYTES_BY_POINTER);
    wr8(DMAP6, TWO_BYTES_BY_POINTER);
    wr8(DMAP7, TWO_BYTES_BY_POINTER);
    wr8(BBAD4, LO(M7A));
    wr8(BBAD5, LO(M7B));
    wr8(BBAD6, LO(M7C));
    wr8(BBAD7, LO(M7D));
    wr8(A1B4, 0);
    wr8(A1B5, 0);
    wr8(A1B6, 0);
    wr8(A1B7, 0);
    wr8(DASB4, 0);
    wr8(DASB5, 0);
    wr8(DASB6, 0);
    wr8(DASB7, 0);

    if (sky_moves) {
        wr8(DMAP1, TWO_BYTES_BY_POINTER);
        wr8(BBAD1, LO(BG2HOFS));
        wr8(A1B1, 0);
        wr8(DASB1, WORK_RAM);
    }

    /* the colour that is added */
    wr8(DMAP2, TWO_BYTES_BY_POINTER);
    wr8(BBAD2, LO(COLDATA));
    wr8(A1B2, WORK_RAM);
    wr8(DASB2, WORK_RAM);

    /* the edges of the two windows */
    wr8(DMAP3, FOUR_BYTES_BY_POINTER);
    wr8(BBAD3, LO(WH0));
    wr8(A1B3, WORK_RAM);
    wr8(DASB3, WORK_RAM);
}

/*
 * @routine EE:0569 WorldSetUpChannelsRide
 * WHAT IT DOES: Sets up the seven channels that feed the picture chip line by line in the air
 * and on a mount.
 * HOW: Each has a table of two parts, 124 and 100 lines, with a pointer to its values. Channels
 * 4 to 7 give the turned layer's factors A to D (tables at $9F, $A6, $AD, $B4; their pointers
 * are filled in each frame), 1 the sky's place across (table at $BB, made elsewhere), 2 the
 * added colour (values from $7E:6007) and 3 the edges of both windows (from $7E:620E).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSetUpChannelsRide(void)
{
    set_up_channels(true);
}

/*
 * @routine EE:065F WorldSetUpChannelsWalk
 * WHAT IT DOES: The same for the view on foot, which has no sky to move.
 * HOW: As WorldSetUpChannelsRide, without channel 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldSetUpChannelsWalk(void)
{
    set_up_channels(false);
}

/*
 * @routine EE:073D WorldBuildSlopeTable
 * WHAT IT DOES: Makes the table of slanting lines with which the horizon leans when the airship
 * turns: 31 slopes, for each how far the line has gone down at 32 places across.
 * HOW: Draws each line with whole numbers: twice the slope is added to an error that starts at
 * -32, and when it is 32 or more the line goes one down and 64 is taken off. Every value is
 * stored as a word though the places are a byte apart, so the last store clears one byte more.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the table is at $7E:B862.
 */
void WorldBuildSlopeTable(void)
{
    enum { ACROSS = 32 };
    u16 slope, i, error, down;
    u16 to = 0;

    wr16(world_loop_count_1, 1);
    do {
        slope = rd16(world_loop_count_1);
        error = (u16)-ACROSS;
        down = 0;
        wr16(world_scratch_1, error);
        wr16(world_scratch_2, down);
        for (i = 0; i < ACROSS; i++) {
            error = (u16)(error + slope * 2);
            if ((s16)(u16)(error - ACROSS) >= 0) {
                down++;
                wr16(world_scratch_2, down);
                error = (u16)(error - 2 * ACROSS);
            }
            wr16(world_scratch_1, error);
            wr16(world_slopes + to, down);
            to++;
        }
    } while (inc16(world_loop_count_1) != ACROSS);
}

/*
 * @routine EE:077A WorldClearColumnShifts
 * WHAT IT DOES: Clears the table in video memory that shifts the sky's columns one by one.
 * HOW: Writes high bytes only, from $4C00: 32 of 0 for the shifts across, then 32 of $40, which
 * says that the shift down of the column is for the second layer. The low bytes come each frame.
 * WAITS: no.
 * Entry: the picture off. Exit: nothing.
 */
void WorldClearColumnShifts(void)
{
    enum { COLUMNS = 32, FOR_LAYER_2 = 0x40 };
    u16 i;

    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x4C00);
    for (i = 0; i < COLUMNS; i++) {
        wr8(VMDATAH, 0);
    }
    for (i = 0; i < COLUMNS; i++) {
        wr8(VMDATAH, FOR_LAYER_2);
    }
}

/*
 * @routine EE:079E WorldClearSkyLayer
 * WHAT IT DOES: Empties a layer's map and the first of its tiles in video memory.
 * HOW: 1024 words of 0 from $4000, then 32 from $5000.
 * WAITS: no.
 * Entry: the picture off, the address going up after a high byte. Exit: nothing.
 */
void WorldClearSkyLayer(void)
{
    u16 i;

    wr16(VMADDL, 0x4000);
    for (i = 0; i < 0x0400; i++) {
        wr16(VMDATAL, 0);
    }
    wr16(VMADDL, 0x5000);
    for (i = 0; i < 0x0020; i++) {
        wr16(VMDATAL, 0);
    }
}
