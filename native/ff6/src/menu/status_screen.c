/* status_screen.c: the status screen: from one member to the next, and Gogo's choice of commands. */
#include "data/battle_commands_tables.h"
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"

/* Goes round the party's four places to the next that is taken: 1 on, -1 back. */
static void choose_next_member(int way)
{
    u8 before = menu_chosen_number;

    do {
        menu_chosen_number = (u8)((menu_chosen_number + MENU_MEMBERS + way) % MENU_MEMBERS);
    } while (menu_party[menu_chosen_number].character == NULL);
    if (menu_chosen_number != before) {
        MenuSoundHand();
        MenuStatusCommandCursor();
    }
}

/* A on one of Gogo's commands: the list of those he may have instead comes in from the side. Mimic he always keeps, and
   it is refused. */
static void choose_command(const Character *gogo)
{
    enum { SLIDE_FRAMES = 6, SLIDE_DOTS = 12 };

    if (gogo->commands[menu_hand.number] == COMMAND_MIMIC) {
        MenuSoundWrong();
        return;
    }
    MenuSoundChosen();
    MenuChosenHandStart();
    menu_member_row_kept = menu_hand.row;
    menu_number_kept = menu_hand.number;
    menu_wait_frames = SLIDE_FRAMES;
    menu_slide_speed = SLIDE_DOTS;
    menu_step_next = STEP_COMMAND_CHOICE;
    menu_step = STEP_SLIDE_ACROSS;
    MenuCommandChoiceHand();
    MenuCommandChoicePlace();
}

/*
 * @routine C3:21F5 MenuStepStatus
 * WHAT IT DOES: STEP_STATUS: the status screen.
 * HOW: R and L go to the next member and the one before, and the screen is drawn anew at once. B fades out to the main
 * menu. For Gogo there is a hand on his four commands; A on one of them opens the list of commands he can have instead.
 */
Flow MenuStepStatus(void)
{
    enum { START, REDRAW };
    enum { GOGO = 0x0C };
    FlowStep *step = FLOW_ENTER_PLAIN();
    const Character *member;

    switch (step->at) {
    case START:
        if (buttons.pressed & (BUTTON_R | BUTTON_L)) {
            choose_next_member(buttons.pressed & BUTTON_R ? 1 : -1);
            step->at = REDRAW;
            break;
        }
        if (buttons.pressed & BUTTON_B) {
            MenuSoundHandAlways();
            menu_step_next = STEP_MAIN_OPEN;
            menu_step = STEP_FADE_OUT;
            return flow_done();
        }
        member = menu_party[menu_chosen_number].character;
        if (member->number == GOGO) {
            MenuGogoHandMove();
            if (buttons.pressed & BUTTON_A) {
                choose_command(member);
            }
        }
        return flow_done();
    case REDRAW:
        break;
    }
    if (MenuStatusRedraw() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine C3:22B4 MenuStepBackOnly
 * WHAT IT DOES: STEP_BACK_ONLY: waits for B, which fades out to the main menu.
 */
void MenuStepBackOnly(void)
{
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_step_next = STEP_MAIN_OPEN;
        menu_step = STEP_FADE_OUT;
    }
}
