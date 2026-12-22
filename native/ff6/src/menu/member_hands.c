/* member_hands.c: the hand in the main menu's list, the one beside the party members, and the blinking hand that stays
   on a first choice. */
#include "data/menu_gear_tables.h"
#include "menu/menu_gear.h"

/*
 * @routine C3:2EEB MenuEsperHandMark
 * WHAT IT DOES: Starts a hand that stays on the first choice of the skills, Espers, while the list of espers is open.
 */
void MenuEsperHandMark(void)
{
    enum { ACROSS = 0x38, DOWN = 0x36 };
    MenuTask *task = MenuTaskStart(TASKS_FIGURES, MenuAllHandsTask);

    menu_task_place(task, ACROSS, DOWN);
}

/*
 * @routine C3:2F06 MenuChosenHandStart
 * WHAT IT DOES: Leaves a blinking hand where the hand is now, two dots to the right.
 */
void MenuChosenHandStart(void)
{
    MenuTask *task = MenuTaskStart(TASKS_FIGURES, MenuChosenHandTask);

    menu_task_place(task, menu_hand.x + 2, menu_hand.y);
}

/*
 * @routine C3:2F21 MenuChosenHandStartAbove
 * WHAT IT DOES: Leaves a blinking hand where the hand is now, four dots to the right and four up, so that both can be
 * seen.
 */
MenuTask *MenuChosenHandStartAbove(void)
{
    MenuTask *task = MenuTaskStart(TASKS_HANDS, MenuChosenHandTask);

    menu_task_place(task, menu_hand.x + 4, menu_hand.y - 4);
    return task;
}

static void place_main_hand(void)
{
    MenuHandPlaceAcrossFirst(menu_gear_hand_places + GEAR_PLACES_MAIN_MENU);
}

/*
 * @routine C3:2F6B MenuMainHandMove
 * WHAT IT DOES: Moves the main menu's hand by the buttons and remembers where it stands, until HAND_MAIN is taken away.
 */
static bool MenuMainHandMove(void)
{
    if (!(menu_hands_shown & HAND_MAIN)) {
        return false;
    }
    MenuHandMove();
    place_main_hand();
    hands_kept.main = (HandChoice){ menu_hand.column, menu_hand.row };
    return true;
}

/*
 * @routine C3:2F4A MenuMainHandBegin
 * WHAT IT DOES: Puts the main menu's hand on its first place, or on the one it had last time when the setting says so.
 */
static bool MenuMainHandBegin(MenuTask *task)
{
    menu_hands_shown |= HAND_MAIN;
    task->state++;
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_MAIN_MENU]);
    if (game.settings.cursor_memory) {
        menu_hand.column = hands_kept.main.column;
        menu_hand.row = hands_kept.main.row;
    }
    place_main_hand();
    return MenuMainHandMove();
}

/*
 * @routine C3:2F42 MenuMainHandTask
 * WHAT IT DOES: Task: moves the hand in the main menu's list.
 */
bool MenuMainHandTask(MenuTask *task)
{
    return task->state == 0 ? MenuMainHandBegin(task) : MenuMainHandMove();
}

/*
 * @routine C3:2FB1 MenuMemberPlacesCopy
 * WHAT IT DOES: Gives the hand its four places beside the members, whether somebody is there or not.
 */
void MenuMemberPlacesCopy(void)
{
    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        menu_all_hands[member] = menu_gear_hand_places[GEAR_PLACES_MEMBERS + member];
    }
}

/*
 * @routine C3:2F98 MenuMemberPlaces
 * WHAT IT DOES: Gives the hand its places beside the members who are there; the others have 0 across, which the hand
 * passes.
 */
void MenuMemberPlaces(void)
{
    MenuMemberPlacesCopy();
    for (unsigned member = 0; member < MENU_MEMBERS; member++) {
        if (menu_party[member].character == NULL) {
            menu_all_hands[member].x = 0;
        }
    }
}

/*
 * @routine C3:3008 MenuMemberHandPlace
 * WHAT IT DOES: Works out where the hand beside the members is drawn.
 */
static void MenuMemberHandPlace(void)
{
    MenuHandPlaceAcrossFirst(menu_all_hands);
}

/*
 * @routine C3:2FF5 MenuMemberHandLayout
 * WHAT IT DOES: Takes up the layout of the hand beside the members and puts the hand at the first member there is.
 */
static void MenuMemberHandLayout(void)
{
    MenuHandLayout(&menu_gear_hand_layouts[GEAR_HANDS_MEMBERS]);
    MenuHandFirstMember();
}

/*
 * @routine C3:2FC8 MenuMemberHandBegin
 * WHAT IT DOES: Puts the hand beside the first member, or beside the one it was at last time when the setting says so.
 * HOW: A remembered place where nobody stands any more is given up for the first member's. On the screens where
 * something is used on a member nothing is remembered.
 */
static bool MenuMemberHandBegin(MenuTask *task)
{
    menu_hands_shown |= HAND_SECOND | HAND_MEMBER_MOVES;
    task->state++;
    MenuMemberHandLayout();
    if (!menu_shows.members_for_use && game.settings.cursor_memory) {
        menu_hand.column = hands_kept.members.column;
        menu_hand.row = hands_kept.members.row;
    }
    MenuMemberHandPlace();
    if (menu_hand.x == 0) {
        MenuMemberHandLayout();
        MenuMemberHandPlace();
    }
    return true;
}

/*
 * @routine C3:3014 MenuMemberHandMove
 * WHAT IT DOES: Moves the hand beside the members by the buttons, past the places where nobody stands, until
 * HAND_SECOND is taken away.
 */
static bool MenuMemberHandMove(void)
{
    if (!menu_shows.members_for_use) {
        hands_kept.members = (HandChoice){ menu_hand.column, menu_hand.row };
    }
    if (!(menu_hands_shown & HAND_SECOND)) {
        return false;
    }
    if (menu_hands_shown & HAND_MEMBER_MOVES) {
        do {
            MenuHandMove();
            MenuMemberHandPlace();
        } while (menu_hand.x == 0);
    }
    return true;
}

/*
 * @routine C3:2FC0 MenuMemberHandTask
 * WHAT IT DOES: Task: moves the hand beside the party members.
 */
bool MenuMemberHandTask(MenuTask *task)
{
    return task->state == 0 ? MenuMemberHandBegin(task) : MenuMemberHandMove();
}
