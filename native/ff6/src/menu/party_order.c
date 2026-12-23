/* Order in the main menu: two party members change places, or one changes his row. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/*
 * @routine C3:240C MenuStepOrderFirst
 * WHAT IT DOES: The player picks the party member whose place or row is to change. B or right goes back to the main
 * menu's list.
 * HOW: The order is written back to the characters every frame. Going back slides the screen as coming here did.
 */
void MenuStepOrderFirst(void)
{
    enum { SLIDE_DOTS = 8, SLIDE_FRAMES = 8 };

    MenuClockFrame();
    MenuKeepPartyOrder();
    if (buttons.pressed & (BUTTON_B | BUTTON_RIGHT)) {
        MenuSoundHandAlways();
        MenuMainWindows();
        menu_wait_frames = SLIDE_FRAMES;
        menu_slide_speed = SLIDE_DOTS;
        menu_hands_shown &= (u8)~(HAND_CHOSEN | HAND_SECOND);
        menu_step_next = STEP_MAIN_AGAIN;
        menu_step = STEP_SLIDE_ACROSS;
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_chosen_number = menu_hand.number;
        menu_step = STEP_ORDER_SECOND;
        MenuChosenHandStartAbove();
        MenuMemberPlacesCopy();
        menu_member_row_kept = menu_hand.row;
    }
}

/*
 * @routine C3:2E10 MenuOrderChangeRow
 * WHAT IT DOES: The chosen member goes from the front row to the back row, or the other way, and his portrait slides
 * there.
 */
static void change_row(void)
{
    MenuMember *member = &menu_party[menu_chosen_number];

    menu_portrait_tasks[menu_chosen_number]->state = member->back_row ? PORTRAIT_GOES_FRONT : PORTRAIT_GOES_BACK;
    member->back_row = !member->back_row;
}

/*
 * @routine C3:2453 MenuStepOrderSecond
 * WHAT IT DOES: The player picks the second member. The same one again changes that member's row; another one changes
 * places with him; B takes the first choice back.
 */
void MenuStepOrderSecond(void)
{
    enum { ROW_FRAMES = 12 };

    MenuClockFrame();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        menu_hands_shown &= (u8)~HAND_CHOSEN;
        menu_step = STEP_ORDER_FIRST;
        MenuMemberPlaces();
        menu_hand.row = menu_member_row_kept;
        return;
    }
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    MenuSoundChosen();
    if (menu_chosen_number == menu_hand.number) {
        menu_hands_shown &= (u8)~HAND_CHOSEN;
        menu_step = STEP_ORDER_ROW;
        change_row();
        menu_wait_frames = ROW_FRAMES;
        MenuMemberPlaces();
        return;
    }
    menu_hands_shown &= (u8)~HAND_MEMBER_MOVES;
    menu_shows.hand = false;
    party_swap_drawn = false;
    MenuPartySwapStart();
    party_swap_left = PARTY_SWAP_FRAMES;
    menu_hands_shown &= (u8)~HAND_CHOSEN;
    menu_step = STEP_ORDER_SWAP;
}

/*
 * @routine C3:24F8 MenuOrderSwapControllers
 * WHAT IT DOES: When two members change places, the setting of who plays them goes with them.
 * HOW: A bit for each place says who has the second pad.
 */
static void swap_pads(void)
{
    u8 *pads = &game.settings.second_pad_members;
    unsigned first = menu_chosen_number, second = menu_hand.number;

    *pads &= (1 << MENU_MEMBERS) - 1;
    if ((*pads >> first & 1) != (*pads >> second & 1)) {
        *pads ^= (u8)(1 << first | 1 << second);
    }
}

/*
 * @routine C3:2DD1 MenuOrderSwapMembers
 * WHAT IT DOES: The two chosen party members change places in the menu's list.
 */
static void swap_members(void)
{
    MenuMember first = menu_party[menu_chosen_number];

    menu_party[menu_chosen_number] = menu_party[menu_hand.number];
    menu_party[menu_hand.number] = first;
}

/*
 * @routine C3:24A9 MenuStepOrderSwap
 * WHAT IT DOES: Changes the two members round and draws the party anew while their boxes are closed; at the end the
 * hand may move again.
 */
Flow MenuStepOrderSwap(void)
{
    enum { CLOSES_AND_OPENS, DRAWN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CLOSES_AND_OPENS:
        MenuClockFrame();
        if (party_swap_left == 0) {
            menu_step = STEP_ORDER_FIRST;
            menu_hands_shown |= HAND_MEMBER_MOVES;
            menu_shows.hand = true;
        }
        if (party_swap_left != PARTY_SWAP_MIDDLE) {
            break;
        }
        swap_pads();
        swap_members();
        MenuPortraitsEnd();
        MenuClearMap(LAYER_1, SCREEN_FIRST);
        MenuMembersDraw();
        MenuHandSwapMembers();
        MenuMemberPlaces();
        MenuTasksRun();
        step->at = DRAWN;
        return flow_wait();
    case DRAWN:
        party_swap_drawn = true;
        break;
    }
    return flow_done();
}

/*
 * @routine C3:24EE MenuPortraitsEnd
 * @routine C3:2E3C MenuPortraitsAskEnd
 * WHAT IT DOES: Takes the four portraits and the signs of ailments off the screen, so that new ones can be started.
 */
void MenuPortraitsEnd(void)
{
    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        menu_portrait_tasks[member]->ends = true;
    }
    figures_shown &= (u8)~FIGURES_STAY;
    MenuTasksRun();
}

/*
 * @routine C3:2537 MenuStepOrderRow
 * WHAT IT DOES: Waits until the portrait has moved to its new row, then the first member can be picked again.
 */
void MenuStepOrderRow(void)
{
    if (menu_wait_frames == 0) {
        menu_step = STEP_ORDER_FIRST;
    }
}
