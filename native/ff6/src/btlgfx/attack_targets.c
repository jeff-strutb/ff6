/* attack_targets.c: who acts and at whom, as the record of the act has it. */
#include "btlgfx/btlgfx_acts.h"

u8 animation_actor;

/*
 * @routine C1:AAA2 BattleGfxPickTarget
 * @routine C1:AA9E BattleGfxPickTargetFar
 * WHAT IT DOES: The first target of the act: by the list of strokes, if the act is one, and otherwise by the set of
 * those aimed at.
 */
u8 BattleGfxPickTarget(void)
{
    return blow_list_on ? BattleGfxPickBlowTarget() : BattleGfxWhoIsAimedAt();
}

/*
 * @routine C1:AAC0 BattleGfxPickBlowTarget
 * WHAT IT DOES: For an act that is a list of strokes: the target of the first stroke; and it notes who acts.
 * HOW: With one_striker the record names him. Without it each has a stroke of his own: his number is that of the
 * stroke's place in the list. A list with nothing in it counts as member 0 striking at member 0.
 */
u8 BattleGfxPickBlowTarget(void)
{
    u8 place = 0;

    while (place < BATTLERS && shown_act->strokes.targets[place] >= BATTLERS) {
        place++;
    }
    animation_actor = one_striker ? BattleGfxWhoActs() : place < BATTLERS ? place : 0;
    return place < BATTLERS ? shown_act->strokes.targets[place] : 0;
}

/*
 * @routine C1:AB64 BattleGfxReadTargets
 * WHAT IT DOES: Takes over whom the act is aimed at from its record.
 */
void BattleGfxReadTargets(void)
{
    targets_aimed = shown_act->at.aimed;
}

/*
 * @routine C1:AB73 BattleGfxScriptClearActorPose
 * WHAT IT DOES: The order SHOW_POSE_ENDS: the member it names no longer holds the pose of a command.
 */
void BattleGfxScriptClearActorPose(void)
{
    if (shown_order->what < MEMBERS) {
        member_figures[shown_order->what].act_pose = 0;
    }
}

/*
 * @routine C1:AB88 BattleGfxClearActorPose
 * WHAT IT DOES: The same for the member who acts in the present record.
 */
void BattleGfxClearActorPose(void)
{
    if (shown_act->at.actor < MEMBERS) {
        member_figures[shown_act->at.actor].act_pose = 0;
    }
}

/*
 * @routine C1:B017 BattleGfxSetActorPose
 * WHAT IT DOES: Shows the acting member over all layers again.
 */
void BattleGfxSetActorPose(void)
{
    u8 actor = BattleGfxWhoActs();

    if (actor < MEMBERS) {
        member_figures[actor].priority = PRIORITY_OVER;
    }
}

/*
 * @routine C1:B868 BattleGfxMarkActorDone
 * WHAT IT DOES: Notes that the acting member has left his place, unless this act does not count.
 */
void BattleGfxMarkActorDone(void)
{
    u8 actor = BattleGfxWhoActs();

    if (actor < MEMBERS && !action_not_counted) {
        member_figures[actor].stepped_out = true;
    }
}
