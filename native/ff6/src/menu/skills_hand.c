/* The hand on the skills screen and in its lists: how each is laid out, moved and placed. */
#include "menu/menu_items.h"

/*
 * @routine C3:4B50 MenuSkillsHandLayout
 * WHAT IT DOES: The hand to the first of the seven kinds of skills.
 */
void MenuSkillsHandLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_SKILLS));
}

/*
 * @routine C3:4B56 MenuSkillsHandMove
 * WHAT IT DOES: Moves the hand among the kinds of skills.
 */
void MenuSkillsHandMove(void)
{
    MenuHandMove();
    MenuSkillsHandPlace();
}

/*
 * @routine C3:4B59 MenuSkillsHandPlace
 * WHAT IT DOES: Finds the hand's place on the screen and keeps its choice for this member.
 */
void MenuSkillsHandPlace(void)
{
    MenuHandPlaceAcrossFirst(items_hand_places(ITEMS_HAND_SKILLS));
    hands_kept.skills[menu_chosen_number] = (HandChoice){ menu_hand.column, menu_hand.row };
}

/*
 * @routine C3:4B82 MenuMagicHandLayout
 * WHAT IT DOES: The hand to the first of the spells.
 */
void MenuMagicHandLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_MAGIC));
}

/*
 * @routine C3:4B88 MenuMagicHandMove
 * WHAT IT DOES: Moves the hand in the list of spells.
 */
void MenuMagicHandMove(void)
{
    MenuListCursorMove();
    MenuMagicHandPlace();
}

/*
 * @routine C3:4B8B MenuMagicHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of spells and keeps it, and the first row shown, for this member.
 */
void MenuMagicHandPlace(void)
{
    MenuHandPlaceInList(items_hand_places(ITEMS_HAND_MAGIC));
    hands_kept.list[menu_chosen_number] = (HandChoice){ menu_hand.list_column, menu_hand.list_row };
    hands_kept.list_first_row[menu_chosen_number] = menu_list.first_row;
}

/*
 * @routine C3:4BCE MenuEightHandLayout
 * WHAT IT DOES: The hand to the first place in the lists of eight: SwdTech, Blitz and Dance.
 */
void MenuEightHandLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_EIGHT));
}

/*
 * @routine C3:4BD4 MenuEightHandMove
 * WHAT IT DOES: Moves the hand in a list of eight.
 */
void MenuEightHandMove(void)
{
    MenuHandMove();
    MenuEightHandPlace();
}

/*
 * @routine C3:4BD7 MenuEightHandPlace
 * WHAT IT DOES: Finds the hand's place in a list of eight.
 */
void MenuEightHandPlace(void)
{
    MenuHandPlaceAcrossFirst(items_hand_places(ITEMS_HAND_EIGHT));
}

/*
 * @routine C3:4BF4 MenuLoreHandLayout
 * WHAT IT DOES: The hand to the first of the lores.
 */
void MenuLoreHandLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_LORES));
}

/*
 * @routine C3:4BFA MenuLoreHandMove
 * WHAT IT DOES: Moves the hand in the list of lores.
 */
void MenuLoreHandMove(void)
{
    MenuListCursorMove();
    MenuLoreHandPlace();
}

/*
 * @routine C3:4BFD MenuLoreHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of lores.
 */
void MenuLoreHandPlace(void)
{
    MenuHandPlaceInList(items_hand_places(ITEMS_HAND_LORES));
}

/*
 * @routine C3:4C18 MenuEsperHandLayout
 * WHAT IT DOES: The hand to the first of the espers.
 * HOW: The Japanese version has the lores' layout and places for them, and its routine at this place is the rages'.
 */
void MenuEsperHandLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_ESPERS));
}

/*
 * @routine C3:4C1E MenuEsperHandMove
 * WHAT IT DOES: Moves the hand in the list of espers.
 */
void MenuEsperHandMove(void)
{
    MenuListCursorMove();
    MenuEsperHandPlace();
}

/*
 * @routine C3:4C21 MenuEsperHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of espers.
 */
void MenuEsperHandPlace(void)
{
    MenuHandPlaceInList(items_hand_places(ITEMS_HAND_ESPERS));
}

/*
 * @routine C3:4C4C MenuRageHandLayout
 * WHAT IT DOES: The hand to the first of the rages.
 */
void MenuRageHandLayout(void)
{
    MenuHandLayout(items_hand_layout(ITEMS_HAND_RAGES));
}

/*
 * @routine C3:4C52 MenuRageHandMove
 * WHAT IT DOES: Moves the hand in the list of rages.
 */
void MenuRageHandMove(void)
{
    MenuListCursorMove();
    MenuRageHandPlace();
}

/*
 * @routine C3:4C55 MenuRageHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of rages.
 */
void MenuRageHandPlace(void)
{
    MenuHandPlaceInList(items_hand_places(ITEMS_HAND_RAGES));
}
