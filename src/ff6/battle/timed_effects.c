/* What time does in battle: ailments that wear off, those that bite, and the doom that runs out. */
#include "ff6.h"

/* Commands the clock puts in the queue of acts. */
enum { ACT_AILMENT_BITES = 0x22, ACT_DOOM = 0x26, ACT_WEARS_OFF = 0x29, ACT_SEIZED = 0x2D };
/* What waits to happen at a battler's next turn of the clock, in $3E4C. */
enum { SAP_OR_REGEN_DUE = 0x08, POISON_DUE = 0x10 };

/*
 * @routine C2:5A83 BattleClockServeOne
 * WHAT IT DOES: One tick of the battle's clock. Each tick serves one of the ten battlers
 * or does one of six things for everybody.
 * HOW: The low 4 bits of the counter at $3A91 choose. 10 to 15 go through the table at
 * C2:5AFA. A battler who is there adds his speed at $3ADD to $3ADC and only goes on when
 * that wraps: a stopped one counts his stop down, and the last count lifts it. Otherwise
 * the doom count at $3B05 drops, and at 1 his doom is queued; then come the run from
 * battle, ailments that are due, timers that run out, and one of eight steps at C2:5AEA
 * by the count at $3AF0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClockServeOne(void)
{
    enum { BATTLERS = 10, HERE = 0x01, NO_TIME = 0x10 };
    u8 turn = rd8(clock_tick);
    u8 battler, speed, gauge, count, step;
    bool full = false;

    inc8(clock_tick);
    turn &= 0x0F;
    if (turn >= BATTLERS) {
        step = (u8)((turn - BATTLERS) << 1);
        BattleClockOtherStepTable(step, step);
        return;
    }

    battler = (u8)(turn << 1);
    if (!(rd8(fighter_marks + battler) & HERE)) {
        BattleClockDone();
        return;
    }
    gauge = rd8(battler_clock + battler);
    speed = rd8(battler_clock_speed + battler);
    wr8(battler_clock + battler, add8(gauge, speed, &full));
    if (!full) {
        BattleClockDone();
        return;
    }
    if (rd8(stop_timer + battler) != 0) {
        if (dec8(stop_timer + battler) != 0) {
            BattleClockDone();
            return;
        }
        BattleAilmentsWearOff(0x01, battler);
        return;
    }
    if (rd8(fighter_marks + battler) & NO_TIME) {
        BattleClockDone();
        return;
    }

    count = rd8(doom_timer + battler);
    if (count >= 2) {
        count--;
        wr8(doom_timer + battler, count);
        count--;
        if (count == 0) {
            BattleDoomQueue(battler);
        }
    }
    BattleRunProgress(battler);
    BattleTimedEffectQueue(battler);
    BattleAilmentsWearOff(0, battler);
    inc8(battler_clock_step + battler);
    step = (u8)((rd8(battler_clock_step + battler) & 7) << 1);
    BattleClockBattlerStepTable(step, battler);
}

/*
 * @routine C2:5AE8 BattleClockStepNone
 * WHAT IT DOES: Nothing, for the battler's steps that have nothing to do.
 * HOW: Puts the battler back in x and returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClockStepNone(void)
{
    BattleClockDone();
}

/*
 * @routine C2:5AE9 BattleClockDone
 * WHAT IT DOES: Nothing: the end of a tick, and three of the six common steps.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleClockDone(void)
{
}

/* Counts a timer down if it runs, and notes the ailment in $B8 when it runs out. */
static void run_down(u32 timer, u8 ailment)
{
    if (rd8(timer) != 0 && dec8(timer) == 0) {
        set8(act_targets, ailment);
    }
}

/*
 * @routine C2:5B06 BattleAilmentsWearOff
 * WHAT IT DOES: Counts down a battler's timed states and queues the end of those that
 * run out.
 * HOW: Bits in $B8 name them for command $29: bit 0 stop, 1 reflect ($3F0C), 2 freeze
 * ($3F0D), 3 sleep ($3CF9). Nothing is queued if no bit is set.
 * WAITS: no.
 * Entry: a bits set beforehand, x the battler. Exit: nothing.
 */
void BattleAilmentsWearOff(u8 a, u8 x)
{
    wr8(act_targets, a);
    run_down(reflect_timer + x, 0x02);
    run_down(freeze_timer + x, 0x04);
    run_down(sleep_timer + x, 0x08);
    if (rd8(act_targets) == 0) {
        BattleClockDone();
        return;
    }
    (void)BattleActNow(ACT_WEARS_OFF, x);
}

/*
 * @routine C2:5B3B BattlePoisonDue
 * WHAT IT DOES: Notes that the battler's poison is due to bite.
 * HOW: Sets bit 4 of $3E4C; step 2 of the eight.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattlePoisonDue(u8 y)
{
    set8(battler_act_marks + y, POISON_DUE);
}

/*
 * @routine C2:5B45 BattleSapDue
 * WHAT IT DOES: Notes that the battler's loss or gain of hit points over time is due.
 * HOW: Sets bit 3 of $3E4C; steps 0 and 4 of the eight.
 * WAITS: no.
 * Entry: y the battler. Exit: nothing.
 */
void BattleSapDue(u8 y)
{
    set8(battler_act_marks + y, SAP_OR_REGEN_DUE);
    BattleTimedEffectNone();
}

/*
 * @routine C2:5B4E BattleTimedEffectNone
 * WHAT IT DOES: Nothing: where the timed effects end that have nothing to do.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTimedEffectNone(void)
{
}

/*
 * @routine C2:5B4F BattleTimedEffectQueue
 * WHAT IT DOES: Queues the ailment that is due to bite a battler.
 * HOW: Bit 4 of $3AA1 says that one is waiting already. Poison goes first, then sap,
 * then regeneration, each as command $22 with the state's bit as its number. If none of
 * them is due and the battler holds somebody ($3358), command $2D is queued against the
 * one held.
 * WAITS: no.
 * Entry: x the battler. Exit: nothing.
 */
void BattleTimedEffectQueue(u8 x)
{
    enum { WAITING = 0x10, POISONED = 0x04, SAPPED = 0x40, REGENERATES = 0x02 };
    u8 due, state;

    if (rd8(fighter_marks_2 + x) & WAITING) {
        BattleTimedEffectNone();
        return;
    }
    due = rd8(battler_act_marks + x);
    if (due & (POISON_DUE | SAP_OR_REGEN_DUE)) {
        if (due & POISON_DUE) {
            wr8(battler_act_marks + x, (u8)(due & ~POISON_DUE));
            state = rd8(fighter_states_1 + x) & POISONED;
        } else {
            wr8(battler_act_marks + x, (u8)(due & ~SAP_OR_REGEN_DUE));
            state = rd8(fighter_states_1 + 1 + x);
            state |= rd8(battler_lasting_marks + x);
            state &= SAPPED;
            if (state == 0) {
                state = rd8(fighter_states_2 + x) & REGENERATES;
            }
        }
        if (state == 0) {
            BattleTimedEffectNone();
            return;
        }
        wr8(action_to_queue + 1, state);
        wr8(action_to_queue, ACT_AILMENT_BITES);
    } else {
        u8 held = rd8(seized_one + x);
        if (held & 0x80) {
            BattleTimedEffectNone();
            return;
        }
        wr16(act_targets, rd16(battler_bit + held));
        wr16(action_to_queue, ACT_SEIZED);
    }
    (void)BattleActAnswer(x);
    BattleTurnFlagSet(WAITING, x);
}

/*
 * @routine C2:5BAB BattleTurnFlagSet
 * WHAT IT DOES: Sets bits among a battler's turn flags.
 * HOW: The byte at $3AA1.
 * WAITS: no.
 * Entry: a the bits, x the battler. Exit: nothing.
 */
void BattleTurnFlagSet(u8 a, u8 x)
{
    set8(fighter_marks_2 + x, a);
}

/*
 * @routine C2:5BB2 BattleRouletteDoom
 * WHAT IT DOES: Queues the doom of the battler on whom the roulette has stopped.
 * HOW: The display leaves the battler's bit in the word at $2F42. Nothing is done if its
 * top bit is set, as in $FFFF for nobody. The last battler in the mask is taken, and the
 * word goes back to $FFFF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRouletteDoom(void)
{
    u8 battler;

    if (rd8(roulette_target + 1) & 0x80) {
        BattleTimedEffectNone();
        return;
    }
    battler = BattleSlotOfBit(rd16(roulette_target));
    wr16(roulette_target, 0xFFFF);
    BattleDoomQueue(battler);
}

/*
 * @routine C2:5BC7 BattleDoomQueue
 * WHAT IT DOES: Queues the act that dooms a battler.
 * HOW: Command $26 with spell $0D.
 * WAITS: no.
 * Entry: x the battler. Exit: nothing.
 */
void BattleDoomQueue(u8 x)
{
    enum { DOOM_SPELL = 0x0D };

    wr8(act_targets, DOOM_SPELL);
    (void)BattleActNow(ACT_DOOM, x);
}

/*
 * @routine C2:5BFC BattleTimersCount
 * WHAT IT DOES: Counts the battle's time and the time of each battler.
 * HOW: The word at $3A44, and the word at $3DC0 of everybody who is there and is neither
 * dead nor a statue.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTimersCount(void)
{
    enum { LAST_BATTLER = 18, HERE = 0x0001, DEAD_OR_STATUE = 0x00C0 };
    int battler;

    inc16(battle_time);
    for (battler = LAST_BATTLER; battler >= 0; battler -= 2) {
        if ((rd16(fighter_marks + battler) & HERE) && !(rd16(fighter_states_1 + battler) & DEAD_OR_STATUE)) {
            inc16(battler_time + battler);
        }
    }
    BattleRunDone();
}
