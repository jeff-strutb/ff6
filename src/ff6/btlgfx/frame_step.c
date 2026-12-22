/* One frame of the battle display outside the interrupt. */
#include "ff6.h"

/* The last part of a frame step. Unless the display holds the battle still, the
   battle program gets its turn. */
static u16 let_battle_run(u16 a)
{
    u8 held = rd8(battle_held);

    a = W(HI(a), held);
    if (held == 0) {
        a = BattleDoorTimePasses();
    }
    return a;
}

/*
 * @routine C1:01FB BattleGfxFrameStepFull
 * WHAT IT DOES: Request 1, and the display's main step: lets one frame pass, with the
 * party's figures brought up to date from what the battle program says of them.
 * HOW: Waits for the interrupt, then takes over the party's state, moves the menu on,
 * picks the figures' poses, opens a waiting menu, animates the menu's parts and the
 * palettes, handles changes among the enemies, gathers the state flags for the battle
 * program and lets it run unless $E9EF holds it.
 * WAITS: for the next frame interrupt.
 * Entry: nothing. Exit: A as the last step left it. X and Y are kept.
 */
u16 BattleGfxFrameStepFull(void)
{
    u16 a;

    BattleGfxWaitFrame();
    a = BattleGfxTakePartyState();
    a = BattleGfxWindowCommandStep(a);
    (void)BattleGfxShowStatusPicture(a);
    a = BattleGfxOpenNextMenu();
    a = BattleGfxPartyWindowStep(a);
    a = BattleGfxShowCountdown(a);
    BattleGfxEnemiesFall(a);
    a = BattleGfxReportFacing();
    return let_battle_run(a);
}

/*
 * @routine C1:0226 BattleGfxFrameStepFar
 * WHAT IT DOES: The short frame step for callers in other banks.
 * HOW: Calls it.
 * WAITS: for the next frame interrupt.
 * Entry: A is passed on. Exit: as C1:022A.
 */
u16 BattleGfxFrameStepFar(u16 a)
{
    return BattleGfxFrameStep(a);
}

/*
 * @routine C1:022A BattleGfxFrameStep
 * WHAT IT DOES: Lets one frame pass while an animation or a script has the display.
 * Menus go on working and the battle program may run.
 * HOW: The full step without taking over the party's state, the figures' poses and the
 * changes among the enemies.
 * WAITS: for the next frame interrupt.
 * Entry: A is passed on. Exit: A as the last step left it. X and Y are kept.
 */
u16 BattleGfxFrameStep(u16 a)
{
    BattleGfxWaitFrame();
    (void)BattleGfxWindowCommandStep(a);
    a = BattleGfxOpenNextMenu();
    a = BattleGfxPartyWindowStep(a);
    (void)BattleGfxShowCountdown(a);
    a = BattleGfxReportFacing();
    return let_battle_run(a);
}
