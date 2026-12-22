/* Where the hand may stand in the settings menus: how many places, and where each is. */
#include "ff6.h"

/*
 * A layout is five bytes in this bank: how the hand goes round at the edges, the column and row
 * it begins at, columns, rows. The list of places behind it has a byte across and a byte down
 * for each.
 */

/*
 * @routine C3:36FF MenuGogoHandLayout
 * WHAT IT DOES: Lays out the hand for the four commands on the status screen of the character
 * who may choose his own, Gogo.
 * HOW: Hands the layout at C3:370E to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGogoHandLayout(void)
{
    MenuHandLayoutHere(VER(0x370E, 0x37D6));
}

/*
 * @routine C3:3705 MenuGogoHandMove
 * WHAT IT DOES: Moves the hand among Gogo's four commands by the buttons and places it.
 * HOW: The common move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGogoHandMove(void)
{
    MenuHandMove();
    MenuGogoHandPlace();
}

/*
 * @routine C3:3708 MenuGogoHandPlace
 * WHAT IT DOES: Places the hand at one of Gogo's four commands.
 * HOW: Hands the places at C3:3713 to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuGogoHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x3713, 0x37DB));
}

/*
 * @routine C3:3858 MenuConfigHandLayout
 * WHAT IT DOES: Lays out the hand for the first page of the settings.
 * HOW: Hands the layout at C3:3867, nine rows and in the Japanese version ten, to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigHandLayout(void)
{
    MenuHandLayoutHere(VER(0x3867, 0x3936));
}

/*
 * @routine C3:385E MenuConfigHandMove
 * WHAT IT DOES: Moves the hand on the first page of the settings by the buttons and places it.
 * HOW: The common move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigHandMove(void)
{
    MenuHandMove();
    MenuConfigHandPlace();
}

/*
 * @routine C3:3861 MenuConfigHandPlace
 * WHAT IT DOES: Places the hand on the first page of the settings.
 * HOW: Hands the places at C3:386C to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x386C, 0x393B));
}

/*
 * @routine C3:387E MenuConfigTwoHandLayout
 * WHAT IT DOES: Lays out the hand for the second page of the settings.
 * HOW: Hands the layout at C3:388D, six rows, to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigTwoHandLayout(void)
{
    MenuHandLayoutHere(VER(0x388D, 0x395E));
}

/*
 * @routine C3:3884 MenuConfigTwoHandMove
 * WHAT IT DOES: Moves the hand on the second page of the settings by the buttons and places it.
 * HOW: The common move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigTwoHandMove(void)
{
    MenuHandMove();
    MenuConfigTwoHandPlace();
}

/*
 * @routine C3:3887 MenuConfigTwoHandPlace
 * WHAT IT DOES: Places the hand on the second page of the settings.
 * HOW: Hands the places at C3:3892 to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigTwoHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x3892, 0x3963));
}

/*
 * @routine C3:45B6 MenuArrangeHandLayout
 * WHAT IT DOES: Lays out the hand for choosing a member on the screen that arranges commands.
 * HOW: Hands the layout at C3:45C5, five rows, to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeHandLayout(void)
{
    MenuHandLayoutHere(VER(0x45C5, 0x46A6));
}

/*
 * @routine C3:45BC MenuArrangeHandMove
 * WHAT IT DOES: Moves the hand among the members and the heading by the buttons and places it.
 * HOW: The common move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeHandMove(void)
{
    MenuHandMove();
    MenuArrangeHandPlace();
}

/*
 * @routine C3:45BF MenuArrangeHandPlace
 * WHAT IT DOES: Places the hand at a member, or at the heading, which is the fifth place.
 * HOW: Hands the places at C3:45CA to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x45CA, 0x46AB));
}

/*
 * @routine C3:45D4 MenuArrangeCommandHandLayout
 * WHAT IT DOES: Lays out the hand for one member's four commands, which stand in a cross.
 * HOW: Hands the layout at C3:464A to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandLayout(void)
{
    MenuHandLayoutHere(VER(0x464A, 0x472B));
}

/*
 * @routine C3:45DA MenuArrangeCommandHandPlace
 * WHAT IT DOES: Places the hand at a command of the member at $64.
 * HOW: Jump table of the four members.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandPlace(void)
{
    u8 index = (u8)(rd8(menu_number_kept) << 1);

    MenuArrangeHandPlaceTable(index);
}

/*
 * @routine C3:45EA MenuArrangeCommandHandFirst
 * WHAT IT DOES: Places the hand at a command of the first member.
 * HOW: Hands the four places at C3:464F to the common routine: up, left, right, down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandFirst(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x464F, 0x4730));
}

/*
 * @routine C3:45F0 MenuArrangeCommandHandSecond
 * WHAT IT DOES: Places the hand at a command of the second member.
 * HOW: The same with the places at C3:4657.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandSecond(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x4657, 0x4738));
}

/*
 * @routine C3:45F6 MenuArrangeCommandHandThird
 * WHAT IT DOES: Places the hand at a command of the third member.
 * HOW: The same with the places at C3:465F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandThird(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x465F, 0x4740));
}

/*
 * @routine C3:45FC MenuArrangeCommandHandFourth
 * WHAT IT DOES: Places the hand at a command of the fourth member.
 * HOW: The same with the places at C3:4667.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandFourth(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x4667, 0x4748));
}

/*
 * @routine C3:4602 MenuArrangeCommandHandMove
 * WHAT IT DOES: Moves the hand in the cross of the four commands of the member at $64 and places it.
 * HOW: The move by direction, then a jump table of the four members.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandMove(void)
{
    u8 index;

    MenuArrangeCommandHandDirection();
    index = (u8)(rd8(menu_number_kept) << 1);
    MenuArrangeHandMoveTable(index);
}

/* One direction of the cross: puts the hand there, with the sound of the hand moving. */
static void cross_direction(u8 button, u8 place)
{
    if (rd8(menu_buttons_repeating + 1) & button) {
        wr8(menu_hand_row, place);
        MenuSoundHand();
    }
}

/*
 * @routine C3:4615 MenuArrangeCommandHandDirection
 * WHAT IT DOES: Puts the hand at the command that lies in the direction pressed: up is place 0,
 * left 1, right 2, down 3.
 * HOW: Tries up, down, left, right in turn; with two pressed the later one holds. The sound is
 * asked for even when the hand stood there already.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArrangeCommandHandDirection(void)
{
    enum { RIGHT = 0x01, LEFT = 0x02, DOWN = 0x04, UP = 0x08 };

    wr8(menu_hand_column, 0);
    cross_direction(UP, 0);
    cross_direction(DOWN, 3);
    cross_direction(LEFT, 1);
    cross_direction(RIGHT, 2);
}

/*
 * @routine C3:48D7 MenuPadHandLayout
 * WHAT IT DOES: Lays out the hand for the screen that gives each member a controller.
 * HOW: Hands the layout at C3:48E6, four rows, to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadHandLayout(void)
{
    MenuHandLayoutHere(VER(0x48E6, 0x4A1B));
}

/*
 * @routine C3:48DD MenuPadHandMove
 * WHAT IT DOES: Moves the hand on the controller screen by the buttons and places it.
 * HOW: The common move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadHandMove(void)
{
    MenuHandMove();
    MenuPadHandPlace();
}

/*
 * @routine C3:48E0 MenuPadHandPlace
 * WHAT IT DOES: Places the hand at a member on the controller screen.
 * HOW: Hands the places at C3:48EB to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPadHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x48EB, 0x4A20));
}

#if JP
/*
 * @routine_jp C3:4AD4 MenuButtonsHandLayout
 * WHAT IT DOES: Lays out the hand for the screen that gives the buttons their work.
 * HOW: Hands the layout at C3:4AE3, seven rows, to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsHandLayout(void)
{
    MenuHandLayoutHere(0x4AE3);
}

/*
 * @routine_jp C3:4ADA MenuButtonsHandMove
 * WHAT IT DOES: Moves the hand on the button screen and places it.
 * HOW: The common move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsHandMove(void)
{
    MenuHandMove();
    MenuButtonsHandPlace();
}

/*
 * @routine_jp C3:4ADD MenuButtonsHandPlace
 * WHAT IT DOES: Places the hand on the button screen.
 * HOW: Hands the places at C3:4AE8 to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonsHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(0x4AE8);
}
#endif
