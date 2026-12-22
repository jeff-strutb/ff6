/*
 * Event commands that fill in a character's saved record: name, starting
 * figures, equipment, and a level to match the others.
 */
#include "ff6.h"

enum {
    CHARACTER_SIZE = 37,
    CHARACTERS_WITH_LEVELS = 14,
    STARTING_DATA_SIZE = 22,
    NAME_LENGTH = 6,
    GEAR_PLACES = 6,
    TOP_LEVEL = 99,
    EMPTY = 0xFF
};

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

static u16 multiply(u8 a, u8 b)
{
    wr8(WRMPYA, a);
    wr8(WRMPYB, b);
    return rd16(RDMPYL);
}

static void copy8(u32 to, u32 from)
{
    wr8(to, rd8(from));
}

/*
 * @routine C0:9F32 EventRaiseToAverageLevel
 * WHAT IT DOES: Event command $77: brings a character up to the average level of the characters
 * found so far. Nobody is brought down.
 * HOW: Adds the hit and magic points of the levels gained, fills both up, and teaches
 * what those levels teach. The experience is set to the least the level needs, even if
 * the level stays as it was.
 * WAITS: no.
 * Entry: the character in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventRaiseToAverageLevel(void)
{
    u16 a = EventAverageLevel();
    u8 average = LO(a);
    u16 who = EventCharacterOffset(a);

    wr8(field_scratch_4, (u8)(rd8(character_level + who) - 1));
    wr8(field_scratch_4 + 1, 0);
    if (average >= rd8(character_level + who)) {
        wr8(character_level + who, average);
        wr8(field_scratch_5, (u8)(average - 1));
        wr8(field_scratch_5 + 1, 0);
        FieldAddLevelHitPoints(who);
        a = FieldAddLevelMagicPoints(who);
        copy8(character_hp + who, character_hp_most + who);
        copy8(character_hp + 1 + who, character_hp_most + 1 + who);
        copy8(character_mp + who, character_mp_most + who);
        copy8(character_mp + 1 + who, character_mp_most + 1 + who);
        EventLearnSkillsOfLevel(a, who);
    }
    a = EventExperienceForLevel(a, who);
    return next_command(a, 2);
}

/*
 * @routine C0:9F78 EventAverageLevel
 * WHAT IT DOES: Works out the average level of the characters found so far.
 * HOW: $1EDE has a bit for each of the fourteen. The levels are added up and divided
 * by the hardware; with nobody found the answer is 3, and it is never over 99.
 * WAITS: no.
 * Entry: nothing. Exit: the level.
 */
u16 EventAverageLevel(void)
{
    u16 number;
    u16 record;
    u8 found;
    u8 average;

    wr16(field_scratch_4, rd16(event_roster_second));
    record = rd16(zero_word);
    number = record;
    wr16(field_scratch_3, record);
    wr8(field_scratch_1 + 1, 0);
    do {
        u16 left = rd16(field_scratch_4);

        wr16(field_scratch_4, left >> 1);
        if (left & 1) {
            u16 total = rd16(field_scratch_3);

            wr16(field_scratch_3, (u16)(total + rd8(character_level + record)));
            inc8(field_scratch_1 + 1);
        }
        number++;
        record += CHARACTER_SIZE;
    } while (number != CHARACTERS_WITH_LEVELS);

    wr16(WRDIVL, rd16(field_scratch_3));
    found = rd8(field_scratch_1 + 1);
    if (found != 0) {
        wr8(WRDIVB, found);
        average = rd8(RDDIVL);
    } else {
        average = 3;
    }
    return average < TOP_LEVEL ? average : TOP_LEVEL;
}

/* One of the item at $1A goes into the bag. With no free place it is lost. */
static void put_in_bag(void)
{
    enum { PLACES = 256 };
    u16 place;
    u8 count;

    for (place = rd16(zero_word); place != PLACES; place++) {
        u8 held = rd8(bag_items + place);

        if (held == rd8(field_scratch_1)) {
            count = rd8(bag_counts + place);
            if (count != 99) {
                wr8(bag_counts + place, (u8)(count + 1));
            }
            return;
        }
    }
    for (place = rd16(zero_word); place != PLACES; place++) {
        if (rd8(bag_items + place) == EMPTY) {
            wr8(bag_items + place, rd8(field_scratch_1));
            wr8(bag_counts + place, 1);
            return;
        }
    }
}

/*
 * @routine C0:9FCE EventTakeOffEquipment
 * WHAT IT DOES: Event command $8D: takes everything a character wears and puts it in the bag.
 * HOW: Empties the esper and the six places for gear; each thing is added to the ones of
 * its kind, up to 99, or takes the first free place. Then the party's equipment is
 * worked out again. The character's number is used as it is, so a party place will not do.
 * WAITS: no.
 * Entry: the character in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventTakeOffEquipment(void)
{
    u16 who = multiply(rd8(event_parameters), CHARACTER_SIZE);
    u16 a;
    int i;

    wr8(character_step_healing_stat + 2 + who, EMPTY);
    for (i = 0; i < GEAR_PLACES; i++) {
        u8 item = rd8(character_step_healing_stat + 3 + who + i);

        if (item != EMPTY) {
            wr8(field_scratch_1, item);
            wr8(character_step_healing_stat + 3 + who + i, EMPTY);
            put_in_bag();
        }
    }
    a = FieldGatherWornEffects();
    return next_command(a, 2);
}

/*
 * @routine C0:A03A EventSetCharacterName
 * WHAT IT DOES: Event command $7F: gives a character one of the names in ROM.
 * HOW: Copies the six letters from the list at C4:78C0.
 * WAITS: no.
 * Entry: the character and the name's number in the bytes after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventSetCharacterName(u16 a_in)
{
    u16 who = EventCharacterOffset(a_in);
    u16 name = multiply(NAME_LENGTH, rd8(event_parameters + 1));
    int i;

    for (i = 0; i < NAME_LENGTH; i++) {
        copy8(character_name + who + i, character_names + name + i);
    }
    return next_command(a_in, 3);
}

/*
 * @routine C0:A07C EventSetUpCharacter
 * WHAT IT DOES: Event command $40: makes a character record from a set of starting figures, at a
 * level that suits the characters found so far.
 * HOW: The sets are 22 bytes each at ED:7CA0: points, commands, strengths, gear and, in
 * bits 2 and 3 of the last byte, a change of 0, 2, 5 or -3 to the average level. The
 * level is kept from 1 to 99. The points are worked out for it and filled, the experience is
 * set to the least it needs, the object is made ready to be shown and the level's skills are
 * taught. For a party place the object lookup changes x, which should still hold the
 * record's offset, so the skills are then looked up in the wrong record.
 * WAITS: no.
 * Entry: the character and the set in the bytes after the command. Exit: what the script's
 * next commands leave.
 */
u16 EventSetUpCharacter(u16 a_in)
{
    enum { COMMANDS_AND_STRENGTHS = 8 };
    u16 who = EventCharacterOffset(a_in);
    u16 set = multiply(STARTING_DATA_SIZE, rd8(event_parameters + 1));
    struct r_x16_y16 found;
    u16 a;
    u16 change;
    u8 level;
    int i;

    for (i = 0; i < COMMANDS_AND_STRENGTHS; i++) {
        copy8(character_status + 2 + who + i, character_starting_data + 2 + set + i);
    }
    wr8(character_step_healing_stat + 2 + who, EMPTY);
    for (i = 0; i < GEAR_PLACES; i++) {
        copy8(character_step_healing_stat + 3 + who + i, character_starting_data + 15 + set + i);
    }
    copy8(character_hp_most + who, character_starting_data + set);
    copy8(character_mp_most + who, character_starting_data + 1 + set);
    wr8(character_hp_most + 1 + who, 0);
    wr8(character_mp_most + 1 + who, 0);
    copy8(character_number + who, event_parameters + 1);

    a = EventAverageLevel();
    wr8(character_level + who, LO(a));
    change = W(HI(a), (rd8(start_run_factor + set) & 0x0C) >> 2);
    level = rd8(level_change_table + change);
    level = (u8)(level + rd8(character_level + who));
    if (level == 0 || (level & 0x80)) {
        level = 1;
    }
    if (level >= TOP_LEVEL) {
        level = TOP_LEVEL;
    }
    wr8(character_level + who, level);

    EventHitPointsForLevel(who);
    copy8(character_hp + who, character_hp_most + who);
    copy8(character_hp + 1 + who, character_hp_most + 1 + who);
    a = EventMagicPointsForLevel(who);
    copy8(character_mp + who, character_mp_most + who);
    copy8(character_mp + 1 + who, character_mp_most + 1 + who);
    a = EventExperienceForLevel(a, who);

    found = EventObjectOffset(a, who);
    wr8(object_movement + found.y, (rd8(object_movement + found.y) & 0xF0) | 1);
    set8(object_look + found.y, 1);
    wr8(object_flags + found.y, 0);
    EventLearnSkillsOfLevel(a, found.x);
    return next_command(a, 3);
}

/* Sixteen pairs of spell and level: every spell up to the character's level is known in full. */
static void learn_spells(u16 a, u16 who, u32 pairs, u32 known)
{
    enum { PAIRS_SIZE = 32 };
    u16 pair = rd16(zero_word);

    do {
        u8 level = rd8(pairs + 1 + pair);

        if (level > rd8(character_level + who)) {
            return;
        }
        wr8(known + W(HI(a), rd8(pairs + pair)), 0xFF);
        pair += 2;
    } while (pair != PAIRS_SIZE);
}

/* Eight levels in rising order: a bit is set for each that has been reached. */
static void learn_skills(u16 a, u16 who, u32 levels, u32 known)
{
    enum { SKILLS = 8 };
    u16 skill;
    u8 bits;

    wr8(field_scratch_1 + 1, 0);
    for (skill = rd16(zero_word); skill != SKILLS; skill++) {
        u8 level = rd8(levels + skill);

        if (level > rd8(character_level + who)) {
            break;
        }
        inc8(field_scratch_1 + 1);
    }
    skill = W(HI(a), rd8(field_scratch_1 + 1));
    bits = rd8(known);
    bits |= rd8(skill_bits_table + skill);
    wr8(known, bits);
}

/*
 * @routine C0:A17F EventLearnSkillsOfLevel
 * WHAT IT DOES: Teaches a character all that the present level should have taught.
 * HOW: Character 0 (Terra) and 6 (Celes) get their spells, 2 (Cyan) the sword skills
 * and 5 (Sabin) the blitzes; nobody else learns by level here.
 * WAITS: no.
 * Entry: the character record's offset. Exit: nothing.
 */
void EventLearnSkillsOfLevel(u16 a_in, u16 who)
{
    enum { TERRA = 0, CYAN = 2, SABIN = 5, CELES = 6 };

    switch (rd8(character_number + who)) {
    case TERRA:
        learn_spells(a_in, who, terra_spell_levels, spells_known);
        break;
    case CELES:
        learn_spells(a_in, who, celes_spell_levels, celes_spells);
        break;
    case CYAN:
        learn_skills(a_in, who, sword_skill_levels, sword_techniques_known);
        break;
    case SABIN:
        learn_skills(a_in, who, blitz_levels, blitzes_known);
        break;
    default:
        break;
    }
}

/*
 * @routine C0:A235 EventExperienceForLevel
 * WHAT IT DOES: Sets a character's experience to the least the level needs.
 * HOW: Adds up the table at ED:8220 for each level below, 24 bits wide; the table is in
 * eighths, so the sum is shifted up three times at the end.
 * WAITS: no.
 * Entry: the character record's offset. Exit: the top byte of the experience; the high
 * byte of A is zero except at level 1, where it is as it came.
 */
u16 EventExperienceForLevel(u16 a_in, u16 who)
{
    u8 high = HI(a_in);
    u16 entry;
    u8 top;

    wr8(field_scratch_1 + 1, rd8(character_level + who));
    entry = rd16(zero_word);
    wr16(field_scratch_pointer, entry);
    wr8(field_scratch_pointer + 2, 0);
    while (dec8(field_scratch_1 + 1) != 0) {
        u16 step = rd16(level_experience + entry);
        bool carry = false;

        wr16(field_scratch_pointer, add16(step, rd16(field_scratch_pointer), &carry));
        wr8(field_scratch_pointer + 2, add8(rd8(field_scratch_pointer + 2), 0, &carry));
        entry += 2;
        high = 0;
    }
    for (int times = 0; times < 3; times++) {       /* the table holds an eighth */
        u8 out = 0;

        for (u32 at = field_scratch_pointer; at <= field_scratch_pointer + 2; at++) {
            u8 part = rd8(at);

            wr8(at, (u8)(part << 1 | out));
            out = part >> 7;
        }
    }

    copy8(character_experience + who, field_scratch_pointer);
    copy8(character_experience + 1 + who, field_scratch_pointer + 1);
    top = rd8(field_scratch_pointer + 2);
    wr8(character_experience + 2 + who, top);
    return W(high, top);
}

/* The starting figure of the character's set plus what each level so far has added. */
static void points_for_level(u16 who, u32 starting, u32 gains, u32 most)
{
    u16 set;
    u16 level;

    wr8(WRMPYA, STARTING_DATA_SIZE);
    wr8(WRMPYB, rd8(character_number + who));
    wr8(field_scratch_1 + 1, rd8(character_level + who));
    wr8(field_scratch_3 + 1, 0);
    set = rd16(RDMPYL);
    wr8(field_scratch_3, rd8(starting + set));
    level = rd16(zero_word);
    while (dec8(field_scratch_1 + 1) != 0) {
        u8 gain = rd8(gains + level);

        wr16(field_scratch_3, (u16)(rd16(field_scratch_3) + gain));
        level++;
    }
    wr16(most + who, rd16(field_scratch_3));
}

/*
 * @routine C0:A27E EventHitPointsForLevel
 * WHAT IT DOES: Works out the most hit points a character has at the present level.
 * HOW: The starting figure plus the gains at E6:F4A0 for each level below.
 * WAITS: no.
 * Entry: the character record's offset. Exit: nothing.
 */
void EventHitPointsForLevel(u16 who)
{
    points_for_level(who, character_starting_data, level_hp_gains, character_hp_most);
}

/*
 * @routine C0:A2BC EventMagicPointsForLevel
 * WHAT IT DOES: Works out the most magic points a character has at the present level.
 * HOW: The starting figure plus the gains at E6:F502 for each level below.
 * WAITS: no.
 * Entry: the character record's offset. Exit: zero.
 */
u16 EventMagicPointsForLevel(u16 who)
{
    points_for_level(who, character_starting_data + 1, level_mp_gains, character_mp_most);
    return 0;
}
