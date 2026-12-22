/* The hand in the main menu's list, the one beside the party members, and the blinking hand that
   stays on a first choice. */
#include "ff6.h"

enum { PARTY_SLOTS = 4, NEXT_COLUMN = 2 };

/* Bit 6 of $1D4E: the menu remembers where the hand was. */
enum { CURSOR_MEMORY = 0x40 };

/* Bits of $46: which hands are drawn, and if the one beside the members may move. */
enum { HAND_LIST = 0x02, HAND_MEMBER = 0x04, HAND_MEMBER_MOVES = 0x10 };

/* Bit 6 of $45: the members are shown to use something on; that hand's place is not remembered. */
enum { PLACE_FORGOTTEN = 0x40 };

/* Where the main menu's hand can go. */
enum {
    MAIN_LAYOUT = VER(0x2F85, 0x3020),
    MAIN_PLACES = VER(0x2F8A, 0x3025)
};

/* The same for the members' hand: these are in work RAM, copied there from ROM. */
enum { MEMBER_LAYOUT = 0x0080, MEMBER_PLACES = 0x0085, WORK_BANK = 0x00 };

/*
 * @routine C3:2EEB MenuEsperHandMark
 * WHAT IT DOES: Starts a hand that stays on the first choice of the skills, Espers, while the
 * list of espers is open.
 * HOW: The task of the hands that stand beside members, in group 2, at $38 across and $36 down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEsperHandMark(void)
{
    u16 task = MenuTaskStart(2, at_MenuAllHandsTask).x;

    wr16(menu_task_across + task, 0x0038);
    wr16(menu_task_down + task, 0x0036);
}

/*
 * @routine C3:2F06 MenuChosenHandStart
 * WHAT IT DOES: Leaves a blinking hand where the hand is now, two dots to the right.
 * HOW: The task at C3:07FF, in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuChosenHandStart(void)
{
    u16 task = MenuTaskStart(2, at_MenuChosenHandTask).x;

    wr16(menu_task_across + task, (u16)(rd16(menu_hand_place_x) + 2));
    wr16(menu_task_down + task, rd16(menu_hand_place_y));
}

/*
 * @routine C3:2F21 MenuChosenHandStartAbove
 * WHAT IT DOES: Leaves a blinking hand where the hand is now, four dots to the right and four up,
 * so that both can be seen.
 * HOW: The task at C3:07FF, in group 1.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task.
 */
u16 MenuChosenHandStartAbove(void)
{
    u16 task = MenuTaskStart(1, at_MenuChosenHandTask).x;

    wr16(menu_task_across + task, (u16)(rd16(menu_hand_place_x) + 4));
    wr16(menu_task_down + task, (u16)(rd16(menu_hand_place_y) - 4));
    return task;
}

/*
 * @routine C3:2F42 MenuMainHandTask
 * WHAT IT DOES: Task: moves the hand in the main menu's list.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: carry set while the task goes on.
 */
bool MenuMainHandTask(u16 a)
{
    return MenuMainHandStateTable(a);
}

/*
 * @routine C3:2F4A MenuMainHandBegin
 * WHAT IT DOES: First state of the main menu's hand: puts it on its first place, or on the one
 * it had last time when the cursor setting is on memory.
 * HOW: Sets bit 1 of $46, which keeps the task going, moves on to the next state and runs it.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuMainHandMove.
 */
bool MenuMainHandBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set8(menu_hands_shown, HAND_LIST);
    (void)inc8(menu_task_state + task);
    MenuHandLayoutHere(MAIN_LAYOUT);
    if (rd8(config_display) & CURSOR_MEMORY) {
        wr16(menu_hand_column, rd16(menu_main_hand_place));
    }
    (void)MenuHandPlaceAcrossFirst(MAIN_PLACES);
    return MenuMainHandMove();
}

/*
 * @routine C3:2F6B MenuMainHandMove
 * WHAT IT DOES: Second state of the main menu's hand: moves it by the buttons and remembers
 * where it stands.
 * HOW: Goes on while bit 1 of $46 is set. The place is kept at $022B.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear ends the task, set keeps it.
 */
bool MenuMainHandMove(void)
{
    if (!(rd8(menu_hands_shown) & HAND_LIST)) {
        return false;
    }
    MenuHandMove();
    (void)MenuHandPlaceAcrossFirst(MAIN_PLACES);
    wr16(menu_main_hand_place, rd16(menu_hand_column));
    return true;
}

/*
 * @routine C3:2F98 MenuMemberPlaces
 * WHAT IT DOES: Prepares the places a hand can take beside the party members.
 * HOW: Copies them all from ROM, then puts 0 for the X of each place in the party that is empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberPlaces(void)
{
    u16 member;

    MenuMemberPlacesCopy();
    for (member = 0; member != PARTY_SLOTS; member++) {
        if (rd8(menu_party_members + member) & 0x80) {
            wr8(DP(menu_all_hands_places, member * NEXT_COLUMN), 0);
        }
    }
}

/*
 * @routine C3:2FB1 MenuMemberPlacesCopy
 * WHAT IT DOES: Copies the layout and the places of the hand beside the members to work RAM.
 * HOW: 13 bytes from C3:3042 to $80: five for the layout, then X and Y of four places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberPlacesCopy(void)
{
    enum { LAYOUT_BYTES = 13 };
    u16 at;

    for (at = rd16(zero_word); at != LAYOUT_BYTES; at++) {
        wr8(DP(menu_member_hand_layout, at), rd8(member_hand_places + at));
    }
}

/*
 * @routine C3:2FC0 MenuMemberHandTask
 * WHAT IT DOES: Task: moves the hand beside the party members.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: carry set while the task goes on.
 */
bool MenuMemberHandTask(u16 a)
{
    return MenuMemberHandStateTable(a);
}

/*
 * @routine C3:2FC8 MenuMemberHandBegin
 * WHAT IT DOES: First state of the hand beside the members: puts it beside the first member, or
 * the one it was at last time when the cursor setting is on memory.
 * HOW: Sets bits 2 and 4 of $46 and moves on to the next state. A remembered place where nobody
 * stands any more, whose X is 0, is given up for the first member's. On the screens where
 * something is used on a member nothing is remembered.
 * WAITS: no.
 * Entry: the task at $2D. Exit: carry set, which keeps the task.
 */
bool MenuMemberHandBegin(void)
{
    u16 task = rd16(menu_task_slot);

    set8(menu_hands_shown, HAND_MEMBER | HAND_MEMBER_MOVES);
    (void)inc8(menu_task_state + task);
    MenuMemberHandLayout();
    if (!(rd8(menu_mode_flags) & PLACE_FORGOTTEN) && (rd8(config_display) & CURSOR_MEMORY)) {
        wr16(menu_hand_column, rd16(menu_party_hand_place));
    }
    MenuMemberHandPlace();
    if (rd8(menu_hand_place_x) == 0) {
        MenuMemberHandLayout();
        MenuMemberHandPlace();
    }
    return true;
}

/*
 * @routine C3:2FF5 MenuMemberHandLayout
 * WHAT IT DOES: Takes up the layout of the hand beside the members and puts the hand at the
 * first member there is.
 * HOW: The layout is read twice: first with the program's bank, which is wrong for a list in
 * work RAM, then with bank 0, which puts everything right.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberHandLayout(void)
{
    MenuHandLayoutHere(MEMBER_LAYOUT);
    wr8(menu_scratch_bank_2, WORK_BANK);
    MenuHandLayout(MEMBER_LAYOUT);
    MenuHandFirstMember();
}

/* Works out where the hand beside the members is drawn. */
static void place_member_hand(void)
{
    wr16(menu_scratch_address_1, MEMBER_PLACES);
    wr8(menu_scratch_bank_1, WORK_BANK);
    (void)MenuHandPlaceAcrossAgain();
}

/*
 * @routine C3:3008 MenuMemberHandPlace
 * WHAT IT DOES: Works out where the hand beside the members is drawn.
 * HOW: Points $E7 at the places in work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMemberHandPlace(void)
{
    place_member_hand();
}

/*
 * @routine C3:3014 MenuMemberHandMove
 * WHAT IT DOES: Second state of the hand beside the members: moves it by the buttons, past the
 * places where nobody stands.
 * HOW: Goes on while bit 2 of $46 is set and moves while bit 4 is. It moves again as long as the
 * place's X is 0, with the same buttons. The place it had before is kept at $022D.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear ends the task, set keeps it.
 */
bool MenuMemberHandMove(void)
{
    u8 shown;

    if (!(rd8(menu_mode_flags) & PLACE_FORGOTTEN)) {
        wr16(menu_party_hand_place, rd16(menu_hand_column));
    }
    shown = rd8(menu_hands_shown);
    if (!(shown & HAND_MEMBER)) {
        return false;
    }
    if (shown & HAND_MEMBER_MOVES) {
        do {
            MenuHandMove();
            place_member_hand();
        } while (rd8(menu_hand_place_x) == 0);
    }
    return true;
}
