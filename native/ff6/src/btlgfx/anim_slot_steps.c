/* anim_slot_steps.c: moving a slot's pictures step by step. */
#include "btlgfx/btlgfx_anim_slots.h"

/* One dot in one of the eight ways of a step. The ways are meant for a slot that faces as drawn; `turned` exchanges
   left and right. */
StepDots step_dots(StepWay way, bool turned)
{
    static const StepDots ways[8] = {
        [SLOT_STEP_DOWN_LEFT] = { -1, 1 }, [SLOT_STEP_DOWN] = { 0, 1 }, [SLOT_STEP_DOWN_RIGHT] = { 1, 1 },
        [SLOT_STEP_LEFT] = { -1, 0 }, [SLOT_STEP_RIGHT] = { 1, 0 },
        [SLOT_STEP_UP_LEFT] = { -1, -1 }, [SLOT_STEP_UP] = { 0, -1 }, [SLOT_STEP_UP_RIGHT] = { 1, -1 }
    };
    StepDots dots = ways[way];

    if (turned) {
        dots.x = (s8)-dots.x;
    }
    return dots;
}

/*
 * @routine C1:F395 BattleGfxAnimTakeStep
 * @routine C1:F3D5 BattleGfxAnimStepDownLeft
 * @routine C1:F3F0 BattleGfxAnimStepDown
 * @routine C1:F402 BattleGfxAnimStepDownRight
 * @routine C1:F41D BattleGfxAnimStepLeft
 * @routine C1:F42F BattleGfxAnimStepRight
 * @routine C1:F441 BattleGfxAnimStepUpLeft
 * @routine C1:F45C BattleGfxAnimStepUp
 * @routine C1:F46E BattleGfxAnimStepUpRight
 * WHAT IT DOES: Moves the slot's pictures so many dots one way, left and right exchanged when it faces the other way.
 */
void BattleGfxAnimTakeStep(StepWay way, u8 distance)
{
    StepDots dots = step_dots(way, anim_slot->facing != 0);

    anim_slot->x = (s16)(anim_slot->x + dots.x * distance);
    anim_slot->y = (s16)(anim_slot->y + dots.y * distance);
}

/*
 * @routine C1:F38A BattleGfxAnimStep
 * WHAT IT DOES: Script command: moves the slot's pictures the step that the parameter says.
 */
void BattleGfxAnimStep(void)
{
    BattleGfxAnimTakeStep(step_way(anim_script[0]), step_distance(anim_script[0]));
}

/*
 * @routine C1:F276 BattleGfxAnimStepIfNearHand
 * WHAT IT DOES: Script command: moves the slot a step if its owner is a party member whose side and striking hand are
 * alike.
 */
void BattleGfxAnimStepIfNearHand(void)
{
    if (anim_slot->owner < MEMBERS && member_figures[anim_slot->owner].facing_right == (anim_slot->hand != 0)) {
        BattleGfxAnimStep();
    }
}

/*
 * @routine C1:F2B5 BattleGfxAnimStepIfTargetUsual
 * WHAT IT DOES: Script command: moves the slot a step if its target is a party member who looks to the left.
 */
void BattleGfxAnimStepIfTargetUsual(void)
{
    if (anim_slot->target < MEMBERS && !member_figures[anim_slot->target].facing_right) {
        BattleGfxAnimStep();
    }
}

/*
 * @routine C1:F8B0 BattleGfxAnimPlaceOnStart
 * WHAT IT DOES: Script command: puts the slot's pictures back on the place they started from.
 */
void BattleGfxAnimPlaceOnStart(void)
{
    anim_slot->x = anim_slot->start_x;
    anim_slot->y = anim_slot->start_y;
    anim_script--;
}

/*
 * @routine C1:F8C7 BattleGfxAnimStartAsOwner
 * WHAT IT DOES: Script command: gives the slot the starting place of its owner's first slot, and puts its pictures
 * there.
 */
void BattleGfxAnimStartAsOwner(void)
{
    const AnimSlot *first = anim_slots_of(anim_slot->owner);

    anim_slot->start_x = first->start_x;
    anim_slot->start_y = first->start_y;
    BattleGfxAnimPlaceOnStart();
}
