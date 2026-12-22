/* Battle animations: making a range of colours lighter or darker step by step. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * @routine C1:EACE BattleGfxAnimStepColourAmounts
 * WHAT IT DOES: Raises or lowers how much red, green and blue a range of colours is changed by.
 * HOW: The parameter has bits 7, 6 and 5 for red, green and blue, bit 4 for lowering, and the step in its lower half.
 * The first part picked is the one that is counted, kept from 0 to 31, and all parts picked get its value.
 */
void BattleGfxAnimStepColourAmounts(ColourAmounts *amounts)
{
    enum { RED = 0x80, GREEN = 0x40, BLUE = 0x20, LOWER = 0x10, STEP = 0x0F, MOST = 31 };
    u8 change = anim_script[0];
    int amount;

    if ((change & RED) != 0) {
        amount = amounts->red;
    } else if ((change & GREEN) != 0) {
        amount = amounts->green;
    } else if ((change & BLUE) != 0) {
        amount = amounts->blue;
    } else {
        return;
    }

    if ((change & LOWER) != 0) {
        amount -= change & STEP;
        amount = amount < 0 ? 0 : amount;
    } else {
        amount += change & STEP;
        amount = amount > MOST ? MOST : amount;
    }

    if ((change & RED) != 0) {
        amounts->red = (u8)amount;
    }
    if ((change & GREEN) != 0) {
        amounts->green = (u8)amount;
    }
    if ((change & BLUE) != 0) {
        amounts->blue = (u8)amount;
    }
}

/*
 * @routine C1:EB48 BattleGfxAnimLightenColours
 * WHAT IT DOES: Makes a range of the battle's colours from the original ones, lighter by the amounts given.
 */
void BattleGfxAnimLightenColours(u16 first, u16 count, ColourAmounts more)
{
    for (unsigned colour = first; colour < first + count; colour++) {
        battle_colours[colour] = BattleGfxAddColour(battle_colours_kept[colour], more);
    }
}

/*
 * @routine C1:EB66 BattleGfxAnimDarkenColours
 * WHAT IT DOES: Makes a range of the battle's colours from the original ones, darker by the amounts given.
 */
void BattleGfxAnimDarkenColours(u16 first, u16 count, ColourAmounts less)
{
    for (unsigned colour = first; colour < first + count; colour++) {
        battle_colours[colour] = BattleGfxSubtractColour(battle_colours_kept[colour], less);
    }
}
