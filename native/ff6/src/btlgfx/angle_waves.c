/* The swirl's two swings, and sine times a size. A full turn is 256 steps. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "data/field_frame_tables.h"

Swirl swirl;

/*
 * @routine C1:6B44 BattleGfxClearSwings
 * WHAT IT DOES: Puts the swirl's swings at rest: no size, and the angle across a quarter turn ahead of the one down.
 */
void BattleGfxClearSwings(void)
{
    enum { A_QUARTER_AHEAD = 0x40 };

    swirl = (Swirl){ .angle_x = A_QUARTER_AHEAD };
}

/*
 * @routine C1:6B96 BattleGfxSineTimesByte
 * @routine C2:DD1D BattleGfxScaledSine
 * WHAT IT DOES: Sine of an angle times a size, up to half the size either way.
 * HOW: The part behind the point is dropped, so that both ways reach equally far.
 */
s8 BattleGfxSineTimesByte(u8 angle, u8 size)
{
    s8 sine = sine_table[angle];

    if (sine < 0) {
        return (s8)-((-sine - 1) * size / 256);
    }
    return (s8)(sine * size / 256);
}

/*
 * @routine C1:6C64 BattleGfxSineTimes
 * @routine C1:6BCC BattleGfxMultiplyFraction
 * @routine C1:6BFF BattleGfxSineTimesByteForWaves
 * WHAT IT DOES: Sine of an angle times a size, up to the size itself. The cosine is had by adding a quarter turn,
 * 0x40, to the angle.
 */
s16 BattleGfxSineTimes(u8 angle, u8 size)
{
    enum { WHOLE = 0x8000 };            /* what a sine of 1 is in the table */
    s16 sine = sine_words[angle];

    if (sine < 0) {
        return (s16)-((-sine - 1) * size / WHOLE);
    }
    return (s16)(sine * size / WHOLE);
}
