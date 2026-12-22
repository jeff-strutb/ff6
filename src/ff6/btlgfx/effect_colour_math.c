/* What the attacks' screen effects set for the whole screen: which layers are added to
   which, and the edges of the windows line by line. */
#include "ff6.h"

/* Bits of the layers the colours are changed on, as CGADSUB takes them. */
enum { LAYER_1 = 0x01, LAYER_2 = 0x02, LAYER_3 = 0x04, HALF = 0x40 };

/* The same bits name what lies on the second screen; this one is the sprites there. */
enum { SPRITES = 0x10 };

/* Adds the second screen, made of `second`, to the layers `changed`. CGWSEL gets 2: the
   second screen is added and not the fixed colour. */
static u16 blend(u8 changed, u8 second)
{
    wr16(display_scratch_1, W(changed, 0x02));
    return BattleGfxSetColourMathFar(second);
}

/*
 * @routine C2:EA54 BattleGfxWaitLine160
 * WHAT IT DOES: Waits until the picture is drawn as far as line 160, so that a change of
 * the screen shows as little as may be.
 * HOW: Reads the line counter: STAT78 puts it back to its low byte, SLHV latches it.
 * WAITS: for line 160 or a later one.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWaitLine160(void)
{
    u8 line;

    do {
        (void)rd8(STAT78);
        (void)rd8(SLHV);
        line = rd8(OPVCT);
    } while (line < 0xA0);
}

/*
 * @routine C2:F178 BattleGfxOpenWindowLines
 * WHAT IT DOES: Opens the window over almost the whole width for a number of lines.
 * HOW: Edges 8 and 247 for each line in the table at $9A21, and $6197 asks for the table
 * to be taken over.
 * WAITS: no.
 * Entry: the number of lines times 4. Exit: nothing.
 */
void BattleGfxOpenWindowLines(u16 size)
{
    u16 at = 0;

    wr16(display_scratch_1, size);
    do {
        wr16(effect_window_lines + at, 0xF708);
        at += 4;
    } while (at != rd16(display_scratch_1));
    inc8(window_restore_asked);
}

/*
 * @routine C2:F96E BattleGfxBlend3With1
 * WHAT IT DOES: Adds layer 1 to layer 3.
 * HOW: Hands the two numbers of the colour arithmetic to C1:AFFD, like all of its kind.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend3With1(void)
{
    (void)blend(LAYER_3, LAYER_1);
}

/*
 * @routine C2:F97A BattleGfxBlendHalf13With2Sprites
 * WHAT IT DOES: Mixes layers 1 and 3 half and half with layer 2 and the sprites.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlendHalf13With2Sprites(void)
{
    (void)blend(HALF | LAYER_1 | LAYER_3, SPRITES | LAYER_2);
}

/*
 * @routine C2:F986 BattleGfxBlend3With12
 * WHAT IT DOES: Adds layers 1 and 2 to layer 3.
 * HOW: As C2:F96E. Nothing calls it.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend3With12(void)
{
    (void)blend(LAYER_3, LAYER_1 | LAYER_2);
}

/*
 * @routine C2:F992 BattleGfxBlend1With2
 * WHAT IT DOES: Adds layer 2 to layer 1.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend1With2(void)
{
    (void)blend(LAYER_1, LAYER_2);
}

/*
 * @routine C2:F99E BattleGfxBlend1With3Sprites
 * WHAT IT DOES: Adds layer 3 and the sprites to layer 1.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend1With3Sprites(void)
{
    (void)blend(LAYER_1, SPRITES | LAYER_3);
}

/*
 * @routine C2:F9AA BattleGfxBlend3With2Sprites
 * WHAT IT DOES: Adds layer 2 and the sprites to layer 3.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend3With2Sprites(void)
{
    (void)blend(LAYER_3, SPRITES | LAYER_2);
}

/*
 * @routine C2:F9B6 BattleGfxBlendHalf1With3Sprites
 * WHAT IT DOES: Mixes layer 1 half and half with layer 3 and the sprites.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlendHalf1With3Sprites(void)
{
    (void)blend(HALF | LAYER_1, SPRITES | LAYER_3);
}

/*
 * @routine C2:F9C2 BattleGfxBlend2With3
 * WHAT IT DOES: Adds layer 3 to layer 2.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend2With3(void)
{
    (void)blend(LAYER_2, LAYER_3);
}

/*
 * @routine C2:F9CE BattleGfxBlend13With2Sprites
 * WHAT IT DOES: Adds layer 2 and the sprites to layers 1 and 3.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend13With2Sprites(void)
{
    (void)blend(LAYER_1 | LAYER_3, SPRITES | LAYER_2);
}

/*
 * @routine C2:F9DA BattleGfxBlendHalf1With2Sprites
 * WHAT IT DOES: Mixes layer 1 half and half with layer 2 and the sprites.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlendHalf1With2Sprites(void)
{
    (void)blend(HALF | LAYER_1, SPRITES | LAYER_2);
}

/*
 * @routine C2:F9E6 BattleGfxBlend3WithSprites
 * WHAT IT DOES: Adds the sprites to layer 3.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend3WithSprites(void)
{
    (void)blend(LAYER_3, SPRITES);
}

/*
 * @routine C2:F9F2 BattleGfxBlend2WithSprites
 * WHAT IT DOES: Adds the sprites to layer 2.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: $10, the layers of the second screen, which one effect goes on to
 * use as a number of frames.
 */
u8 BattleGfxBlend2WithSprites(void)
{
    return LO(blend(LAYER_2, SPRITES));
}

/*
 * @routine C2:F9FE BattleGfxBlendHalf1WithSprites
 * WHAT IT DOES: Mixes layer 1 half and half with the sprites.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlendHalf1WithSprites(void)
{
    (void)blend(HALF | LAYER_1, SPRITES);
}

/*
 * @routine C2:FA0A BattleGfxBlend3With1Sprites
 * WHAT IT DOES: Adds layer 1 and the sprites to layer 3.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend3With1Sprites(void)
{
    (void)blend(LAYER_3, SPRITES | LAYER_1);
}

/*
 * @routine C2:FA16 BattleGfxBlend1With3
 * WHAT IT DOES: Adds layer 3 to layer 1.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: as C1:AFFD, 4 in the low byte.
 */
u16 BattleGfxBlend1With3(void)
{
    return blend(LAYER_1, LAYER_3);
}

/*
 * @routine C2:FA22 BattleGfxBlend1With2Sprites
 * WHAT IT DOES: Adds layer 2 and the sprites to layer 1.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend1With2Sprites(void)
{
    (void)blend(LAYER_1, SPRITES | LAYER_2);
}

/*
 * @routine C2:FA2E BattleGfxBlend1WithSprites
 * WHAT IT DOES: Adds the sprites to layer 1.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend1WithSprites(void)
{
    (void)blend(LAYER_1, SPRITES);
}

/*
 * @routine C2:FA3A BattleGfxBlend3With12Sprites
 * WHAT IT DOES: Adds layers 1 and 2 and the sprites to layer 3.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend3With12Sprites(void)
{
    (void)blend(LAYER_3, SPRITES | LAYER_1 | LAYER_2);
}

/*
 * @routine C2:FA46 BattleGfxBlend12WithSprites
 * WHAT IT DOES: Adds the sprites to layers 1 and 2.
 * HOW: As C2:F96E.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlend12WithSprites(void)
{
    (void)blend(LAYER_1 | LAYER_2, SPRITES);
}

/*
 * @routine C2:FA52 BattleGfxShutWindowsFar
 * WHAT IT DOES: Shuts the effect's windows, for callers in bank C1.
 * HOW: Calls C2:FA56.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxShutWindowsFar(void)
{
    return BattleGfxShutWindows();
}

/*
 * @routine C2:FA56 BattleGfxShutWindows
 * WHAT IT DOES: Shuts the effect's window on every line.
 * HOW: A left edge of 255 and a right one of 0, for 151 lines, both in the table that is
 * sent ($9A21, four bytes a line) and in the one the shapes are worked out in ($961F, two
 * bytes a line). $6197 asks for the table to be taken over.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxShutWindows(void)
{
    enum { LINES = 151 };

    for (u16 line = 0; line != LINES; line++) {
        wr8(effect_window_lines + line * 4, 0xFF);
        wr8(window_shape_edges + line * 2, 0xFF);
        wr8(effect_window_lines + 1 + line * 4, 0);
        wr8(window_shape_edges + 1 + line * 2, 0);
    }
    inc8(window_restore_asked);
    return 0;
}
