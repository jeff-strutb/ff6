/* The ground's perspective: a Mode 7 matrix for every line of the picture. */
#include "ff6.h"

enum {
    SCREEN_LINES = 0xE0,
    FIRST_LINES = 126,         /* an 8-bit index reaches this many words */
    SECOND_PART = 0x00F8,      /* the HDMA's second part begins 124 lines on */
    HALF_TURN = 180,
    QUARTER_TURN = 90
};

/* Where the numbers for a stretch of lines go. The index stands at 1 or 2 when they are stored. */
struct matrix_lines {
    u32 cosines;               /* less 1 */
    u32 sines;                 /* less 2: the sine as it is */
    u32 minus_sines;           /* less 2: the sine with its sign changed */
};

/* One line: the scale for its distance, then that times the cosine and times the sine. */
static u8 set_line(const struct matrix_lines *to, u8 index, bool cosine_below_zero)
{
    u16 distance, scale, low, number;
    u8 high;

    wr16(WRDIVL, rd16(world_line_dividend));
    wr8(WRDIVB, rd8(world_line_distance + 1));
    distance = rd16(world_line_distance);
    distance = (u16)(distance + rd16(world_distance_step));
    wr16(world_line_distance, distance);

    index = (u8)(index + 1);
    wr8(WRMPYA, rd8(world_cosine));
    scale = rd16(RDDIVL);
    wr16(world_scratch_long_2, scale);
    wr8(WRMPYB, LO(scale));
    low = rd16(RDMPYL);
    wr16(world_scratch_long_1, low);
    wr8(WRMPYB, HI(scale));
    number = rd16(world_scratch_long_1 + 1);
    number = (u16)(number + rd16(RDMPYL));
    if (cosine_below_zero) {
        number = (u16)-number;
    }
    wr16(to->cosines + index, number);

    wr8(WRMPYA, rd8(world_sine));
    wr8(WRMPYB, rd8(world_scratch_long_2));
    high = rd8(world_scratch_long_2 + 1);
    index = (u8)(index + 1);
    low = rd16(RDMPYL);
    wr16(world_scratch_long_1, low);
    wr8(WRMPYB, high);
    number = rd16(world_scratch_long_1 + 1);
    number = (u16)(number + rd16(RDMPYL));
    wr16(to->sines + index, number);
    wr16(to->minus_sines + index, (u16)-number);
    return index;
}

/*
 * @routine EE:3A80 WorldGroundPerspective
 * WHAT IT DOES: Works out the Mode 7 matrix for each line of the ground, from the direction faced in $73
 * (0 to 359 degrees) and the distances of the first and the last line, so that the map lies flat to the
 * horizon.
 * HOW: $87 is how many lines of ground there are. Up to 224 the numbers are for that many lines; over 224
 * they are for 448 less $87 while the picture is full of ground. First the pointers of the HDMA's line tables
 * are set, two parts of 124 lines on from each other for each of the four numbers, starting so far before the
 * numbers that these begin at the horizon; the first and the fourth number are the same table. The step in
 * the distance from line to line is the difference of $8F and $8D over the lines. For each line the scale is
 * $8B divided by the whole part of the distance, and is multiplied by the sine and the cosine, 8 bits each,
 * in two halves. The cosines go to $0300, the sine and its opposite to $04C0 and $0680, which way round by
 * the half turn faced. The lines are done in two stretches, the first of 126, as the index has 8 bits.
 * Original bug: with no lines at all the first loop would run 65,536 times.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldGroundPerspective(void)
{
    static const struct matrix_lines first_facing_up = { world_matrix_a_base, world_matrix_a + 446, (world_matrix_b + 446) };
    static const struct matrix_lines first_facing_down = { world_matrix_a_base, world_matrix_b + 446, (world_matrix_a + 446) };
    static const struct matrix_lines second_facing_up = { world_matrix_a + 251, world_matrix_b + 250, (world_matrix_c + 250) };
    static const struct matrix_lines second_facing_down = { world_matrix_a + 251, world_matrix_c + 250, (world_matrix_b + 250) };
    u16 lines, reach, first, last, step, angle;
    bool nearer, cosine_below_zero, second_half;
    u8 index;

    wr16(world_scratch_long_1 + 1, 0);
    wr16(world_scratch_long_2 + 1, 0);

    /* No sum of the pointers carries: the lines are 224 at most. */
    lines = rd16(world_ground_lines);
    if (lines > SCREEN_LINES) {
        wr16(world_matrix_line_count, (u16)(2 * SCREEN_LINES - rd16(world_ground_lines)));
        lines = SCREEN_LINES;
    } else {
        wr16(world_matrix_line_count, lines);
    }
    reach = (u16)(lines * 2);
    wr16(world_matrix_a_table + 1, (u16)(reach + 0x0140));
    wr16(world_matrix_d_table + 1, (u16)(reach + 0x0140));
    wr16(world_matrix_a_table + 4, (u16)(reach + 0x0140 + SECOND_PART));
    wr16(world_matrix_d_table + 4, (u16)(reach + 0x0140 + SECOND_PART));
    wr16(world_matrix_b_table + 1, (u16)(reach + 0x0300));
    wr16(world_matrix_b_table + 4, (u16)(reach + 0x0300 + SECOND_PART));
    wr16(world_matrix_c_table + 1, (u16)(reach + 0x04C0));
    wr16(world_matrix_c_table + 4, (u16)(reach + 0x04C0 + SECOND_PART));

    /* How much the distance changes from line to line. */
    lines = rd8(world_matrix_line_count);
    last = rd16(world_distance_last);
    first = rd16(world_distance_first);
    nearer = last < first;
    step = (u16)(last - first);
    if (nearer) {
        step = (u16)-step;
    }
    wr16(WRDIVL, step);
    wr8(WRDIVB, (u8)lines);

    angle = rd16(world_heading);
    if (angle >= HALF_TURN) {
        angle = (u16)(angle - HALF_TURN);
    }
    wr16(world_sine, rd16(world_sine_table + LO(angle)));
    wr16(world_cosine, rd16(world_cosine_table + LO(angle)));
    step = rd16(RDDIVL);
    if (nearer) {
        step = (u16)-step;
    }
    wr16(world_distance_step, step);

    lines = rd16(world_matrix_line_count);
    if (lines < FIRST_LINES) {
        wr16(world_loop_count_1, lines);
        wr16(world_loop_count_2, 0);
    } else {
        wr16(world_loop_count_1, 0);
        wr8(world_loop_count_1, FIRST_LINES);
        wr16(world_loop_count_2, (u16)(lines - FIRST_LINES));
    }
    wr16(world_line_dividend, rd16(world_scale));
    wr16(world_line_distance, rd16(world_distance_first));

    angle = rd16(world_heading);
    second_half = angle >= HALF_TURN;
    cosine_below_zero = angle >= QUARTER_TURN && angle < HALF_TURN + QUARTER_TURN;

    index = 0;
    do {
        index = set_line(second_half ? &first_facing_down : &first_facing_up, index, cosine_below_zero);
    } while (dec16(world_loop_count_1) != 0);

    index = 0;
    while (!(dec16(world_loop_count_2) & 0x8000)) {
        index = set_line(second_half ? &second_facing_down : &second_facing_up, index, cosine_below_zero);
    }
}
