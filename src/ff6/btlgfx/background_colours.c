/*
 * The battle background's colours: three palettes at $7EA0, copied every frame to $EC11,
 * where some backgrounds then let a few of them go round or move the picture.
 */
#include "ff6.h"

enum { PALETTES_BYTES = 0x60, ALL_8 = 0x10, ALL_4 = 0x08 };

/* Three palettes for the background. */
static void take_palettes(u32 from)
{
    for (u16 i = 0; i != PALETTES_BYTES; i += 2) {
        wr16(background_palettes + i, rd16(from + i));
    }
}

/*
 * @routine C2:AF21 BattleGfxLoadBackgroundColours
 * WHAT IT DOES: Script command: gives the background one of two sets of three palettes.
 * HOW: Operand 0 takes the set at C2:E288, 1 the one at C2:E2E8. Any other takes the second
 * one time in eight and changes nothing the other times.
 * WAITS: no.
 * Entry: the high byte of A is handed back when nothing changes.
 * Exit: 0, or that byte with the random number below it.
 */
u16 BattleGfxLoadBackgroundColours(u16 a)
{
    u8 which, chance;

    inc16(anim_script_at);
    which = rd8(rd24(anim_script_at));
    if (which == 0) {
        take_palettes(background_colours_a);
        return 0;
    }
    if (which != 1) {
        chance = BattleGfxLookRandom(W(HI(a), which)) & 0x07;
        if (chance != 0) {
            return W(HI(a), chance);
        }
    }
    take_palettes(background_colours_b);
    return 0;
}

/*
 * @routine C2:B13D BattleGfxBackgroundStill
 * WHAT IT DOES: The frame's work for a background that does not move: none.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackgroundStill(void)
{
}

/*
 * @routine C2:B14E BattleGfxBackground54Sways
 * WHAT IT DOES: The frame's work for background 54: while an enemy crumbles, lets the first
 * enemy and the first layer tremble sideways.
 * HOW: While $9A is set. A list of eight steps at C2:B13E, by the frame count, gives 0 to 2
 * points, which are put on 16 for the enemy and on -16 for the layer's scroll.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackground54Sways(void)
{
    u16 step, shift;

    if (rd16(enemy_crumbling) == 0) {
        return;
    }
    step = (rd16(battle_clock) & 0x0007) << 1;
    shift = rd16(crumble_tremble + step);
    wr16(animation_a_scroll_x, shift + 0xFFF0);
    wr16(enemy_left_x, shift + 0x0010);
}

/*
 * @routine C2:B170 BattleGfxBackground46Colours
 * WHAT IT DOES: The frame's work for background 46: lets colours 1 to 8 of its first and
 * third palette go round.
 * HOW: Writes each eight twice in a row, then takes eight from a place that moves on by one
 * every eight frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackground46Colours(void)
{
    u16 v, from;

    for (u16 i = 0; i != ALL_8; i += 2) {
        v = rd16(background_colours_now + 2 + i);
        wr16(cycled_colours + i, v);
        wr16(cycled_colours + 16 + i, v);
        v = rd16(background_colours_now + 66 + i);
        wr16(cycled_colours + 32 + i, v);
        wr16(cycled_colours + 48 + i, v);
    }
    from = ((rd16(battle_clock) >> 3) & 0x0007) << 1;
    for (u16 i = 0; i != ALL_8; i += 2) {
        wr16(background_colours_now + 2 + i, rd16(cycled_colours + from));
        wr16(background_colours_now + 66 + i, rd16(cycled_colours + 32 + from));
        from += 2;
    }
}

/*
 * @routine C2:B1AD BattleGfxBackground7Scrolls
 * WHAT IT DOES: The frame's work for background 7: scrolls it by 6 lines, always the same way.
 * HOW: Adds 6 to the scroll at $64B2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackground7Scrolls(void)
{
    wr16(shake_down, rd16(shake_down) + 6);
}

/*
 * @routine C2:B1B8 BattleGfxBackgroundRunsPast
 * WHAT IT DOES: The frame's work for backgrounds 15 and 33: lets them run past sideways.
 * HOW: Takes 4 from the scroll at $64B0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackgroundRunsPast(void)
{
    wr16(shake_across, rd16(shake_across) - 4);
}

/*
 * @routine C2:B1C3 BattleGfxBackground44Rattles
 * WHAT IT DOES: The frame's work for background 44: runs past sideways twice as fast, and
 * rattles up and down.
 * HOW: Takes 8 from the scroll at $64B0; a random number picks 0 to -3 from C2:B0C5 for the
 * one at $64B2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackground44Rattles(void)
{
    u16 across = rd16(shake_across) - 8;
    u16 pick;

    wr16(shake_across, across);
    pick = (BattleGfxLookRandom(across) & 0x03) << 1;
    wr16(shake_down, rd16(background_rattle + pick));
}

/*
 * @routine C2:B1E1 BattleGfxBackground31Scrolls
 * WHAT IT DOES: The frame's work for background 31: scrolls it by 6 lines and lets colours 1
 * to 8 of its first palette go round.
 * HOW: Writes the eight twice in a row, then takes eight from a place that moves on by one
 * every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackground31Scrolls(void)
{
    u16 v, from;

    for (u16 i = 0; i != ALL_8; i += 2) {
        v = rd16(background_colours_now + 2 + i);
        wr16(cycled_colours + i, v);
        wr16(cycled_colours + 16 + i, v);
    }
    wr16(shake_down, rd16(shake_down) + 6);
    from = ((rd16(battle_clock) >> 2) & 0x0007) << 1;
    for (u16 i = 0; i != ALL_8; i += 2) {
        wr16(background_colours_now + 2 + i, rd16(cycled_colours + from));
        from += 2;
    }
}

/*
 * @routine C2:B218 BattleGfxBackground13Colours
 * WHAT IT DOES: The frame's work for background 13: lets colours 1 to 4 and 5 to 8 of its
 * first palette go round, each four by themselves.
 * HOW: Writes each four twice in a row, then takes four from a place that moves back by one
 * every eight frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackground13Colours(void)
{
    u16 v, from;

    for (u16 i = 0; i != ALL_4; i += 2) {
        v = rd16(background_colours_now + 2 + i);
        wr16(cycled_colours + i, v);
        wr16(cycled_colours + 8 + i, v);
        v = rd16(background_colours_now + 10 + i);
        wr16(cycled_colours + 16 + i, v);
        wr16(cycled_colours + 24 + i, v);
    }
    from = (((rd16(battle_clock) >> 3) & 0x0003) ^ 0x0003) << 1;
    for (u16 i = 0; i != ALL_4; i += 2) {
        wr16(background_colours_now + 2 + i, rd16(cycled_colours + from));
        wr16(background_colours_now + 10 + i, rd16(cycled_colours + 16 + from));
        from += 2;
    }
}

/*
 * @routine C2:B258 BattleGfxBackgroundFrame
 * WHAT IT DOES: Puts out the background's colours for the frame and does what the background
 * has of its own each frame.
 * HOW: Copies the three palettes from $7EA0 to $EC11, then goes through a table by the
 * background's number at $ECB8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBackgroundFrame(void)
{
    for (u8 i = 0; i != 0x20; i += 2) {
        wr16(background_colours_now + i, rd16(background_palettes + i));
        wr16(background_colours_now + 32 + i, rd16(background_palettes + 32 + i));
        wr16(background_colours_now + 64 + i, rd16(background_palettes + 64 + i));
    }
    BattleGfxBackgroundFrameTable((u16)((rd16(battle_background_shown) & 0x003F) << 1));
}

/*
 * @routine C2:B442 BattleGfxColoursToOneTint
 * WHAT IT DOES: Takes the colour out of a stretch of the battle's palettes and leaves shades
 * of yellow, as bright as the colours were.
 * HOW: A third of the sum of red, green and blue becomes both the red and the green; blue
 * goes to 0. The hardware divides.
 * WAITS: no.
 * Entry: $18 the first byte at $7E00 to change, $1A the one after the last. Exit: 0.
 */
u16 BattleGfxColoursToOneTint(void)
{
    enum { PART = 0x001F };
    u16 i = rd16(display_scratch_5);
    u16 colour, sum;

    do {
        colour = rd16(battle_colours + i);
        wr16(display_scratch_1, colour);
        wr16(display_scratch_2, colour >> 5);
        wr16(display_scratch_3, (colour >> 10) & PART);
        sum = rd16(display_scratch_1) & PART;
        sum += rd16(display_scratch_3);
        wr16(display_scratch_3, sum);
        sum = rd16(display_scratch_2) & PART;
        sum += rd16(display_scratch_3);
        wr16(WRDIVL, sum);
        wr8(WRDIVB, 3);
        colour = rd16(RDDIVL);
        wr16(display_scratch_1, colour);
        colour = (u16)(colour << 5);
        colour |= rd16(display_scratch_1);
        wr16(battle_colours + i, colour);
        i += 2;
    } while (i != rd16(display_scratch_6));
    return 0;
}
