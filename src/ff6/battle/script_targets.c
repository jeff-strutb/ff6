/* Whom a monster's script means: the names for targets, worked out into bits at B8. */
#include "ff6.h"

/*
 * B8 has a bit for each character, B9 for each monster. The routines from C2:1F88 to
 * C2:2023 are the tail of C2:1F25: the original leaves its caller's Y and X on the stack
 * and they pull them at the end, here the parameters `saved_y` and `saved_x`.
 */
enum { LAST_SLOT = 0x12, LAST_CHARACTER = 6, LAST_MONSTER = 0x0A, NOBODY = 0x80 };

/* Put into B8 all who have the top bit set in a table of 16-bit states. */
static void gather_by_top_bit(u32 states)
{
    int slot;

    wr16(act_targets, 0);
    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        if (rd16(states + slot) & 0x8000) {
            set16(act_targets, rd16(battler_bit + slot));
        }
    }
}

/*
 * @routine C2:1F25 BattleScriptTargets
 * WHAT IT DOES: Works out whom a script's name for targets means.
 * HOW: First B8 is filled with all characters and monsters there are. Without the carry
 * the two routines at C2:5A4D and 5917 then take away those who cannot be aimed at. Names
 * below $30 are characters by their number, $30 to $35 the monsters by their place, $36 to
 * $4D pick a routine from the table at C2:2065. The original saves the caller's X on
 * the way and gives it back; nothing depends on it, so 0 stands for it here.
 * WAITS: no.
 * Entry: whom, the name; actor; everybody, true to leave out nobody. Exit: true if there is anybody.
 */
bool BattleScriptTargets(u8 whom, u8 actor, bool everybody)
{
    enum { FIRST_PLACE = 0x30, FIRST_GROUP = 0x36 };
    const u8 saved_x = 0;
    int slot;
    u8 index;

    wr8(act_targets, 0);
    for (slot = LAST_CHARACTER; slot >= 0; slot -= 2) {
        if (!(rd8(battler_character + slot) & NOBODY)) {
            set8(act_targets, rd8(battler_bit + slot));
        }
    }
    wr8(act_targets + 1, 0);
    for (slot = LAST_MONSTER; slot >= 0; slot -= 2) {
        if (!(rd8(monster_number + 1 + slot) & NOBODY)) {
            set8(act_targets + 1, rd8(battler_bit + 9 + slot));
        }
    }
    if (!everybody) {
        BattleTargetsStanding();
        BattleTargetsInReach();
    }

    if (whom >= FIRST_GROUP) {
        index = (u8)((whom - FIRST_GROUP) << 1);
        return BattleScriptTargetTable(index, index, actor, actor, saved_x);
    }
    if (whom >= FIRST_PLACE) {
        index = (u8)((whom - FIRST_PLACE) << 1);
        if (rd8(monster_number + 1 + index) & NOBODY) {
            return BattleTargetNobody(actor, saved_x);
        }
        wr8(act_targets + 1, rd8(battler_bit + 9 + index));
        return BattleTargetMonsters(actor, saved_x);
    }
    for (slot = LAST_CHARACTER; slot >= 0; slot -= 2) {
        if (whom == rd8(battler_character + slot)) {
            wr8(act_targets, rd8(battler_bit + slot));
            return BattleTargetCharacters(actor, saved_x);
        }
    }
    return BattleTargetNobody(actor, saved_x);
}

/*
 * @routine C2:1F88 BattleTargetOneCharacter
 * WHAT IT DOES: One character by chance ($44).
 * HOW: Drops the monsters and picks one of the rest.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneCharacter(u8 saved_y, u8 saved_x)
{
    wr8(act_targets + 1, 0);
    return BattleTargetPickOne(saved_y, saved_x);
}

/*
 * @routine C2:1F8A BattleTargetPickOne
 * WHAT IT DOES: Leaves one of the battlers in B8, by chance.
 * HOW: The pick itself is at C2:522A.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetPickOne(u8 saved_y, u8 saved_x)
{
    wr16(act_targets, BattlePickOneBit(rd16(act_targets)));
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:1F93 BattleTargetDone
 * WHAT IT DOES: Ends the search: is there anybody in B8 ($46: everybody)?
 * HOW: Reads both halves at once.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetDone(u8 saved_y, u8 saved_x)
{
    u16 marks = rd16(act_targets);

    (void)saved_y;
    (void)saved_x;
    return marks != 0;
}

/*
 * @routine C2:1F9F BattleTargetNobody
 * WHAT IT DOES: Nobody ($47).
 * HOW: Empties both halves.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: false.
 */
bool BattleTargetNobody(u8 saved_y, u8 saved_x)
{
    wr8(act_targets, 0);
    return BattleTargetCharacters(saved_y, saved_x);
}

/*
 * @routine C2:1FA1 BattleTargetCharacters
 * WHAT IT DOES: All characters ($43).
 * HOW: Drops the monsters.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetCharacters(u8 saved_y, u8 saved_x)
{
    wr8(act_targets + 1, 0);
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:1FA5 BattleTargetOtherMonsters
 * WHAT IT DOES: All monsters but the one who acts ($37).
 * HOW: Takes the actor out, then as for all monsters.
 * WAITS: no.
 * Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOtherMonsters(u8 actor, u8 saved_y, u8 saved_x)
{
    BattleTargetsWithoutActor(actor);
    return BattleTargetMonsters(saved_y, saved_x);
}

/*
 * @routine C2:1FA8 BattleTargetMonsters
 * WHAT IT DOES: All monsters ($38).
 * HOW: Drops the characters.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetMonsters(u8 saved_y, u8 saved_x)
{
    wr8(act_targets, 0);
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:1FAC BattleTargetOneOtherMonster
 * WHAT IT DOES: One monster by chance, not the one who acts ($39).
 * HOW: Takes the actor out, then as for one monster.
 * WAITS: no.
 * Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneOtherMonster(u8 actor, u8 saved_y, u8 saved_x)
{
    BattleTargetsWithoutActor(actor);
    return BattleTargetOneMonster(saved_y, saved_x);
}

/*
 * @routine C2:1FAF BattleTargetOneMonster
 * WHAT IT DOES: One monster by chance ($3A).
 * HOW: Drops the characters and picks one of the rest.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneMonster(u8 saved_y, u8 saved_x)
{
    wr8(act_targets, 0);
    return BattleTargetPickOne(saved_y, saved_x);
}

/*
 * @routine C2:1FB3 BattleTargetFallenCharacters
 * WHAT IT DOES: All characters who have fallen ($3B).
 * HOW: Gathers the wounded and drops the monsters.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetFallenCharacters(u8 saved_y, u8 saved_x)
{
    BattleTargetsFallen();
    return BattleTargetCharacters(saved_y, saved_x);
}

/*
 * @routine C2:1FB8 BattleTargetOneFallenCharacter
 * WHAT IT DOES: One character who has fallen, by chance ($3C).
 * HOW: Gathers the wounded, then as for one character.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneFallenCharacter(u8 saved_y, u8 saved_x)
{
    BattleTargetsFallen();
    return BattleTargetOneCharacter(saved_y, saved_x);
}

/*
 * @routine C2:1FBD BattleTargetFallenMonsters
 * WHAT IT DOES: All monsters who have fallen ($3D).
 * HOW: Gathers the wounded and drops the characters.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetFallenMonsters(u8 saved_y, u8 saved_x)
{
    BattleTargetsFallen();
    return BattleTargetMonsters(saved_y, saved_x);
}

/*
 * @routine C2:1FC2 BattleTargetOneFallenMonster
 * WHAT IT DOES: One monster who has fallen, by chance ($3E).
 * HOW: Gathers the wounded, then as for one monster.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneFallenMonster(u8 saved_y, u8 saved_x)
{
    BattleTargetsFallen();
    return BattleTargetOneMonster(saved_y, saved_x);
}

/*
 * @routine C2:1FC7 BattleTargetReflectingCharacters
 * WHAT IT DOES: All characters who throw spells back ($3F).
 * HOW: Gathers those with Reflect and drops the monsters.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetReflectingCharacters(u8 saved_y, u8 saved_x)
{
    BattleTargetsReflecting();
    return BattleTargetToCharacters(saved_y, saved_x);
}

/*
 * @routine C2:1FCA BattleTargetToCharacters
 * WHAT IT DOES: Goes on as for all characters.
 * HOW: A step on the way that two others share.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetToCharacters(u8 saved_y, u8 saved_x)
{
    return BattleTargetCharacters(saved_y, saved_x);
}

/*
 * @routine C2:1FCC BattleTargetOneReflectingCharacter
 * WHAT IT DOES: One character who throws spells back, by chance ($40).
 * HOW: Gathers those with Reflect, then as for one character.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneReflectingCharacter(u8 saved_y, u8 saved_x)
{
    BattleTargetsReflecting();
    return BattleTargetOneCharacter(saved_y, saved_x);
}

/*
 * @routine C2:1FD1 BattleTargetReflectingMonsters
 * WHAT IT DOES: All monsters who throw spells back ($41).
 * HOW: Gathers those with Reflect and drops the characters.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetReflectingMonsters(u8 saved_y, u8 saved_x)
{
    BattleTargetsReflecting();
    return BattleTargetMonsters(saved_y, saved_x);
}

/*
 * @routine C2:1FD6 BattleTargetOneReflectingMonster
 * WHAT IT DOES: One monster who throws spells back, by chance ($42).
 * HOW: Gathers those with Reflect, then as for one monster.
 * WAITS: no.
 * Entry: saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetOneReflectingMonster(u8 saved_y, u8 saved_x)
{
    BattleTargetsReflecting();
    return BattleTargetOneMonster(saved_y, saved_x);
}

/*
 * @routine C2:1FDB BattleTargetAnyOthers
 * WHAT IT DOES: Everybody but the one who acts, or just one of them ($4C).
 * HOW: An even chance between the two.
 * WAITS: no.
 * Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetAnyOthers(u8 actor, u8 saved_y, u8 saved_x)
{
    BattleTargetsWithoutActor(actor);
    if (!BattleTossCoin()) {
        return BattleTargetPickOne(saved_y, saved_x);
    }
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:1FE5 BattleTargetLastAttacker
 * WHAT IT DOES: The one noted for the actor at 32F5, once ($4D).
 * HOW: The note is used up, and he only counts if he can still be aimed at (C2:5A4D).
 * WAITS: no.
 * Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetLastAttacker(u8 actor, u8 saved_y, u8 saved_x)
{
    u8 who = rd8(marked_target + actor);

    if (who & NOBODY) {
        return BattleTargetNobody(saved_y, saved_x);
    }
    wr8(marked_target + actor, 0xFF);
    wr16(act_targets, rd16(battler_bit + who));
    BattleTargetsStanding();
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:1FFB BattleTargetLastWhoHit
 * WHAT IT DOES: The one who struck the actor last ($45).
 * HOW: 32E0 has his number, 10 and more meaning nobody.
 * WAITS: no.
 * Entry: actor; saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetLastWhoHit(u8 actor, u8 saved_y, u8 saved_x)
{
    enum { BATTLERS = 10 };
    u8 who;

    wr8(act_targets, 0);
    wr8(act_targets + 1, 0);
    who = rd8(last_hit_by + actor);
    if (who < BATTLERS) {
        wr16(act_targets, rd16(battler_bit + (u32)who * 2));
    }
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:2011 BattleTargetCharacterByPlace
 * WHAT IT DOES: The character in one of the four places ($48 to $4B).
 * HOW: The table's index less $24 is his slot; he must be in play.
 * WAITS: no.
 * Entry: index into the table; saved_y, saved_x. Exit: true if there is anybody.
 */
bool BattleTargetCharacterByPlace(u8 index, u8 saved_y, u8 saved_x)
{
    u8 slot = (u8)(index - 0x24);

    if (!(rd8(fighter_marks + slot) & 0x01)) {
        return BattleTargetNobody(saved_y, saved_x);
    }
    wr8(act_targets, rd8(battler_bit + slot));
    return BattleTargetToCharacters(saved_y, saved_x);
}

/*
 * @routine C2:2023 BattleTargetItself
 * WHAT IT DOES: The one who acts ($36).
 * HOW: His own bit.
 * WAITS: no.
 * Entry: actor; saved_y, saved_x. Exit: true.
 */
bool BattleTargetItself(u8 actor, u8 saved_y, u8 saved_x)
{
    wr16(act_targets, rd16(battler_bit + actor));
    return BattleTargetDone(saved_y, saved_x);
}

/*
 * @routine C2:202D BattleTargetsWithoutActor
 * WHAT IT DOES: Takes the one who acts out of the targets.
 * HOW: Clears his bit in B8.
 * WAITS: no.
 * Entry: actor. Exit: nothing.
 */
void BattleTargetsWithoutActor(u8 actor)
{
    clear16(act_targets, rd16(battler_bit + actor));
}

/*
 * @routine C2:2037 BattleTargetsFallen
 * WHAT IT DOES: Gathers everybody who has fallen.
 * HOW: The wound state is bit 7 of 3EE4, read as the top bit of the word before it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetsFallen(void)
{
    gather_by_top_bit(before_fighter_states);
}

/*
 * @routine C2:204E BattleTargetsReflecting
 * WHAT IT DOES: Gathers everybody who throws spells back.
 * HOW: The Reflect state is bit 7 of 3EF8, read as the top bit of the word before it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleTargetsReflecting(void)
{
    gather_by_top_bit(fighter_states_1 + 19);
}
