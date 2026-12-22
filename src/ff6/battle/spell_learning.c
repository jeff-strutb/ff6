/* Learning magic from gear and espers after a battle. */
#include "ff6.h"

/*
 * Each of the actors 0 to 11 has 54 bytes from $1A6E on, one for each spell: how far it
 * is learned, up to 99, or $FF once it is known. $80 marks one just learned until it has
 * been told. $F4 points at the member's bytes.
 */
enum { SPELLS = 54, FULLY = 100, JUST_LEARNED = 0x80, KNOWN = 0xFF };

static u32 progress_of(u16 spell)
{
    return AT(0x7E, rd16(states_to_clear_1)) + spell;
}

/*
 * @routine C2:5FEF BattleLearnFromGear
 * WHAT IT DOES: Lets a character learn from what he wears, and wears the curse off the
 * shield.
 * HOW: Of the six pieces of gear, each of 30 bytes of data at D8:5000, the fourth and
 * fifth bytes are how fast it teaches and which spell. The cursed shield, item $66,
 * counts at $3EC0; when the count wraps at 256 it turns into item $67.
 * WAITS: no.
 * Entry: x the character's offset. Exit: nothing.
 */
void BattleLearnFromGear(u16 x)
{
    enum { PIECES = 6, ITEM_BYTES = 30, CURSED_SHIELD = 0x66, CURE_SHIELD = 0x67, CURSE_BROKEN = 0x01 };
    int piece;

    for (piece = 0; piece < PIECES; piece++) {
        u32 worn = character_gear + (u16)(x + piece);
        u8 item = rd8(worn), spell, speed;
        u16 record;

        if (item == 0xFF) {
            continue;
        }
        if (item == CURSED_SHIELD && inc8(cursed_shield_battles) == 0) {
            set8(battle_scratch_2, CURSE_BROKEN);
            item = CURE_SHIELD;
            wr8(worn, item);
        }
        record = BattleMultiplyBytes(W(item, ITEM_BYTES));
        spell = rd8(item_data + 4 + record);
        speed = rd8(item_data + 3 + record);
        BattleLearnSpell(speed, spell, speed == 0);
    }
}

/*
 * @routine C2:602A BattleLearnFromEsper
 * WHAT IT DOES: Lets a character learn from the esper he wears.
 * HOW: An esper's data are 11 bytes at D8:6E00; the first ten are five pairs of how fast
 * and which spell, $FF for none.
 * WAITS: no.
 * Entry: a the esper. Exit: nothing.
 */
void BattleLearnFromEsper(u8 a)
{
    enum { PAIRS = 5 };
    u16 record = BattleEsperOffset(a);
    int pair;

    for (pair = 0; pair < PAIRS; pair++) {
        u16 at = (u16)(record + pair * 2);
        u8 spell = rd8(esper_data + 1 + at), speed;

        if (spell == 0xFF) {
            continue;
        }
        speed = rd8(esper_data + at);
        BattleLearnSpell(speed, spell, speed == 0);
    }
}

/*
 * @routine C2:604B BattleLearnSpell
 * WHAT IT DOES: Brings a spell nearer to being known by the points won.
 * HOW: Adds speed times magic points, of which only the low byte is kept. At 100 the
 * spell is marked as just learned. Bit 3 of $F0 is set if the party learns magic at all,
 * so that the points are told.
 * WAITS: no.
 * Entry: a the speed, y the spell, z set if the speed is 0. Exit: nothing.
 */
void BattleLearnSpell(u8 a, u16 y, bool z)
{
    u16 gain;
    u8 progress, learns;
    unsigned sum;

    if (z) {
        BattleRewardDone();
        return;
    }
    gain = BattleMultiplyBytes(W(a, rd8(states_held_2 + 1)));
    wr8(battle_scratch_1, LO(gain));
    progress = rd8(progress_of(y));
    if (progress == KNOWN) {
        BattleRewardDone();
        return;
    }
    sum = progress;
    sum += rd8(battle_scratch_1);
    wr8(progress_of(y), sum >= FULLY ? JUST_LEARNED : (u8)sum);
    learns = rd8(battle_scratch_2 + 1);
    set8(battle_scratch_2, learns);
    BattleRewardDone();
}

/*
 * @routine C2:6133 BattleLearnedSpellsTell
 * WHAT IT DOES: Tells which spells a member has just learned.
 * HOW: From the last spell to the first, each marked $80 becomes $FF, known, with a line
 * that finds its number at $2F35.
 * WAITS: as the lines do.
 * Entry: nothing. Exit: nothing.
 */
void BattleLearnedSpellsTell(void)
{
    enum { LINE_SPELL = 0x32 };
    int spell;

    for (spell = SPELLS - 1; spell >= 0; spell--) {
        if (rd8(progress_of((u16)spell)) == JUST_LEARNED) {
            wr8(progress_of((u16)spell), KNOWN);
            wr16(message_values, (u16)spell);
            BattleSayLine_x16(LINE_SPELL);
        }
    }
}

/*
 * @routine C2:6283 BattleLearnedSpellsOf
 * WHAT IT DOES: Points $F4 at an actor's 54 bytes of learned magic.
 * HOW: The actor times 54 from $1A6E.
 * WAITS: no.
 * Entry: a the actor. Exit: nothing.
 */
void BattleLearnedSpellsOf(u8 a)
{
    wr16(states_to_clear_1, (u16)(BattleMultiplyBytes(W(a, SPELLS)) + 0x1A6E));
}

/*
 * @routine C2:6293 BattleEsperOffset
 * WHAT IT DOES: Finds an esper's place among the data on espers.
 * HOW: 11 bytes each.
 * WAITS: no.
 * Entry: a the esper. Exit: its offset.
 */
u16 BattleEsperOffset(u8 a)
{
    enum { ESPER_BYTES = 11 };

    return BattleMultiplyBytes(W(a, ESPER_BYTES));
}
