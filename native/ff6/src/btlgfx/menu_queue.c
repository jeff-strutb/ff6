/* menu_queue.c: the line of party members whose turn has come and who wait for the command menu. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"

u8 menu_queue_place[MEMBERS];
u8 open_menu_member;
bool menu_open;
bool menu_close_asked;
bool menus_forbidden;
bool menu_open_forbidden;
bool menu_controls_enemy[MEMBERS];
MenuLeft menu_left_how;

/*
 * @routine C1:024C BattleGfxRequestDropMenu
 * WHAT IT DOES: Takes a party member out of the line. A menu open for that member closes
 * because of it.
 */
void BattleGfxRequestCloseCommandWindow(u8 member)
{
    menu_queue_place[member] = NOT_QUEUED;
}

/*
 * @routine C1:0286 BattleGfxPackMenuQueue
 * @routine C1:02B2 BattleGfxRenumberQueuePlace
 * WHAT IT DOES: Closes the gaps in the line, so that its places run from 0 up.
 * HOW: The places run from 0 to 4: who leaves his menu for the next member's is put at 4, behind
 * all others.
 */
static void BattleGfxPackMenuQueue(void)
{
    enum { PLACES = MEMBERS + 1 };
    u8 next = 0;
    u8 packed[MEMBERS];

    for (u8 member = 0; member < MEMBERS; member++) {
        packed[member] = NOT_QUEUED;
    }
    for (u8 place = 0; place < PLACES; place++) {
        for (u8 member = 0; member < MEMBERS; member++) {
            if (menu_queue_place[member] == place) {
                packed[member] = next++;
            }
        }
    }
    for (u8 member = 0; member < MEMBERS; member++) {
        menu_queue_place[member] = packed[member];
    }
}

/*
 * @routine C1:0257 BattleGfxRequestQueueMenu
 * WHAT IT DOES: A party member's turn has come: puts him last in the line for the command menu,
 * with the kind of menu he is to have. Nothing is done while menus are forbidden; one who is in
 * line already keeps his place and only the kind of menu changes.
 */
void BattleGfxRequestCommandWindow(u8 member, bool controls_monster)
{
    if (menus_forbidden) {
        return;
    }
    menu_controls_enemy[member] = controls_monster;
    if (menu_queue_place[member] != NOT_QUEUED) {
        return;
    }
    BattleGfxPackMenuQueue();
    menu_queue_place[member] = MEMBERS - 1;
}

/*
 * @routine C1:449F BattleGfxOpenCommandMenu
 * WHAT IT DOES: Opens the command menu of open_menu_member.
 * HOW: The party window's numbers are held still, waiting items go into the bag, the party's side
 * of the window is laid out and sent. The menu's steps wait for that and then open the command
 * window.
 */
static void BattleGfxOpenCommandMenu(void)
{
    party_window_held = true;
    BattleGfxTakeItemChanges();
    BattleGfxLayoutPartyMap();
    menu_steps[0] = MENU_STEP_WAIT_JOBS;
    menu_steps[1] = MENU_STEP_OPEN_COMMANDS;
    menu_open = true;
}

/*
 * @routine C1:02CA BattleGfxOpenNextMenu
 * WHAT IT DOES: Opens the command menu for the first party member in line, if the display is
 * free for it: no menu open or left just now, no job and no window on its way. Else it is put
 * off to a later frame.
 */
void BattleGfxOpenNextMenu(void)
{
    u8 member = 0;

    BattleGfxPackMenuQueue();
    if (BattleGfxFollowLanguage()) {
        return;
    }
    while (member < MEMBERS && menu_queue_place[member] != 0) {
        member++;
    }
    if (member == MEMBERS) {
        return;
    }
    if (menu_open_forbidden || menus_forbidden || menu_open || menu_jobs[0] != MENU_JOB_NONE
        || window_send.rows_left != 0 || menu_left_how != MENU_LEFT_WITH_ORDER) {
        return;
    }
    menu_close_asked = false;
    open_menu_member = member;
    BattleGfxOpenCommandMenu();
}
