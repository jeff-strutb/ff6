/* script_targets.c: whom a monster's script means: the names for targets, worked out into act_targets. */
#include "battle/battle_rules.h"
#include "battle/battle_script.h"

/* The names. Those below the first place are characters. */
enum {
    WHOM_FIRST_PLACE = 0x30,                /* the monster in each of the six places */
    WHOM_ITSELF = 0x36,
    WHOM_OTHER_MONSTERS, WHOM_MONSTERS, WHOM_ONE_OTHER_MONSTER, WHOM_ONE_MONSTER,
    WHOM_FALLEN_CHARACTERS, WHOM_ONE_FALLEN_CHARACTER, WHOM_FALLEN_MONSTERS, WHOM_ONE_FALLEN_MONSTER,
    WHOM_REFLECTING_CHARACTERS, WHOM_ONE_REFLECTING_CHARACTER, WHOM_REFLECTING_MONSTERS, WHOM_ONE_REFLECTING_MONSTER,
    WHOM_CHARACTERS, WHOM_ONE_CHARACTER,
    WHOM_LAST_WHO_HIT, WHOM_EVERYBODY, WHOM_NOBODY,
    WHOM_FIRST_MEMBER,                      /* the member in each of the four places */
    WHOM_ANY_OTHERS = WHOM_FIRST_MEMBER + MEMBERS,
    WHOM_MARKED
};

/* Everybody there is, standing or not. */
static BattlerSet all_there_are(void)
{
    BattlerSet all = 0;

    for (u8 member = 0; member < MEMBERS; member++) {
        if (battlers[member].character != NOBODY) {
            all |= battler_bit(member);
        }
    }
    for (u8 battler = MEMBERS; battler < BATTLERS; battler++) {
        if (battlers[battler].monster_number != NO_MONSTER) {
            all |= battler_bit(battler);
        }
    }
    return all;
}

/*
 * @routine C2:2037 BattleTargetsFallen
 * @routine C2:204E BattleTargetsReflecting
 * WHAT IT DOES: Everybody there is who has a state, whoever may be aimed at.
 */
static BattlerSet with_state(States state)
{
    BattlerSet found = 0;

    for (u8 battler = 0; battler < BATTLERS; battler++) {
        if (fighters[battler].states & state) {
            found |= battler_bit(battler);
        }
    }
    return found & all_there_are();
}

/* The member who is a certain character, if he is here. */
static BattlerSet member_who_is(u8 character)
{
    for (int member = MEMBERS - 1; member >= 0; member--) {
        if (battlers[member].character == character) {
            return battler_bit((u8)member);
        }
    }
    return 0;
}

/*
 * @routine C2:1FFB BattleTargetLastWhoHit
 * WHAT IT DOES: The one who struck the battler last.
 */
static BattlerSet last_who_hit(u8 battler)
{
    return last_hit[battler].by == NOBODY ? 0 : battler_bit(last_hit[battler].by);
}

/*
 * @routine C2:1FE5 BattleTargetLastAttacker
 * WHAT IT DOES: The one the battler has marked, once, if he can still be aimed at.
 */
static BattlerSet marked_one(u8 battler)
{
    if (marked_target[battler] == NOBODY) {
        return 0;
    }
    act_targets = battler_bit(marked_target[battler]);
    marked_target[battler] = NOBODY;
    BattleTargetsStanding();
    return act_targets;
}

/*
 * @routine C2:1F88 BattleTargetOneCharacter
 * @routine C2:1F8A BattleTargetPickOne
 * @routine C2:1F93 BattleTargetDone
 * @routine C2:1F9F BattleTargetNobody
 * @routine C2:1FA1 BattleTargetCharacters
 * @routine C2:1FA5 BattleTargetOtherMonsters
 * @routine C2:1FA8 BattleTargetMonsters
 * @routine C2:1FAC BattleTargetOneOtherMonster
 * @routine C2:1FAF BattleTargetOneMonster
 * @routine C2:1FB3 BattleTargetFallenCharacters
 * @routine C2:1FB8 BattleTargetOneFallenCharacter
 * @routine C2:1FBD BattleTargetFallenMonsters
 * @routine C2:1FC2 BattleTargetOneFallenMonster
 * @routine C2:1FC7 BattleTargetReflectingCharacters
 * @routine C2:1FCA BattleTargetToCharacters
 * @routine C2:1FCC BattleTargetOneReflectingCharacter
 * @routine C2:1FD1 BattleTargetReflectingMonsters
 * @routine C2:1FD6 BattleTargetOneReflectingMonster
 * @routine C2:1FDB BattleTargetAnyOthers
 * @routine C2:2011 BattleTargetCharacterByPlace
 * @routine C2:2023 BattleTargetItself
 * @routine C2:202D BattleTargetsWithoutActor
 * WHAT IT DOES: The groups that a script can name, out of those there are. One of a group is drawn by chance.
 */
static BattlerSet group(u8 whom, u8 battler, BattlerSet there)
{
    const BattlerSet others = there & (BattlerSet)~battler_bit(battler);

    if (whom >= WHOM_FIRST_MEMBER && whom < WHOM_FIRST_MEMBER + MEMBERS) {
        const u8 member = whom - WHOM_FIRST_MEMBER;

        return fighter_marks[member] & MARK_HERE ? battler_bit(member) : 0;
    }
    switch (whom) {
    case WHOM_ITSELF:
        return battler_bit(battler);
    case WHOM_OTHER_MONSTERS:
        return others & ALL_MONSTERS;
    case WHOM_MONSTERS:
        return there & ALL_MONSTERS;
    case WHOM_ONE_OTHER_MONSTER:
        return BattlePickOneBit(others & ALL_MONSTERS);
    case WHOM_ONE_MONSTER:
        return BattlePickOneBit(there & ALL_MONSTERS);
    case WHOM_FALLEN_CHARACTERS:
        return with_state(STATE_WOUND) & ALL_MEMBERS;
    case WHOM_ONE_FALLEN_CHARACTER:
        return BattlePickOneBit(with_state(STATE_WOUND) & ALL_MEMBERS);
    case WHOM_FALLEN_MONSTERS:
        return with_state(STATE_WOUND) & ALL_MONSTERS;
    case WHOM_ONE_FALLEN_MONSTER:
        return BattlePickOneBit(with_state(STATE_WOUND) & ALL_MONSTERS);
    case WHOM_REFLECTING_CHARACTERS:
        return with_state(STATE_REFLECT) & ALL_MEMBERS;
    case WHOM_ONE_REFLECTING_CHARACTER:
        return BattlePickOneBit(with_state(STATE_REFLECT) & ALL_MEMBERS);
    case WHOM_REFLECTING_MONSTERS:
        return with_state(STATE_REFLECT) & ALL_MONSTERS;
    case WHOM_ONE_REFLECTING_MONSTER:
        return BattlePickOneBit(with_state(STATE_REFLECT) & ALL_MONSTERS);
    case WHOM_CHARACTERS:
        return there & ALL_MEMBERS;
    case WHOM_ONE_CHARACTER:
        return BattlePickOneBit(there & ALL_MEMBERS);
    case WHOM_LAST_WHO_HIT:
        return last_who_hit(battler);
    case WHOM_EVERYBODY:
        return there;
    case WHOM_ANY_OTHERS:
        /* All of them or just one, an even chance. */
        return BattleTossCoin() ? others : BattlePickOneBit(others);
    case WHOM_MARKED:
        return marked_one(battler);
    default:                                /* WHOM_NOBODY */
        return 0;
    }
}

/*
 * @routine C2:1F25 BattleScriptTargets
 * WHAT IT DOES: Works out whom a script's name for targets means. True if there is anybody.
 * HOW: A character or a monster named alone is meant even when he cannot be aimed at.
 */
bool BattleScriptTargets(u8 whom, u8 battler, bool everybody)
{
    act_targets = all_there_are();
    if (!everybody) {
        BattleTargetsStanding();
        BattleTargetsInReach();
    }
    if (whom >= WHOM_ITSELF) {
        act_targets = group(whom, battler, act_targets);
    } else if (whom >= WHOM_FIRST_PLACE) {
        const u8 monster = MEMBERS + whom - WHOM_FIRST_PLACE;

        act_targets = battlers[monster].monster_number != NO_MONSTER ? battler_bit(monster) : 0;
    } else {
        act_targets = member_who_is(whom);
    }
    return act_targets != 0;
}
