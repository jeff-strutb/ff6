/* background_change.c: changing the battle's background in the middle of a battle. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

/*
 * @routine C1:BAC7 BattleGfxChangeBackground
 * @routine C1:BAC3 BattleGfxChangeBackgroundFar
 * WHAT IT DOES: Fades the background out, puts another in its place and fades that in.
 * HOW: Sixteen frames, each two steps darker than the one before, then the load, and fifteen frames lighter again;
 * last the new colours are there in full. What shook or ran on is at rest after it, and the lines move as the new
 * background's do.
 */
Flow BattleGfxChangeBackground(u8 background)
{
    enum { START, FADING_OUT, LOADING, FADING_IN, DARKEST = 30, SHADES = 2 };
    struct { u8 darker; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        BattleGfxKeepColours();
        BattleGfxAnimDarkenBackground(same_amounts(0));
        step->at = FADING_OUT;
        // fall through
    case FADING_OUT:
        while (true) {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (k->darker == DARKEST) {
                break;
            }
            k->darker += SHADES;
            BattleGfxAnimDarkenBackground(same_amounts(k->darker));
        }
        step->at = LOADING;
        // fall through
    case LOADING:
        if (BattleGfxLoadOtherBackground(background) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_background_shown = background;
        BattleGfxPickBackgroundScroll();
        shake_across = 0;
        shake_down = 0;
        BattleGfxAnimDarkenBackground(same_amounts(k->darker));
        step->at = FADING_IN;
        // fall through
    case FADING_IN:
        while (k->darker != 0) {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->darker -= SHADES;
            BattleGfxAnimDarkenBackground(same_amounts(k->darker));
        }
    }
    return flow_done();
}
