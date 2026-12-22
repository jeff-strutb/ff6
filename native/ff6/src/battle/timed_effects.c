/* timed_effects.c: what time does in battle: ailments that wear off, those that bite, and the doom that runs out. */
#include "battle/battle_rules.h"

u8 clock_tick;
u8 roulette_target = NOBODY;

/*
 * @routine C2:5BC7 BattleDoomQueue
 * WHAT IT DOES: Queues the act that dooms a battler.
 */
static void BattleDoomQueue(u8 battler)
{
    enum { SPELL_DOOM = 0x0D };

    act_operands[0] = SPELL_DOOM;
    BattleActNow(COMMAND_AIMED_SPELL, battler);
}

/*
 * @routine C2:5BB2 BattleRouletteDoom
 * WHAT IT DOES: Queues the doom of the battler on whom the roulette has stopped, once.
 */
static void BattleRouletteDoom(void)
{
    if (roulette_target != NOBODY) {
        u8 battler = roulette_target;

        roulette_target = NOBODY;
        BattleDoomQueue(battler);
    }
}

/* Counts a timer down if it runs. True when it has run out just now. */
static bool runs_out(u8 *timer)
{
    if (*timer == 0) {
        return false;
    }
    (*timer)--;
    return *timer == 0;
}

/* What COMMAND_STATUS_RUNS_OUT is given: the states that end. */
enum { ENDS_STOP = 0x01, ENDS_REFLECT = 0x02, ENDS_FREEZE = 0x04, ENDS_SLEEP = 0x08 };

/*
 * @routine C2:5B06 BattleAilmentsWearOff
 * WHAT IT DOES: Counts down a battler's timed states and queues the end of those that run out. stop_ends: that one has
 * run out already.
 */
static void BattleAilmentsWearOff(u8 battler, bool stop_ends)
{
    FighterTimers *timers = &fighters[battler].timers;
    u8 ends = stop_ends ? ENDS_STOP : 0;

    if (runs_out(&timers->reflect)) {
        ends |= ENDS_REFLECT;
    }
    if (runs_out(&timers->freeze)) {
        ends |= ENDS_FREEZE;
    }
    if (runs_out(&timers->sleep)) {
        ends |= ENDS_SLEEP;
    }
    if (ends != 0) {
        act_operands[0] = ends;
        BattleActNow(COMMAND_STATUS_RUNS_OUT, battler);
    }
}

/* What COMMAND_SLOW_DAMAGE is given: the state that bites, or heals. NO_BITE is the only one it is never given. */
enum { NO_BITE = 0, BITE_REGEN = 0x02, BITE_POISON = 0x04, BITE_SEIZURE = 0x40 };

/* Of poison, then of losing or gaining hit points, takes the one that is due off the battler's marks and says what it
   is by his states. */
static u8 take_due_bite(u8 battler)
{
    const Fighter *fighter = &fighters[battler];

    if (battler_act_marks[battler] & ACT_MARK_POISON_DUE) {
        battler_act_marks[battler] &= (u8)~ACT_MARK_POISON_DUE;
        return fighter->states & STATE_POISON ? BITE_POISON : NO_BITE;
    }
    battler_act_marks[battler] &= (u8)~ACT_MARK_SAP_OR_REGEN_DUE;
    if ((fighter->states & STATE_SEIZURE) || fighter->always_loses_hp) {
        return BITE_SEIZURE;
    }
    return fighter->states & STATE_REGEN ? BITE_REGEN : NO_BITE;
}

/*
 * @routine C2:5B4F BattleTimedEffectQueue
 * WHAT IT DOES: Queues the ailment that is due to bite a battler, unless one waits in his line already.
 * HOW: Poison goes first, then the loss or gain of hit points over time. If none of them is due and the battler holds
 * somebody, he draws hit points from him.
 */
static void BattleTimedEffectQueue(u8 battler)
{
    if (fighter_marks[battler] & MARK_AILMENT_QUEUED) {
        return;
    }
    if (battler_act_marks[battler] & (ACT_MARK_POISON_DUE | ACT_MARK_SAP_OR_REGEN_DUE)) {
        u8 bite = take_due_bite(battler);

        if (bite == NO_BITE) {
            return;
        }
        action_to_queue = (CommandChoice){ .command = COMMAND_SLOW_DAMAGE, .what = bite };
    } else {
        if (fighters[battler].ties.seized == NOBODY) {
            return;
        }
        act_targets = battler_bit(fighters[battler].ties.seized);
        action_to_queue = (CommandChoice){ .command = COMMAND_DRAIN_HELD, .what = 0 };
    }
    BattleActAnswer(battler);
    fighter_marks[battler] |= MARK_AILMENT_QUEUED;
}

/*
 * @routine C2:5BFC BattleTimersCount
 * WHAT IT DOES: Counts the battle's time and the time of each battler who is there and is neither dead nor stone.
 */
static void BattleTimersCount(void)
{
    battle_time++;
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        if ((fighter_marks[battler] & MARK_HERE) && BattleStatusNoneOf(battler, STATE_WOUND | STATE_PETRIFY)) {
            battler_time[battler]++;
        }
    }
}

/*
 * @routine C2:5B3B BattlePoisonDue
 * @routine C2:5B45 BattleSapDue
 * WHAT IT DOES: One of eight steps, one for each turn of the battler's clock: his poison is due to bite once in the
 * eight, his loss or gain of hit points twice.
 */
static void next_step(u8 battler)
{
    enum { STEPS = 8, STEP_POISON = 2, STEP_SAP = 0, STEP_SAP_AGAIN = 4 };

    fighters[battler].clock_step++;
    switch (fighters[battler].clock_step % STEPS) {
    case STEP_POISON:
        battler_act_marks[battler] |= ACT_MARK_POISON_DUE;
        break;
    case STEP_SAP:
    case STEP_SAP_AGAIN:
        battler_act_marks[battler] |= ACT_MARK_SAP_OR_REGEN_DUE;
        break;
    default:
        break;
    }
}

/* A battler who is there adds to his clock and is served when it has gone round. A stopped one only counts his stop
   down, and the last count ends it. Otherwise the doom's count drops, and at 1 it is over; then come running away,
   ailments that are due, timers that run out, and one of the eight steps. */
static void serve_battler(u8 battler)
{
    Fighter *fighter = &fighters[battler];
    bool served = fighter->clock + fighter->clock_speed > 0xFF;

    if (!(fighter_marks[battler] & MARK_HERE)) {
        return;
    }
    fighter->clock += fighter->clock_speed;
    if (!served) {
        return;
    }
    if (fighter->timers.stop != 0) {
        if (runs_out(&fighter->timers.stop)) {
            BattleAilmentsWearOff(battler, true);
        }
        return;
    }
    if (fighter_marks[battler] & MARK_STOPPED) {
        return;
    }
    if (fighter->timers.doom >= 2) {
        fighter->timers.doom--;
        if (fighter->timers.doom == 1) {
            BattleDoomQueue(battler);
        }
    }
    BattleRunProgress(battler);
    BattleTimedEffectQueue(battler);
    BattleAilmentsWearOff(battler, false);
    next_step(battler);
}

/*
 * @routine C2:5A83 BattleClockServeOne
 * WHAT IT DOES: One tick of the battle's clock. Of sixteen, each of the first ten serves one battler, and three of the
 * rest do something for everybody.
 */
void BattleClockServeOne(void)
{
    enum { TICKS = 16, TICK_ROULETTE = 10, TICK_TIMERS = 11, TICK_RUNNING = 15 };
    u8 tick = clock_tick % TICKS;

    clock_tick++;
    if (tick < BATTLERS) {
        serve_battler(tick);
    } else if (tick == TICK_ROULETTE) {
        BattleRouletteDoom();
    } else if (tick == TICK_TIMERS) {
        BattleTimersCount();
    } else if (tick == TICK_RUNNING) {
        BattleRunCheckByClock();
    }
}
