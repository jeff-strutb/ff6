/* anim_battler_steps.c: battle animations: moving a figure itself step by step. With it goes the place the slot starts
   from or, when its target is the one that moves, the place it is bound for. */
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"

typedef enum { MOVES_OWNER, MOVES_TARGET } WhoMoves;

/*
 * @routine C1:F568 BattleGfxAnimEndDownLeft
 * @routine C1:F591 BattleGfxAnimEndDown
 * @routine C1:F5BA BattleGfxAnimEndDownRight
 * @routine C1:F5E3 BattleGfxAnimEndLeft
 * @routine C1:F603 BattleGfxAnimEndRight
 * @routine C1:F62C BattleGfxAnimEndUpLeft
 * @routine C1:F655 BattleGfxAnimEndUp
 * @routine C1:F67E BattleGfxAnimEndUpRight
 * WHAT IT DOES: Moves the slot's starting place or its goal along with the figure. (In the original it went down when
 * the figure went up and to the right.)
 */
static void move_slot_end(WhoMoves who, s16 across, s16 down)
{
    if (who == MOVES_OWNER) {
        anim_slot->start_x += across;
        anim_slot->start_y += down;
    } else {
        anim_slot->end_x += across;
        anim_slot->end_y += down;
    }
}

/*
 * @routine C1:F4BB BattleGfxAnimBattlerTakesStep
 * @routine C1:F554 BattleGfxAnimEnemyDownLeft
 * @routine C1:F586 BattleGfxAnimEnemyDown
 * @routine C1:F5A6 BattleGfxAnimEnemyDownRight
 * @routine C1:F5D8 BattleGfxAnimEnemyLeft
 * @routine C1:F5F8 BattleGfxAnimEnemyRight
 * @routine C1:F618 BattleGfxAnimEnemyUpLeft
 * @routine C1:F64A BattleGfxAnimEnemyUp
 * @routine C1:F66A BattleGfxAnimEnemyUpRight
 * @routine C1:F69C BattleGfxAnimMemberDownLeft
 * @routine C1:F6B3 BattleGfxAnimMemberDown
 * @routine C1:F6C1 BattleGfxAnimMemberDownRight
 * @routine C1:F6D8 BattleGfxAnimMemberLeft
 * @routine C1:F6E6 BattleGfxAnimMemberRight
 * @routine C1:F6F4 BattleGfxAnimMemberUpLeft
 * @routine C1:F70B BattleGfxAnimMemberUp
 * @routine C1:F719 BattleGfxAnimMemberUpRight
 * WHAT IT DOES: Moves a member or an enemy a step, and the slot's place with him. When the slot faces the other way,
 * left and right change about.
 */
static void figure_takes_step(WhoMoves who, StepWay way, u8 distance)
{
    u8 figure = who == MOVES_OWNER ? anim_slot->owner : anim_slot->target;
    StepDots dots = step_dots(way, anim_slot->facing != 0);
    s16 across = (s16)(dots.x * distance);
    s16 down = (s16)(dots.y * distance);

    if (figure_is_enemy(figure)) {
        enemy_figures[enemy_of(figure)].left_x += across;
        enemy_figures[enemy_of(figure)].top_y += down;
    } else if (figure_is_member(figure)) {
        member_figures[figure].shift_x += across;
        member_figures[figure].leap_y += down;
    }
    move_slot_end(who, across, down);
}

/*
 * @routine C1:F489 BattleGfxAnimStepTarget
 * WHAT IT DOES: Script command: moves the figure the slot is aimed at a step.
 */
void BattleGfxAnimStepTarget(void)
{
    figure_takes_step(MOVES_TARGET, step_way(anim_script[0]), step_distance(anim_script[0]));
}

/*
 * @routine C1:F4A4 BattleGfxAnimStepOwner
 * @routine C1:F4AF BattleGfxAnimOwnerTakesStep
 * WHAT IT DOES: Script command: moves the figure the slot belongs to a step.
 */
void BattleGfxAnimStepOwner(void)
{
    figure_takes_step(MOVES_OWNER, step_way(anim_script[0]), step_distance(anim_script[0]));
}

/* A step of the slot's pictures; in the figure's first slot he moves as well. */
static void hop_step(StepWay way, u8 distance)
{
    if ((anim_slot - anim_slots) % SLOTS_EACH == 0) {
        figure_takes_step(MOVES_OWNER, way, distance);
    }
    BattleGfxAnimTakeStep(way, distance);
}

/*
 * @routine C1:F730 BattleGfxAnimHopForward
 * WHAT IT DOES: Script command: one of the eight steps of the hop by which a party member who has just left his place
 * comes forward: three dots to the left each time, and up or down. In Magitek armour there is no hop, only a dot to the
 * left.
 */
void BattleGfxAnimHopForward(void)
{
    enum { HOP_STEPS = 8, AHEAD = 3, AHEAD_IN_ARMOUR = 1 };
    static const struct { StepWay way; u8 distance; } hop[HOP_STEPS] = {
        { SLOT_STEP_UP, 3 }, { SLOT_STEP_UP, 3 }, { SLOT_STEP_UP, 2 }, { SLOT_STEP_UP, 1 },
        { SLOT_STEP_UP, 0 }, { SLOT_STEP_DOWN, 2 }, { SLOT_STEP_DOWN, 3 }, { SLOT_STEP_DOWN, 4 }
    };
    u8 owner = anim_slot->owner;
    u8 number = anim_script[0];

    if (!figure_is_member(owner) || !member_figures[owner].stepped_out) {
        return;
    }
    if (member_in_armour(owner)) {
        hop_step(SLOT_STEP_LEFT, AHEAD_IN_ARMOUR);
        return;
    }
    hop_step(hop[number].way, hop[number].distance);
    hop_step(SLOT_STEP_LEFT, AHEAD);
}
