/* enemy_dissolve.c: enemies that come apart line by line and fade away. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"

/*
 * @routine C1:B05C BattleGfxSpreadLines
 * WHAT IT DOES: Moves half of the lines of layer 1 to one side and the others as far to the other.
 */
static void spread_lines(s16 shift)
{
    enum { HALF = 16 };

    for (u8 line = 0; line < HALF; line++) {
        layer_1_line_shifts[line].x = shift;
        layer_1_line_shifts[HALF + line].x = (s16)-shift;
    }
}

/*
 * @routine C1:B02A BattleGfxDarkenLayerColours
 * WHAT IT DOES: One step darker for 16 of the colours shown.
 */
void BattleGfxDarkenPalette(u16 first)
{
    for (u16 n = first; n < first + 16; n++) {
        battle_colours[n] = BattleGfxSubtractColour(battle_colours[n], same_amounts(1));
    }
}

/* One enemy of the six, if he is among those struck: drawn alone on layer 1, while the others alone stay figures. For
   32 frames the lines move by the sine of an angle that grows to a quarter turn. Then he is struck from those who are
   there. */
static Flow dissolve_one(u8 enemy, u8 struck)
{
    enum { START, ON_LAYER, DRAWN, COMING_APART, CLEARING };
    enum { AMPLITUDE = 16, QUARTER = 0x40, ANGLE_STEP = 2, SOUND = 0xBE, MIDDLE = 0x80 };
    struct { u8 angle; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if ((struck >> enemy & 1) == 0) {
            return flow_done();
        }
        BattleGfxDrawEnemiesOnLayer((u8)(1 << enemy));
        BattleGfxSetActorPose();
        step->at = ON_LAYER;
        // fall through
    case ON_LAYER:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = DRAWN;
        // fall through
    case DRAWN:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemies_drawn = (u8)~(1 << enemy);
        BattleGfxAskSound(SOUND, MIDDLE);
        step->at = COMING_APART;
        // fall through
    case COMING_APART:
        while (k->angle != QUARTER) {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            spread_lines(BattleGfxSineTimes(k->angle, AMPLITUDE));
            BattleGfxDarkenPalette(COLOURS_LAYER);
            k->angle += ANGLE_STEP;
        }
        spread_lines(0);
        enemies_in_battle &= enemies_shown & enemies_drawn;
        step->at = CLEARING;
        // fall through
    case CLEARING:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:AF57 BattleGfxDissolveEnemies
 * WHAT IT DOES: Makes the struck enemies vanish one after the other: each comes apart, the even lines to one side and
 * the odd ones to the other, while his colours go dark.
 */
Flow BattleGfxDissolveEnemies(void)
{
    enum { START, BEGUN, ONE_BY_ONE, AT_END, CLEARING };
    struct { u8 struck, enemy; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case START:
        BattleGfxEffectPummel();
        scroll_choice[0] = SCROLL_1_32_LINES;
        k->struck = monsters_of(shown_act->at.hit);
        draw_marked_enemies = true;
        step->at = BEGUN;
        // fall through
    case BEGUN:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = ONE_BY_ONE;
        // fall through
    case ONE_BY_ONE:
        while (k->enemy < MONSTERS) {
            if (dissolve_one(k->enemy, k->struck) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->enemy++;
        }
        step->at = AT_END;
        // fall through
    case AT_END:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLEARING;
        // fall through
    case CLEARING:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        animation_scroll_x = 0;
        animation_scroll_y = 0;
        BattleGfxFillColourArithmetic(&(LineBlend){ .layers = 0 }, 0);
        scroll_choice[0] = SCROLL_1_ONE_LINE;
    }
    return flow_done();
}
