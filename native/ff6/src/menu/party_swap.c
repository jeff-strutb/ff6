/* Two party members change places on the main menu: their boxes close and open again. */
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

u8 party_swap_left;
bool party_swap_drawn;

/* What a line of a box shows: while it is dark the windows and layer 3, else everything. */
enum { LINE_DARK = SHOW_2 | SHOW_3, LINE_LIGHT = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES };

/* A box's lines, and how many of them change in a frame. */
enum { BOX_LINES = 48, LINES_A_FRAME = 4 };

/* The tasks' states, and what they keep: the next line of the screen to change. */
enum { SWAP_BEGINS, SWAP_DARKENS, SWAP_LIGHTENS };
enum { OWN_LINE };

/*
 * @routine C3:3677 MenuPartySwapLinesDown
 * @routine C3:368D MenuPartySwapLinesUp
 * WHAT IT DOES: Sets which layers a box's next four lines show, going down the screen (`way` 1) or up (-1).
 */
static void change_lines(MenuTask *task, u8 layers, s32 way)
{
    for (unsigned n = 0; n < LINES_A_FRAME; n++) {
        picture_line_set(LINE_SET_MAIN, (unsigned)task->own.values[OWN_LINE], layers);
        task->own.values[OWN_LINE] += way;
    }
}

/*
 * @routine C3:35D4 MenuPartySwapUpperTask
 * @routine C3:35DE MenuPartySwapUpperBegin
 * @routine C3:35E3 MenuPartySwapUpperDark
 * @routine C3:3602 MenuPartySwapUpperLight
 * WHAT IT DOES: Task: takes the box of the member who stands higher up off the screen, line by line from the top, and
 * puts it back from the bottom up when the two have changed places.
 * HOW: Stands still in the middle until the panels are drawn. The lower box's task counts the frames for both.
 */
static bool upper_box(MenuTask *task)
{
    if (task->state == SWAP_BEGINS) {
        task->state = SWAP_DARKENS;
    }
    if (task->state == SWAP_DARKENS) {
        if (party_swap_left != PARTY_SWAP_MIDDLE) {
            change_lines(task, LINE_DARK, 1);
            return true;
        }
        task->state = SWAP_LIGHTENS;
        task->own.values[OWN_LINE]--;
    }
    if (party_swap_drawn) {
        if (party_swap_left == 0) {
            return false;
        }
        change_lines(task, LINE_LIGHT, -1);
    }
    return true;
}

/*
 * @routine C3:361F MenuPartySwapLowerTask
 * @routine C3:3629 MenuPartySwapLowerBegin
 * @routine C3:3637 MenuPartySwapLowerDark
 * @routine C3:3658 MenuPartySwapLowerLight
 * WHAT IT DOES: Task: the same for the box of the member who stands lower down, the other way up. It counts
 * party_swap_left down for the upper box and the menu's step as well.
 */
static bool lower_box(MenuTask *task)
{
    if (task->state == SWAP_BEGINS) {
        task->state = SWAP_DARKENS;
        task->own.values[OWN_LINE] += BOX_LINES - 1;
    }
    if (task->state == SWAP_DARKENS) {
        if (party_swap_left != PARTY_SWAP_MIDDLE) {
            change_lines(task, LINE_DARK, -1);
            party_swap_left--;
            return true;
        }
        task->state = SWAP_LIGHTENS;
        task->own.values[OWN_LINE]++;
    }
    if (party_swap_drawn) {
        if (party_swap_left == 0) {
            return false;
        }
        change_lines(task, LINE_LIGHT, 1);
        party_swap_left--;
    }
    return true;
}

/*
 * @routine C3:35B2 MenuPartySwapLineFirst
 * @routine C3:35C1 MenuPartySwapLineSecond
 * WHAT IT DOES: Starts the task of a member's box at the box's first line.
 */
static void start_box(MenuTaskRoutine *box, u8 member)
{
    enum { FIRST_BOX_LINE = 13 };
    MenuTask *task = MenuTaskStart(TASKS_BEHIND, box);

    task->own.values[OWN_LINE] = FIRST_BOX_LINE + BOX_LINES * member;
}

/*
 * @routine C3:3582 MenuPartySwapStart
 * WHAT IT DOES: Starts the effect for two party members who change places: the lines of their two boxes go dark and
 * light up again, the upper one from the top down and the lower one from the bottom up.
 */
void MenuPartySwapStart(void)
{
    bool first_is_upper = menu_chosen_number < menu_hand.number;

    start_box(upper_box, first_is_upper ? menu_chosen_number : menu_hand.number);
    start_box(lower_box, first_is_upper ? menu_hand.number : menu_chosen_number);
}

/*
 * @routine C3:36A3 MenuMainLineSpacing
 * WHAT IT DOES: Spreads the text lines of layer 3 on the main menu and the screens for saving. It ends what is moved
 * line by line on the screens it replaces.
 */
void MenuMainLineSpacing(void)
{
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, main_menu_lines);
}

/*
 * @routine C3:36E7 MenuStepSlideAcross
 * WHAT IT DOES: Slides the three layers sideways, and goes on to the next step when the time is over.
 * HOW: The layers move once more in the frame that ends the slide. The members' window gets its right edge once they
 * stand alone.
 */
void MenuStepSlideAcross(void)
{
    s16 across = (s16)(picture.layer[LAYER_1].scroll_x + menu_slide_speed);

    if (menu_wait_frames == 0) {
        menu_step = menu_step_next;
        if (menu_step == STEP_ORDER_FIRST) {
            MenuMembersWindowAlone();
        }
    }
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        picture.layer[layer].scroll_x = across;
    }
}
