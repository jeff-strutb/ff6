/* answers.c: who still stands, and what battlers do in answer to an act: their scripts, retorts, counterattacks. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

BattlerSet battlers_here;
BattlerSet battlers_able;
BattlerSet party_enemies_standing;
u8 members_able_count;
u8 foes_able_count;
BattlerSet battlers_coming;
BattlerSet party_as_enemies;
u8 members_gone;
LastHit last_hit[BATTLERS];
u8 attacked_by[BATTLERS];
u8 suffered_command[BATTLERS];
u8 marked_target[BATTLERS];
BattlerSet answer_scripts_left;
BattlerSet fall_answers_given;
BattlerSet fell_just_now;
u8 answer_battler;

/* Whether a battler counts as standing. Notes him in battlers_here too, if he is there. One about to come counts
   unseen. */
static bool stands(u8 battler)
{
    const BattlerSet bit = battler_bit(battler);

    if (battlers_going & bit) {
        return false;
    }
    if (!(battlers_coming & bit)) {
        if (!(fighter_marks[battler] & MARK_HERE)) {
            return false;
        }
        battlers_here |= bit;
        if ((monsters_of(bit) & monsters_fallen)
            || (fighters[battler].states & (STATE_WOUND | STATE_PETRIFY | STATE_ZOMBIE))) {
            return false;
        }
    }
    return (battlers_in_play & bit) != 0;
}

/*
 * @routine C2:4AB9 BattleCountStanding
 * WHAT IT DOES: Finds out anew who is here and who stands, and how many on either side. Members who fight on the
 * monsters' side are counted with them.
 */
void BattleCountStanding(void)
{
    battlers_coming &= (BattlerSet)~battlers_going;
    battlers_here = battlers_coming;
    battlers_able = 0;
    party_enemies_standing = 0;
    for (u8 battler = 0; battler < BATTLERS; battler++) {
        const BattlerSet bit = battler_bit(battler);

        if (!stands(battler)) {
            continue;
        }
        if (battler < MEMBERS && (party_as_enemies & bit)) {
            party_enemies_standing |= bit;
        } else {
            battlers_able |= bit;
        }
    }
    members_able_count = BattleCountBits(battlers_able & ALL_MEMBERS);
    foes_able_count = BattleCountBits((battlers_able & ALL_MONSTERS) | party_enemies_standing);
}

/* Whether the answer that was just taken from its line may still be given. Not by a member who has got away, or who
   cannot act; nor by one of the party's side when nobody is left to fight. */
static bool may_answer(u8 battler)
{
    const BattlerSet bit = battler_bit(battler);

    if (act_shown_kind >= COMMANDS_OF_PLAYERS || battler >= MEMBERS) {
        return true;
    }
    if (members_gone & bit) {
        return false;
    }
    if (party_as_enemies & bit) {
        return true;
    }
    return foes_able_count != 0 && !(fighter_marks[battler] & (MARK_STOPPED | MARK_HELD));
}

/*
 * Whether a script may do no more than its last lines, those for when the battler falls. So it is if he fell and has
 * given his answer to that already, if he cannot act by himself, or if somebody else has Quick.
 */
static bool only_last_lines(u8 battler)
{
    const States cannot_act = STATE_BERSERK | STATE_MUDDLE | STATE_SLEEP | STATE_STOP | STATE_FREEZE;
    const BattlerSet bit = battler_bit(battler);

    if (fell_just_now & bit) {
        bool answered = (fall_answers_given & bit) != 0;

        fell_just_now &= (BattlerSet)~bit;
        fall_answers_given |= bit;
        if (answered) {
            return true;
        }
    } else if (quick_battler != NOBODY && battler != quick_battler) {
        return true;
    }
    return (fighters[battler].states_after_attack & cannot_act) || fighters[battler].ties.charmed_by != NOBODY;
}

/*
 * @routine C2:4BF4 BattleAnswerRunScript
 * WHAT IT DOES: Runs a battler's script for being attacked, once for each act. A monster that has come into the place
 * of the one that was to answer may have none.
 */
static void run_answer_script(u8 battler)
{
    if (!(answer_scripts_left & battler_bit(battler)) || answer_script[battler].start == NO_SCRIPT_STEP) {
        return;
    }
    answer_scripts_left &= (BattlerSet)~battler_bit(battler);
    BattleScriptRun(battler, &answer_script[battler], only_last_lines(battler));
}

/* Takes the next answer out of a battler's line and loads it. While it is a script that is run instead, which may put
   acts of its own in the line. False when the line is empty. */
static bool take_answer(u8 battler)
{
    for (;;) {
        u8 first = counter_queue[battler];
        u8 command;

        if (first == NO_ACT) {
            return false;
        }
        command = BattleActionLoad(battler, first, false);
        BattleQueueDropFirst(&counter_queue[battler]);
        if (command != COMMAND_SCRIPT) {
            return true;
        }
        run_answer_script(battler);
    }
}

/*
 * @routine C2:4B7B BattleAnswerTake
 * WHAT IT DOES: Takes the next answer to an act out of a battler's line and carries it out.
 * HOW: With more of them waiting the battler goes on answering. After the last one the display of it is closed, unless
 * it came in the middle of somebody's turn, which closes it.
 */
Flow BattleAnswerTake(u8 battler)
{
    enum { START, ACTING, DONE, CLOSING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        answer_battler = NOBODY;
        battle_marks.out_of_turn = true;
        if (!take_answer(battler)) {
            return flow_done();
        }
        step->at = DONE;
        if (may_answer(battler)) {
            battler_requests[battler] |= REQUEST_GAUGE_SPEED;
            step->at = ACTING;
        }
    }
    if (step->at == ACTING) {
        if (BattleCarryOutCommand(battler) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleMimicRemember(battler);
        step->at = DONE;
    }
    if (step->at == DONE) {
        if (counter_queue[battler] != NO_ACT) {
            answer_battler = battler;
            return flow_done();
        }
        if (turn_goes_on) {
            return flow_done();
        }
        step->at = CLOSING;
    }
    if (BattleTurnShowEnd() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/* Puts an answer in a battler's line. */
static void answer_with(BattleCommand command, u8 what, u8 battler)
{
    action_to_queue = (CommandChoice){ (u8)command, what };
    BattleActAnswer(battler);
}

/*
 * @routine C2:4CC3 BattleAnswerCharacter
 * WHAT IT DOES: A member's answer to a blow: the retort he stands ready for, against anybody; and against a monster an
 * attack by the dog that took the blow for him, or the counterattack of a relic.
 */
static void answer_blow(u8 member)
{
    enum { TECHNIQUE_RETORT = 0x56, ATTACKS_OF_DOG = 0xFC, RELIC_ANSWERS = 192 };       /* of 256 */
    const States kept_from_it = STATE_ZOMBIE | STATE_MAGITEK | STATE_PETRIFY | STATE_WOUND | STATE_MUDDLE | STATE_SLEEP
        | STATE_DANCE | STATE_STOP | STATE_FREEZE | STATE_CONTROLS | STATE_HIDDEN;

    if (battler_act_marks[member] & ACT_MARK_RETORT) {
        answer_with(COMMAND_SWORDTECH, TECHNIQUE_RETORT, member);
        return;
    }
    if (monsters_of(act_targets) == 0) {
        return;
    }
    if (member == dog_answers_for) {
        u8 chance = BattleRandomByte();

        /* One time in two, with either of its two attacks. */
        if (chance & 1) {
            answer_with(COMMAND_MAGIC, (u8)(ATTACKS_OF_DOG + (chance >> 1 & 1)), member);
            return;
        }
    }
    if ((members_unhurt & battler_bit(member)) || !(fighters[member].fight_relics & RELIC_COUNTERS)) {
        return;
    }
    if (BattleRandomByte() < RELIC_ANSWERS && BattleStatusNoneOf(member, kept_from_it)) {
        answer_with(COMMAND_FIGHT, 0, member);
    }
}

/* Has one battler answer the act, if there is reason to. */
static void ask_for_answer(u8 battler)
{
    const BattlerSet bit = battler_bit(battler);

    act_targets = 0;
    if (last_hit[battler].in_this_act && last_hit[battler].by != battler) {
        act_targets = battler_bit(last_hit[battler].by);
        fall_answers_given &= (BattlerSet)~bit;
    }
    if (!(fell_just_now & bit) && (battle_marks.out_of_turn || act_targets == 0)) {
        return;
    }
    if (answer_script[battler].start != NO_SCRIPT_STEP && counter_queue[battler] == NO_ACT) {
        answer_with(COMMAND_SCRIPT, 0, battler);
    } else if (battler < MEMBERS && (attack.flags_1 & ATTACK_PHYSICAL)) {
        answer_blow(battler);
    }
}

/*
 * @routine C2:4C5B BattleAnswersAsk
 * WHAT IT DOES: After an act, has everybody it hit or felled answer it: by his script if he has one for it and is not
 * answering already, any other member by a counterattack.
 * HOW: The answer is aimed at who hit him. Hitting oneself gives nobody to answer. One who has not fallen answers only
 * when he was hit, and nobody answers an answer. Fallen monsters come first, so that they are gone before anybody else
 * acts.
 */
void BattleAnswersAsk(void)
{
    const BattlerSet fallen = battlers_from(0, monsters_fallen);

    if (!answers_allowed) {
        return;
    }
    for (int turn = 0; turn < 2; turn++) {
        const BattlerSet asked = turn == 0 ? fallen : (BattlerSet)~fallen;

        for (int battler = BATTLERS - 1; battler >= 0; battler--) {
            if ((asked & battler_bit((u8)battler)) && (fighter_marks[battler] & MARK_HERE)) {
                ask_for_answer((u8)battler);
            }
        }
    }
}
