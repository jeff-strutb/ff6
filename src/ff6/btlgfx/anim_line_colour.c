/* Battle animations: a colour laid over the screen that changes from line to line. */
#include "ff6.h"

/*
 * The table at $8996 has four bytes a line; the first goes to COLDATA: three bits that
 * pick blue, green and red, and a strength of 0 to 31.
 */
enum {
    LINE_BYTES = 4,
    LINES_END = 0x25C,
    ALL_OFF = 0xE0,       /* strength 0 for all three colours */
    BLUE = 0x80,
    WAVE_MASK = 0x1F      /* the wave of strengths at C1:D299 is 32 long */
};

/*
 * @routine C1:CC90 BattleGfxAnimBlueFromEdges
 * WHAT IT DOES: Script command: blue light that is strongest in the middle of the screen
 * and fades to both edges.
 * HOW: Far call to the routine in the next bank; the parameter is added to the darkness
 * at $62AE.
 * WAITS: no.
 * Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimBlueFromEdges(u16 acc)
{
    return BattleGfxBlueFromEdges(acc);
}

/*
 * @routine C1:D1DB BattleGfxAnimSetDarkness
 * WHAT IT DOES: Script command: sets how much is taken from the strength of the coloured
 * lines.
 * HOW: The parameter goes to $62AE.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetDarkness(u16 arg)
{
    wr8(colour_wave_darkness, rd8(rd24(anim_script_at) + arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D1E3 BattleGfxAnimBlueWaves
 * WHAT IT DOES: Script command: waves of blue light that run over the screen.
 * HOW: The strength goes up and down along the 32 values at C1:D299, less the darkness at
 * $62AE, to which the parameter is added first. $62AD, one more each frame, is where the
 * wave starts. 32 lines make a whole wave, so they are written into four places at once
 * and the last 22 lines are copied.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the last line's colour.
 */
u16 BattleGfxAnimBlueWaves(u16 acc)
{
    u8 high = HI(acc);
    u8 darkness = rd8(colour_wave_darkness);
    u8 colour = 0;
    u16 wave;

    wr8(display_scratch_4, BLUE);
    darkness = (u8)(darkness + rd8(rd24(anim_script_at) + 1));
    wr8(colour_wave_darkness, darkness);
    wr8(display_scratch_2, darkness);
    wr8(fixed_colour_lines, ALL_OFF);
    wr8(display_scratch_1, BLUE);
    wave = W(high, rd8(colour_wave_at) & WAVE_MASK);
    for (u16 line = LINE_BYTES; line != 0x84; line += LINE_BYTES) {
        u8 strength = (u8)(rd8(colour_wave_strengths + wave) - darkness);

        if ((strength & 0x80) != 0) {
            strength = 0;
            high = 0;
        }
        colour = strength | BLUE;
        wr8(fixed_colour_lines + line, colour);
        wr8(fixed_colour_lines + 128 + line, colour);
        wr8(fixed_colour_lines + 256 + line, colour);
        wr8(fixed_colour_lines + 384 + line, colour);
        wave = W(high, (wave + 1) & WAVE_MASK);
        if (wave == 0) {
            wr8(display_scratch_1, BLUE);
        }
    }
    for (u16 line = LINE_BYTES; line != 0x5C; line += LINE_BYTES) {
        colour = rd8(fixed_colour_lines + line);
        wr8(fixed_colour_lines + 512 + line, colour);
    }
    inc8(colour_wave_at);
    BattleGfxAnimSkipOne();
    return W(high, colour);
}

/*
 * @routine C1:D253 BattleGfxAnimClearLineColours
 * WHAT IT DOES: Script command: takes the coloured lines off the screen.
 * HOW: Strength 0 for every colour on all 151 lines.
 * WAITS: no.
 * Entry: nothing. Exit: $E0.
 */
u16 BattleGfxAnimClearLineColours(void)
{
    for (u16 line = 0; line != LINES_END; line += LINE_BYTES) {
        wr8(fixed_colour_lines + line, ALL_OFF);
    }
    return ALL_OFF;
}

/*
 * @routine C1:D2C9 BattleGfxAnimTwoColourWaves
 * WHAT IT DOES: Script command: waves of light that run over the screen in two colours by
 * turns.
 * HOW: The colours at C1:D2B9, second set.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: as C1:D2D1.
 */
u16 BattleGfxAnimTwoColourWaves(u16 acc, u16 arg)
{
    enum { SECOND_SET = 8 };

    wr8(display_scratch_4, SECOND_SET);
    return BattleGfxAnimColourWaves(W(HI(acc), SECOND_SET), arg);
}

/*
 * @routine C1:D2CF BattleGfxAnimRainbowWaves
 * WHAT IT DOES: Script command: waves of light that run over the screen in changing
 * colours.
 * HOW: The colours at C1:D2B9, first set.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: as C1:D2D1.
 */
u16 BattleGfxAnimRainbowWaves(u16 acc, u16 arg)
{
    wr8(display_scratch_4, 0);
    return BattleGfxAnimColourWaves(acc, arg);
}

/*
 * @routine C1:D2D1 BattleGfxAnimColourWaves
 * WHAT IT DOES: Draws the waves of coloured light for all lines of the screen.
 * HOW: Each wave is the 32 strengths at C1:D299 less the parameter, starting at $62AD.
 * With each new wave the colour goes to the next of the eight in the set at $16; the top
 * three bits of $62AE say which is first. Both counters grow by one each frame.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: what the last line left
 * in A: the next place in the wave, or the next colour if a wave has just ended.
 */
u16 BattleGfxAnimColourWaves(u16 acc, u16 arg)
{
    u8 high = HI(acc);
    u8 darkness = rd8(rd24(anim_script_at) + arg);
    u8 turn;
    u8 set;
    u8 colour;
    u8 left = 0;
    u16 wave;

    wr8(display_scratch_2, darkness);
    wr8(fixed_colour_lines, ALL_OFF);
    turn = rd8(colour_wave_darkness) >> 5;
    set = rd8(display_scratch_4);
    turn = (u8)(turn + set);
    wr8(display_scratch_3, turn);
    colour = rd8(colour_wave_colours + W(high, turn));
    wr8(display_scratch_1, colour);
    wave = W(high, rd8(colour_wave_at) & WAVE_MASK);
    for (u16 line = LINE_BYTES; line != LINES_END; line += LINE_BYTES) {
        u8 strength = (u8)(rd8(colour_wave_strengths + wave) - darkness);

        if ((strength & 0x80) != 0) {
            strength = 0;
            high = 0;
        }
        wr8(fixed_colour_lines + line, strength | colour);
        wave = W(high, (wave + 1) & WAVE_MASK);
        left = LO(wave);
        if (wave == 0) {
            turn = (turn + 1) & 7;
            wr8(display_scratch_3, turn);
            colour = rd8(colour_wave_colours + W(high, turn + set));
            wr8(display_scratch_1, colour);
            left = colour;
        }
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    inc8(colour_wave_at);
    inc8(colour_wave_darkness);
    return W(high, left);
}
