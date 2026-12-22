/* After the party falls: load a save, but let the characters keep the experience they earned. */
#include "ff6.h"

enum { CHARACTER_SIZE = 0x25, CHARACTERS = 16, OBJECT_SIZE = 0x29 };

/*
 * @routine C0:BD20 FieldRestorePartyObjects
 * WHAT IT DOES: Sets the 16 characters' map objects up again from the character records and
 * makes the saved leader the one the player moves.
 * HOW: Each object takes its character's first two bytes as its two graphics numbers, has no
 * kind of movement and is switched on. The object whose offset was saved at $1FA6 becomes the
 * leader, with movement kind 2 (the player's), and the other three party slots point at the
 * empty object $07D9. Ends by asking for the map to be opened afresh.
 * WAITS: no.
 * Entry: nothing. Exit: the accumulator, low byte 1, high byte from the last routine called.
 */
u16 FieldRestorePartyObjects(void)
{
    enum { NO_OBJECT = 0x07D9, MOVED_BY_PLAYER = 2 };
    u16 object, character, leader, kept;

    wr8(field_same_map, 0);
    leader = rd16(leader_object);
    wr8(object_look + leader, 1);
    (void)ObjectLoadCharacterFlags();

    object = rd16(zero_word);
    character = object;
    do {
        wr8(object_character + object, rd8(character_number + character));
        wr8(object_picture_set + object, rd8(character_sprite + character));
        wr8(object_movement + object, 0);
        wr8(object_movement_kept + object, 0);
        wr8(object_look + object, 1);
        object = (u16)(object + OBJECT_SIZE);
        character = (u16)(character + CHARACTER_SIZE);
    } while (character != CHARACTERS * CHARACTER_SIZE);

    leader = rd16(saved_leader_object);
    wr16(party_objects, leader);
    wr8(object_movement + leader, MOVED_BY_PLAYER);
    wr8(arrival_facing, rd8(return_facing));
    ObjectRestorePalettes();
    wr16(party_objects + 2, NO_OBJECT);
    wr16(party_objects + 4, NO_OBJECT);
    wr16(party_objects + 6, NO_OBJECT);
    ObjectBuildOrder();
    kept = ObjectResetCharacterFlags();
    wr8(map_open_flags, 0x80);
    wr8(map_wanted, 1);
    return W(HI(kept), 1);
}

/*
 * @routine C0:C4B3 FieldReloadKeepExperience
 * WHAT IT DOES: The load after a game over. The menu program lets the player pick a save; every
 * character who is the same one in the save then gets back the level and experience he had when
 * the party fell, and his greatest hit and magic points are raised to suit.
 * HOW: Number, level and the three experience bytes of all 16 characters are put aside at
 * $7F:F1C0 while the menu runs. If the menu's answer at $0205 is not 0 the game starts over
 * from the top. Otherwise the level loaded and the level kept, each less one, go in $20 and $22
 * for the two routines that add up the gains between them, and a third gives him what the level
 * teaches. Original bug: those sums stop only where the two levels are equal, so a save with a
 * higher level than the one kept goes on past the table, round nearly 65,536 steps.
 * WAITS: as the menu does.
 * Entry: nothing. Exit: nothing.
 */
void FieldReloadKeepExperience(void)
{
    u16 i, character, kept;
    u8 now, before;

    i = rd16(zero_word);
    character = i;
    do {
        wr8(kept_character + i, rd8(character_number + character));
        wr8(kept_level + i, rd8(character_level + character));
        wr8(kept_experience_low + i, rd8(character_experience + character));
        wr8(kept_experience_middle + i, rd8(character_experience + 1 + character));
        wr8(kept_experience_high + i, rd8(character_experience + 2 + character));
        character = (u16)(character + CHARACTER_SIZE);
        i++;
    } while (i != CHARACTERS);

    FieldSaveDirectPage();
    MenuDoorReload();
    FieldRestoreDirectPage();
    (void)ObjectRestoreMaps();
    if (rd8(menu_answer) != 0) {
        FieldSoftReset();
        return;
    }

    i = rd16(zero_word);
    character = i;
    do {
        now = rd8(character_number + character);
        before = rd8(kept_character + i);
        if (now == before) {
            u8 level = rd8(character_level + character);

            wr8(field_scratch_4, (u8)(level - 1));
            wr8(field_scratch_4 + 1, 0);
            level = rd8(kept_level + i);
            wr8(character_level + character, level);
            wr8(field_scratch_5, (u8)(level - 1));
            wr8(field_scratch_5 + 1, 0);
            FieldAddLevelHitPoints(character);
            kept = FieldAddLevelMagicPoints(character);
            wr8(character_experience + character, rd8(kept_experience_low + i));
            wr8(character_experience + 1 + character, rd8(kept_experience_middle + i));
            level = rd8(kept_experience_high + i);
            wr8(character_experience + 2 + character, level);
            EventLearnSkillsOfLevel(W(HI(kept), level), character);
        }
        character = (u16)(character + CHARACTER_SIZE);
        i++;
    } while (i != CHARACTERS);
    (void)FieldGatherWornEffects();
}

/* A character's greatest points of one sort, plus the gains of levels $20 up to $22. */
static void add_level_gains(u32 place, u32 gains, u16 cap)
{
    u16 level;

    wr16(field_scratch_3, rd16(place) & 0x3FFF);
    level = rd16(field_scratch_4);
    while (level != rd16(field_scratch_5)) {
        u8 gain = rd8(gains + level);
        bool carry = false;

        wr8(field_scratch_3, add8(gain, rd8(field_scratch_3), &carry));
        wr8(field_scratch_3 + 1, add8(rd8(field_scratch_3 + 1), 0, &carry));
        level++;
    }
    if (cap < rd16(field_scratch_3)) {
        wr16(field_scratch_3, cap);
    }
    wr16(place, rd16(field_scratch_3));
}

/*
 * @routine C0:C562 FieldAddLevelHitPoints
 * WHAT IT DOES: Raises a character's greatest hit points by what the levels gained bring, up to
 * 9999.
 * HOW: Drops the two flag bits on top of the number, then adds one byte of the gain table for
 * each level from $20 until $22 is met.
 * WAITS: no.
 * Entry: y the character's offset from $1600; $20 the old level less one, $22 the new one less
 * one. Exit: nothing.
 */
void FieldAddLevelHitPoints(u16 y)
{
    add_level_gains(character_hp_most + y, level_hp_gains, 9999);
}

/*
 * @routine C0:C59B FieldAddLevelMagicPoints
 * WHAT IT DOES: Raises a character's greatest magic points by what the levels gained bring, up
 * to 999.
 * HOW: As for hit points, with the magic point table.
 * WAITS: no.
 * Entry: y the character's offset from $1600; $20 the old level less one, $22 the new one less
 * one. Exit: 0.
 */
u16 FieldAddLevelMagicPoints(u16 y)
{
    add_level_gains(character_mp_most + y, level_mp_gains, 999);
    return 0;
}

/*
 * @routine C0:FF00 FieldSoftReset
 * WHAT IT DOES: Starts the game over from the top, as the reset button does.
 * HOW: Interrupts off, the processor back in its 6502 mode, and a jump to the boot code, which
 * sets everything else up itself.
 * WAITS: no.
 * Entry: nothing. Exit: does not come back.
 */
void FieldSoftReset(void)
{
    FieldPowerOn();
}
