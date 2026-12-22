/* Which bad states a fighter can take at all. */
#include "ff6.h"

/*
 * @routine C2:2650 BattleSetDeathAndPoisonGuards
 * WHAT IT DOES: Sorts out the guards against sudden death and poison.
 * HOW: A clear bit in $331C means the state cannot be laid on the fighter. Guarded against wounds (bit 7)
 * he gets the mark against deadly blows (bit 2 of $3AA1) instead, and the bit is set again, so that he can
 * still fall. One who takes in or shrugs off poison as an element ($3BCD bit 3) cannot be poisoned.
 * WAITS: no.
 * Entry: the fighter. Exit: nothing.
 */
void BattleSetDeathAndPoisonGuards(u8 fighter)
{
    u8 marks = rd8(fighter_marks_2 + fighter) & 0xFB;
    u8 open = rd8(open_states_1 + fighter);

    if (!(open & 0x80)) {
        open |= 0x80;
        marks |= 0x04;
    }
    wr8(fighter_marks_2 + fighter, marks);
    if (rd8(elements_without_effect + fighter) & 0x08) {
        open &= 0xFB;
    }
    wr8(open_states_1 + fighter, open);
}

/*
 * @routine C2:2675 BattleSetPairedGuards
 * WHAT IT DOES: Closes the states that a fighter has for good, and those that would undo them.
 * HOW: States his gear gives ($3C6C, $3C6D) are taken out of the open ones. States that push each other
 * out go in pairs: bits 3 and 2 of $3330, and bit 1 of it with bit 6 of $331D; if one of a pair is closed
 * so is the other. Bit 7 of $3331 closes with bit 0 of $3C6D, bit 3 of it when the event byte $3EBB
 * has bit 2.
 * WAITS: no.
 * Entry: the fighter. Exit: his byte of $331D in the high half, of $3330 in the low;
 * true when his gear gives him the state of bit 0 of $3C6D.
 */
struct r_a16_c BattleSetPairedGuards(u8 fighter)
{
    u8 last = rd8(open_states_2 + 1 + fighter);
    bool kept;
    u8 third, second;
    u16 open;

    kept = rd8(lasting_states + 1 + fighter) & 0x01;
    if (kept) {
        last &= 0x7F;
    }
    if (rd8(script_variables + 11) & 0x04) {
        last &= 0xF7;
    }
    wr8(open_states_2 + 1 + fighter, last);

    third = rd8(open_states_2 + fighter);
    second = rd8(open_states_1 + 1 + fighter);
    open = W(third, second);
    wr16(battle_scratch_1, open);
    open &= (u16)~(rd16(lasting_states + fighter) & 0xEE78);
    if ((open & 0x0240) != 0x0240) {
        open &= 0xFDBF;
    }
    second = LO(open);
    wr8(open_states_1 + 1 + fighter, second);
    third = HI(open);
    if ((third & 0x0C) != 0x0C) {
        third &= 0xF3;
    }
    wr8(open_states_2 + fighter, third);
    return (struct r_a16_c){ W(second, third), kept };
}

/*
 * @routine C2:26C9 BattleSetAllPairedGuards
 * WHAT IT DOES: Does the paired guards for all ten fighters.
 * HOW: From the last to the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleSetAllPairedGuards(void)
{
    for (int fighter = 0x12; fighter >= 0; fighter -= 2) {
        (void)BattleSetPairedGuards((u8)fighter);
    }
}
