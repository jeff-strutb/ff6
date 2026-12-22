/* level_gain.c: gaining levels: when, what they bring, what the esper worn adds, and the arts that come with them. */
#include "battle/battle_flow.h"
#include "data/field_objects_tables.h"
#include "data/menu_gear_tables.h"
#include "data/menu_items_tables.h"

/* Whether a character has the experience for the level after his. */
static bool level_reached(const Character *character)
{
    enum { TOP_LEVEL = 99, EXPERIENCE_UNIT = 8 };
    u32 needed = 0;

    if (character->level >= TOP_LEVEL) {
        return false;
    }
    for (int level = 0; level < character->level; level++) {
        needed += (u32)level_experience[level] * EXPERIENCE_UNIT;
    }
    return character->experience >= needed;
}

/*
 * @routine C2:6170 BattleBonusTenth
 * @routine C2:6174 BattleBonusThird
 * @routine C2:6178 BattleBonusHalf
 * @routine C2:617A BattleBonusPart
 * @routine C2:618E BattleBonusAdd
 * WHAT IT DOES: Adds a part of the points gained to them, at least 1.
 */
static u16 with_part(u16 gained, u8 parts_of_256)
{
    u16 more = gained * parts_of_256 / 256;

    return gained + (more == 0 ? 1 : more);
}

/*
 * @routine C2:6198 BattleBonusMagic
 * @routine C2:6199 BattleBonusStamina
 * @routine C2:619A BattleBonusSpeed
 * @routine C2:619B BattleBonusVigor
 * WHAT IT DOES: Raises one of the four strengths by 1 or 2, to 128 at most.
 */
static void raise_strength(u8 *strength, u8 by)
{
    enum { MOST = 128 };

    *strength = *strength + by > MOST ? MOST : (u8)(*strength + by);
}

/*
 * @routine C2:61B0 BattleBonusDouble
 * @routine C2:6197 BattleBonusNone
 * WHAT IT DOES: What the esper worn adds to a new level: to the hit or magic points gained, or to a strength.
 */
static void add_esper_bonus(Character *character, u16 *hp_gained, u16 *mp_gained)
{
    enum { A_TENTH = 26, THREE_TENTHS = 78, A_HALF = 128 };         /* of 256 */

    if (character->esper == NOTHING) {
        return;
    }
    switch (esper_records[character->esper].bonus) {
    case 0: *hp_gained = with_part(*hp_gained, A_TENTH); break;
    case 1: *hp_gained = with_part(*hp_gained, THREE_TENTHS); break;
    case 2: *hp_gained = with_part(*hp_gained, A_HALF); break;
    case 3: *mp_gained = with_part(*mp_gained, A_TENTH); break;
    case 4: *mp_gained = with_part(*mp_gained, THREE_TENTHS); break;
    case 5: *mp_gained = with_part(*mp_gained, A_HALF); break;
    case 6: *hp_gained *= 2; break;
    case 9: raise_strength(&character->vigor, 1); break;
    case 10: raise_strength(&character->vigor, 2); break;
    case 11: raise_strength(&character->speed, 1); break;
    case 12: raise_strength(&character->speed, 2); break;
    case 13: raise_strength(&character->stamina, 1); break;
    case 14: raise_strength(&character->stamina, 2); break;
    case 15: raise_strength(&character->magic_power, 1); break;
    case 16: raise_strength(&character->magic_power, 2); break;
    default: break;                     /* 7 and 8 do nothing, and no esper has them */
    }
}

static u16 raised(u16 points, u16 by, u16 most)
{
    return points + by > most ? most : points + by;
}

/*
 * @routine C2:60C2 BattleLevelRaise
 * WHAT IT DOES: Raises a character one level: more hit and magic points, and what his esper adds.
 */
static void raise_level(Character *character)
{
    enum { MOST_HP = 9999, MOST_MP = 999 };
    u16 hp_gained = level_hp_gains[character->level - 1];
    u16 mp_gained = level_mp_gains[character->level - 1];

    character->level++;
    add_esper_bonus(character, &hp_gained, &mp_gained);
    character->hp_most = raised(character->hp_most, hp_gained, MOST_HP);
    character->mp_most = raised(character->mp_most, mp_gained, MOST_MP);
}

/*
 * @routine C2:6222 BattleArtOfLevel
 * WHAT IT DOES: Has a character know the art that comes with his level, of eight, if there is one. True when it is new.
 */
static bool learn_art(u8 *arts, const u8 levels[SKILLS_BY_LEVEL], u8 level)
{
    for (int art = 0; art < SKILLS_BY_LEVEL; art++) {
        if (levels[art] == level) {
            bool is_new = !(*arts >> art & 1);

            *arts |= (u8)(1u << art);
            return is_new;
        }
    }
    return false;
}

static void learn_magic(const Character *character, const SpellAtLevel spells[SPELLS_BY_LEVEL])
{
    for (int n = 0; n < SPELLS_BY_LEVEL; n++) {
        u8 *progress = &game.spells[character->number][spells[n].spell];

        if (spells[n].level == character->level && *progress != SPELL_LEARNT) {
            *progress = SPELL_JUST_LEARNT;
        }
    }
}

/*
 * @routine C2:61B6 BattleLevelTeaches
 * WHAT IT DOES: Gives a character what comes with the level he has reached: spells to Terra and Celes, a sword
 * technique to Cyan, a blitz to Sabin. Gives the line that tells of it, or NO_LINE.
 * HOW: A line about an art is said only once in a battle. The spells are told later, with the others learnt.
 */
static u8 level_teaches(const Character *character)
{
    switch (character->number) {
    case CHARACTER_TERRA:
        learn_magic(character, terra_spell_levels);
        break;
    case CHARACTER_CELES:
        learn_magic(character, celes_spell_levels);
        break;
    case CHARACTER_CYAN:
        if (learn_art(&game.swordtechs, sword_skill_levels, character->level) && !winnings.swordtech_told) {
            winnings.swordtech_told = true;
            return LINE_SWORDTECH;
        }
        break;
    case CHARACTER_SABIN:
        if (learn_art(&game.blitzes, blitz_levels, character->level) && !winnings.blitz_told) {
            winnings.blitz_told = true;
            return LINE_BLITZ;
        }
        break;
    }
    return NO_LINE;
}

/*
 * @routine C2:606D BattleLevelsGain
 * WHAT IT DOES: Raises a member's level as long as his experience is enough, up to 99.
 * HOW: Only the first level says so. message_values[1] is the member.
 */
Flow BattleLevelsGain(u8 member)
{
    enum { LOOKING, LEVEL_TOLD, ART_TOLD };
    struct { bool told; u8 line; } *k;
    FlowStep *step = FLOW_ENTER(k);
    Character *character = member_character(member);

    for (;;) {
        switch (step->at) {
        case LOOKING:
            if (!level_reached(character)) {
                return flow_done();
            }
            step->at = LEVEL_TOLD;
            break;
        case LEVEL_TOLD:
            if (!k->told && BattleSayLine(LINE_LEVEL) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->told = true;
            raise_level(character);
            k->line = level_teaches(character);
            step->at = ART_TOLD;
            break;
        case ART_TOLD:
            if (BattleSayLine(k->line) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = LOOKING;
            break;
        }
    }
}
