/* Who acts and at whom: what the display program reads from an action's result entry. */
#include "ff6.h"

/* An action has a command of a few bytes at the pointer $76 and a result entry of
   16 bytes at the pointer $78, both in bank $7E. Members are numbered 0 to 3, enemies
   from 4 on; where the two must be told apart, $80 is set for an enemy. */
enum { FIRST_ENEMY = 4, IS_ENEMY = 0x80, BLOWS = 10 };

static u8 command_byte(u16 at)
{
    return rd8(AT(0x7E, rd16(display_command_pointer)) + at);
}

static u8 result_byte(u16 at)
{
    return rd8(AT(0x7E, rd16(display_action_pointer)) + at);
}

/*
 * @routine C1:AA9E BattleGfxPickTargetFar
 * WHAT IT DOES: Finds the first target of the action, for callers in bank C2.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: A as C1:AAA2 leaves it, the target in $12.
 */
u16 BattleGfxPickTargetFar(u16 a)
{
    return BattleGfxPickTarget(a);
}

/*
 * @routine C1:AAA2 BattleGfxPickTarget
 * WHAT IT DOES: Finds the first target of the action.
 * HOW: When $62D1 says that the result entry is a list of blows, from that list;
 * otherwise from the target bits at $613D and $613E.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: A as the routine chosen leaves it; the target
 * in $12.
 */
u16 BattleGfxPickTarget(u16 a)
{
    u8 blow_list = rd8(blow_list_on);

    a = W(HI(a), blow_list);
    if (blow_list != 0) {
        return BattleGfxPickBlowTarget(a);
    }
    return BattleGfxWhoIsAimedAt(a);
}

/*
 * @routine C1:AAAA BattleGfxFindBlowsActor
 * WHAT IT DOES: Finds who strikes, for an action that is a list of blows.
 * HOW: The entry's bytes 14 and 15 have a bit for the member or the enemy who acts. The
 * first bit set gives the number; an enemy counts from 4 and has bit 7 set.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: the actor in A's low byte.
 */
u16 BattleGfxFindBlowsActor(u16 a)
{
    u8 bits = result_byte(0x0E);

    if (bits != 0) {
        return BattleGfxNumberOfBit(W(HI(a), bits));
    }
    bits = result_byte(0x0F);
    a = BattleGfxNumberOfBit(W(HI(a), bits));
    return W(HI(a), (u8)(LO(a) + FIRST_ENEMY) | IS_ENEMY);
}

/*
 * @routine C1:AAC0 BattleGfxPickBlowTarget
 * WHAT IT DOES: For an action that is a list of blows, notes in $6140 who acts.
 * HOW: With $62D0 set one battler strikes every blow, and the entry names him. Without it
 * each blow of the list has a striker of its own: the first place of the list that is
 * used gives the striker, and what stands there the target, which goes to $12. A list
 * with nothing in it counts as striker 0 and target 0.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: the actor in A.
 */
u16 BattleGfxPickBlowTarget(u16 a)
{
    u16 blow;
    u8 target = 0;

    if (rd8(one_striker) != 0) {
        a = BattleGfxFindBlowsActor(a);
        wr8(animation_actor, LO(a));
        return a;
    }
    for (blow = 0; blow < BLOWS; blow++) {
        target = result_byte(blow);
        if (!(target & 0x80)) {
            break;
        }
    }
    if (blow == BLOWS) {
        target = 0;
        blow = 0;
    }
    if (target >= FIRST_ENEMY) {
        target |= IS_ENEMY;
    }
    wr8(display_scratch_2, target);
    wr8(animation_actor, (u8)blow);
    return blow;
}

/*
 * @routine C1:AB64 BattleGfxReadTargets
 * WHAT IT DOES: Takes the action's targets from its result entry.
 * HOW: Byte 2 has a bit for each member and goes to $613D, byte 3 a bit for each enemy
 * and goes to $613E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxReadTargets(void)
{
    wr8(aimed_members, result_byte(2));
    wr8(aimed_enemies, result_byte(3));
}

/*
 * @routine C1:AB73 BattleGfxScriptClearActorPose
 * WHAT IT DOES: Display commands 14 and 22 to 26: clears $61BB in the display record of
 * the member the command names. An enemy has no such record and nothing happens.
 * HOW: The member's number times 32 leads to his record.
 * WAITS: no.
 * Entry: A's high byte, which is 0. Exit: nothing.
 */
void BattleGfxScriptClearActorPose(u16 a)
{
    u8 member = command_byte(1);

    if (member >= FIRST_ENEMY) {
        return;
    }
    wr8(member_act_pose + W(HI(a), (member & 3) << 5), 0);
}

/*
 * @routine C1:AB88 BattleGfxClearActorPose
 * WHAT IT DOES: Clears $61BB in the display record of the member who acts, as the result
 * entry names him. For an enemy nothing happens.
 * HOW: The member's number times 32 leads to his record.
 * WAITS: no.
 * Entry: A's high byte is kept. Exit: A is 0 for a member, the number for an enemy.
 */
u16 BattleGfxClearActorPose(u16 a)
{
    u8 actor = result_byte(1);

    if (actor >= FIRST_ENEMY) {
        return W(HI(a), actor);
    }
    wr8(member_act_pose + W(HI(a), actor << 5), 0);
    return 0;
}

/*
 * @routine C1:B017 BattleGfxSetActorPose
 * WHAT IT DOES: Puts $30 into $61BD of the acting member's display record, the value
 * every record gets when an effect takes the screen.
 * HOW: Asks who acts; an enemy is left alone.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: A's low byte is $30, or the enemy's number.
 */
u16 BattleGfxSetActorPose(u16 a)
{
    u8 actor;

    a = BattleGfxWhoActs(a);
    actor = rd8(display_scratch_1);
    if (actor & IS_ENEMY) {
        return W(HI(a), actor);
    }
    wr8(member_priority + W(HI(a), actor << 5), 0x30);
    return W(HI(a), 0x30);
}

/*
 * @routine C1:B868 BattleGfxMarkActorDone
 * WHAT IT DOES: After a member's action, counts up his byte at $61AE, by which the
 * party's figures are moved. Nothing happens for an enemy, or while $62A4 forbids it.
 * HOW: Asks who acts and adds one to the byte of that member.
 * WAITS: no.
 * Entry: A's high byte is handed on. Exit: A's low byte is $62A4, or the enemy's number.
 * X is kept.
 */
u16 BattleGfxMarkActorDone(u16 a)
{
    u16 member;
    u8 actor, forbidden;

    a = BattleGfxWhoActs(a);
    actor = rd8(display_scratch_1);
    if (actor & IS_ENEMY) {
        return W(HI(a), actor);
    }
    member = W(HI(a), actor & 3);
    forbidden = rd8(action_not_counted);
    if (forbidden == 0) {
        inc8(member_stepped_out + member);
    }
    return W(HI(a), forbidden);
}
