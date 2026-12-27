/* running_away.c: running from battle: who has run far enough, and when the party leaves. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefkas_side.h"

bool party_running;
u8 run_speed[MEMBERS];
bool escape_waits;

/*
 * @routine C2:5BF1 BattleRunQueue
 * WHAT IT DOES: Puts the act of leaving in line, once.
 */
static void queue_escape(void)
{
    if (!escape_waits) {
        escape_waits = true;
        BattleActNow(COMMAND_RUN_AWAY, 0);
    }
}

/*
 * @routine C2:5BD0 BattleRunCheckByClock
 * WHAT IT DOES: Now and then lets those who have run far enough leave.
 * HOW: Only while the party runs, once in eight rounds of the clock. Where there is no running the act is put in line
 * at once, whoever is ready: it says so.
 */
void BattleRunCheckByClock(void)
{
    enum { TICKS_A_ROUND = 16, ROUNDS = 8 };

    if (!party_running) {
        return;
    }
    if (battle_marks.no_running) {
        queue_escape();
    } else if (clock_tick / TICKS_A_ROUND % ROUNDS == 0) {
        BattleRunIfReady();
    }
}

/*
 * @routine C2:5BE2 BattleRunIfReady
 * WHAT IT DOES: Has the party leave if it runs and somebody has run far enough. Nobody runs from the arena.
 */
void BattleRunIfReady(void)
{
    if (party_running && ready_to_run != 0 && !colosseum_match) {
        queue_escape();
    }
}

/*
 * @routine C2:5C1B BattleRunProgress
 * @routine C2:5C4D BattleRunReady
 * WHAT IT DOES: Lets a member run a little further, and marks him ready when he has run far enough.
 * HOW: How far that is, the monsters make out; where it is no distance at all he is ready and the party leaves at once.
 */
void BattleRunProgress(u8 battler)
{
    BattlerSet bit;

    if (battler >= MEMBERS || !party_running) {
        return;
    }
    bit = battler_bit(battler);
    if ((bit & members_gone) || !BattleMemberRuns(battler)) {
        return;
    }
    if (run_distance == 0) {
        ready_to_run |= members_of(bit);
        BattleRunIfReady();
        return;
    }
    battlers[battler].run_progress += (u8)(BattleRandomBelow(run_speed[battler]) + 1);
    if (battlers[battler].run_progress >= run_distance) {
        ready_to_run |= members_of(bit);
    }
}
