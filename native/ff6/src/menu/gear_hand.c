/* gear_hand.c: the hand on the screens for equipment and relics: how each set of choices lies, and its moves. */
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/*
 * @routine C3:8E50 MenuEquipOptionsHandLayout
 * WHAT IT DOES: Takes the hand to the equipment screen's four options, side by side.
 */
void MenuEquipOptionsHandLayout(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_EQUIP_OPTIONS]);
}

/*
 * @routine C3:8E56 MenuEquipOptionsHandMove
 * WHAT IT DOES: Moves the hand among the equipment screen's four options, as the player presses.
 */
void MenuEquipOptionsHandMove(void)
{
    MenuHandMove();
    MenuEquipOptionsHandPlace();
}

/*
 * @routine C3:8E59 MenuEquipOptionsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the four options.
 */
void MenuEquipOptionsHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_EQUIP_OPTIONS);
}

/*
 * @routine C3:8E6C MenuEquipSlotsHandLayout
 * WHAT IT DOES: Takes the hand to the four places for equipment, one below the other: two hands, head and body.
 */
void MenuEquipSlotsHandLayout(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_EQUIP_SLOTS]);
}

/*
 * @routine C3:8E72 MenuEquipSlotsHandMove
 * WHAT IT DOES: Moves the hand among the four places for equipment, as the player presses.
 */
void MenuEquipSlotsHandMove(void)
{
    MenuHandMove();
    MenuEquipSlotsHandPlace();
}

/*
 * @routine C3:8E75 MenuEquipSlotsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the four places for equipment.
 */
void MenuEquipSlotsHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_EQUIP_SLOTS);
}

/*
 * @routine C3:8E88 MenuGearListLongHandLayout
 * @routine C3:8E97 MenuGearListShortHandLayout
 * WHAT IT DOES: Takes the hand to the list of things to put on, nine rows.
 */
void MenuGearListHandLayout(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_LIST]);
}

/*
 * @routine C3:8E8E MenuGearListLongHandMove
 * WHAT IT DOES: Moves the hand in a list of things to put on that scrolls, as the player presses.
 */
void MenuGearListLongHandMove(void)
{
    MenuListCursorMove();
    MenuGearListLongHandPlace();
}

/*
 * @routine C3:8E91 MenuGearListLongHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen row of a list of things to put on that scrolls.
 */
void MenuGearListLongHandPlace(void)
{
    MenuHandPlaceInList(menu_gear_hand_places + GEAR_PLACES_LIST);
}

/*
 * @routine C3:8E9D MenuGearListShortHandMove
 * WHAT IT DOES: Moves the hand in a list of things to put on that fits, as the player presses.
 */
void MenuGearListShortHandMove(void)
{
    MenuHandMove();
    MenuGearListShortHandPlace();
}

/*
 * @routine C3:8EA0 MenuGearListShortHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen row of a list of things to put on that fits.
 */
void MenuGearListShortHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_LIST);
}

/*
 * @routine C3:8EBD MenuRelicOptionsHandLayout
 * WHAT IT DOES: Takes the hand to the relic screen's two options, side by side.
 */
void MenuRelicOptionsHandLayout(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_RELIC_OPTIONS]);
}

/*
 * @routine C3:8EC3 MenuRelicOptionsHandMove
 * WHAT IT DOES: Moves the hand between the relic screen's two options, as the player presses.
 */
void MenuRelicOptionsHandMove(void)
{
    MenuHandMove();
    MenuRelicOptionsHandPlace();
}

/*
 * @routine C3:8EC6 MenuRelicOptionsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the relic screen's two options.
 */
void MenuRelicOptionsHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_RELIC_OPTIONS);
}

/*
 * @routine C3:8ED5 MenuRelicSlotsHandLayout
 * WHAT IT DOES: Takes the hand to the two places for relics, one below the other.
 */
void MenuRelicSlotsHandLayout(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_RELIC_SLOTS]);
}

/*
 * @routine C3:8EDB MenuRelicSlotsHandMove
 * WHAT IT DOES: Moves the hand between the two places for relics, as the player presses.
 */
void MenuRelicSlotsHandMove(void)
{
    MenuHandMove();
    MenuRelicSlotsHandPlace();
}

/*
 * @routine C3:8EDE MenuRelicSlotsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the two places for relics.
 */
void MenuRelicSlotsHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_RELIC_SLOTS);
}
