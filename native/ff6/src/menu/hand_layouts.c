/* hand_layouts.c: the hand on the settings' screens, and on the commands of the status screen. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

/*
 * @routine C3:36FF MenuGogoHandLayout
 * WHAT IT DOES: Lays out the hand for the four commands on the status screen of the character who may choose his own,
 * Gogo.
 */
void MenuGogoHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_GOGO]);
}

/*
 * @routine C3:3705 MenuGogoHandMove
 * WHAT IT DOES: Moves the hand among Gogo's four commands by the buttons and places it.
 */
void MenuGogoHandMove(void)
{
    MenuHandMove();
    MenuGogoHandPlace();
}

/*
 * @routine C3:3708 MenuGogoHandPlace
 * WHAT IT DOES: Places the hand at one of Gogo's four commands.
 */
void MenuGogoHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_GOGO]);
}

/*
 * @routine C3:3858 MenuConfigHandLayout
 * WHAT IT DOES: Lays out the hand for the first page of the settings.
 */
void MenuConfigHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_CONFIG]);
}

/*
 * @routine C3:385E MenuConfigHandMove
 * WHAT IT DOES: Moves the hand on the first page of the settings by the buttons and places it.
 */
void MenuConfigHandMove(void)
{
    MenuHandMove();
    MenuConfigHandPlace();
}

/*
 * @routine C3:3861 MenuConfigHandPlace
 * WHAT IT DOES: Places the hand on the first page of the settings.
 */
void MenuConfigHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_CONFIG]);
}

/*
 * @routine C3:387E MenuConfigTwoHandLayout
 * WHAT IT DOES: Lays out the hand for the second page of the settings.
 */
void MenuConfigTwoHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_CONFIG_TWO]);
}

/*
 * @routine C3:3884 MenuConfigTwoHandMove
 * WHAT IT DOES: Moves the hand on the second page of the settings by the buttons and places it.
 */
void MenuConfigTwoHandMove(void)
{
    MenuHandMove();
    MenuConfigTwoHandPlace();
}

/*
 * @routine C3:3887 MenuConfigTwoHandPlace
 * WHAT IT DOES: Places the hand on the second page of the settings.
 */
void MenuConfigTwoHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_CONFIG_TWO]);
}

/*
 * @routine C3:45B6 MenuArrangeHandLayout
 * WHAT IT DOES: Lays out the hand for choosing a member on the screen that arranges commands.
 */
void MenuArrangeHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_ARRANGE]);
}

/*
 * @routine C3:45BC MenuArrangeHandMove
 * WHAT IT DOES: Moves the hand among the members and the heading by the buttons and places it.
 */
void MenuArrangeHandMove(void)
{
    MenuHandMove();
    MenuArrangeHandPlace();
}

/*
 * @routine C3:45BF MenuArrangeHandPlace
 * WHAT IT DOES: Places the hand at a member, or at the heading, which is the fifth place.
 */
void MenuArrangeHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_ARRANGE]);
}

enum { MEMBER_COMMANDS = 4 };

/*
 * @routine C3:45D4 MenuArrangeCommandHandLayout
 * WHAT IT DOES: Lays out the hand for one member's four commands, which stand in a cross.
 */
void MenuArrangeCommandHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_ARRANGE_COMMAND]);
}

/*
 * @routine C3:45DA MenuArrangeCommandHandPlace
 * @routine C3:45EA MenuArrangeCommandHandFirst
 * @routine C3:45F0 MenuArrangeCommandHandSecond
 * @routine C3:45F6 MenuArrangeCommandHandThird
 * @routine C3:45FC MenuArrangeCommandHandFourth
 * WHAT IT DOES: Places the hand at a command of the member menu_number_kept.
 */
void MenuArrangeCommandHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_ARRANGE_COMMAND + menu_number_kept * MEMBER_COMMANDS]);
}

/* One direction of the cross: puts the hand there, with the sound of the hand moving. */
static void cross_direction(Buttons button, u8 place)
{
    if (buttons.repeating & button) {
        menu_hand.row = place;
        MenuSoundHand();
    }
}

/*
 * @routine C3:4615 MenuArrangeCommandHandDirection
 * WHAT IT DOES: Puts the hand at the command that lies in the direction pressed. Of two directions the later one here
 * counts.
 */
static void MenuArrangeCommandHandDirection(void)
{
    menu_hand.column = 0;
    cross_direction(BUTTON_UP, 0);
    cross_direction(BUTTON_DOWN, 3);
    cross_direction(BUTTON_LEFT, 1);
    cross_direction(BUTTON_RIGHT, 2);
    MenuTouchHandMoves();
}

/*
 * @routine C3:4602 MenuArrangeCommandHandMove
 * WHAT IT DOES: Moves the hand in the cross of the four commands of the member menu_number_kept and places it.
 */
void MenuArrangeCommandHandMove(void)
{
    MenuArrangeCommandHandDirection();
    MenuArrangeCommandHandPlace();
}

/*
 * @routine C3:48D7 MenuPadHandLayout
 * WHAT IT DOES: Lays out the hand for the screen that gives each member a controller.
 */
void MenuPadHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_PAD]);
}

/*
 * @routine C3:48DD MenuPadHandMove
 * WHAT IT DOES: Moves the hand on the controller screen by the buttons and places it.
 */
void MenuPadHandMove(void)
{
    MenuHandMove();
    MenuPadHandPlace();
}

/*
 * @routine C3:48E0 MenuPadHandPlace
 * WHAT IT DOES: Places the hand at a member on the controller screen.
 */
void MenuPadHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_PAD]);
}

#if JP
/*
 * @routine_jp C3:4AD4 MenuButtonsHandLayout
 * WHAT IT DOES: Lays out the hand for the screen that gives the buttons their work.
 */
void MenuButtonsHandLayout(void)
{
    MenuHandLayout(&menu_core_hand_layouts[HANDS_BUTTONS]);
}

/*
 * @routine_jp C3:4ADA MenuButtonsHandMove
 * WHAT IT DOES: Moves the hand on the button screen and places it.
 */
void MenuButtonsHandMove(void)
{
    MenuHandMove();
    MenuButtonsHandPlace();
}

/*
 * @routine_jp C3:4ADD MenuButtonsHandPlace
 * WHAT IT DOES: Places the hand on the button screen.
 */
void MenuButtonsHandPlace(void)
{
    MenuHandPlaceAcrossFirst(&menu_core_hand_places[PLACES_BUTTONS]);
}
#endif
