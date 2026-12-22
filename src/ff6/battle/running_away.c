/* Running from battle: who has run far enough, and when the party leaves. */
#include "ff6.h"

/*
 * @routine C2:5BD0 BattleRunCheckByClock
 * WHAT IT DOES: Now and then lets those who have run far enough leave.
 * HOW: Only while the player holds the run buttons ($2F45). If bit 1 of $B1 says there
 * is no escape, the act is queued at once whoever is ready; otherwise only one round of
 * the clock in eight looks.
 * WAITS: no.
 * Entry: x is passed on to the queue. Exit: nothing.
 */
void BattleRunCheckByClock(u8 x)
{
    u8 escape;

    if (rd8(party_running) == 0) {
        BattleRunDone();
        return;
    }
    escape = rd8(battle_marks);
    if (escape & 0x02) {
        (void)BattleRunQueue(escape, x);
        return;
    }
    if (rd8(clock_tick) & 0x70) {
        BattleRunDone();
        return;
    }
    (void)BattleRunIfReady(0, x);
}

/*
 * @routine C2:5BE2 BattleRunIfReady
 * WHAT IT DOES: Queues the escape if the player is running and somebody is ready.
 * HOW: The ready ones are in the mask at $3A38. There is no running in the arena
 * ($3A97).
 * WAITS: no.
 * Entry: a its high byte is only passed on, x goes to the queue. Exit: a, as the queue
 * leaves it if the act is queued.
 */
u16 BattleRunIfReady(u16 a, u8 x)
{
    u8 last = 0;

    if (rd8(party_running) != 0 && rd8(ready_to_run) != 0) {
        last = rd8(colosseum_match);
        if (last == 0) {
            return BattleRunQueue(W(HI(a), last), x);
        }
    }
    BattleRunDone();
    return W(HI(a), last);
}

/*
 * @routine C2:5BF1 BattleRunQueue
 * WHAT IT DOES: Queues the act of leaving, once.
 * HOW: Bit 2 of $B0 says that it waits already. Command $2A.
 * WAITS: no.
 * Entry: a its high byte is only passed on, x goes to the queue. Exit: a, as the queue
 * leaves it if the act is queued.
 */
u16 BattleRunQueue(u16 a, u8 x)
{
    enum { ESCAPE_WAITS = 0x04, ACT_ESCAPE = 0x2A };
    u8 flags = rd8(battle_start_marks);

    wr8(battle_start_marks, flags | ESCAPE_WAITS);
    if (flags & ESCAPE_WAITS) {
        BattleRunDone();
        return W(HI(a), ESCAPE_WAITS);
    }
    return BattleActNow(ACT_ESCAPE, x);
}

/*
 * @routine C2:5C1A BattleRunDone
 * WHAT IT DOES: Nothing: where the checks for running end.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRunDone(void)
{
}

/*
 * @routine C2:5C1B BattleRunProgress
 * WHAT IT DOES: Lets a party member run a little further, and marks him ready when he
 * has run far enough.
 * HOW: Only party members, while the run buttons are held, who are neither gone nor in
 * $3A40. The way is as long as the monsters make it ($3A3B); if it is nothing the member
 * is ready and the escape is queued. Otherwise $3D70 grows by a random part of $3D71
 * plus 1 until it reaches that. The sum wraps at 256.
 * WAITS: no.
 * Entry: x the battler. Exit: nothing.
 */
void BattleRunProgress(u8 x)
{
    u8 out, speed, step, way;

    if (x >= 8 || rd8(party_running) == 0) {
        BattleRunProgressDone();
        return;
    }
    out = rd8(members_gone);
    out |= rd8(party_as_enemies);
    if (out & rd8(battler_bit + x)) {
        BattleRunProgressDone();
        return;
    }
    if (rd8(run_distance) == 0) {
        BattleRunReady(x);
        (void)BattleRunIfReady(0, x);
        return;
    }
    speed = rd8(run_speed + x);
    step = (u8)(LO(BattleRandomBelow(speed)) + 1);
    way = (u8)(step + rd8(run_progress + x));
    wr8(run_progress + x, way);
    if (way < rd8(run_distance)) {
        BattleRunProgressDone();
        return;
    }
    BattleRunReady(x);
}

/*
 * @routine C2:5C4D BattleRunReady
 * WHAT IT DOES: Marks a party member as ready to leave.
 * HOW: Sets his bit in $3A38.
 * WAITS: no.
 * Entry: x the member's slot times 2. Exit: nothing.
 */
void BattleRunReady(u8 x)
{
    set8(ready_to_run, rd8(battler_bit + x));
    BattleRunProgressDone();
}

/*
 * @routine C2:5C53 BattleRunProgressDone
 * WHAT IT DOES: Nothing: where the run of one member ends.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRunProgressDone(void)
{
}
