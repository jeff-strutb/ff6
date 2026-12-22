/* The Mode 7 matrix, line by line, for a ground that is seen without being turned. */
#include "ff6.h"

/* Points the two halves of one matrix number's line table at its values. */
static void aim_line_table(u32 first_half, u32 second_half, u16 values)
{
    enum { HALF = 0x7C * 2 };

    wr16(first_half, values);
    wr16(second_half, (u16)(values + HALF));
}

/* One line of ground: its scale goes to A and D, nothing to B and C. */
static void ground_line(u32 a, u32 b, u32 c, u32 d)
{
    u16 dividend = rd16(world_line_dividend);
    u16 distance, step, scale;

    wr16(WRDIVL, dividend);
    /* A word is written: the byte after the divisor, a sine, lands in HTIMEL. */
    wr16(WRDIVB, rd16(world_line_distance + 1));
    distance = rd16(world_line_distance);
    step = rd16(world_distance_step);
    wr16(world_line_distance, (u16)(distance + step));
    wr16(b, 0);
    wr16(c, 0);
    scale = rd16(RDDIVL);
    wr16(a, scale);
    wr16(d, scale);
}

/*
 * @routine EE:3E51 WorldGroundMatrixLevel
 * WHAT IT DOES: Works out the Mode 7 matrix of every line of the ground for scenes in which the
 * picture is not turned: each line has a scale and no rotation.
 * HOW: $87 is the number of ground lines. Past 224 the count is folded back ($1C0 less the
 * number) while the tables stay as for 224. The HDMA pointers of the four numbers, two halves
 * each, are set so that the ground's first line reads the first value of its table; the tables
 * are A at $0300, B at $04C0, C at $0680, D at $0840. The distance goes from $8D (first line) to
 * $8F (last) in even steps of their difference divided by the lines, and each line's scale is $8B
 * divided by the high byte of the distance. The division of one line runs while the distance of
 * the next is added up. The lines are done in two runs of up to 126. The sine and cosine of the
 * angle $73 (half a turn at most) are left in $9B and $9D for others. A count of 0 would do 256
 * lines. The divisor is written as a word, so the sine also goes to HTIMEL each line.
 * WAITS: no.
 * Entry: $87 lines, $8B scale, $8D and $8F first and last distance, $73 angle. Exit: nothing.
 */
void WorldGroundMatrixLevel(void)
{
    enum { ALL_LINES = 0xE0, HALF_TURN = 0xB4, FIRST_RUN = 0x7E };
    u16 lines = rd16(world_ground_lines);
    u16 twice, last, first, span, angle, step;
    bool grows;
    u8 divisor, at, left;

    if (lines > ALL_LINES) {
        wr16(world_matrix_line_count, (u16)(2 * ALL_LINES - rd16(world_ground_lines)));
        lines = ALL_LINES;
    } else {
        wr16(world_matrix_line_count, lines);
    }
    twice = (u16)(lines * 2);
    aim_line_table(world_matrix_a_table + 1, world_matrix_a_table + 4, (u16)(twice + PTR(world_matrix_a) - 2 * ALL_LINES));
    aim_line_table(world_matrix_b_table + 1, world_matrix_b_table + 4, (u16)(twice + PTR(world_matrix_b) - 2 * ALL_LINES));
    aim_line_table(world_matrix_c_table + 1, world_matrix_c_table + 4, (u16)(twice + PTR(world_matrix_c) - 2 * ALL_LINES));
    aim_line_table(world_matrix_d_table + 1, world_matrix_d_table + 4, (u16)(twice + PTR(world_matrix_d) - 2 * ALL_LINES));

    divisor = rd8(world_matrix_line_count);
    last = rd16(world_distance_last);
    first = rd16(world_distance_first);
    grows = last >= first;
    span = (u16)(grows ? last - first : first - last);
    wr16(WRDIVL, span);
    wr8(WRDIVB, divisor);

    angle = rd16(world_heading);
    if (angle >= HALF_TURN) {
        angle = (u16)(angle - HALF_TURN);
    }
    wr16(world_sine, rd16(world_sine_table + LO(angle)));
    wr16(world_cosine, rd16(world_cosine_table + LO(angle)));

    step = rd16(RDDIVL);
    wr16(world_distance_step, (u16)(grows ? step : -step));

    lines = rd16(world_matrix_line_count);
    if (lines < FIRST_RUN) {
        wr16(world_loop_count_1, lines);
        wr16(world_loop_count_2, 0);
    } else {
        wr8(world_loop_count_1, FIRST_RUN);
        wr16(world_loop_count_2, (u16)(lines - FIRST_RUN));
    }

    wr16(world_line_dividend, rd16(world_scale));
    wr16(world_line_distance, rd16(world_distance_first));
    wr16(WRDIVH, 0);

    at = 0;
    left = rd8(world_loop_count_1);
    do {
        ground_line(world_matrix_a + at, world_matrix_b + at, world_matrix_c + at, world_matrix_d + at);
        at = (u8)(at + 2);
        left--;
    } while (left != 0);

    at = 0;
    left = (u8)(rd8(world_loop_count_2) - 1);
    while ((left & 0x80) == 0) {
        ground_line(world_matrix_a + 252 + at, world_matrix_b + 252 + at, world_matrix_c + 252 + at, world_matrix_d + 252 + at);
        at = (u8)(at + 2);
        left--;
    }
}
