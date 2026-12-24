/* battler_turn.c: a battler's turn: the next act is taken from his line, carried out, and remembered for Mimic. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefkas_pupil.h"

CommandChoice command_given;
BattlerSet act_targets;
u8 act_operands[2];
MimicMemory mimic;
u8 turn_battler;
bool turn_goes_on;
bool enemy_names_stale;
bool actor_steps_out;
BattlerSet battlers_off_ground;
u8 members_changed;

/*
 * @routine C2:00E4 BattleTurnJumpLand
 * WHAT IT DOES: A battler who jumps has his turn when he has only just left the ground: he is noted as in the air and
 * makes ready again. The turn after that he comes down.
 */
static void stay_in_air(u8 battler)
{
    battlers_off_ground |= battler_bit(battler);
    fighter_marks[battler] |= MARK_WAITS_TO_ACT;
    fighter_marks[battler] &= (u16)~MARK_WAIT_OVER;
    battlers[battler].act_wait_count %= 0x100;
    BattleQueueGetReady(battler);
}

/* A battler told to act by himself does so by chance, not by his script, in the arena, while somebody has him charmed,
   and when he is berserk or muddled. */
static bool acts_at_random(u8 battler)
{
    return colosseum_match || fighters[battler].ties.charmed_by != NOBODY
        || (fighters[battler].states & (STATE_BERSERK | STATE_MUDDLE));
}

/*
 * @routine C2:01D9 BattleMimicRecall
 * WHAT IT DOES: Puts the act remembered for Mimic in the place of a Mimic in line.
 * HOW: A jump goes before all. Else it is the last act, and the second spell of X-Magic, if there was one, joins the
 * line behind it and costs nothing. With nothing remembered it stays a Mimic, which does nothing.
 */
static void recall_for_mimic(u8 battler, WaitingAct *act)
{
    if (mimic.has_jump) {
        act->act = (CommandChoice){ COMMAND_JUMP, 0 };
        act->targets = mimic_jump_targets;
        return;
    }
    act->act = mimic.act;
    act->targets = mimic.targets;
    if (mimic.has_second) {
        action_to_queue = mimic.second_act;
        act_targets = mimic.second_targets;
        battle_marks.next_act_free = true;
        BattleActTurn(battler);
    }
}

/*
 * @routine C2:021E BattleMimicRemember
 * WHAT IT DOES: Remembers a member's act, for a Mimic that may follow. Only commands that can be mimicked; any such act
 * makes the jump before it forgotten.
 */
void BattleMimicRemember(u8 battler)
{
    if (battler >= MEMBERS || command_given.command >= COMMANDS_OF_PLAYERS
        || !command_data[command_given.command].can_be_mimicked) {
        return;
    }
    mimic.has_jump = false;
    if (command_given.command == COMMAND_X_MAGIC) {
        mimic.has_second = true;
        mimic.second_act = command_given;
        mimic.second_targets = targets_kept;
    } else {
        mimic.has_second = false;
        mimic.act = command_given;
        mimic.targets = targets_kept;
    }
}

/*
 * @routine C2:0276 BattleActionLoad
 * WHAT IT DOES: Makes a waiting act the one that is carried out.
 * HOW: One who has changed since he chose loses the targets of his own turn's act; others are found for him. An imp who
 * has a command that imps cannot give fights instead, against one of the same targets by chance. On his own side only
 * those who fight for the other one stay among them, so a monster's targets are never other monsters. The blow that a
 * stance of SwdTech promised is that Fight too, and the stance ends with it.
 */
u8 BattleActionLoad(u8 battler, u8 place, bool own_turn)
{
    const WaitingAct *act = &waiting_acts[place];
    u8 command = act->act.command;

    act_targets = act->targets;
    act_operands[0] = act->operands[0];
    act_operands[1] = act->operands[1];
    command_given = act->act;
    act_shown_kind = act->act.command;
    act_shown_number = act->act.what;
    act_mp_cost = act->mp_cost;

    if (own_turn && command < COMMAND_MAGITEK && (members_changed & members_of(battler_bit(battler)))) {
        members_changed &= (u8)~members_of(battler_bit(battler));
        act_targets = 0;
    }
    if (command < COMMANDS_OF_PLAYERS && !command_data[command].imps_can && (fighters[battler].states & STATE_IMP)) {
        BattlerSet own_side = battler < MEMBERS ? ALL_MEMBERS : ALL_MONSTERS;

        if (command == COMMAND_SWORDTECH) {
            battler_act_marks[battler] &= (u8)~ACT_MARK_RETORT;
        }
        act_mp_cost = 0;
        command_given = (CommandChoice){ COMMAND_FIGHT, 0 };
        act_shown_kind = COMMAND_FIGHT;
        act_shown_number = 0;
        act_targets = BattlePickOneBit(act_targets & (party_as_enemies | (BattlerSet)~own_side));
    }
    return command;
}

/*
 * @routine C2:02DC BattleMonsterScriptRun
 * WHAT IT DOES: Runs the script of a battler for one turn.
 */
void BattleMonsterScriptRun(u8 battler)
{
    BattleScriptRun(battler, &turn_script[battler], false);
}

/*
 * Takes the act for this turn out of the battler's line and loads it. False when he does nothing now: he jumps, or he
 * is held up and keeps his act for later. With nothing in line he has a turn, but his act shows nothing.
 */
static bool take_act(u8 battler)
{
    for (;;) {
        u8 first, command;

        act_shown_kind = SHOWN_NOTHING;
        command_given.command = COMMAND_MIMIC;
        first = turn_queue[battler];
        if (first == NO_ACT) {
            return true;
        }
        if (waiting_acts[first].act.command == COMMAND_MIMIC) {
            recall_for_mimic(battler, &waiting_acts[first]);
        }
        command = BattleActionLoad(battler, first, true);

        if (command == COMMAND_SCRIPT) {
            /* What the script or chance puts in line is then looked at in its turn. */
            BattleQueueDropFirst(&turn_queue[battler]);
            if (acts_at_random(battler)) {
                BattleMonsterActAtRandom(battler);
            } else {
                BattleMonsterScriptRun(battler);
            }
            continue;
        }
        if (command == COMMAND_JUMP) {
            if (!(battlers_off_ground & battler_bit(battler))) {
                stay_in_air(battler);
                return false;
            }
            battlers_off_ground &= (BattlerSet)~battler_bit(battler);
        }

        if (waiting_acts[first].next == first) {
            battle_marks.monster_strikes_first = false;
            if (battler == quick_battler) {
                quick_turns--;
                if (quick_turns == 0) {
                    quick_battler = NOBODY;
                }
            }
        }
        if (fighter_marks[battler] & (MARK_STOPPED | MARK_HELD)) {
            fighter_marks[battler] |= MARK_PASSED_OVER;
            return false;
        }
        BattleQueueDropFirst(&turn_queue[battler]);
        return true;
    }
}

/*
 * The act is done. With more acts in line the battler keeps the turn, unless something ends it; else his gauge begins
 * anew. True when the turn is over and its display is to be closed.
 */
static bool end_turn(u8 battler)
{
    enum { GAUGE_POINT = 0x100 };
    bool ends_early = turn_ends_early;

    turn_goes_on = true;
    enemy_names_stale = true;
    turn_ends_early = false;
    if (!ends_early && turn_queue[battler] != NO_ACT) {
        turn_battler = battler;
        return false;
    }
    if (!(fighter_marks[battler] & MARK_WAITS_TO_ACT) && battlers[battler].gauge < 0xFF * GAUGE_POINT) {
        battlers[battler].gauge += GAUGE_POINT;
    }
    act_wait[battler] = ACT_WAIT_NONE;
    battlers[battler].act_wait_count %= 0x100;
    turn_goes_on = false;
    return true;
}

/*
 * @routine C2:0267 BattleTurnShowEnd
 * WHAT IT DOES: Has the one who acted step back, which closes the display of a turn.
 */
Flow BattleTurnShowEnd(void)
{
    return BattleShowOneOrder((DisplayOrder){ .kind = SHOW_STEP_BACK });
}

/*
 * @routine C2:00F9 BattleTurnTake
 * WHAT IT DOES: A battler's turn: takes the first act of his line and carries it out.
 */
Flow BattleTurnTake(u8 battler)
{
    enum { START, ACTING, CLOSING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        turn_battler = NOBODY;
        if (!take_act(battler)) {
            return flow_done();
        }
        fighter_marks[battler] &= (u16)~(MARK_WAITS_TO_ACT | MARK_WAIT_OVER);
        fighter_marks[battler] |= MARK_HELD;
        if (fighter_marks[battler] & MARK_HERE) {
            battler_requests[battler] |= REQUEST_GAUGE_SPEED;
            battler_turn_marks[battler].jumping = false;
            step->at = ACTING;
        } else {
            /* One who has left the battle does not act, but his turn passes. */
            if (!end_turn(battler)) {
                return flow_done();
            }
            step->at = CLOSING;
        }
    }
    if (step->at == ACTING) {
        if (BattleCarryOutCommand(battler) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleMimicRemember(battler);
        BattlePupilFollows(battler);
        if (!end_turn(battler)) {
            return flow_done();
        }
        step->at = CLOSING;
    }
    if (BattleTurnShowEnd() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}
