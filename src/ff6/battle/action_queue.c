/* A battler's queue of actions: taking entries out, filling it, and how long each action is waited for. */
#include "ff6.h"

enum {
    CMD_MAGIC = 0x02,
    CMD_RAGE = 0x10,
    CMD_DANCE = 0x13,
    CMD_X_MAGIC = 0x17,
    CMD_MAGITEK = 0x1D,
    CMD_ORDINARY_END = 0x1E,
    CMD_SCRIPT = 0x1F,
    NOTHING = 0xFF,
    FIRST_MONSTER = 8
};

/*
 * @routine C2:0301 BattleQueueDropFirst
 * WHAT IT DOES: Takes the first action out of a battler's queue, if there is one.
 * HOW: The head is at $32CC. Its next at $3184 becomes the head; an entry that names itself was the
 * last and leaves $FF. The freed entry gets $FF as its next. Counterattacks have their head one byte
 * further on, and are reached with the battler's number plus one.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleQueueDropFirst(u8 x)
{
    u8 entry = rd8(turn_queue + x);
    u8 next;

    if (entry & 0x80) {
        return;
    }
    next = rd8(action_next + entry);
    if (next == rd8(turn_queue + x)) {
        next = NOTHING;
    }
    wr8(turn_queue + x, next);
    wr8(action_next + entry, NOTHING);
}

/* Goes through the actions already in a queue and sets each one's targets and the wait. Gives the
   last entry. */
static u8 prepare_queued(u8 battler, u8 entry)
{
    for (;;) {
        u8 row = (u8)(entry << 1);
        wr16(act_targets, rd16(action_targets + row));
        BattleActionWaitAndTargets(rd16(action_command + row), battler);
        wr16(action_targets + row, rd16(act_targets));
        if (entry == rd8(action_next + entry)) {
            return entry;
        }
        entry = rd8(action_next + entry);
    }
}

/*
 * @routine C2:031C BattleGaugeFullChooseAction
 * WHAT IT DOES: What happens when a battler's gauge is full: his queue is put in order, or filled
 * if it is empty. A monster gets the command to run its script. A member with a script runs it. A
 * member who dances, rages or rides Magitek armour gets such an attack at random, and one with no
 * will of his own a command and attack at random.
 * HOW: A wait of $FF at $322C becomes 0. Flags 5 of $3E4C go, and flag 2 of $3AA1. Bit 7 of the
 * script's place at $3255 clear means a member has a script. X-Magic at random is given as two
 * actions, a first spell and then the spell already drawn.
 * WAITS: no.
 * Entry: X the battler, Y whatever the caller has there. Exit: Y, the caller's own where nothing
 * here changes it: a monster given its script, and a member in Magitek armour.
 */
u8 BattleGaugeFullChooseAction(u8 x, u8 y)
{
    u8 battler = x;
    u8 value, entry;
    u16 action;
    struct r_a16_y8 choice;

    wr8(act_targets, 0);
    wr8(act_targets + 1, 0);
    if (inc8(act_wait + battler) != 0) {
        dec8(act_wait + battler);
    }
    BattleDefendEnd(battler);
    clear8(battler_act_marks + battler, 0x05);

    if (battler >= FIRST_MONSTER) {
        entry = rd8(turn_queue + battler);
        if (entry & 0x80) {
            wr8(action_to_queue, CMD_SCRIPT);
            (void)BattleActTurn(battler);
            return y;
        }
        return prepare_queued(battler, entry);
    }

    value = rd8(battler_bit + battler);
    clear8(members_changed, value);
    if (!(rd8(script_start + 1 + battler) & 0x80)) {
        return BattleMonsterScriptRun(battler).y;
    }
    entry = rd8(turn_queue + battler);
    if (!(entry & 0x80)) {
        return prepare_queued(battler, entry);
    }

    if (rd8(fighter_states_2 + battler) & 0x01) {
        return BattleDanceAct(battler);
    }
    if (rd8(fighter_states_2 + 1 + battler) & 0x01) {
        return BattleRageAct(battler);
    }
    if (rd8(fighter_states_1 + battler) & 0x08) {
        BattleMagitekAtRandom(battler);
        return y;
    }

    choice = BattleCommandAtRandom(battler);
    action = choice.a;
    if (LO(action) == CMD_X_MAGIC) {
        /* the byte it may strike out on the stack is written over right after */
        u8 spell = BattleSpellAtRandom(battler, true, HI(action)).a;
        BattleActionWaitAndTargets(W(spell, CMD_MAGIC), battler);
        (void)BattleActTurn(battler);
        wr8(act_targets, 0);
        wr8(act_targets + 1, 0);
        choice.y = battler;
    }
    BattleActionWaitAndTargets(BattleRouletteOwnCommand(action), battler);
    (void)BattleActTurn(battler);
    return choice.y;
}

/*
 * @routine C2:03B9 BattleRouletteOwnCommand
 * WHAT IT DOES: Gives the lore Roulette (attack $8C) its own command: $0C, Lore, becomes $1E.
 * HOW: One compare of both bytes.
 * WAITS: no.
 * Entry: A the command, and over it the attack. Exit: the same, changed or not.
 */
u16 BattleRouletteOwnCommand(u16 a)
{
    return a == 0x8C0C ? 0x8C1E : a;
}

/*
 * @routine C2:03C6 BattleMagitekAtRandom
 * WHAT IT DOES: Queues a beam at random for a member in Magitek armour who does not obey.
 * HOW: Draws the attack and gives it command $1D.
 * WAITS: no.
 * Entry: X the battler. Exit: nothing.
 */
void BattleMagitekAtRandom(u8 x)
{
    BattleActionAdd(W(BattleBeamAtRandom().a, CMD_MAGITEK), x);
}

/*
 * @routine C2:03CE BattleRageAct
 * WHAT IT DOES: Queues the attack of a member in a rage.
 * HOW: Draws one of the rage's two attacks and gives it command $10.
 * WAITS: no.
 * Entry: X the battler. Exit: Y the battler.
 */
u8 BattleRageAct(u8 x)
{
    BattleActionAdd(W(BattleRageAttackAtRandom(x), CMD_RAGE), x);
    return x;
}

/*
 * @routine C2:03D7 BattleDanceAct
 * WHAT IT DOES: Queues the next step of a member who dances.
 * HOW: Draws one of the dance's four steps and gives it command $13.
 * WAITS: no.
 * Entry: X the battler. Exit: Y the battler.
 */
u8 BattleDanceAct(u8 x)
{
    BattleActionAdd(W(BattleDanceStepAtRandom(x).a, CMD_DANCE), x);
    return x;
}

/*
 * @routine C2:03DE BattleActionAdd
 * WHAT IT DOES: Sets an action's wait and targets and adds it to the battler's queue.
 * HOW: Two calls.
 * WAITS: no.
 * Entry: A the command, and over it the attack; X the battler. Exit: nothing.
 */
void BattleActionAdd(u16 a, u8 x)
{
    BattleActionWaitAndTargets(a, x);
    (void)BattleActTurn(x);
}

/*
 * @routine C2:03E4 BattleActionWaitAndTargets
 * WHAT IT DOES: Gets an action ready to be queued: the battler waits longer the slower the command,
 * and if no targets are chosen yet they are found.
 * HOW: Stores the action at $3A7A. The command's wait from C2:067B is added to $322C, which stops at
 * $FE. The attack's values are loaded, flag 4 goes out of the targeting flags at $BA, and with no
 * bits at $B8 $3A4E is cleared and targets are drawn. Commands from $1E on have neither wait nor
 * targets.
 * WAITS: no.
 * Entry: A the command, and over it the attack; X the battler. Exit: nothing.
 */
void BattleActionWaitAndTargets(u16 a, u8 x)
{
    u8 command = LO(a);

    wr8(action_to_queue, command);
    wr8(action_to_queue + 1, HI(a));
    if (command < CMD_ORDINARY_END) {
        bool carry = false;
        u8 wait = rd8(command_waits + command);

        wait = add8(wait, rd8(act_wait + x), &carry);
        if (carry || wait == 0xFF) {
            wait = 0xFE;
        }
        wr8(act_wait + x, wait);
        (void)BattleLoadCommand(a);
        clear8(act_aim_bits, 0x04);
        if (rd16(act_targets) == 0) {
            wr16(targets_spare, 0);
            BattleTargetsSettle(x);
        }
    }
}
