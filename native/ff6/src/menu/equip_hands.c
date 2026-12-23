/* equip_hands.c: what the two hands may hold together, and how the screen marks the hands. */
#include "battle/battle_commands.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

static bool fits_both_hands(u16 item)
{
    return (item_records[item].weapon_flags & WEAPON_IN_BOTH_HANDS) != 0;
}

/*
 * @routine C3:9998 MenuTextFirstHand
 * @routine C3:999F MenuTextSecondHand
 * WHAT IT DOES: Write the names of the two hands' slots, "R-hand" and "L-hand".
 */
static void write_hand_names(u8 first_colour, u8 second_colour)
{
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_FIRST_HAND, first_colour);
    MenuTextHere(&menu_gear_texts, GEAR_TEXT_SECOND_HAND, second_colour);
}

/*
 * @routine C3:9975 MenuEquipHandNames
 * @routine C3:998F MenuEquipHandNamesPlain
 * @routine C3:99A6 MenuEquipHandNamesFirstEmpty
 * @routine C3:99CA MenuEquipHandNamesSecondEmpty
 * WHAT IT DOES: Writes the names of the two hand slots, and shows by the colour of the empty hand's name that it helps
 * to hold the weapon of the other.
 * HOW: Only with the relic for holding a weapon in both hands, if one hand is empty and the other's weapon is fit for
 * that.
 */
void MenuEquipHandNames(void)
{
    const Character *member = MenuTakeUpChosenMember();
    u8 first = LETTERS_3_BLUE, second = LETTERS_3_BLUE;

    if (MenuEquipOneWeaponInBothHands(member)) {
        if (member->gear[GEAR_RIGHT_HAND] == NOTHING) {
            first = LETTERS_3_GREY;
        } else {
            second = LETTERS_3_GREY;
        }
    }
    write_hand_names(first, second);
}

/*
 * @routine C3:99E8 MenuEquipNoteHands
 * WHAT IT DOES: Tells whether a member holds one weapon in both hands: the relic for it, one hand empty, and a weapon
 * in the other that is fit.
 */
bool MenuEquipOneWeaponInBothHands(const Character *character)
{
    u16 first = character->gear[GEAR_RIGHT_HAND], second = character->gear[GEAR_LEFT_HAND];

    if (!(worn.effects_equipment & WORN_ONE_WEAPON_BOTH_HANDS) || (first == NOTHING) == (second == NOTHING)) {
        return false;
    }
    return fits_both_hands(first == NOTHING ? second : first);
}

/*
 * @routine C3:9A42 MenuEquipMayTakeChosen
 * @routine C3:9A56 MenuEquipMayTake
 * WHAT IT DOES: Tells whether an item of the list may go in the chosen slot, by what the other hand holds.
 * HOW: For head, body and relics always. For a hand: if the other is empty, yes. If the other holds a weapon and the
 * relic for two weapons is worn, yes. Else the two must not be of the same kind, two weapons or two shields.
 */
bool MenuEquipMayTake(u16 entry, u8 slot)
{
    const Character *member = MenuTakeUpChosenMember();
    u8 kind = item_records[menu_gear_list_item(entry)].kind;
    u16 other;

    if (slot >= GEAR_HEAD || kind == ITEM_RELIC) {
        return true;
    }
    other = member->gear[slot == GEAR_LEFT_HAND ? GEAR_RIGHT_HAND : GEAR_LEFT_HAND];
    if (other == NOTHING) {
        return true;
    }
    if (item_records[other].kind != ITEM_SHIELD && (worn.effects_equipment & WORN_TWO_WEAPONS)) {
        return true;
    }
    return item_records[other].kind != kind;
}
