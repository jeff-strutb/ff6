/* Battle animations: tables with an entry for each line, worked out for script commands. */
#include "ff6.h"

/* The picture of the battle: 152 lines, four bytes of a table for each. */
enum { MIDDLE_LINE = 0x130, LAST_LINE = 0x25C };

/*
 * @routine C2:BC38 BattleGfxBlueFromEdges
 * WHAT IT DOES: Lays blue light over the picture, strongest in the middle and fading to the
 * top and the bottom.
 * HOW: The parameter is added to the darkness at $62AE. From both ends at once each line
 * gets a quarter of its distance from the edge less the darkness, not below 0, with bit 7
 * for the blue part of the fixed colour. The first line is $E0, no light in any colour.
 * $62AD is moved on by one.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 76, the pairs of lines done.
 */
u16 BattleGfxBlueFromEdges(u16 a)
{
    enum { PAIRS = 0x4C, BLUE = 0x80, ALL_COLOURS = 0xE0 };
    u8 darkness = rd8(colour_wave_darkness);
    u8 high = HI(a);
    u16 upper = 4;
    u16 lower = LAST_LINE;

    darkness += rd8(rd24(anim_script_at) + 1);
    wr8(colour_wave_darkness, darkness);
    wr8(display_scratch_2, darkness);
    wr8(fixed_colour_lines, ALL_COLOURS);
    wr8(display_scratch_1, 0);
    do {
        u8 light = (u8)((rd8(display_scratch_1) >> 2) - darkness);

        if (light & 0x80) {
            light = 0;
            high = 0;
        }
        light |= BLUE;
        wr8(fixed_colour_lines + upper, light);
        wr8(fixed_colour_lines + lower, light);
        lower -= 4;
        upper += 4;
    } while (inc8(display_scratch_1) != PAIRS);
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    inc8(colour_wave_at);
    return W(high, PAIRS);
}

/* The falling lines: 64 words in each table, of which every second one is worked. */
enum { FALL_BYTES = 0x80 };

/*
 * @routine C2:BC81 BattleGfxFallClear
 * WHAT IT DOES: Puts the lines that can fall at rest.
 * HOW: Zeroes their delays at $44F5, speeds at $4475 and shifts at $63B0.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxFallClear(void)
{
    u16 i;

    for (i = 0; i != FALL_BYTES; i += 2) {
        wr16(line_effect_table + i, 0);
        wr16(fall_speeds + i, 0);
        wr16(layer1_line_shifts + i, 0);
    }
    return 0;
}

/*
 * @routine C2:BC99 BattleGfxFallDelays
 * WHAT IT DOES: Gives each line its own delay before it falls.
 * HOW: The low five bits of the random table's bytes, 0 to 31 frames; the same ones every
 * time, as it starts at the head of the table. The speeds are zeroed.
 * WAITS: no.
 * Entry: nothing. Exit: the last delay.
 */
u16 BattleGfxFallDelays(void)
{
    u8 delay = 0;
    u16 i;

    for (i = 0; i != FALL_BYTES; i += 4) {
        delay = rd8(random_table + i) & 0x1F;
        wr8(line_effect_table + i, delay);
        wr8(line_effect_table + 1 + i, 0);
        wr8(fall_speeds + i, 0);
        wr8(fall_speeds + 1 + i, 0);
    }
    return delay;
}

/*
 * @routine C2:BCB7 BattleGfxFallStep
 * WHAT IT DOES: One frame of the falling lines.
 * HOW: A line whose delay is not over counts it down. For any other the speed goes down by
 * 8 and is added to the shift, so the scroll runs backwards faster and faster.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxFallStep(void)
{
    u16 i;

    for (i = 0; i != FALL_BYTES; i += 4) {
        if (rd16(line_effect_table + i) != 0) {
            dec16(line_effect_table + i);
        } else {
            u16 speed = (u16)(rd16(fall_speeds + i) - 8);

            wr16(fall_speeds + i, speed);
            wr16(layer1_line_shifts + i, (u16)(speed + rd16(layer1_line_shifts + i)));
        }
    }
    return 0;
}

/*
 * @routine C2:BCE3 BattleGfxShutter
 * WHAT IT DOES: Leaves a band of the picture open and shuts the lines above and below it.
 * HOW: The parameter is how many lines are shut at the top and as many at the bottom. The
 * second window's edges in the clean table are $08 and $F7 for an open line, $FF and 0 for
 * a shut one. With 0 all but the last line are set open. Else the table is written from both
 * ends towards the middle. $6197 asks for it to be taken over. A parameter above 76 would
 * write on over the rest of the bank.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0.
 */
u16 BattleGfxShutter(u16 a)
{
    enum { OPEN = 0xF708, SHUT = 0x00FF };
    u8 shut_lines = rd8(rd24(anim_script_at) + 1);
    u16 upper = 0;
    u16 lower = LAST_LINE;

    if (shut_lines == 0) {
        for (upper = 0; upper != LAST_LINE; upper += 4) {
            wr16(effect_window_lines + upper, OPEN);
        }
    } else {
        u16 band = (u16)(W(HI(a), shut_lines) << 2);

        wr16(display_scratch_1, band);
        do {
            wr16(effect_window_lines + upper, SHUT);
            wr16(effect_window_lines + lower, SHUT);
            upper += 4;
            lower -= 4;
        } while (upper != band);
        while (upper != MIDDLE_LINE) {
            wr16(effect_window_lines + upper, OPEN);
            wr16(effect_window_lines + lower, OPEN);
            upper += 4;
            lower -= 4;
        }
    }
    inc16(anim_script_at);
    inc8(window_restore_asked);
    return 0;
}
