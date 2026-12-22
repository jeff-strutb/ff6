/* Battle animations: scroll tables with a value for every line of the screen. */
#include "ff6.h"

/*
 * Both animation layers have a table of four bytes a line, across and then down: the
 * first at $43F5, the second at $4AF5.
 */
enum {
    LINE_BYTES = 4,
    LINES_END = 0x25C,    /* 151 lines */
    HALF_WAY = 0x12C      /* 75 lines */
};

/*
 * @routine C1:CB40 BattleGfxAnimLevelLayerB
 * WHAT IT DOES: Script command: sets the first 32 lines of the second layer's table to
 * the scroll that puts its picture in place, down.
 * HOW: Far call to the routine in the next bank.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimLevelLayerB(void)
{
    return BattleGfxLevelLayerBLines();
}

/*
 * @routine C1:CB4E BattleGfxAnimSlantLines
 * WHAT IT DOES: Script command: adds a growing amount to each line of the table at
 * $63B0.
 * HOW: Far call to the routine in the next bank.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimSlantLines(void)
{
    return BattleGfxSlantLines();
}

/*
 * @routine C1:CD00 BattleGfxAnimFallClear
 * WHAT IT DOES: Script command: clears the tables that let single lines fall.
 * HOW: Far call; $44F5, $4475 and $63B0 are zeroed, 128 bytes of each.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimFallClear(void)
{
    return BattleGfxFallClear();
}

/*
 * @routine C1:CD05 BattleGfxAnimFallStart
 * WHAT IT DOES: Script command: gives each line its own delay before it falls.
 * HOW: Far call; the delays are random, 0 to 31 frames.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimFallStart(void)
{
    return BattleGfxFallDelays();
}

/*
 * @routine C1:CD0A BattleGfxAnimFallStep
 * WHAT IT DOES: Script command: one frame of the falling lines.
 * HOW: Far call; a line whose delay is over gains speed and moves by it.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimFallStep(void)
{
    return BattleGfxFallStep();
}

/* Scrolls every line across from a random start: some at one speed, the rest faster. */
static void stream_lines(u32 across, u16 slow, u16 fast)
{
    u16 line = 0;

    for (u16 i = 0; i != 0x97; i++) {
        u16 start = rd16(random_table + i);

        wr16(across + line, (u16)(start - ((start & 0x8000) != 0 ? fast : slow)));
        line += LINE_BYTES;
    }
}

/*
 * @routine C1:CD25 BattleGfxAnimStreamLayerA
 * WHAT IT DOES: Script command: breaks the first layer into lines that stream past
 * sideways, as wind or speed does.
 * HOW: Each line starts at a random place and moves with the frame counter at $0E, by
 * two pixels a frame, or by eight where the random word's top bit is set. An animation
 * whose facing at $6F87 is 0 streams the other way.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimStreamLayerA(void)
{
    u16 slow = (u16)(rd16(battle_clock) << 1);
    u16 fast = (u16)(slow << 2);
    u16 slot = rd16(animation_slot);

    wr16(display_scratch_2, slow);
    wr16(display_scratch_1, fast);
    if (LO(rd16(slot_facing + slot)) == 0) {
        fast = (u16)(0 - fast);
        wr16(display_scratch_1, fast);
        slow = (u16)(0 - slow);
        wr16(display_scratch_2, slow);
    }
    stream_lines(scroll_table_a, slow, fast);
    return 0;
}

/* The first layer's sideways scroll, the same on every line and on the one after them. */
static void level_layer_a(void)
{
    u16 across = rd16(animation_a_scroll_x);

    for (u16 line = 0; line != HALF_WAY; line += LINE_BYTES) {
        wr16(scroll_table_a + line, across);
        wr16(line_effect_table + 44 + line, across);
    }
    wr16(scroll_table_a + 600, across);
}

/*
 * @routine C1:CD6F BattleGfxAnimSmearDown
 * WHAT IT DOES: Script command: draws the first layer's picture out downward, a line
 * further each frame.
 * HOW: The parameter 0 begins it, with the edge at line 1; anything else does a frame.
 * Lines above the edge at $E9D0 scroll normally; from the edge on the scroll falls by
 * one with each line, so that they all show the same line of the picture. An edge of 0
 * would write all through the bank; it starts at 1 and grows.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: 0.
 */
u16 BattleGfxAnimSmearDown(u16 acc, u16 arg)
{
    u16 edge;
    u16 down;
    u16 line = 0;

    if (rd8(rd24(anim_script_at) + arg) == 0) {
        wr16(smear_edge_line, 1);
        BattleGfxAnimSkipOne();
        return W(HI(acc), 0);
    }
    edge = (u16)(rd16(smear_edge_line) << 2);
    wr16(display_scratch_1, edge);
    down = rd16(animation_a_scroll_y);
    do {
        wr16(scroll_table_a + 2 + line, down);
        line += LINE_BYTES;
    } while (line != edge);
    do {
        wr16(scroll_table_a + 2 + line, down);
        down--;
        line += LINE_BYTES;
    } while (line != LINES_END);
    inc16(smear_edge_line);
    level_layer_a();
    BattleGfxAnimSkipOne();
    return 0;
}

/*
 * @routine C1:CE97 BattleGfxAnimStreamLayerB
 * WHAT IT DOES: Script command: breaks the second layer into lines that stream past
 * sideways.
 * HOW: As for the first layer. The parameter was meant to turn the direction round, but
 * the command's own number is read in its place; that is never 0, so the mask is always
 * 0 and an animation with facing 0 streams the same way as the others, one pixel off.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimStreamLayerB(void)
{
    u16 flip = rd8(rd24(anim_script_at)) != 0 ? 0 : 0xFFFF;
    u16 slow = (u16)(rd16(battle_clock) << 1);
    u16 fast = (u16)(slow << 2);
    u16 slot = rd16(animation_slot);

    wr16(display_scratch_3, flip);
    wr16(display_scratch_2, slow);
    wr16(display_scratch_1, fast);
    if (LO(rd16(slot_facing + slot)) == 0) {
        fast = (u16)((fast ^ flip) + 1);
        wr16(display_scratch_1, fast);
        slow = (u16)((slow ^ flip) + 1);
        wr16(display_scratch_2, slow);
    }
    stream_lines(scroll_table_c, slow, fast);
    BattleGfxAnimSkipOne();
    return 0;
}

/*
 * @routine C1:D008 BattleGfxAnimSmearUp
 * WHAT IT DOES: Script command: rolls the first layer's picture out from the top, the
 * smeared part a line shorter each frame.
 * HOW: The parameter 0 begins it, with the edge at line 128; anything else does a frame.
 * Above the edge at $E9D0 the scroll falls by one with each line, so that those lines all
 * show the one at the edge; from there on it is normal.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: 0.
 */
u16 BattleGfxAnimSmearUp(u16 acc, u16 arg)
{
    u16 lines;
    u16 edge;
    u16 down;
    u16 line = 0;

    if (rd8(rd24(anim_script_at) + arg) == 0) {
        wr16(smear_edge_line, 0x80);
        BattleGfxAnimSkipOne();
        return W(HI(acc), 0);
    }
    lines = rd16(smear_edge_line);
    edge = (u16)(lines << 2);
    wr16(display_scratch_1, edge);
    down = (u16)(rd16(animation_a_scroll_y) + lines);
    do {
        wr16(scroll_table_a + 2 + line, down);
        down--;
        line += LINE_BYTES;
    } while (line != edge);
    down = rd16(animation_a_scroll_y);
    do {
        wr16(scroll_table_a + 2 + line, down);
        line += LINE_BYTES;
    } while (line != LINES_END);
    dec16(smear_edge_line);
    level_layer_a();
    BattleGfxAnimSkipOne();
    return 0;
}

/*
 * @routine C1:D498 BattleGfxAnimClearScrollB
 * WHAT IT DOES: Script command: zeroes the second layer's scroll table.
 * HOW: 151 lines of four bytes.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimClearScrollB(void)
{
    for (u16 i = 0; i != LINES_END; i += 2) {
        wr16(scroll_table_c + i, 0);
    }
    return 0;
}

/*
 * @routine C1:D4AA BattleGfxAnimClearScrollA
 * WHAT IT DOES: Script command: zeroes the first layer's scroll table.
 * HOW: 151 lines of four bytes.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimClearScrollA(void)
{
    for (u16 i = 0; i != LINES_END; i += 2) {
        wr16(scroll_table_a + i, 0);
    }
    return 0;
}

/*
 * @routine C1:D4BB BattleGfxAnimSinkLayerA
 * WHAT IT DOES: Script command: moves the first layer's picture down by a pixel on every
 * line.
 * HOW: Takes one from each line's scroll, in eight runs of 19 lines side by side. That is
 * one line more than the table has, so the word after it is kept and put back.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimSinkLayerA(void)
{
    u16 kept = rd16(scroll_table_a + 606);

    for (u8 i = 0; i != 19 * LINE_BYTES; i += LINE_BYTES) {
        dec16(scroll_table_a + 2 + i);
        dec16(scroll_table_a + 78 + i);
        dec16(fall_speeds + 26 + i);
        dec16(fall_speeds + 102 + i);
        dec16(line_effect_table + 50 + i);
        dec16(line_effect_table + 126 + i);
        dec16(line_effect_table + 202 + i);
        dec16(scroll_table_a + 534 + i);
    }
    wr16(scroll_table_a + 606, kept);
    return 0;
}

/*
 * One line of the picture held for as many lines as the table at C2:D39F says, or until
 * `end`. The lines still to come are counted in $12. True when `end` was reached.
 */
static bool hold_line(u32 down, u16 end, u16 step, u16 *line, u16 *scroll)
{
    bool ended;

    wr16(display_scratch_2, LO(rd16(bend_line_counts + step)));
    do {
        wr16(down + *line, *scroll);
        *scroll = (u16)(*scroll - 1);
        *line = (u16)(*line + LINE_BYTES);
        ended = *line == end;
    } while (!ended && dec16(display_scratch_2) != 0);
    *scroll = (u16)(*scroll - 1);
    return ended;
}

/*
 * Bends a layer over the whole screen, from the scroll in $10. The first half goes up
 * the table of line counts; the second goes back down it if `back`, or else stays with
 * the count it has come to.
 */
static void bend_lines(u32 down, bool back)
{
    u16 line = 0;
    u16 step = 0;
    u16 scroll = rd16(display_scratch_1);

    while (!hold_line(down, HALF_WAY, step, &line, &scroll)) {
        wr16(display_scratch_1, scroll);
        inc16(display_scratch_3);
        step++;
    }
    wr16(display_scratch_1, scroll);
    while (!hold_line(down, LINES_END, step, &line, &scroll)) {
        wr16(display_scratch_1, scroll);
        dec16(display_scratch_3);
        if (back) {
            step--;
        }
    }
}

/*
 * @routine C1:D4EF BattleGfxAnimBendLayerA
 * WHAT IT DOES: Script command: bends the first layer's picture down the screen, lines
 * being held longer and longer toward the middle.
 * HOW: The scroll starts at the layer's own less the slot's place and falls by one with
 * each line, which holds a line of the picture; at the end of each stretch it falls by
 * one more, the next stretch's step. The lengths come from the table at C2:D39F. Below
 * the middle the place in the table should go back again as it does for the second
 * layer, but here it stays where it is. $14 counts the stretches without being set
 * first; nothing here uses it.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimBendLayerA(void)
{
    u16 scroll = rd16(layer1_middle_y);

    wr16(display_scratch_1, (u16)(scroll - rd16(layer1_map_y)));
    bend_lines(scroll_table_a + 2, false);
    return 0;
}

/*
 * @routine C1:D568 BattleGfxAnimSinkLayerB
 * WHAT IT DOES: Script command: moves the second layer's picture down by a pixel on
 * every line.
 * HOW: As for the first layer: eight runs of 19 lines, with the word after the table
 * kept and put back.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimSinkLayerB(void)
{
    u16 kept = rd16(scroll_table_c + 606);

    for (u8 i = 0; i != 19 * LINE_BYTES; i += LINE_BYTES) {
        dec16(scroll_table_c + 2 + i);
        dec16(scroll_table_c + 78 + i);
        dec16(scroll_table_c + 154 + i);
        dec16(scroll_table_c + 230 + i);
        dec16(scroll_table_c + 306 + i);
        dec16(scroll_table_c + 382 + i);
        dec16(scroll_table_c + 458 + i);
        dec16(scroll_table_c + 534 + i);
    }
    wr16(scroll_table_c + 606, kept);
    return 0;
}

/*
 * @routine C1:D59C BattleGfxAnimBendLayerB
 * WHAT IT DOES: Script command: bends the second layer's picture down the screen, lines
 * being held longest in the middle.
 * HOW: As for the first layer, but below the middle the table of lengths is gone through
 * backward, so that the lower half mirrors the upper.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimBendLayerB(void)
{
    u16 scroll = rd16(layer3_middle_y);

    wr16(display_scratch_1, (u16)(scroll - rd16(layer3_map_y)));
    bend_lines(scroll_table_c + 2, true);
    return 0;
}

/*
 * @routine C1:D5F9 BattleGfxAnimRoundLayerB
 * WHAT IT DOES: Script command: bends the second layer sideways along a circle.
 * HOW: Has the round window worked out with size and middle at fixed values and $961B at
 * 0, then takes each line's left edge from the window table as that line's scroll
 * across. $961B is put back.
 * WAITS: no.
 * Entry: nothing. Exit: the $961B it found.
 */
u16 BattleGfxAnimRoundLayerB(void)
{
    u8 kept;

    wr8(round_window_size, 0x4C);
    kept = rd8(effect_window_shape);
    wr8(effect_window_shape, 0);
    wr8(round_window_down, 0x4C);
    wr8(round_window_across, 0x80);
    (void)BattleGfxDrawRoundWindow();
    for (u16 line = 0; line != LINES_END; line += LINE_BYTES) {
        wr8(scroll_table_c + line, rd8(effect_window_lines + line));
        wr8(scroll_table_c + 1 + line, 0);
    }
    wr8(effect_window_shape, kept);
    return kept;
}
