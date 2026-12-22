/* After the party falls: a saved game comes back, but the characters keep the experience they earned. */
#include "data/field_frame_tables.h"
#include "data/field_objects_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "menu/menu.h"
#include "system/system.h"

/*
 * @routine C0:BD20 FieldRestorePartyObjects
 * WHAT IT DOES: Sets the characters' objects up again from the game that came back, makes its leader the one the player
 * moves, and asks for the map to be opened afresh.
 */
void FieldRestorePartyObjects(void)
{
    static const ObjectLook walks = { .walks = true };

    field_same_map = false;
    leader_object()->look = walks;
    ObjectLoadCharacterFlags();
    for (unsigned n = 0; n < CHARACTERS; n++) {
        objects[n].pictures = game.characters[n].sprite;
        objects[n].movement = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
        objects[n].movement_kept = objects[n].movement;
        objects[n].look = walks;
    }

    party_objects[0] = game.leader_object;
    objects[game.leader_object].movement = (ObjectMovement){ .mover = MOVED_BY_PLAYER };
    arrival_facing = (Facing)game.return_facing;
    arrival_facing_kept = game.returned_to_parent;
    ObjectRestorePalettes();
    for (unsigned place = 1; place < PARTY_PLACES; place++) {
        party_objects[place] = OBJECT_NOBODY;
    }
    ObjectBuildOrder();
    ObjectResetCharacterFlags();
    map_change.how = OPEN_RUNS_SCRIPT;
    map_wanted = true;
}

/*
 * @routine C0:C4B3 FieldReloadKeepExperience
 * @routine C0:FF00 FieldSoftReset
 * WHAT IT DOES: Brings back the last saved game after a defeat. Every character who is the same one in it gets back
 * the level and the experience he had when the party fell; his most hit and magic points and his skills are raised to
 * suit. Whoever has more experience in the saved game stays as he was saved. Without a saved game everything starts
 * over from power on.
 */
Flow FieldReloadKeepExperience(void)
{
    struct { u8 number, level; u32 experience; } kept[CHARACTERS];

    (void)FLOW_ENTER_PLAIN();
    for (unsigned n = 0; n < CHARACTERS; n++) {
        kept[n].number = game.characters[n].number;
        kept[n].level = game.characters[n].level;
        kept[n].experience = game.characters[n].experience;
    }
    MenuDoorReload();
    ObjectRestoreMaps();
    if (menu_request.answer != 0) {
        system_restart();
        return flow_wait();
    }

    for (unsigned n = 0; n < CHARACTERS; n++) {
        Character *character = &game.characters[n];

        if (character->number == kept[n].number && character->experience < kept[n].experience) {
            u8 saved_level = character->level;

            character->level = kept[n].level;
            FieldAddLevelHitPoints(character, saved_level, kept[n].level);
            FieldAddLevelMagicPoints(character, saved_level, kept[n].level);
            character->experience = kept[n].experience;
            EventLearnSkillsOfLevel(character);
        }
    }
    FieldGatherWornEffects();
    return flow_done();
}

/* What the levels after `from` up to `to` bring. */
static unsigned gains_between(const u8 *gains, u8 from, u8 to)
{
    unsigned sum = 0;

    for (unsigned level = from; level < to; level++) {
        sum += gains[level - 1];
    }
    return sum;
}

static u16 points_with(u16 points, unsigned gained, u16 most)
{
    unsigned sum = points + gained;

    return sum > most ? most : (u16)sum;
}

/*
 * @routine C0:C562 FieldAddLevelHitPoints
 * WHAT IT DOES: Raises a character's most hit points by what the levels gained bring, up to 9999. What an esper or a
 * relic adds to them is dropped until it is worked out again.
 */
void FieldAddLevelHitPoints(Character *character, u8 from, u8 to)
{
    enum { MOST = 9999 };
    unsigned gained = gains_between(level_hp_gains, from, to);

    character->hp_most = points_with(character->hp_most, gained, MOST);
    character->hp_bonus = MOST_PLAIN;
}

/*
 * @routine C0:C59B FieldAddLevelMagicPoints
 * WHAT IT DOES: Raises a character's most magic points by what the levels gained bring, up to 999, in the same way.
 */
void FieldAddLevelMagicPoints(Character *character, u8 from, u8 to)
{
    enum { MOST = 999 };
    unsigned gained = gains_between(level_mp_gains, from, to);

    character->mp_most = points_with(character->mp_most, gained, MOST);
    character->mp_bonus = MOST_PLAIN;
}
