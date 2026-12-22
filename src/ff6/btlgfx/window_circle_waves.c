/* The round window with edges that run in waves. */
#include "ff6.h"

/* A line for each half with edges that are half widths to both sides of 0. The half width
   at `half_at` is read once for each edge. */
static void put_bare_line(u8 at, u32 half_at)
{
    u8 edge = (u8)(0 - rd8(half_at));

    wr8(WMDATA, edge);
    wr8(window_shape_edges + at, edge);
    edge = rd8(half_at);
    wr8(WMDATA, edge);
    wr8(window_shape_edges + 1 + at, edge);
}

/* Sets how the waves run: turn of the angle for each frame, size, turn for each line. */
static void set_waves(u8 frame_turn, u8 size, u8 line_turn)
{
    wr8(window_wave_frame_turn, frame_turn);
    wr8(window_wave_size, size);
    wr8(window_wave_line_turn, line_turn);
}

/*
 * @routine C2:D80C BattleGfxRoundWavesMiddling
 * WHAT IT DOES: The round window with waves of a middling size.
 * HOW: The circle around 0, then the waves of C2:D9DE.
 * WAITS: no.
 * Entry: y, the first half width. Exit: A as that routine leaves it.
 */
u16 BattleGfxRoundWavesMiddling(u8 y)
{
    BattleGfxRoundAroundZero(y);
    return BattleGfxWavesMiddling();
}

/*
 * @routine C2:D812 BattleGfxRoundWavesLarge
 * WHAT IT DOES: The round window with large waves.
 * HOW: The circle around 0, then the waves of C2:DA04.
 * WAITS: no.
 * Entry: y, the first half width. Exit: A as that routine leaves it.
 */
u16 BattleGfxRoundWavesLarge(u8 y)
{
    BattleGfxRoundAroundZero(y);
    return BattleGfxWavesLarge();
}

/*
 * @routine C2:D818 BattleGfxRoundWavesSmall
 * WHAT IT DOES: The round window with small waves, close together.
 * HOW: The circle around 0, then the waves of C2:D9F1.
 * WAITS: no.
 * Entry: y, the first half width. Exit: A as that routine leaves it.
 */
u16 BattleGfxRoundWavesSmall(u8 y)
{
    BattleGfxRoundAroundZero(y);
    return BattleGfxWavesSmall();
}

/*
 * @routine C2:D81E BattleGfxRoundAroundZero
 * WHAT IT DOES: Writes a plain circle whose middle is column 0, for the waves to move.
 * HOW: As the plain round window, by two eighths and with the lower half through the work
 * RAM port, but the edges are the half width and its opposite and are not kept on the
 * screen.
 * WAITS: no.
 * Entry: y, the first half width. Exit: nothing.
 */
void BattleGfxRoundAroundZero(u8 y)
{
    u8 at = 0xFE;
    u8 step = y;

    do {
        put_bare_line(at, circle_half_widths + step);
        at -= 2;
        step++;
    } while (step != rd8(display_scratch_2));

    wr8(circle_half_widths + step, 0);
    step--;
    wr8(display_scratch_2, (u8)(rd8(circle_half_widths + step) - 1));
    do {
        u8 half = rd8(circle_half_widths + step);

        if (half != rd8(window_table_clean + 1023 + step)) {
            put_bare_line(at, display_scratch_2);
            at -= 2;
        }
        dec8(display_scratch_2);
        step--;
    } while (step != 0);
}

/*
 * @routine C2:D9DE BattleGfxWavesMiddling
 * WHAT IT DOES: Bends the lines of the round window in waves of a middling size.
 * HOW: 8 steps of angle a frame, size $10, 4 steps a line.
 * WAITS: no.
 * Entry: nothing. Exit: A as C2:DA15 leaves it.
 */
u16 BattleGfxWavesMiddling(void)
{
    set_waves(8, 0x10, 4);
    return BattleGfxBendWindowLines();
}

/*
 * @routine C2:D9F1 BattleGfxWavesSmall
 * WHAT IT DOES: Bends the lines of the round window in small waves, close together.
 * HOW: 4 steps of angle a frame, size $0A, 8 steps a line.
 * WAITS: no.
 * Entry: nothing. Exit: A as C2:DA15 leaves it.
 */
u16 BattleGfxWavesSmall(void)
{
    set_waves(4, 0x0A, 8);
    return BattleGfxBendWindowLines();
}

/*
 * @routine C2:DA04 BattleGfxWavesLarge
 * WHAT IT DOES: Bends the lines of the round window in large waves.
 * HOW: 8 steps of angle a frame, size $20, 4 steps a line.
 * WAITS: no.
 * Entry: nothing. Exit: A as C2:DA15 leaves it.
 */
u16 BattleGfxWavesLarge(void)
{
    set_waves(8, 0x20, 4);
    return BattleGfxBendWindowLines();
}

/*
 * @routine C2:DA15 BattleGfxBendWindowLines
 * WHAT IT DOES: Moves the window's lines to the middle of the shape and sideways in waves.
 * HOW: The angle at $961A goes on by $961C a frame and by $961D for each of 256 lines; its
 * sine times $961E and the middle at $16 are added to both edges, which are kept between
 * $08 and $F7. The left edge is below 0, so a sum without carry is off the screen's left
 * side. Lines whose right edge is 0 are shut and are passed over.
 * WAITS: no.
 * Entry: nothing. Exit: the last line's right edge.
 */
u16 BattleGfxBendWindowLines(void)
{
    enum { TABLE_BYTES = 0x200, LEFTMOST = 0x08, RIGHTMOST = 0xF7 };
    u8 angle = rd8(round_window_angle);
    u8 right = 0;
    u16 line;

    angle += rd8(window_wave_frame_turn);
    wr8(round_window_angle, angle);
    wr8(display_scratch_12, angle);
    wr8(display_scratch_11, rd8(window_wave_size));
    wr8(display_scratch_13, rd8(window_wave_line_turn));
    for (line = 0; line != TABLE_BYTES; line += 2) {
        angle = rd8(display_scratch_12);
        angle += rd8(display_scratch_13);
        wr8(display_scratch_12, angle);
        right = rd8(window_shape_edges + 1 + line);
        if (right != 0) {
            u8 way = BattleGfxScaledSine_x16(angle);
            u8 shift = (u8)(way + rd8(display_scratch_4));
            u16 sum;

            wr8(display_scratch_10, shift);
            sum = (u16)(rd8(window_shape_edges + line) + shift);
            wr8(window_shape_edges + line, sum < 0x100 || LO(sum) < LEFTMOST ? LEFTMOST : LO(sum));
            sum = (u16)(rd8(window_shape_edges + 1 + line) + shift);
            right = sum >= RIGHTMOST ? RIGHTMOST : LO(sum);
            wr8(window_shape_edges + 1 + line, right);
        }
    }
    return right;
}
