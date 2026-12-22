/* The hand on the skills screen and in its lists: how each is laid out, moved and drawn. */
#include "ff6.h"

/*
 * @routine C3:4B50 MenuSkillsHandLayout
 * WHAT IT DOES: Sets the hand up for the seven kinds of skills.
 * HOW: One column of seven rows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsHandLayout(void)
{
    MenuHandLayoutHere(VER(0x4B6F, 0x5232));
}

/*
 * @routine C3:4B56 MenuSkillsHandMove
 * WHAT IT DOES: Moves the hand among the kinds of skills by the pad.
 * HOW: The common moving, then the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuSkillsHandMove(void)
{
    MenuHandMove();
    MenuSkillsHandPlace();
}

/*
 * @routine C3:4B59 MenuSkillsHandPlace
 * WHAT IT DOES: Finds the hand's place on the screen and keeps its choice for this member.
 * HOW: Column and row go to the member's pair at $0236.
 * WAITS: for the part of a line outside the picture.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuSkillsHandPlace(void)
{
    u16 member;

    (void)MenuHandPlaceAcrossFirst(VER(0x4B74, 0x5237));
    member = (u8)(rd8(menu_chosen_number) << 1);
    wr8(menu_member_hand_place + member, rd8(menu_hand_column));
    wr8(menu_member_hand_place + 1 + member, rd8(menu_hand_row));
}

/*
 * @routine C3:4B82 MenuMagicHandLayout
 * WHAT IT DOES: Sets the hand up for the list of spells.
 * HOW: Hands its layout to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMagicHandLayout(void)
{
    MenuHandLayoutHere(VER(0x4BA9, 0x526C));
}

/*
 * @routine C3:4B88 MenuMagicHandMove
 * WHAT IT DOES: Moves the hand in the list of spells by the pad.
 * HOW: The moving for lists that scroll, then the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuMagicHandMove(void)
{
    MenuListCursorMove();
    MenuMagicHandPlace();
}

/*
 * @routine C3:4B8B MenuMagicHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of spells and keeps it for this member.
 * HOW: Column and row in the whole list go to the member's pair at $023E, the first row shown to
 * his byte at $0246.
 * WAITS: for the part of a line outside the picture.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuMagicHandPlace(void)
{
    u16 member;

    (void)MenuHandPlaceInList(VER(0x4BAE, 0x5271));
    member = (u8)(rd8(menu_chosen_number) << 1);
    wr8(menu_member_list_place + member, rd8(menu_hand_list_column));
    wr8(menu_member_list_place + 1 + member, rd8(menu_hand_list_row));
    member = rd8(menu_chosen_number);
    wr8(menu_member_list_first_row + member, rd8(menu_list_first_row));
}

/*
 * @routine C3:4BCE MenuEightHandLayout
 * WHAT IT DOES: Sets the hand up for the lists of eight: SwdTech, Blitz and Dance.
 * HOW: Hands their layout to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEightHandLayout(void)
{
    MenuHandLayoutHere(VER(0x4BDF, 0x52B8));
}

/*
 * @routine C3:4BD4 MenuEightHandMove
 * WHAT IT DOES: Moves the hand in a list of eight by the pad.
 * HOW: The common moving, then the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuEightHandMove(void)
{
    MenuHandMove();
    (void)MenuEightHandPlace();
}

/*
 * @routine C3:4BD7 MenuEightHandPlace
 * WHAT IT DOES: Finds the hand's place in a list of eight.
 * HOW: Sets the pointer to the places itself, which the common part does once more.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the place search leaves it.
 */
bool MenuEightHandPlace(void)
{
    enum { PLACES = VER(0x4BE4, 0x52BD) };

    wr16(menu_scratch_address_1, PLACES);
    return MenuHandPlaceAcrossFirst(PLACES).c;
}

/*
 * @routine C3:4BF4 MenuLoreHandLayout
 * WHAT IT DOES: Sets the hand up for the list of lores; in the Japanese version for the espers too.
 * HOW: Hands its layout to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoreHandLayout(void)
{
    MenuHandLayoutHere(VER(0x4C03, 0x52DC));
}

/*
 * @routine C3:4BFA MenuLoreHandMove
 * WHAT IT DOES: Moves the hand in the list of lores by the pad; Japanese: the espers too.
 * HOW: The moving for lists that scroll, then the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuLoreHandMove(void)
{
    MenuListCursorMove();
    (void)MenuLoreHandPlace();
}

/*
 * @routine C3:4BFD MenuLoreHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of lores; Japanese: the espers too.
 * HOW: The place search for lists that scroll.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the place search leaves it.
 */
bool MenuLoreHandPlace(void)
{
    return MenuHandPlaceInList(VER(0x4C08, 0x52E1));
}

/*
 * @routine C3:4C18 MenuEsperHandLayout
 * WHAT IT DOES: Sets the hand up for the list of espers. In the Japanese version, whose espers
 * share the lores' layout, it is the rages' one.
 * HOW: Hands its layout to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEsperHandLayout(void)
{
    MenuHandLayoutHere(VER(0x4C27, 0x5314));
}

/*
 * @routine C3:4C1E MenuEsperHandMove
 * WHAT IT DOES: Moves the hand in the list of espers by the pad; Japanese: in the list of rages.
 * HOW: The moving for lists that scroll, then the place. The Japanese version goes on into
 * MenuRageHandPlace, which stands right behind it there.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuEsperHandMove(void)
{
    MenuListCursorMove();
#if JP
    (void)MenuRageHandPlace();
#else
    (void)MenuEsperHandPlace();
#endif
}

#if !JP
/*
 * @routine C3:4C21 MenuEsperHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of espers.
 * HOW: The place search for lists that scroll.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the place search leaves it.
 */
bool MenuEsperHandPlace(void)
{
    return MenuHandPlaceInList(0x4C2C);
}

/*
 * @routine C3:4C4C MenuRageHandLayout
 * WHAT IT DOES: Sets the hand up for the list of rages.
 * HOW: Hands its layout to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRageHandLayout(void)
{
    MenuHandLayoutHere(0x4C5B);
}

/*
 * @routine C3:4C52 MenuRageHandMove
 * WHAT IT DOES: Moves the hand in the list of rages by the pad.
 * HOW: The moving for lists that scroll, then the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuRageHandMove(void)
{
    MenuListCursorMove();
    (void)MenuRageHandPlace();
}
#endif

/*
 * @routine C3:4C55 MenuRageHandPlace
 * WHAT IT DOES: Finds the hand's place in the list of rages.
 * HOW: The place search for lists that scroll.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: carry as the place search leaves it.
 */
bool MenuRageHandPlace(void)
{
    return MenuHandPlaceInList(VER(0x4C60, 0x5319));
}
