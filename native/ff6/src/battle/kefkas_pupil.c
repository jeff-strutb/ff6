/* kefkas_pupil.c: Terra under the Slave Crown, in the arena where Kefka teaches her to kill
 * (tools/convert/kefka_arena.py).
 *
 * She takes no commands and has no menu. What Kefka does she does right after him, as by Mimic: the same spell, blow or
 * item, for the same targets. When he is low on hit points she casts Cure on them both as soon as her own gauge is
 * full.
 * The arena is one battle after the other without a pause, and it is lost if either of them falls.
 */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefkas_pupil.h"

/* The arena's battles, one after the other. */
enum { ARENA_FIRST = 566, ARENA_LAST = 570 };
enum { SPELL_CURE = 0x2D };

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

/* Whether her teacher has a third of his hit points left or less. */
static bool teacher_is_low(void)
{
    enum { LOW_SHARE = 3 };
    u8 teacher = member_who_is(CHARACTER_KEFKA);

    return is_able(teacher) && fighters[teacher].hp <= fighters[teacher].hp_most / LOW_SHARE;
}

bool BattlePupilWaits(u8 battler)
{
    return BattleIsPupil(battler) && !teacher_is_low();
}

void BattlePupilCures(u8 pupil)
{
    act_targets = battler_bit(pupil) | battler_bit(member_who_is(CHARACTER_KEFKA));
    BattleActionWaitAndTargets((CommandChoice){ COMMAND_MAGIC, SPELL_CURE }, pupil);
    battle_marks.next_act_free = true;
    BattleActTurn(pupil);
}

void BattlePupilFollows(u8 battler)
{
    u8 pupil = member_who_is(CHARACTER_TERRA);
    BattlerSet standing;

    if (battler >= MEMBERS || battler != member_who_is(CHARACTER_KEFKA) || command_given.command >= COMMANDS_OF_PLAYERS
        || !command_data[command_given.command].can_be_mimicked) {
        return;
    }
    BattleCountStanding();
    if (!is_able(pupil)) {
        return;
    }
    standing = battlers_able & ALL_MONSTERS;
    act_targets = mimic.targets & battlers_able;
    if (act_targets == 0 && monsters_of(mimic.targets) != 0) {
        act_targets = BattlePickOneBit(standing);       /* the one he meant is down: another */
    }
    if (act_targets != 0) {
        action_to_queue = mimic.act;
        battle_marks.next_act_free = true;
        BattleActAnswer(pupil);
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
    BattleNextFormation(next);
    return true;
}
