/* The hand on the screens for equipment and relics: how each set of choices lies, and its moves. */
#include "ff6.h"

/*
 * @routine C3:8E50 MenuEquipOptionsHandLayout
 * WHAT IT DOES: Takes the hand layout of the equipment screen's four options.
 * HOW: Four side by side; hands its place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipOptionsHandLayout(void)
{
    MenuHandLayoutHere(VER(0x8E5F, 0x95D4));
}

/*
 * @routine C3:8E56 MenuEquipOptionsHandMove
 * WHAT IT DOES: Moves the hand among the equipment screen's four options, as the player presses.
 * HOW: Works the pad, then puts the hand where it now belongs.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuEquipOptionsHandMove(void)
{
    MenuHandMove();
    MenuEquipOptionsHandPlace();
}

/*
 * @routine C3:8E59 MenuEquipOptionsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the four options.
 * HOW: Hands the list of places on.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipOptionsHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x8E64, 0x95D9));
}

/*
 * @routine C3:8E6C MenuEquipSlotsHandLayout
 * WHAT IT DOES: Takes the hand layout of the four places for equipment: two hands, head and body.
 * HOW: Four one below the other; hands its place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEquipSlotsHandLayout(void)
{
    MenuHandLayoutHere(VER(0x8E7B, 0x95F0));
}

/*
 * @routine C3:8E72 MenuEquipSlotsHandMove
 * WHAT IT DOES: Moves the hand among the four places for equipment, as the player presses.
 * HOW: Works the pad, then puts the hand where it now belongs.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuEquipSlotsHandMove(void)
{
    MenuHandMove();
    (void)MenuEquipSlotsHandPlace();
}

/*
 * @routine C3:8E75 MenuEquipSlotsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the four places for equipment.
 * HOW: Hands the list of places on.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the common routine leaves it.
 */
bool MenuEquipSlotsHandPlace(void)
{
    return MenuHandPlaceAcrossFirst(VER(0x8E80, 0x95F5)).c;
}

/*
 * @routine C3:8E88 MenuGearListLongHandLayout
 * WHAT IT DOES: Takes the hand layout of the list of things to put on, for a list that scrolls.
 * HOW: Nine rows; hands its place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearListLongHandLayout(void)
{
    MenuHandLayoutHere(VER(0x8EA6, 0x961B));
}

/*
 * @routine C3:8E8E MenuGearListLongHandMove
 * WHAT IT DOES: Moves the hand in a list of things to put on that scrolls, as the player presses.
 * HOW: Works the pad for a scrolling list, then puts the hand where it now belongs.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuGearListLongHandMove(void)
{
    MenuListCursorMove();
    MenuGearListLongHandPlace();
}

/*
 * @routine C3:8E91 MenuGearListLongHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen row of a list of things to put on that scrolls.
 * HOW: Hands the list of places on.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearListLongHandPlace(void)
{
    (void)MenuHandPlaceInList(VER(0x8EAB, 0x9620));
}

/*
 * @routine C3:8E97 MenuGearListShortHandLayout
 * WHAT IT DOES: Takes the hand layout of the list of things to put on, for a list that fits.
 * HOW: The same as for the long list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearListShortHandLayout(void)
{
    MenuHandLayoutHere(VER(0x8EA6, 0x961B));
}

/*
 * @routine C3:8E9D MenuGearListShortHandMove
 * WHAT IT DOES: Moves the hand in a list of things to put on that fits, as the player presses.
 * HOW: Works the pad, then puts the hand where it now belongs.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuGearListShortHandMove(void)
{
    MenuHandMove();
    MenuGearListShortHandPlace();
}

/*
 * @routine C3:8EA0 MenuGearListShortHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen row of a list of things to put on that fits.
 * HOW: Hands the list of places on.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuGearListShortHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x8EAB, 0x9620));
}

/*
 * @routine C3:8EBD MenuRelicOptionsHandLayout
 * WHAT IT DOES: Takes the hand layout of the relic screen's two options.
 * HOW: Two side by side; hands its place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicOptionsHandLayout(void)
{
    MenuHandLayoutHere(VER(0x8ECC, 0x9641));
}

/*
 * @routine C3:8EC3 MenuRelicOptionsHandMove
 * WHAT IT DOES: Moves the hand between the relic screen's two options, as the player presses.
 * HOW: Works the pad, then puts the hand where it now belongs.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuRelicOptionsHandMove(void)
{
    MenuHandMove();
    MenuRelicOptionsHandPlace();
}

/*
 * @routine C3:8EC6 MenuRelicOptionsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the relic screen's two options.
 * HOW: Hands the list of places on.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicOptionsHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x8ED1, 0x9646));
}

/*
 * @routine C3:8ED5 MenuRelicSlotsHandLayout
 * WHAT IT DOES: Takes the hand layout of the two places for relics.
 * HOW: One below the other; hands its place in ROM on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRelicSlotsHandLayout(void)
{
    MenuHandLayoutHere(VER(0x8EE4, 0x9659));
}

/*
 * @routine C3:8EDB MenuRelicSlotsHandMove
 * WHAT IT DOES: Moves the hand between the two places for relics, as the player presses.
 * HOW: Works the pad, then puts the hand where it now belongs.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuRelicSlotsHandMove(void)
{
    MenuHandMove();
    (void)MenuRelicSlotsHandPlace();
}

/*
 * @routine C3:8EDE MenuRelicSlotsHandPlace
 * WHAT IT DOES: Puts the hand beside the chosen one of the two places for relics.
 * HOW: Hands the list of places on.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the common routine leaves it.
 */
bool MenuRelicSlotsHandPlace(void)
{
    return MenuHandPlaceAcrossFirst(VER(0x8EE9, 0x965E)).c;
}
