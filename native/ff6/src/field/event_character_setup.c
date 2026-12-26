/* event_character_setup.c: event commands that fill in a character's record: name, starting figures, equipment, and a
   level to match the others. */
#include "data/battle_flow_tables.h"
#include "data/field_objects_tables.h"
#include "data/menu_gear_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_objects.h"
#include "system/language.h"

#include <string.h>

enum { TOP_LEVEL = 99 };

/*
 * @routine C0:9F78 EventAverageLevel
 * WHAT IT DOES: Works out the average level of the characters found so far; with nobody found it is 3.
 */
static u8 EventAverageLevel(void)
{
    enum { CHARACTERS_WITH_LEVELS = 14, LEVEL_OF_NOBODY = 3 };
    unsigned total = 0, found = 0, average;

    for (unsigned n = 0; n < CHARACTERS_WITH_LEVELS; n++) {
        if (event_flag(FLAG_ROSTER_LEVEL + n)) {
            total += game.characters[n].level;
            found++;
        }
    }
    average = found != 0 ? total / found : LEVEL_OF_NOBODY;
    return average < TOP_LEVEL ? (u8)average : TOP_LEVEL;
}

/*
 * @routine C0:A235 EventExperienceForLevel
 * WHAT IT DOES: Sets a character's experience to the least his level needs.
 */
static void EventExperienceForLevel(Character *character)
{
    u32 eighths = 0;

    for (unsigned level = 1; level < character->level; level++) {
        eighths += level_experience[level - 1];
    }
    character->experience = eighths * 8;
}

/* A starting figure and what each level up to this one has added. */
static u16 points_for_level(u8 start, const u8 *gains, u8 level)
{
    u16 points = start;

    for (unsigned i = 0; i + 1 < level; i++) {
        points = (u16)(points + gains[i]);
    }
    return points;
}

/*
 * @routine C0:A27E EventHitPointsForLevel
 * WHAT IT DOES: Works out the most hit points a character has at his level, without a bonus from what he wears.
 */
static void EventHitPointsForLevel(Character *character)
{
    character->hp_most = points_for_level(character_starts[character->number].hp, level_hp_gains, character->level);
    character->hp_bonus = MOST_PLAIN;
}

/*
 * @routine C0:A2BC EventMagicPointsForLevel
 * WHAT IT DOES: Works out the most magic points a character has at his level, without a bonus from what he wears.
 */
static void EventMagicPointsForLevel(Character *character)
{
    character->mp_most = points_for_level(character_starts[character->number].mp, level_mp_gains, character->level);
    character->mp_bonus = MOST_PLAIN;
}

/* Every spell of the list up to the level is known in full. */
static void learn_spells(const SpellAtLevel *list, u8 level, u8 *spells)
{
    for (unsigned i = 0; i < SPELLS_BY_LEVEL && list[i].level <= level; i++) {
        spells[list[i].spell] = SPELL_LEARNT;
    }
}

/* The skills whose levels, in rising order, have been reached: a bit for each, the first the lowest. */
static u8 skills_reached(const u8 *levels, u8 level)
{
    unsigned count = 0;

    while (count < SKILLS_BY_LEVEL && levels[count] <= level) {
        count++;
    }
    return (u8)((1u << count) - 1);
}

/*
 * @routine C0:A17F EventLearnSkillsOfLevel
 * WHAT IT DOES: Teaches a character all that his present level should have taught him: Terra and Celes their spells,
 * Cyan the sword skills and Sabin the blitzes. Nobody else learns by level here.
 */
void EventLearnSkillsOfLevel(const Character *character)
{
    enum { TERRA = 0, CYAN = 2, SABIN = 5, CELES = 6 };

    switch (character->number) {
    case TERRA:
        learn_spells(terra_spell_levels, character->level, game.spells[TERRA]);
        break;
    case CELES:
        learn_spells(celes_spell_levels, character->level, game.spells[CELES]);
        break;
    case CYAN:
        game.swordtechs |= skills_reached(sword_skill_levels, character->level);
        break;
    case SABIN:
        game.blitzes |= skills_reached(blitz_levels, character->level);
        break;
    default:
        break;
    }
}

/*
 * @routine C0:9F32 EventRaiseToAverageLevel
 * WHAT IT DOES: Event command $77: brings a character up to the average level of the characters found so far, with full
 * points and the skills of the levels gained. Nobody is brought down.
 * HOW: When the level goes up the experience becomes the least the new one needs; otherwise it stays as it was.
 */
EventTurn EventRaiseToAverageLevel(const u8 *operand)
{
    enum { LENGTH = 2 };
    u8 number = EventCharacterOffset(operand[0]);
    u8 average = EventAverageLevel();

    if (number < CHARACTERS) {
        Character *character = &game.characters[number];
        u8 before = character->level;

        if (average >= before) {
            character->level = average;
            FieldAddLevelHitPoints(character, before, average);
            FieldAddLevelMagicPoints(character, before, average);
            character->hp = character->hp_most;
            character->mp = character->mp_most;
            EventLearnSkillsOfLevel(character);
        }
        if (average > before) {
            EventExperienceForLevel(character);
        }
    }
    return EventNextCommand(LENGTH);
}

/*
 * @routine C0:9FCE EventTakeOffEquipment
 * WHAT IT DOES: Event command $8D: takes everything a character wears and puts it in the bag; his esper is just let go.
 */
EventTurn EventTakeOffEquipment(const u8 *operand)
{
    enum { LENGTH = 2 };
    u8 number = EventCharacterOffset(operand[0]);

    if (number < CHARACTERS) {
        Character *character = &game.characters[number];

        character->esper = NOTHING;
        for (unsigned place = 0; place < GEAR_PLACES; place++) {
            u16 item = character->gear[place];

            if (item != NOTHING) {
                character->gear[place] = NOTHING;
                FieldAddItem(item);
            }
        }
        FieldGatherWornEffects();
    }
    return EventNextCommand(LENGTH);
}

/*
 * @routine C0:A03A EventSetCharacterName
 * WHAT IT DOES: Event command $7F: gives a character one of the game's own names.
 */
EventTurn EventSetCharacterName(const u8 *operand)
{
    enum { LENGTH = 3 };
    u8 number = EventCharacterOffset(operand[0]);

    if (number < CHARACTERS) {
        memcpy(game.characters[number].name, character_names[operand[1]], NAME_LETTERS);
        language_name_given(&game, number);
    }
    return EventNextCommand(LENGTH);
}

/* A level, with the full points and the experience that go with it. */
static void set_level(Character *character, int level)
{
    character->level = (u8)(level < 1 ? 1 : level > TOP_LEVEL ? TOP_LEVEL : level);
    EventHitPointsForLevel(character);
    character->hp = character->hp_most;
    EventMagicPointsForLevel(character);
    character->mp = character->mp_most;
    EventExperienceForLevel(character);
}

/* Event command 0xA4: gives a character a level of the script's own choice. */
EventTurn EventSetLevel(const u8 *operand)
{
    u8 number = EventCharacterOffset(operand[0]);

    if (number < CHARACTERS) {
        set_level(&game.characters[number], operand[1]);
    }
    return EventNextCommand(3);
}

/* Event command 0x6D: gives a character the most magic points there can be. */
EventTurn EventAllMagicPoints(const u8 *operand)
{
    enum { MOST = 999 };
    u8 number = EventCharacterOffset(operand[0]);

    if (number < CHARACTERS) {
        game.characters[number].mp_most = MOST;
        game.characters[number].mp = MOST;
    }
    return EventNextCommand(2);
}

/* Event command 0x68: puts an item into a character's right hand; what was there is gone. */
EventTurn EventPutInHand(const u8 *operand)
{
    u8 number = EventCharacterOffset(operand[0]);

    if (number < CHARACTERS) {
        game.characters[number].gear[GEAR_RIGHT_HAND] = operand[1];
    }
    return EventNextCommand(3);
}

/* Event command 0xA3: a row of game.spells has a spell in full from now on. */
EventTurn EventTeachSpell(const u8 *operand)
{
    game.spells[operand[0]][operand[1]] = SPELL_LEARNT;
    return EventNextCommand(3);
}

/* Makes the record anew from a set of starting figures, at a level that suits the characters found so far. */
static void make_character(Character *character, u8 set)
{
    const CharacterStart *start = &character_starts[set];

    memcpy(character->commands, start->commands, sizeof character->commands);
    character->vigor = start->vigor;
    character->speed = start->speed;
    character->stamina = start->stamina;
    character->magic_power = start->magic_power;
    character->esper = NOTHING;
    for (unsigned place = 0; place < GEAR_PLACES; place++) {
        character->gear[place] = start->gear[place];
    }
    character->number = set;

    set_level(character, EventAverageLevel() + start->level_change);
}

/*
 * @routine C0:A07C EventSetUpCharacter
 * WHAT IT DOES: Event command $40: makes a character's record from a set of starting figures, readies his object to be
 * shown, and teaches him the skills of his level.
 */
EventTurn EventSetUpCharacter(const u8 *operand)
{
    enum { LENGTH = 3 };
    u8 number = EventCharacterOffset(operand[0]);
    Object *object = &objects[EventObjectOffset(operand[0])];

    if (number < CHARACTERS) {
        make_character(&game.characters[number], operand[1]);
        EventLearnSkillsOfLevel(&game.characters[number]);
    }
    object->movement.mover = MOVED_BY_SCRIPT;
    object->look.walks = true;
    object->state = (CharacterPlace){ .shown = false };
    return EventNextCommand(LENGTH);
}
