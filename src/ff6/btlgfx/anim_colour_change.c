/* Battle animations: making a range of colours lighter or darker step by step. */
#include "ff6.h"

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Gives one of the three amounts to the colour arithmetic, in `place`. An amount that the
   parameter's `bit` picks is set to the new value first. */
static void take_amount(u8 bit, u16 part, u32 place)
{
    u8 amount;

    if ((script_byte(0) & bit) != 0) {
        amount = rd8(display_scratch_1);
        wr8(AT(0x7E, rd16(display_scratch_6)) + part, amount);
    } else {
        amount = rd8(AT(0x7E, rd16(display_scratch_6)) + part);
    }
    wr8(place, amount);
}

/*
 * @routine C1:EACE BattleGfxAnimStepColourAmounts
 * WHAT IT DOES: Raises or lowers how much red, green and blue a range of colours is changed
 * by.
 * HOW: The parameter has bits 7, 6 and 5 for red, green and blue, bit 4 for lowering, and the
 * step in its lower half. The first part picked is the one that is counted, kept from 0 to
 * 31, and all parts picked get its value. With none picked the byte after the three is
 * counted, and nothing keeps the outcome.
 * WAITS: no.
 * Entry: amounts: the three bytes, in bank $7E. Exit: $14, $16 and $18, red, green and blue.
 */
void BattleGfxAnimStepColourAmounts(u16 amounts)
{
    enum { RED = 0x80, GREEN = 0x40, BLUE = 0x20, LOWER = 0x10, PARTS = 3, MOST = 0x1F };
    u8 picked, amount;
    u16 first = 0;

    wr16(display_scratch_6, amounts);
    picked = script_byte(0);
    while (first != PARTS && (picked & (RED >> first)) == 0) {
        first++;
    }
    wr8(display_scratch_1, rd8(AT(0x7E, rd16(display_scratch_6)) + first) & MOST);

    if ((script_byte(0) & LOWER) != 0) {
        wr8(display_scratch_10, script_byte(0) & 0x0F);
        amount = rd8(display_scratch_1);
        amount -= rd8(display_scratch_10);
        wr8(display_scratch_1, amount);
        if ((amount & ~MOST) != 0) {
            wr8(display_scratch_1, 0);
        }
    } else {
        amount = script_byte(0) & 0x0F;
        amount += rd8(display_scratch_1);
        wr8(display_scratch_1, amount);
        if ((amount & ~MOST) != 0) {
            wr8(display_scratch_1, MOST);
        }
    }
    wr8(display_scratch_2, script_byte(0) & (RED | GREEN | BLUE));

    take_amount(RED, 0, display_scratch_3);
    take_amount(GREEN, 1, display_scratch_4);
    take_amount(BLUE, 2, display_scratch_5);
}

/*
 * @routine C1:EB48 BattleGfxAnimLightenColours
 * WHAT IT DOES: Makes a range of the battle's colours from the original ones, lighter by the
 * amounts given.
 * HOW: C1:FC81 puts the amounts in the places they have in a colour, C1:FD13 adds them, each
 * part at most 31. The original colours are at $7C00, those shown at $7E00.
 * WAITS: no.
 * Entry: $10, the offset of the first colour in bytes; $12, how many colours, 0 for 65536;
 * $14, $16 and $18, the red, green and blue to add. Exit: 0.
 */
u16 BattleGfxAnimLightenColours(void)
{
    u16 colour;

    wr8(display_scratch_3 + 1, 0);
    wr8(display_scratch_2 + 1, 0);
    colour = rd16(display_scratch_1);
    BattleGfxSpreadColourLevels();
    do {
        wr16(battle_colours + colour, BattleGfxAddColour(rd16(battle_colours_kept + colour)));
        colour += 2;
    } while (dec16(display_scratch_2) != 0);
    return 0;
}

/*
 * @routine C1:EB66 BattleGfxAnimDarkenColours
 * WHAT IT DOES: Makes a range of the battle's colours from the original ones, darker by the
 * amounts given.
 * HOW: As C1:EB48, with C1:FCAC, which takes the amounts away, each part at least to 0.
 * WAITS: no.
 * Entry: as for C1:EB48. Exit: 0.
 */
u16 BattleGfxAnimDarkenColours(void)
{
    u16 colour;

    wr8(display_scratch_3 + 1, 0);
    wr8(display_scratch_2 + 1, 0);
    colour = rd16(display_scratch_1);
    BattleGfxSpreadColourLevels();
    do {
        wr16(battle_colours + colour, BattleGfxSubtractColour(rd16(battle_colours_kept + colour)));
        colour += 2;
    } while (dec16(display_scratch_2) != 0);
    return 0;
}
