/* Who still stands, and what battlers do in answer to an act: counterattacks, last acts, cover. */
#include "ff6.h"

enum {
    LAST_SLOT = 0x12,           /* ten battlers, two bytes apart: characters 0 to 6, monsters 8 to 18 */
    LAST_CHARACTER = 6,
    LAST_MONSTER = 0x0A,        /* counted from the first monster */
    FIRST_MONSTER = 8,
    FALLEN = 0xC2,              /* wound, petrify, zombie */
    NONE = 0xFF,                /* no more in a line of waiting acts */
    MONSTER_SCRIPT = 0x1F       /* the command that runs a monster's script */
};

/* A character's part of counting who stands. */
static void count_character(int slot)
{
    u8 here = rd8(fighter_marks + slot);
    u8 who = rd8(battler_bit + slot);

    if (who & rd8(battlers_going)) {
        return;
    }
    if (!(who & rd8(battlers_coming))) {
        if (!(here & 0x01)) {
            return;
        }
        set8(battlers_here, who);
        if (rd8(fighter_states_1 + slot) & FALLEN) {
            return;
        }
    }
    who &= rd8(battlers_in_play);
    set8(members_able, who);
    who &= rd8(party_as_enemies);
    set8(party_enemies_standing, who);
    clear8(members_able, who);
}

/* A monster's part of the same. */
static void count_monster(int monster)
{
    u8 here = rd8(fighter_marks_2 + 7 + monster);
    u8 who = rd8(battler_bit + 9 + monster);

    if (who & rd8(battlers_going + 1)) {
        return;
    }
    if (!(who & rd8(battlers_coming + 1))) {
        if (!(here & 0x01)) {
            return;
        }
        set8(battlers_here + 1, who);
        if (who & rd8(monsters_fallen)) {
            return;
        }
        if (rd8(fighter_states_1 + 8 + monster) & FALLEN) {
            return;
        }
    }
    who &= rd8(battlers_in_play + 1);
    set8(monsters_able, who);
}

/*
 * @routine C2:4AB9 BattleCountStanding
 * WHAT IT DOES: Finds out anew who is here and who stands, and how many on either side.
 * HOW: Who is just leaving (battlers_going) does not count, who is just coming (battlers_coming) counts
 * unseen; the others have to be here and not fallen. members_able becomes the characters standing,
 * monsters_able the monsters, party_enemies_standing the characters who fight on the monsters' side and are
 * therefore not in members_able. members_able_count is how many of the first there are, foes_able_count how many of
 * the other two together.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleCountStanding(void)
{
    u8 characters, monsters, turned;
    u16 coming;
    int i;

    coming = (u16)~rd16(battlers_going);
    coming &= rd16(battlers_coming);
    wr16(battlers_coming, coming);
    wr16(battlers_here, coming);
    wr16(members_able, 0);
    wr16(party_enemies_standing, 0);
    for (i = LAST_CHARACTER; i >= 0; i -= 2) {
        count_character(i);
    }
    for (i = LAST_MONSTER; i >= 0; i -= 2) {
        count_monster(i);
    }

    characters = rd8(members_able);
    wr8(members_able_count, BattleCountBits(characters));
    monsters = rd8(monsters_able);
    turned = rd8(party_enemies_standing);
    wr8(foes_able_count, BattleCountBits_a16(W(monsters, turned)));
}

/* Whether the answer that was just taken from its line may still be given. */
static bool may_answer(u8 slot)
{
    u8 command = rd8(act_shown_kind), who;

    if (command >= 0x1E || slot >= FIRST_MONSTER) {
        return true;
    }
    who = rd8(battler_bit + slot);
    if (who & rd8(members_gone)) {
        return false;
    }
    if (who & rd8(party_as_enemies)) {
        return true;
    }
    if (rd8(foes_able_count) == 0) {
        return false;
    }
    return (rd8(fighter_marks + slot) & 0x50) == 0;
}

/*
 * @routine C2:4B7B BattleAnswerTake
 * WHAT IT DOES: Takes the next answer to an act out of a battler's line and carries it out: a
 * counterattack or a last act.
 * HOW: While the line's first entry is a monster's script, the script is run, which may put
 * acts of its own into the line. Any other entry leaves the line (its next one, at action_next,
 * moves up, one that is its own next was the last) and is carried out like a turn, unless it
 * is a character's who has got away, or for whom there is nobody left to fight, or who
 * cannot act. If more is waiting answer_battler remembers the battler, so that the loop comes back here;
 * after the last one the display script is closed if anything was shown (top bit of battle_start_marks
 * clear). The original returns to an address it put on the stack, the battle's loop.
 * WAITS: as the act does.
 * Entry: a, unused; the battler's slot; y, which goes on to the battle's loop when the line is
 * empty. Exit: a and y as the battle's loop leaves them.
 */
struct r_a16_y8 BattleAnswerTake(u16 a, u8 slot, u8 y)
{
    u8 entry, next;

    (void)a;
    wr8(answer_battler, rd8(answer_battler) >> 1 | 0x80);
    set8(battle_marks, 0x01);

    for (;;) {
        entry = rd8(counter_queue + slot);
        if (entry & 0x80) {
            return BattleLoop(y);
        }
        y = (u8)(entry << 1);
        a = BattleActionLoad(slot, y, false);
        if (LO(a) != MONSTER_SCRIPT) {
            break;
        }
        BattleAnswerDropFirst(slot);
        y = BattleAnswerRunScript(slot, y).y;
    }

    entry = rd8(counter_queue + slot);
    y = entry;
    next = rd8(action_next + entry);
    if (next == rd8(counter_queue + slot)) {
        next = NONE;
    }
    wr8(counter_queue + slot, next);
    wr8(action_next + entry, NONE);

    if (may_answer(slot)) {
        struct r_a16_y8 done;
        u8 later = rd8(battler_requests + slot) | 0x04;

        wr8(battler_requests + slot, later);
        done = BattleCarryOutCommand(W(HI(a), later), slot);
        y = done.y;
        (void)BattleMimicRemember(done.a, slot);
    }

    if (rd8(counter_queue + slot) != NONE) {
        wr8(answer_battler, slot);
    } else if (!(rd8(battle_start_marks) & 0x80)) {
        (void)BattleTurnShowEnd();
    }
    return BattleLoop(y);
}

/*
 * Whether a monster's script may do more than its last lines, those for when it falls. It may
 * not if it fell just now and has been told so before, or if it cannot act, or if somebody
 * else alone is to answer.
 */
static bool only_last_lines(u8 slot)
{
    u16 who = rd16(battler_bit + slot), v;

    v = rd16(fell_just_now);
    wr16(fell_just_now, (u16)(v & ~who));
    if (v & who) {
        who = rd16(battler_bit + slot);
        v = rd16(fall_answers_given);
        wr16(fall_answers_given, v | who);
        if (v & who) {
            return true;
        }
    } else {
        v = rd16(members_in_reach);
        if (!(v & 0x8000) && slot != rd8(quick_battler)) {
            return true;
        }
    }
    if (rd16(states_answered_1 + slot) & 0xB000) {
        return true;
    }
    if (rd16(states_answered_2 + slot) & 0x0210) {
        return true;
    }
    return (rd16(charmed_one + slot) & 0x8000) == 0;
}

/*
 * @routine C2:4BF4 BattleAnswerRunScript
 * WHAT IT DOES: Runs the part of a monster's script that answers an act.
 * HOW: Only for one that is noted in answer_scripts_left, which is cleared. script_asks_only becomes $FFFF when the
 * script may run nothing but what is meant for its end. The script runs from the place at
 * answer_script_start, and where it stopped is kept at answer_script_resume and answer_resume_part.
 * WAITS: no.
 * Entry: the monster's slot; y, handed back when no script ran. Exit: y as the script leaves
 * it; the high byte of A.
 */
struct r_a16_y8 BattleAnswerRunScript(u8 slot, u8 y)
{
    u16 who, asked, stopped;
    u8 part;

    wr16(script_asks_only, 0);
    who = rd16(battler_bit + slot);
    asked = rd16(answer_scripts_left);
    wr16(answer_scripts_left, (u16)(asked & ~who));
    if (!(asked & who)) {
        return (struct r_a16_y8){who, y};
    }
    if (only_last_lines(slot)) {
        dec16(script_asks_only);
    }
    wr16(battle_scratch_2, rd16(answer_script_start + slot));
    wr16(battle_scratch_3, rd16(answer_script_resume + slot));
    wr16(states_to_clear_1, rd16(answer_resume_part + slot));
    y = BattleScriptRun(slot);
    stopped = rd16(battle_scratch_3);
    wr16(answer_script_resume + slot, stopped);
    part = rd8(states_to_clear_1 + 1);
    wr8(answer_resume_part + slot, part);
    return (struct r_a16_y8){W(HI(stopped), part), y};
}

/*
 * @routine C2:4C54 BattleAnswerDropFirst
 * WHAT IT DOES: Takes the first entry out of a battler's line of answers.
 * HOW: The line of answers lies one byte after the line of turns, so the routine for that one
 * is called with the slot one higher.
 * WAITS: no.
 * Entry: the battler's slot. Exit: nothing.
 */
void BattleAnswerDropFirst(u8 slot)
{
    BattleQueueDropFirst((u8)(slot + 1));
}

/*
 * @routine C2:4C5B BattleAnswersAsk
 * WHAT IT DOES: After an act, has everybody it hit or felled answer it: monsters by their
 * scripts, characters by a counterattack.
 * HOW: last_hit_by says who hit each battler last, with the top bit when it was by this act; his bit
 * is put at act_targets as the target. Hitting oneself gives nobody to answer. Who has not fallen
 * answers only when hit, and not while answers are being carried out. A battler with a script
 * for it and nothing else in the line gets command $1F; any other character may
 * counter a physical act.
 * WAITS: no.
 * Entry: y. Exit: y, the last attacker's slot if there was one, or that of the last character
 * whose statuses were asked.
 */
u8 BattleAnswersAsk(u8 y)
{
    enum { NO_SCRIPT = 0x80, PHYSICAL = 0x01 };
    int slot;

    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        u8 hit_by;
        u16 who;

        if (!(rd8(fighter_marks + slot) & 0x01)) {
            continue;
        }
        if (rd8(answers_allowed) == 0) {
            continue;
        }
        wr8(act_targets, 0);
        wr8(act_targets + 1, 0);
        hit_by = rd8(last_hit_by + slot);
        if (hit_by & 0x80) {
            hit_by = (u8)(hit_by << 1);
            wr8(battle_scratch_1, hit_by);
            if (slot != rd8(battle_scratch_1)) {
                y = hit_by;
                wr16(act_targets, rd16(battler_bit + y));
                who = rd16(battler_bit + slot);
                clear16(fall_answers_given, who);
            }
        }

        who = rd16(battler_bit + slot);
        if (!(who & rd16(fell_just_now))) {
            u8 attackers;

            if (rd8(battle_marks) & 0x01) {
                continue;
            }
            attackers = rd8(act_targets);
            attackers |= rd8(act_targets + 1);
            if (attackers == 0) {
                continue;
            }
        }

        if (!(rd8(answer_script_start + 1 + slot) & NO_SCRIPT) && (rd8(counter_queue + slot) & 0x80)) {
            wr8(action_to_queue, MONSTER_SCRIPT);
            (void)BattleActAnswer((u8)slot);
        } else if (slot < FIRST_MONSTER) {
            if (rd8(attack_flags_1) & PHYSICAL) {
                y = BattleAnswerCharacter((u8)slot, y);
            }
        }
    }
    BattleAnswersNothing();
    return y;
}

/*
 * @routine C2:4CC2 BattleAnswersNothing
 * WHAT IT DOES: Nothing; the return of the routines that ask for answers.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAnswersNothing(void)
{
}

/*
 * @routine C2:4CC3 BattleAnswerCharacter
 * WHAT IT DOES: A character's answer to a physical act: the Retort, a stand-in's own attack
 * for the character that dog_answers_for names, or the counterattack of a relic.
 * HOW: Bit 0 of battler_act_marks stands for the Retort, command 7 with technique $56. The one of
 * dog_answers_for answers one time in two with an attack of number $FC or $FD. The relic, bit $02 of
 * fight_relics, answers three times in four with a plain fight, unless the character is petrified,
 * asleep, stopped or kept from it by another status of $A0CA and $3211, two sets that are
 * pushed for the test, or is off in members_unhurt.
 * WAITS: no.
 * Entry: the character's slot; y. Exit: y, the slot once the statuses have been asked.
 */
u8 BattleAnswerCharacter(u8 slot, u8 y)
{
    enum { RETORT = 0x01, COUNTERS = 0x02, CANNOT_1 = 0xA0CA, CANNOT_2 = 0x3211 };
    u8 who;

    if (rd8(battler_act_marks + slot) & RETORT) {
        wr8(action_to_queue, 0x07);
        wr8(action_to_queue + 1, 0x56);
        (void)BattleActAnswer(slot);
        return y;
    }
    if (rd8(act_targets + 1) == 0) {
        BattleAnswersNothing();
        return y;
    }
    if (slot == rd8(dog_answers_for)) {
        u8 chance = BattleRandomByte();

        if (chance & 0x01) {
            wr8(action_to_queue + 1, (u8)(0xFC + (chance >> 1 & 0x01)));
            wr8(action_to_queue, 0x02);
            (void)BattleActAnswer(slot);
            return y;
        }
    }
    who = rd8(battler_bit + slot);
    if ((who & rd8(members_unhurt)) || !(rd8(fight_relics + slot) & COUNTERS) || BattleRandomByte() >= 0xC0) {
        BattleAnswersNothing();
        return y;
    }
    y = slot;
    if (!BattleStatusNoneOf(y, CANNOT_2, CANNOT_1)) {
        BattleAnswersNothing();
        return y;
    }
    wr8(action_to_queue, 0);
    wr8(action_to_queue + 1, 0);
    (void)BattleActAnswer(slot);
    return y;
}
