/* frame_step.c: one frame of the battle's display in its main program. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"

/* The battle's rules get their turn, unless a scene holds the battle. */
static void let_battle_run(void)
{
    if (!battle_held) {
        BattleDoorTimePasses();
    }
}

/*
 * @routine C1:01FB BattleGfxFrameStepFull
 * WHAT IT DOES: The display's main step: lets one frame pass, with the members' figures brought in line with what the
 * battle's rules say of them, the menus moved on and beaten enemies taken away. Then the battle may go on.
 */
Flow BattleGfxFrameStepFull(void)
{
    enum { WAITING, MENUS, ENEMIES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WAITING:
        if (BattleGfxWaitFrame() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxTakePartyState();
        step->at = MENUS;
        // fall through
    case MENUS:
        if (BattleGfxWindowCommandStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxShowStatusPicture();
        BattleGfxOpenNextMenu();
        BattleGfxPartyWindowStep();
        BattleGfxShowCountdown();
        step->at = ENEMIES;
        // fall through
    case ENEMIES:
        if (BattleGfxEnemiesFall() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxReportFacing();
        let_battle_run();
    }
    return flow_done();
}

/*
 * @routine C1:022A BattleGfxFrameStep
 * @routine C1:0226 BattleGfxFrameStepFar
 * WHAT IT DOES: Lets one frame pass while an animation or a scene has the display. The menus go on, and the battle may.
 */
Flow BattleGfxFrameStep(void)
{
    enum { WAITING, MENUS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case WAITING:
        if (BattleGfxWaitFrame() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = MENUS;
        // fall through
    case MENUS:
        if (BattleGfxWindowCommandStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxOpenNextMenu();
        BattleGfxPartyWindowStep();
        BattleGfxShowCountdown();
        BattleGfxReportFacing();
        let_battle_run();
    }
    return flow_done();
}
