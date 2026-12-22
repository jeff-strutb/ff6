/* Changing the battle background in the middle of a battle. */
#include "ff6.h"

/* Shows the background's colours with `darker` taken off red, green and blue, for a frame. */
static u16 show_darker(u8 darker)
{
    u16 a;

    wr8(display_scratch_3, darker);
    wr8(display_scratch_4, darker);
    wr8(display_scratch_5, darker);
    a = BattleGfxAnimDarkenBackground().a;
    return BattleGfxFrameStep(a);
}

/*
 * @routine C1:BAC3 BattleGfxChangeBackgroundFar
 * WHAT IT DOES: Door to the background change for callers in other banks.
 * HOW: Calls it.
 * WAITS: for the frames of the two fades.
 * Entry: the new background's number. Exit: the high byte of A, the low one 0.
 */
u16 BattleGfxChangeBackgroundFar(u8 background)
{
    return BattleGfxChangeBackground(background);
}

/*
 * @routine C1:BAC7 BattleGfxChangeBackground
 * WHAT IT DOES: Fades the battle background out, puts another in its place and fades it
 * in.
 * HOW: Sixteen frames that take 0, 2, 4 up to 30 off each colour, the load, and fifteen
 * frames that take 30 down to 2 off. The colours are worked out from the clean copy at
 * $7C00. The number goes to $ECB8 and the shake of the screen is put back to 0.
 * WAITS: for a frame at each step, and for what the load waits for.
 * Entry: the new background's number. Exit: the high byte of A, the low one 0.
 */
u16 BattleGfxChangeBackground(u8 background)
{
    enum { DARKEST = 0x1E };
    u16 a = 0;
    u8 darker;

    (void)BattleGfxKeepColours();
    for (darker = 0; darker <= DARKEST; darker += 2) {
        (void)show_darker(darker);
    }
    BattleGfxLoadOtherBackground(background);
    wr8(battle_background_shown, background);
    wr16(shake_across, 0);
    wr16(shake_down, 0);
    for (darker = DARKEST; darker != 0; darker -= 2) {
        a = show_darker(darker);
    }
    return W(HI(a), 0);
}
