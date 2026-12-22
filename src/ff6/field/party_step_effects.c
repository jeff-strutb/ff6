/* What every step of the party does by itself: poison, healing, flags and the step count. */
#include "ff6.h"

enum {
    CHARACTERS = 16,
    CHARACTER_SIZE = 37,
    IN_USE = 0x40,          /* character_flags: this character can be had */
    PARTY_NUMBER = 0x07,    /* character_flags: the party it is in */
    STATUS_OUT = 0xC2,      /* character_status: the states that keep a character from healing */
    STATUS_POISON = 0x04,
    HEALING_RELIC = 0xE5
};

/*
 * @routine C0:4A3F FieldStepPoisonAndHeal
 * WHAT IT DOES: The hit points a step costs or gives. A member of the walking
 * party who wears relic $E5 in either relic place gains a quarter of the stat
 * at $161C, up to the full hit points. A poisoned one loses a thirty second
 * of the full hit points, but never the last one, and the screen flashes.
 * HOW: Goes through the 16 characters, 37 bytes each, and takes those who are
 * in use and in the party that walks. FieldFindMostHitPoints leaves the full hit points
 * with their bonus at $1E. The four words at $1E are saved and put back. The
 * flash is started once for each poisoned member, which is the same as once.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 FieldStepPoisonAndHeal(void)
{
    u16 saved_1e = rd16(field_scratch_3);
    u16 saved_20 = rd16(field_scratch_4);
    u16 saved_22 = rd16(field_scratch_5);
    u16 saved_24 = rd16(field_scratch_6);
    u16 who = rd16(zero_word);
    u16 y = who;

    for (; who != CHARACTERS; who++, y = (u16)(y + CHARACTER_SIZE)) {
        u8 party;

        if ((rd8(character_flags + who) & IN_USE) == 0) {
            continue;
        }
        party = rd8(character_flags + who) & PARTY_NUMBER;
        if (party != rd8(party_number)) {
            continue;
        }

        if ((rd8(character_status + y) & STATUS_OUT) == 0
            && (rd8(character_relic_1 + y) == HEALING_RELIC || rd8(character_relic_2 + y) == HEALING_RELIC)) {
            u8 high = HI(FieldFindMostHitPoints(y));
            u16 hp = W(high, rd8(character_step_healing_stat + y) >> 2);

            hp = (u16)(hp + rd16(character_hp + y));
            if (hp >= rd16(field_scratch_3)) {
                hp = rd16(field_scratch_3);
            }
            wr16(character_hp + y, hp);
        }

        if (rd8(character_status + y) & STATUS_POISON) {
            u16 hp, loss;

            wr8(mosaic_speed, 0x0F);
            wr16(mosaic_count, 0x0F00);
            (void)FieldFindMostHitPoints(y);
            wr16(field_scratch_3, rd16(field_scratch_3) >> 5);
            hp = rd16(character_hp + y);
            loss = rd16(field_scratch_3);
            wr16(character_hp + y, hp > loss ? (u16)(hp - loss) : 1);
        }
    }

    wr16(field_scratch_6, saved_24);
    wr16(field_scratch_5, saved_22);
    wr16(field_scratch_4, saved_20);
    wr16(field_scratch_3, saved_1e);
    return 0;
}

/*
 * @routine C0:4AEC FieldStepClearPartyFlags
 * WHAT IT DOES: Clears the four event flags that belong to the party that walks.
 * HOW: Party 1 has the high half of $1ED8, party 2 the low half of $1ED9 and
 * party 3 the high half of $1ED9. Each flag is cleared by itself, lowest bit
 * first. Any other party number clears nothing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldStepClearPartyFlags(void)
{
    int bit;

    switch (rd8(party_number)) {
    case 1:
        for (bit = 0x10; bit <= 0x80; bit <<= 1) {
            clear8(event_flags + 88, (u8)bit);
        }
        break;
    case 2:
        for (bit = 0x01; bit <= 0x08; bit <<= 1) {
            clear8(event_flags + 89, (u8)bit);
        }
        break;
    case 3:
        for (bit = 0x10; bit <= 0x80; bit <<= 1) {
            clear8(event_flags + 89, (u8)bit);
        }
        break;
    default:
        break;
    }
}

/*
 * @routine C0:4B60 FieldStepCount
 * WHAT IT DOES: Counts a step, up to 9,999,999.
 * HOW: Adds one to the 24-bit count at $1866 unless it is $98967F already.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldStepCount(void)
{
    if (rd8(party_steps) == 0x7F && rd8(party_steps + 1) == 0x96 && rd8(party_steps + 2) == 0x98) {
        return;
    }
    if (inc8(party_steps) == 0 && inc8(party_steps + 1) == 0) {
        inc8(party_steps + 2);
    }
}
