/* The settings' screen that puts each member's four battle commands in another order. */
#include <string.h>

#include "battle/battle.h"
#include "data/field_objects_tables.h"
#include "menu/ending_scenes.h"
#include "menu/menu_gear.h"
#include "menu/menu_shops.h"

enum { HEADING = MENU_MEMBERS, GOGO = 12 };     /* the hand's place on the heading; the character */
enum { LETTERS_3_HEADING = 4 };                 /* the colour of heading and names here */

/*
 * @routine C3:466F MenuArrangeLineSpacing
 * WHAT IT DOES: Brings the lines of text on this screen to their places. It ends the settings' mask line by line.
 */
static void MenuArrangeLineSpacing(void)
{
    static const LineRun runs[] = {
        { 31, 0 }, { 12, 4 }, { 12, 8 }, { 36, 12 }, { 12, 16 }, { 36, 20 }, { 12, 24 }, { 36, 28 }, { 12, 32 },
        { 36, 36 }, { 0, 0 }
    };

    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, runs);
}

/*
 * @routine C3:44B4 MenuArrangeDrawFirst
 * @routine C3:44ED MenuArrangeDrawSecond
 * @routine C3:4526 MenuArrangeDrawThird
 * @routine C3:455F MenuArrangeDrawFourth
 * @routine C3:4598 MenuArrangeCommandTop
 * @routine C3:459E MenuArrangeCommandLeft
 * @routine C3:45A5 MenuArrangeCommandRight
 * @routine C3:45AD MenuArrangeCommandBottom
 * WHAT IT DOES: Draws a member, if there is one: his name, in Japanese what he is, and his four commands
 * in a cross. What he wears is worked out first, since relics change some commands.
 */
static void draw_member(u8 place)
{
    enum { NAME_X = 3, ROWS_APART = 7 };
    const int NAME_Y = VER(5, 4);
    static const struct { u8 right, down; } cross[COMMAND_SLOTS] = { { 15, 0 }, { 10, 2 }, { 20, 2 }, { 15, 4 } };
    const MenuMember *member = &menu_party[place];
    u8 y = (u8)(NAME_Y + place * ROWS_APART);
    u8 slot;

    if (member->character == NULL) {
        return;
    }
    BattleDoorEquipmentStats(member->number);
    menu_member = member->character;
    MenuNameDraw(MENU_PLACE(LAYER_3, NAME_X, y), menu_member, LETTERS_3_HEADING);
    if (JP) {
        MenuCallingDraw(MENU_PLACE(LAYER_3, NAME_X, (u8)(y + 2)), menu_member, LETTERS_WHITE);
    }
    for (slot = 0; slot < COMMAND_SLOTS; slot++) {
        MenuCommandNameOfSlot(MENU_PLACE(LAYER_3, (u8)(NAME_X + cross[slot].right), (u8)(y + cross[slot].down)), slot);
    }
}

static void draw_members(void)
{
    u8 place;

    for (place = 0; place < MENU_MEMBERS; place++) {
        draw_member(place);
    }
}

/*
 * @routine C3:43D0 MenuArrangeResetFirst
 * @routine C3:43D8 MenuArrangeResetSecond
 * @routine C3:43E1 MenuArrangeResetThird
 * @routine C3:43EA MenuArrangeResetFourth
 * @routine C3:43F3 MenuArrangeResetCommands
 * WHAT IT DOES: Gives all members back the commands they came into the game with. Gogo is passed over, whose commands
 * are the player's choice.
 */
static void reset_commands(void)
{
    u8 place;

    for (place = 0; place < MENU_MEMBERS; place++) {
        Character *who = menu_party[place].character;

        if (who != NULL && who->number != GOGO) {
            memcpy(who->commands, character_starts[who->number].commands, sizeof who->commands);
        }
        draw_member(place);
    }
}

/*
 * @routine C3:442C MenuArrangeDraw
 * WHAT IT DOES: Draws the screen that arranges the commands: nine windows, the heading and the four members with
 * their commands.
 */
static void MenuArrangeDraw(void)
{
    static const MenuBox windows[] = {
        { 11, 3, 18, 4 }, { 11, 9, 18, 4 }, { 11, 15, 18, 4 }, { 11, 21, 18, 4 },
        { 1, 3, 8, 4 }, { 1, 9, 8, 4 }, { 1, 15, 8, 4 }, { 1, 21, 8, 4 }, { 1, 1, 8, 1 }
    };
    unsigned i;

    MenuClearMap(LAYER_2, SCREEN_FIRST);
    for (i = 0; i < COUNT(windows); i++) {
        MenuWindow(&windows[i]);
    }
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuTextHere(&shops_texts, SHOPS_TEXT_ARRANGE, LETTERS_3_HEADING);
    draw_members();
}

/*
 * @routine C3:42C2 MenuStepArrangeOpen
 * WHAT IT DOES: The step that opens the screen that arranges the commands.
 */
void MenuStepArrangeOpen(void)
{
    MenuScreenOff();
    MenuArrangeDraw();
    MenuArrangeLineSpacing();
    MenuArrangeHandLayout();
    MenuArrangeHandPlace();
    MenuHandTaskStart();
    menu_step = STEP_FADE_IN;
    menu_step_next = STEP_ARRANGE_MEMBER;
    MenuScreenOn();
}

/*
 * @routine C3:42DF MenuStepArrangeMember
 * WHAT IT DOES: The step in which a member is chosen. A on a member goes on to his commands, on the heading it gives
 * all members back the commands they came with, on an empty place it is refused, and then B and Start are still
 * looked at. B or Start goes back to the settings.
 */
void MenuStepArrangeMember(void)
{
    MenuArrangeHandMove();
    if (buttons.pressed & BUTTON_A) {
        if (menu_hand.number == HEADING) {
            MenuSoundChosen();
            reset_commands();
            return;
        }
        if (menu_party[menu_hand.number].character != NULL) {
            MenuSoundChosen();
            menu_member_row_kept = menu_hand.row;
            menu_number_kept = menu_hand.number;
            MenuArrangeCommandHandLayout();
            MenuArrangeCommandHandPlace();
            menu_step = STEP_ARRANGE_FIRST;
            return;
        }
        MenuSoundWrong();
        MenuFlickerStart();
    }
    if (buttons.pressed & (BUTTON_START | BUTTON_B)) {
        MenuSoundHandAlways();
        menu_step_next = STEP_CONFIG_OPEN;
        menu_step = STEP_FADE_OUT;
    }
}

/*
 * @routine C3:4338 MenuStepArrangeFirst
 * WHAT IT DOES: The step in which the first of two commands to change places is chosen. A second hand stays on it. B
 * goes back to the choice of a member.
 */
void MenuStepArrangeFirst(void)
{
    MenuArrangeCommandHandMove();
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_chosen_number = menu_hand.number;
        MenuChosenHandStart();
        menu_step = STEP_ARRANGE_SECOND;
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        MenuArrangeHandLayout();
        menu_hand.row = menu_member_row_kept;
        MenuArrangeHandPlace();
        menu_step = STEP_ARRANGE_MEMBER;
    }
}

/*
 * @routine C3:4376 MenuStepArrangeSecond
 * WHAT IT DOES: The step in which the second command is chosen, and the two change places. B gives up the first
 * choice. Either way the first one is chosen anew.
 */
void MenuStepArrangeSecond(void)
{
    MenuArrangeCommandHandMove();
    if (buttons.pressed & BUTTON_A) {
        u8 *commands = menu_party[menu_number_kept].character->commands;
        u8 second = commands[menu_hand.number];

        MenuSoundChosen();
        commands[menu_hand.number] = commands[menu_chosen_number];
        commands[menu_chosen_number] = second;
        draw_members();
    } else if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
    } else {
        return;
    }
    menu_hands_shown &= (u8)~(HAND_CHOSEN | HAND_SECOND);
    menu_step = STEP_ARRANGE_FIRST;
}
