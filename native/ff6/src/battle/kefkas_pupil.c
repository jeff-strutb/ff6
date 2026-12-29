/* kefkas_pupil.c: Terra under the Slave Crown, in the arena where Kefka teaches her to kill
 * (tools/convert/kefka_arena.py).
 *
 * She takes no commands and has no menu. What Kefka does she does right after him, as by Mimic: the same spell, blow or
 * item, for the same targets, and the line at the top of the screen says Mimic. When one of them is low on hit points
 * he orders her to heal them, and she casts Cure on them both as soon as her own gauge is full.
 * What he did last she still knows when the next enemies come: if her gauge is full before he acts, she does it to them.
 * The arena is one battle after the other without a pause, and it is lost if either of them falls.
 */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefkas_pupil.h"

/* The arena's battles, one after the other. */
enum { ARENA_FIRST = 566, ARENA_LAST = 570 };
enum { SPELL_CURE = 0x2D };

/* What Kefka shouts at her for it: the texts of kefka_arena.py. The first ones when he is low, else the last ones. */
enum { ORDERS_FOR_HIM = 3, ORDERS_FOR_HER = 2, FIRST_FOR_HIM = 251, FIRST_FOR_HER = FIRST_FOR_HIM + ORDERS_FOR_HIM };

/* What Kefka did last. */
static struct {
    CommandChoice act;
    BattlerSet targets;
    bool to_repeat;                     /* other enemies have come, and neither has done anything to them */
    bool gauge_full;
    u8 orders;                          /* to heal them, so far */
} lesson;

static bool in_arena(void)
{
    return battle_request.formation >= ARENA_FIRST && battle_request.formation <= ARENA_LAST;
}

/* The member who is somebody; NOBODY if he is not here, or if this is not the arena. */
static u8 member_who_is(u8 character)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (in_arena() && battlers[member].character == character) {
            return member;
        }
    }
    return NOBODY;
}

static bool is_able(u8 member)
{
    return member != NOBODY && (battlers_able & battler_bit(member));
}

bool BattleIsPupil(u8 battler)
{
    return battler < MEMBERS && battler == member_who_is(CHARACTER_TERRA);
}

/* Whether he has a third of his hit points left or less. */
static bool is_low(u8 character)
{
    enum { LOW_SHARE = 3 };
    u8 member = member_who_is(character);

    return is_able(member) && fighters[member].hp <= fighters[member].hp_most / LOW_SHARE;
}

/* The arena is lost with either of them. */
static bool one_is_low(void)
{
    return is_low(CHARACTER_KEFKA) || is_low(CHARACTER_TERRA);
}

bool BattlePupilWaits(u8 battler)
{
    return BattleIsPupil(battler) && !one_is_low();
}

void BattlePupilCures(u8 pupil)
{
    int order = is_low(CHARACTER_KEFKA) ? FIRST_FOR_HIM + lesson.orders % ORDERS_FOR_HIM
                                        : FIRST_FOR_HER + lesson.orders % ORDERS_FOR_HER;

    lesson.orders++;
    action_to_queue = (CommandChoice){ COMMAND_SHOW_MESSAGE, (u16)order };
    BattleActTurn(pupil);
    act_targets = battler_bit(pupil) | battler_bit(member_who_is(CHARACTER_KEFKA));
    BattleActionWaitAndTargets((CommandChoice){ COMMAND_MAGIC, SPELL_CURE }, pupil);
    battle_marks.next_act_free = true;
    BattleActTurn(pupil);
}

/* Her copies are the only acts she does out of turn (BattlePupilFollows); the Cure has a turn of its own. */
bool BattlePupilMimics(u8 battler)
{
    return battle_marks.out_of_turn && BattleIsPupil(battler);
}

/* She does what he did last, to those who stand. All of them, if it is for new enemies and it struck more than one. */
static void repeat_lesson(bool new_enemies)
{
    u8 pupil = member_who_is(CHARACTER_TERRA);
    BattlerSet standing;

    BattleCountStanding();
    if (!is_able(pupil)) {
        return;
    }
    standing = battlers_able & ALL_MONSTERS;
    act_targets = lesson.targets & battlers_able;
    if (new_enemies && BattleCountBits(monsters_of(lesson.targets)) > 1) {
        act_targets |= standing;
    }
    if (act_targets == 0 && monsters_of(lesson.targets) != 0) {
        act_targets = BattlePickOneBit(standing);       /* the one he meant is down: another */
    }
    if (act_targets != 0) {
        lesson.to_repeat = false;
        action_to_queue = lesson.act;
        battle_marks.next_act_free = true;
        BattleActAnswer(pupil);
    }
}

void BattlePupilFollows(u8 battler)
{
    if (battler >= MEMBERS || battler != member_who_is(CHARACTER_KEFKA) || command_given.command >= COMMANDS_OF_PLAYERS
        || !command_data[command_given.command].can_be_mimicked) {
        return;
    }
    lesson.act = mimic.act;
    lesson.targets = mimic.targets;
    lesson.to_repeat = false;
    repeat_lesson(false);
}

void BattlePupilGaugeFull(void)
{
    lesson.gauge_full = true;
}

void BattlePupilRepeats(void)
{
    if (in_arena() && lesson.to_repeat && lesson.gauge_full && !one_is_low()) {
        repeat_lesson(true);
    }
}

bool BattleArenaLost(void)
{
    return in_arena() && !(is_able(member_who_is(CHARACTER_KEFKA)) && is_able(member_who_is(CHARACTER_TERRA)));
}

void BattleNextFormation(u16 formation)
{
    enum { WHOLE = 0x80 };              /* they begin with all their points */

    monsters_fallen = 0;                /* the places of the fallen are free for others */
    monsters_left = monsters_of(ALL_MONSTERS);      /* and of those who went away */
    battlers_in_play |= ALL_MONSTERS;
    enemy_names_stale = true;
    act_operands[0] = (u8)formation;
    act_operands[1] = (u8)(formation >> 8 | WHOLE);
    BattleActNow(COMMAND_NEW_FORMATION, 0);
}

bool BattleArenaGoesOn(void)
{
    u16 next = battle_request.formation + 1;

    if (!in_arena() || next > ARENA_LAST) {
        return false;
    }
    lesson.to_repeat = true;
    lesson.gauge_full = false;          /* the clock says it again if it is */
    BattleNextFormation(next);
    return true;
}
