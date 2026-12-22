/* A battler's turn: the next action is taken from his queue, carried out, and remembered for Mimic. */
#include "ff6.h"

enum {
    CMD_MIMIC = 0x12,
    CMD_JUMP = 0x16,
    CMD_X_MAGIC = 0x17,
    CMD_MAGITEK = 0x1D,
    CMD_ORDINARY_END = 0x1E,    /* commands from here on are not the player's */
    CMD_SCRIPT = 0x1F,          /* the battler acts on his own: a monster's script, or chance */
    NOTHING = 0xFF,             /* end of a queue, no battler */
    FIRST_MONSTER = 8           /* battlers are numbered by twos, the four members first */
};

/*
 * @routine C2:00E4 BattleTurnJumpLand
 * WHAT IT DOES: A battler who jumped earlier has his turn while still in the air: he is marked as
 * in the air again and sent back to wait for his gauge.
 * HOW: Puts his bits back in the set at $3F2C, sets flag 8 and clears flag $20 of $3AA0, starts
 * the wait at $3AB5 again and puts him on the list of full gauges.
 * WAITS: no.
 * Entry: A his two bits, X the battler. Exit: nothing.
 */
void BattleTurnJumpLand(u16 a, u8 x)
{
    u8 flags;

    set16(battlers_off_ground, a);
    flags = rd8(fighter_marks + x);
    flags |= 0x08;
    flags &= 0xDF;
    wr8(fighter_marks + x, flags);
    wr8(turn_wait + x, 0);
    BattleQueueGetReady(x);
}

/* A battler told to act on his own does so at random, not by script, in the arena, while somebody
   has him charmed, and when he is berserk or confused. */
static bool acts_at_random(u8 battler)
{
    if (rd8(colosseum_match) != 0) {
        return true;
    }
    if (!(rd8(charmed_by + battler) & 0x80)) {
        return true;
    }
    return (rd8(fighter_states_1 + 1 + battler) & 0x30) != 0;
}

/*
 * The end of a turn. If the battler still has an action in his queue he keeps
 * the turn, his number at $3406; if not, or if flag $10 of $3A46 ends it
 * whatever is queued, his gauge starts from the beginning. With flag 8 of $3AA0
 * clear a gauge of $FF at $3219 stays $FF and any other goes up by one. The
 * wait before the next action goes to $FF and the display is told.
 */
static void close_turn(u8 battler)
{
    u8 ended;

    set8(battle_start_marks, 0xA0);
    ended = rd8(aim_exceptions);
    wr8(aim_exceptions, ended & 0xEF);
    if (!(ended & 0x10) && rd8(turn_queue + battler) != NOTHING) {
        wr8(turn_battler, battler);
        BattleTurnDone();
        return;
    }
    if (!(rd8(fighter_marks + battler) & 0x08)) {
        if (inc8(fighter_gauge + battler) == 0) {
            dec8(fighter_gauge + battler);
        }
    }
    wr8(act_wait + battler, 0xFF);
    wr8(turn_wait + battler, 0);
    clear8(battle_start_marks, 0x80);
    (void)BattleTurnShowEnd();
}

/*
 * @routine C2:00F9 BattleTurnTake
 * WHAT IT DOES: A battler's turn: takes the first action of his queue and carries it out. A
 * monster's turn first has its script, or chance, put real actions in the queue.
 * HOW: The queue's head is at $32CC, each entry's next at $3184 (an entry that names itself is the
 * last, and then the battler's Quick turns at $3402 go down by one). Command $1F is taken off the
 * queue and replaced by what the script or chance gives, and the queue is looked at again. Mimic is
 * replaced by what is remembered. A battler with flags $50 of $3AA0 keeps his action and is only
 * marked. If he is in the battle at all (flag 1) the action is carried out and remembered for
 * Mimic, and then the turn is closed. The original pushes the loop's address first, so every way
 * out goes on with the battle loop.
 * WAITS: as the action's display does.
 * Entry: X the battler; A's high byte goes on to the action, Y is only carried through. Exit: as
 * the battle loop.
 */
struct r_a16_y8 BattleTurnTake(u16 a, u8 x, u8 y)
{
    u8 battler = x;
    u8 high = HI(a);                /* A's high byte, which goes on to the action */
    u8 flags;

    wr8(turn_battler, rd8(turn_battler) >> 1 | 0x80);
    for (;;) {
        u8 entry, row, command, next;
        u16 action;

        wr8(act_shown_kind, CMD_MIMIC);
        wr8(command_given, CMD_MIMIC);
        entry = rd8(turn_queue + battler);
        if (entry & 0x80) {
            break;
        }
        row = (u8)(entry << 1);
        y = row;
        if (rd8(action_command + row) == CMD_MIMIC) {
            BattleMimicRecall(battler, row);
        }
        action = BattleActionLoad(battler, row, true);
        command = LO(action);
        high = HI(action);

        if (command == CMD_SCRIPT) {
            BattleQueueDropFirst(battler);
            if (acts_at_random(battler)) {
                high = HI(BattleMonsterActAtRandom(battler));
            } else {
                struct r_a16_y8 script = BattleMonsterScriptRun(battler);
                high = HI(script.a);
                y = script.y;
            }
            continue;
        }
        if (command == CMD_JUMP) {
            u16 bits = rd16(battler_bit + battler);
            u16 in_air = rd16(battlers_off_ground);
            wr16(battlers_off_ground, (u16)(in_air & ~bits));
            if (!(in_air & bits)) {
                BattleTurnJumpLand(bits, battler);
                return BattleLoop(y);
            }
        }

        entry = rd8(turn_queue + battler);
        y = entry;
        next = rd8(action_next + entry);
        if (next == rd8(turn_queue + battler)) {
            clear8(battle_marks, 0x80);
            next = NOTHING;
            if (battler == rd8(quick_battler) && dec8(quick_turns) == 0) {
                wr8(quick_battler, NOTHING);
            }
        }
        if (rd8(fighter_marks + battler) & 0x50) {
            BattleTurnFlagSet(0x80, battler);
            return BattleLoop(y);
        }
        wr8(action_next + entry, NOTHING);
        wr8(turn_queue + battler, next);
        high = NOTHING;
        break;
    }

    flags = rd8(fighter_marks + battler);
    flags = (u8)((flags & 0xD7) | 0x40);
    wr8(fighter_marks + battler, flags);
    if (flags & 0x01) {
        struct r_a16_y8 done;

        set8(battler_requests + battler, 0x04);
        flags = rd8(battler_turn_bits + battler) | 0x80;
        wr8(battler_turn_bits + battler, flags);
        done = BattleCarryOutCommand(W(high, flags), battler);
        y = done.y;
        (void)BattleMimicRemember(done.a, battler);
    }
    close_turn(battler);
    return BattleLoop(y);
}

/*
 * @routine C2:01D8 BattleTurnDone
 * WHAT IT DOES: Nothing: the return that two routines share.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTurnDone(void)
{
}

/*
 * @routine C2:01D9 BattleMimicRecall
 * WHAT IT DOES: Puts the action remembered for Mimic in the place of a Mimic in the queue.
 * HOW: A remembered Jump (at $3F28) goes first; otherwise what is at $3F20, and then, if a second
 * action was remembered at $3F24 (an X-Magic after the first), that one joins the queue as well, with
 * flag $40 of $B1 set. Command $12, Mimic itself, stands for nothing remembered.
 * WAITS: no.
 * Entry: X the battler, Y the row of the queue tables. Exit: nothing.
 */
void BattleMimicRecall(u8 x, u8 y)
{
    if (rd8(mimic_jump_command) == CMD_JUMP) {
        wr16(action_command + y, rd16(mimic_jump_command));
        wr16(action_targets + y, rd16(mimic_jump_targets));
        return;
    }
    wr16(action_command + y, rd16(mimic_action));
    wr16(action_targets + y, rd16(mimic_targets));
    if (rd8(mimic_second_action) == CMD_MIMIC) {
        BattleTurnDone();
        return;
    }
    wr16(action_to_queue, rd16(mimic_second_action));
    wr16(act_targets, rd16(mimic_second_targets));
    set8(battle_marks, 0x40);
    (void)BattleActTurn(x);
}

/*
 * @routine C2:021E BattleMimicRemember
 * WHAT IT DOES: Remembers a party member's action, for a Mimic that may follow.
 * HOW: Only commands that the table at CF:FE00 marks with flag 2. Any such action forgets the
 * remembered Jump. X-Magic goes to the second place at $3F24 and leaves the first alone;
 * everything else goes to the first at $3F20 and empties the second.
 * WAITS: no.
 * Entry: X the battler, A carried through. Exit: A.
 */
u16 BattleMimicRemember(u16 a, u8 x)
{
    if (x < FIRST_MONSTER) {
        u8 value = rd8(command_given);
        a = W(HI(a), value);
        if (value < CMD_ORDINARY_END) {
            value = rd8(command_data + value * 2u);
            a = W(HI(a), value);
            if (value & 0x02) {
                wr8(mimic_jump_command, CMD_MIMIC);
                if (rd8(command_given) == CMD_X_MAGIC) {
                    wr16(mimic_second_action, rd16(command_given));
                    a = rd16(targets_kept);
                    wr16(mimic_second_targets, a);
                } else {
                    wr8(mimic_second_action, CMD_MIMIC);
                    wr16(mimic_action, rd16(command_given));
                    a = rd16(targets_kept);
                    wr16(mimic_targets, a);
                }
            }
        }
    }
    return a;
}

/*
 * @routine C2:0267 BattleTurnShowEnd
 * WHAT IT DOES: Has the display play what was written for it, closed by its end marks.
 * HOW: Writes the script $0D, $FF in the first two lines at $2D6E and makes request 4.
 * WAITS: as the display's request does.
 * Entry: nothing. Exit: A as the request leaves it.
 */
u16 BattleTurnShowEnd(void)
{
    wr8(display_script, 0x0D);
    wr8(display_script + 4, 0xFF);
    return BattleDisplayCall(0x04);
}

/*
 * @routine C2:0276 BattleActionLoad
 * WHAT IT DOES: Brings an action from the queue tables to where it is carried out, and turns an
 * imp's command into Fight if imps cannot give it.
 * HOW: Targets to $B8, command and attack to $B5 and $3A7C, magic points to $3A4C. On a battler's own
 * turn (the carry; counterattacks and forced actions come with it clear) a command below $1D loses
 * the targets chosen before if his bit is set at $3A4A. An imp's command that the table at CF:FE00
 * does not let imps give (flag 4) becomes Fight against one of the same targets, taken at random.
 * WAITS: no.
 * Entry: X the battler, Y the row of the queue tables, the carry whether this is his own turn. Exit:
 * A's low byte the command as it was queued, over it the attack or a leftover of the draw.
 */
u16 BattleActionLoad(u8 x, u8 y, bool c)
{
    u16 action;
    u8 command, high;

    wr16(act_targets, rd16(action_targets + y));
    action = rd16(action_command + y);
    wr16(command_given, action);
    wr16(act_shown_kind, action);
    command = LO(action);
    high = HI(action);

    if (c && command < CMD_MAGITEK) {
        u8 bit = rd8(battler_bit + x);
        u8 old = rd8(members_changed);
        wr8(members_changed, (u8)(old & ~bit));
        if (old & bit) {
            wr8(act_targets, 0);
            wr8(act_targets + 1, 0);
        }
    }
    wr8(act_mp_cost, rd8(action_mp_cost + y));

    if (rd8(fighter_states_1 + x) & 0x20) {
        u8 number = rd8(act_shown_kind);
        if (number < CMD_ORDINARY_END && !(rd8(command_data + number * 2u) & 0x04)) {
            u8 side = x >= FIRST_MONSTER;
            u8 targets;
            u16 one;
            wr8(act_mp_cost, 0);
            targets = rd8(DP(act_targets, side));
            targets &= rd8(party_as_enemies + side);
            wr8(DP(act_targets, side), targets);
            wr16(command_given, 0);
            wr16(act_shown_kind, 0);
            one = BattlePickOneBit(rd16(act_targets));
            wr16(act_targets, one);
            high = HI(one);
        }
    }
    return W(high, command);
}

/*
 * @routine C2:02DC BattleMonsterScriptRun
 * WHAT IT DOES: Runs the main part of a battler's script for one turn.
 * HOW: The script's place, what is remembered of it, and its counter go from the battler's own
 * places to $F0, $F2 and $F4, the interpreter runs, and the last two are put back.
 * WAITS: no.
 * Entry: X the battler. Exit: A, and Y as the interpreter leaves it.
 */
struct r_a16_y8 BattleMonsterScriptRun(u8 x)
{
    u16 resume;
    u8 step, y;

    wr16(script_asks_only, 0);
    wr16(battle_scratch_2, rd16(script_start + x));
    wr16(battle_scratch_3, rd16(script_resume + x));
    wr16(states_to_clear_1, rd16(script_resume_part + x));
    y = BattleScriptRun(x);
    resume = rd16(battle_scratch_3);
    wr16(script_resume + x, resume);
    step = rd8(states_to_clear_1 + 1);
    wr8(script_resume_part + x, step);
    return (struct r_a16_y8){ W(HI(resume), step), y };
}
