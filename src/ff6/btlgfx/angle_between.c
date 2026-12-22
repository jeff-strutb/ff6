/* How far apart two places on the screen are and which way the one lies from the other. */
#include "ff6.h"

/* Difference of two bytes, and $FF as its sign when it went below 0. */
static void take_away(u32 difference, u32 sign, u32 from, u32 what)
{
    u8 minuend = rd8(from);
    u8 taken = rd8(what);

    wr8(difference, (u8)(minuend - taken));
    wr8(sign, minuend >= taken ? 0 : 0xFF);
}

/* The size of a difference without its sign. */
static u8 size_of(u32 difference, u32 sign)
{
    u8 bits = rd8(difference);

    bits ^= rd8(sign);
    return (u8)(bits - rd8(sign));
}

/*
 * @routine C1:6C8E BattleGfxMeasureLine
 * WHAT IT DOES: Finds the distance and the angle between two places.
 * HOW: Takes both differences, their sizes in steps of eight dots, and with 32 columns to
 * a row looks up distance (word) and angle (byte) in two tables of 32 by 32. The tables
 * hold one quarter of the circle; the signs put the angle in the right one.
 * WAITS: no.
 * Entry: $7D and $7E, one place across and down; $7F and $80, the other. Exit: a, 0 to $FF as
 * left; $86, the distance; $85, the angle, 256 to a turn; $81 to $84, the differences.
 */
u16 BattleGfxMeasureLine(void)
{
    u16 columns, rows;
    u8 sign, angle;

    take_away(line_across, line_across + 1, line_to, line_from);
    take_away(line_down, line_down + 1, line_to + 1, line_from + 1);
    wr8(line_across_size, size_of(line_across, line_across + 1));
    wr8(line_across_size + 1, 0);
    wr8(line_down_size, size_of(line_down, line_down + 1));
    wr8(line_down_size + 1, 0);

    columns = rd16(line_across_size) >> 3;
    wr16(line_length, columns);
    rows = rd16(line_down_size) >> 3;
    wr16(line_table_entry, (u16)(rows * 32 + rd16(line_length)));
    columns = rd16(line_table_entry);
    wr16(line_length, rd16(distance_table + columns * 2));
    wr8(line_angle, rd8(angle_table + columns));

    if (rd8(line_across + 1) & 0x80) {
        sign = rd8(line_down + 1);
        if (sign & 0x80) {
            return sign;
        }
        angle = (u8)(0 - rd8(line_angle));
    } else if (rd8(line_down + 1) & 0x80) {
        angle = (u8)(0x80 - rd8(line_angle));
    } else {
        angle = (u8)(0x80 + rd8(line_angle));
    }
    wr8(line_angle, angle);
    return angle;
}

/*
 * @routine C1:6D09 BattleGfxMakeDistanceTable
 * WHAT IT DOES: Makes the table of distances at $F800, 32 rows of 32 words.
 * HOW: Unpacks 1024 bytes to 7F:A400. They are steps: each entry of a row is the one before
 * plus its byte.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxMakeDistanceTable(void)
{
    enum { ROW_BYTES = 0x40, ENTRIES = 0x400 };
    u16 entry, at, distance;

    wr16(unpack_source, VER(0xCD45, 0xCCE7));
    wr8(unpack_source + 2, 0xC2);
    wr16(unpack_target, 0xA400);
    wr8(unpack_target + 2, 0x7F);
    (void)BattleGfxUnpack();

    wr16(display_scratch_1, 0xF800);
    entry = 0;
    do {
        wr16(display_scratch_2, 0);
        for (at = 0; at != ROW_BYTES; at += 2) {
            distance = rd16(distance_steps + entry) & 0x00FF;
            distance = (u16)(distance + rd16(display_scratch_2));
            wr16(display_scratch_2, distance);
            wr16(AT(0x7E, rd16(display_scratch_1)) + at, distance);
            entry++;
        }
        wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + ROW_BYTES));
    } while (entry != ENTRIES);
}
