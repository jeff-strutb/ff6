/* Small things the battle display needs from the frame: its end, the pad, other banks. */
#include "ff6.h"

/*
 * @routine C1:1A24 BattleGfxWaitFrame
 * WHAT IT DOES: Waits until the battle's frame interrupt has done its work once.
 * HOW: Raises $0047, which the interrupt clears.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWaitFrame(void)
{
    inc8(battle_frame_wait);
    while (rd8(battle_frame_wait) != 0) {
    }
}

/*
 * @routine C1:1B85 BattleGfxReadPad
 * WHAT IT DOES: Reads the pad for the battle's menus, once a frame.
 * HOW: The menu program reads it; $0201 tells it whose command menu is open, so that a
 * second player's characters answer to the second pad. The two words it leaves at $0004
 * and $000A change places. $6268 gets the buttons of the first word (A, B, X, Y, L, R,
 * Select, Start) only in the frame they go down, against $6266 from the frame before, and
 * the four directions as they are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxReadPad(void)
{
    enum { BUTTONS = 0xF0F0, DIRECTIONS = 0x0F0F };
    u16 pressed, other, bits;

    wr8(menu_operand, rd8(menu_member) & 3);
    MenuDoorButtonsMember();
    pressed = rd16(battle_pad_repeating);
    other = rd16(battle_pad_bare);
    wr16(battle_pad_repeating, other);
    wr16(battle_pad_bare, pressed);
    wr16(battle_pad_pressed, pressed);
    bits = (u16)~rd16(battle_pad_before);
    bits &= rd16(battle_pad_pressed);
    wr16(battle_pad_pressed, bits & BUTTONS);
    bits = pressed & DIRECTIONS;
    wr16(battle_pad_pressed, bits | rd16(battle_pad_pressed));
    wr16(battle_pad_before, pressed);
}

/*
 * @routine C1:1BC7 BattleGfxDrawRoundWindow
 * WHAT IT DOES: Calls C2:D8DD, which works out the lines of a round window for an
 * animation, from its size at $9613.
 * HOW: A far call, for callers in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: what C2:D8DD hands back.
 */
u16 BattleGfxDrawRoundWindow(void)
{
    return BattleGfxRoundWindowFar();
}

/*
 * @routine C1:1BCC BattleGfxDrawTriangleWindow
 * WHAT IT DOES: Calls C2:DA6D, which works out the lines of a three cornered window for an
 * animation, from its corners at $615B, $615D and $615F.
 * HOW: A far call, for callers in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: what C2:DA6D hands back.
 */
u16 BattleGfxDrawTriangleWindow(void)
{
    return BattleGfxTriangleWindowFar();
}
