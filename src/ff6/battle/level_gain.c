/* Gaining levels: when, what they bring, what the esper worn adds, and the arts that come of themselves. */
#include "ff6.h"

enum { TOP_LEVEL = 99, HIT_POINTS = 0, MAGIC_POINTS = 2 };

/*
 * @routine C2:606C BattleRewardDone
 * WHAT IT DOES: Nothing: where learning and levelling end.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRewardDone(void)
{
}

/*
 * Puts the experience needed for the level after this one at $F6, 3 bytes: the sum of
 * the table's words up to this level, times 8. $F9 is not cleared first and takes what
 * is carried out of the third byte.
 */
static void experience_needed(u16 level)
{
    u16 at = (u16)(level * 2), sum = 0;
    int i;

    do {
        bool over = false;
        sum = add16(sum, rd16(character_starting_data + 1406 + at), &over);
        if (over) {
            inc16(states_held_1);
        }
        at = (u16)(at - 2);
    } while (at != 0);
    for (i = 0; i < 3; i++) {
        u16 high = rd16(states_held_1);
        wr16(states_held_1, (u16)(high << 1 | sum >> 15));
        sum = (u16)(sum << 1);
    }
    wr16(states_to_clear_2, sum);
}

/*
 * @routine C2:606D BattleLevelsGain
 * WHAT IT DOES: Raises a character's level as long as his experience is enough.
 * HOW: The first gain says so, with the line at $F2, which is then cleared. Level 99 is
 * the last. A level of 0 would run through 64 KB of table.
 * WAITS: as the lines do.
 * Entry: x the character's offset, y is only passed on. Exit: y as it came.
 */
u16 BattleLevelsGain(u16 x, u16 y)
{
    for (;;) {
        u8 level, line, character;
        u16 have, need;

        wr8(states_held_1, 0);
        level = rd8(character_level + x);
        if (level >= TOP_LEVEL) {
            BattleRewardDone();
            return y;
        }
        experience_needed(level);
        have = rd16(character_experience + 1 + x);
        need = rd16(states_to_clear_2 + 1);
        if (have < need) {
            BattleRewardDone();
            return y;
        }
        if (have == need) {
            u8 low = rd8(character_experience + x);
            if (low < rd8(states_to_clear_2)) {
                BattleRewardDone();
                return y;
            }
        }
        line = rd8(battle_scratch_3);
        if (line != 0) {
            wr8(battle_scratch_3, 0);
            BattleSayLine_x16(line);
        }
        BattleLevelRaise(x);
        level = rd8(character_level + x);
        character = rd8(character_number + x);
        y = BattleLevelTeaches(W(level, character), y);
    }
}

/* Adds to a most-points word of 14 bits, held down to a limit; its top two bits stay. */
static void raise_points(u32 place, u32 gain, u16 limit)
{
    u16 word = rd16(place), sum;

    wr16(battle_scratch_1, word & 0xC000);
    sum = (u16)((word & 0x3FFF) + rd16(gain));
    if (sum > limit) {
        sum = limit;
    }
    wr16(place, sum | rd16(battle_scratch_1));
}

/*
 * @routine C2:60C2 BattleLevelRaise
 * WHAT IT DOES: Raises a character one level.
 * HOW: The new level picks the hit points and magic points gained, put at $FC and $FE;
 * the esper worn may add to them or to a strength, through the table at C2:614E by the
 * eleventh of its data bytes. Hit points stop at 9999 and magic points at 999.
 * WAITS: no.
 * Entry: x the character's offset. Exit: nothing.
 */
void BattleLevelRaise(u16 x)
{
    u8 level, esper;

    inc8(character_level + x);
    wr8(states_to_set_1 + 1, 0);
    wr8(states_to_set_2 + 1, 0);
    level = rd8(character_level + x);
    wr8(states_to_set_2, rd8(level_hp_gains + 96 + level));
    wr8(states_to_set_1, rd8(blitz_levels + 6 + level));
    esper = rd8(character_esper + x);
    if (!(esper & 0x80)) {
        u8 bonus = rd8(esper_data + 10 + BattleEsperOffset(esper));
        if (!(bonus & 0x80)) {
            u8 index = (u8)(bonus << 1);
            BattleLevelBonusTable(index, index, x);
        }
    }
    raise_points(character_hp_most + x, states_to_set_1, 9999);
    raise_points(character_mp_most + x, states_to_set_2, 999);
}

/* The esper's bonuses. The table's index says which: below 6 for hit points, 6 to 11 for magic points. */

/*
 * @routine C2:6170 BattleBonusTenth
 * WHAT IT DOES: Adds a tenth to the points gained.
 * HOW: 26/256.
 * WAITS: no.
 * Entry: x the table's index. Exit: nothing.
 */
void BattleBonusTenth(u16 x)
{
    BattleBonusPart(0x1A, x);
}

/*
 * @routine C2:6174 BattleBonusThird
 * WHAT IT DOES: Adds three tenths to the points gained.
 * HOW: 78/256.
 * WAITS: no.
 * Entry: x the table's index. Exit: nothing.
 */
void BattleBonusThird(u16 x)
{
    BattleBonusPart(0x4E, x);
}

/*
 * @routine C2:6178 BattleBonusHalf
 * WHAT IT DOES: Adds a half to the points gained.
 * HOW: 128/256.
 * WAITS: no.
 * Entry: x the table's index. Exit: nothing.
 */
void BattleBonusHalf(u16 x)
{
    BattleBonusPart(0x80, x);
}

/*
 * @routine C2:617A BattleBonusPart
 * WHAT IT DOES: Adds a part of the points gained to them.
 * HOW: Hit points at $FC for an index below 6, else magic points at $FE. The part is at
 * least 1.
 * WAITS: no.
 * Entry: a the part in 256ths, x the table's index. Exit: nothing.
 */
void BattleBonusPart(u8 a, u16 x)
{
    u16 points = x < 6 ? HIT_POINTS : MAGIC_POINTS;
    u8 gained = rd8(DP(states_to_set_1, points));
    u8 more = HI(BattleMultiplyBytes(W(a, gained)));

    if (more == 0) {
        more = 1;
    }
    BattleBonusAdd(more, points);
}

/*
 * @routine C2:618E BattleBonusAdd
 * WHAT IT DOES: Adds to the points gained.
 * HOW: An 8-bit number to a word.
 * WAITS: no.
 * Entry: a how much, x 0 for hit points, 2 for magic points. Exit: nothing.
 */
void BattleBonusAdd(u8 a, u16 x)
{
    bool carry = false;

    wr8(DP(states_to_set_1, x), add8(a, rd8(DP(states_to_set_1, x)), &carry));
    if (carry) {
        inc8(DP(states_to_set_1 + 1, x));
    }
    BattleBonusNone();
}

/*
 * @routine C2:6197 BattleBonusNone
 * WHAT IT DOES: Nothing, for two bonuses that do not exist.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleBonusNone(void)
{
}

/*
 * @routine C2:6198 BattleBonusMagic
 * WHAT IT DOES: Raises magic power by 1 or 2.
 * HOW: The fourth of the strengths; the count is carried down to the routine that adds.
 * WAITS: no.
 * Entry: x the table's index, y the character's offset. Exit: nothing.
 */
void BattleBonusMagic(u8 x, u16 y)
{
    BattleBonusStamina(x, (u16)(y + 1));
}

/*
 * @routine C2:6199 BattleBonusStamina
 * WHAT IT DOES: Raises stamina by 1 or 2.
 * HOW: The third of the strengths.
 * WAITS: no.
 * Entry: x the table's index, y the character's offset, or 1 more from the routine
 * above. Exit: nothing.
 */
void BattleBonusStamina(u8 x, u16 y)
{
    BattleBonusSpeed(x, (u16)(y + 1));
}

/*
 * @routine C2:619A BattleBonusSpeed
 * WHAT IT DOES: Raises speed by 1 or 2.
 * HOW: The second of the strengths.
 * WAITS: no.
 * Entry: x the table's index, y the character's offset, or more from the routines above.
 * Exit: nothing.
 */
void BattleBonusSpeed(u8 x, u16 y)
{
    BattleBonusVigor(x, (u16)(y + 1));
}

/*
 * @routine C2:619B BattleBonusVigor
 * WHAT IT DOES: Raises vigor, or the strength the routines above have moved on to, by 1
 * or 2.
 * HOW: Bit 1 of the table's index says 1, else 2. The strength stops at 128.
 * WAITS: no.
 * Entry: x the table's index, y the character's offset plus the strength. Exit: nothing.
 */
void BattleBonusVigor(u8 x, u16 y)
{
    enum { ONE_ONLY = 0x02, MOST = 128 };
    u8 strength = (u8)(rd8(character_strengths + y) + 1);

    if (!(x & ONE_ONLY)) {
        strength++;
    }
    if (strength > MOST) {
        strength = MOST;
    }
    wr8(character_strengths + y, strength);
}

/*
 * @routine C2:61B0 BattleBonusDouble
 * WHAT IT DOES: Doubles the hit points gained.
 * HOW: Adds them to themselves.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleBonusDouble(void)
{
    BattleBonusAdd(rd8(states_to_set_1), HIT_POINTS);
}

/* Notes an art as known and tells of the first one learned in this battle. */
static void learn_art(u32 arts, u8 art, u8 told_bit, u8 line)
{
    u8 known = rd8(arts), told;

    wr8(arts, known | art);
    if (known & art) {
        return;
    }
    told = rd8(battle_scratch_2);
    wr8(battle_scratch_2, told | told_bit);
    if (told & told_bit) {
        return;
    }
    BattleSayLine_x16(line);
}

/*
 * @routine C2:61B6 BattleLevelTeaches
 * WHAT IT DOES: Gives a character what comes with the level he has reached: spells to
 * characters 0 and 6, a sword skill to 2, a blitz to 5.
 * HOW: Two lists of 16 pairs at EC:E3C0, a spell and its level, by which the spell is
 * marked as just learned unless it is known. For the other two a bit found by level goes
 * into $1CF7 or $1D28; bits 6 and 7 of $F0 see to it that each line is said only once in
 * a battle.
 * WAITS: as the line does.
 * Entry: a the character in the low byte, the level in the high, y is only passed on.
 * Exit: y as it came.
 */
u16 BattleLevelTeaches(u16 a, u16 y)
{
    enum { TERRA = 0, CYAN = 2, SABIN = 5, CELES = 6, PAIRS = 16, JUST_LEARNED = 0x80, KNOWN = 0xFF };
    enum { SWORD_SKILLS = 0, BLITZES = 8, SWORD_TOLD = 0x40, BLITZ_TOLD = 0x80 };
    enum { LINE_SWORD = 0x42, LINE_BLITZ = 0x33 };
    u8 character = LO(a), level = HI(a);
    struct r_a8_z found;
    u16 pair;
    int left;

    if (character == CYAN) {
        found = BattleArtOfLevel(a, SWORD_SKILLS);
        if (!found.z) {
            learn_art(sword_techniques_known, found.a, SWORD_TOLD, LINE_SWORD);
        }
        return y;
    }
    if (character == SABIN) {
        found = BattleArtOfLevel(a, BLITZES);
        if (!found.z) {
            learn_art(blitzes_known, found.a, BLITZ_TOLD, LINE_BLITZ);
        }
        return y;
    }
    if (character != TERRA && character != CELES) {
        return y;
    }
    pair = character == CELES ? PAIRS * 2 : 0;
    for (left = PAIRS; left > 0; left--) {
        if (rd8(terra_spell_levels + 1 + pair) == level) {
            u8 spell = rd8(terra_spell_levels + pair);
            if (rd8(AT(0x7E, rd16(states_to_clear_1)) + spell) != KNOWN) {
                wr8(AT(0x7E, rd16(states_to_clear_1)) + spell, JUST_LEARNED);
            }
        }
        pair += 2;
    }
    return y;
}

/*
 * @routine C2:6222 BattleArtOfLevel
 * WHAT IT DOES: Finds which of eight arts comes with a level.
 * HOW: Looks for the level in eight bytes at E6:F490 while a bit moves up in $EE; it
 * falls out at the top if there is none.
 * WAITS: no.
 * Entry: a the level in the high byte, x where the list starts. Exit: a the art's bit, z set
 * if there is none.
 */
struct r_a8_z BattleArtOfLevel(u16 a, u16 x)
{
    u8 level = HI(a), art;

    wr8(battle_scratch_1, 1);
    while (rd8(sword_skill_levels + x) != level) {
        x++;
        art = rd8(battle_scratch_1);
        wr8(battle_scratch_1, (u8)(art << 1));
        if (art & 0x80) {
            break;
        }
    }
    art = rd8(battle_scratch_1);
    return (struct r_a8_z){ art, art == 0 };
}
