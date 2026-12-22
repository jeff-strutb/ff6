/* The queue of window commands: one is at work each frame until it passes the turn on. */
#include "ff6.h"

enum {
    MEMBERS = 4,
    NOT_QUEUED = 0xFF
};

/*
 * @routine C1:4501 BattleGfxWindowCommandStep
 * WHAT IT DOES: Runs the present window command, once a frame.
 * HOW: Nothing happens while a drawn window is on its way to video memory. Then the
 * command at $7BF0 picks its routine from the table at C1:4514, with $0010 cleared, which
 * means opening to the motion planners. A command goes on until it writes another over
 * itself or closes up the queue.
 * WAITS: as the command does.
 * Entry: the high byte of A, always 0, goes into the index. Exit: A as the command left it.
 */
u16 BattleGfxWindowCommandStep(u16 a)
{
    u8 sending = rd8(window_send_asked);
    u16 index;

    if (sending != 0) {
        return W(HI(a), sending);
    }
    wr16(display_scratch_1, rd16(zero_word));
    index = W(HI(a), rd8(menu_jobs) << 1);
    return BattleGfxWindowCommandTable(index, index);
}

/*
 * @routine C1:4513 BattleGfxWindowCommandNone
 * WHAT IT DOES: Window command 0, and three numbers without use: nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; A is kept.
 */
void BattleGfxWindowCommandNone(void)
{
}

/*
 * @routine C1:50E6 BattleGfxNextWindowCommand
 * WHAT IT DOES: Goes on to the next window command. As command $10 it just drops itself.
 * HOW: Moves the 15 waiting commands one place up and puts 0 in at the end.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte moved, 0.
 */
u16 BattleGfxNextWindowCommand(void)
{
    enum { COMMANDS_WAITING = 15 };
    u8 command = 0;

    wr8(menu_jobs + 15, 0);
    for (u16 i = 0; i != COMMANDS_WAITING; i++) {
        command = rd8(menu_jobs + 1 + i);
        wr8(menu_jobs + i, command);
    }
    return command;
}

/* Not 0 while scroll or outline of a window still move. */
static u8 window_moving(void)
{
    u8 moving = rd8(window_scroll_moving);

    moving |= rd8(window_outline_moving);
    return moving;
}

/*
 * @routine C1:50CB BattleGfxWaitWindowThenParty
 * WHAT IT DOES: Window command 1: waits until the window stands open, then lets the party
 * window be kept up to date again.
 * HOW: Looks each frame at the two flags of the motion.
 * WAITS: no; it is asked again each frame.
 * Entry: the high byte of A is kept while it waits. Exit: the flags, or 0.
 */
u16 BattleGfxWaitWindowThenParty(u16 a)
{
    u8 moving = window_moving();

    if (moving != 0) {
        return W(HI(a), moving);
    }
    wr8(party_window_held, 0);
    return BattleGfxNextWindowCommand();
}

/*
 * @routine C1:50DA BattleGfxWaitWindow
 * WHAT IT DOES: Window command 2: waits until the window has stopped moving.
 * HOW: Looks each frame at the two flags of the motion.
 * WAITS: no; it is asked again each frame.
 * Entry: the high byte of A is kept while it waits. Exit: the flags, or 0.
 */
u16 BattleGfxWaitWindow(u16 a)
{
    u8 moving = window_moving();

    if (moving != 0) {
        return W(HI(a), moving);
    }
    return BattleGfxNextWindowCommand();
}

/*
 * @routine C1:50C5 BattleGfxWindowCommandResetMap
 * WHAT IT DOES: Window command $1F: makes the side windows' map like the main one again.
 * HOW: Copies it and goes on to the next command.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxWindowCommandResetMap(void)
{
    (void)BattleGfxResetSideMap();
    return BattleGfxNextWindowCommand();
}

/*
 * @routine C1:521D BattleGfxShowCommandFrame
 * WHAT IT DOES: Window command $29: has the frame shown that the member's command window
 * needs.
 * HOW: Asks for one of three ready screen maps: 3 for the other kind of menu, 1 for the
 * short command setting, 2 for the usual one.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxShowCommandFrame(void)
{
    u16 member = rd16(menu_member);

    if (rd8(menu_kind + member) != 0) {
        return BattleGfxShowOtherFrame();
    }
    if (rd8(command_menu_short) == 0) {
        return BattleGfxShowUsualFrame();
    }
    wr8(ready_map_asked, 1);
    return BattleGfxNextWindowCommand();
}

/*
 * @routine C1:5232 BattleGfxShowUsualFrame
 * WHAT IT DOES: Window command $2A: has the usual command window's frame shown.
 * HOW: Asks for ready screen map 2.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxShowUsualFrame(void)
{
    wr8(ready_map_asked, 2);
    return BattleGfxNextWindowCommand();
}

/*
 * @routine C1:523A BattleGfxShowOtherFrame
 * WHAT IT DOES: Has the frame of the other kind of command window shown.
 * HOW: Asks for ready screen map 3.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxShowOtherFrame(void)
{
    wr8(ready_map_asked, 3);
    return BattleGfxNextWindowCommand();
}

/* Turns back to the member before: everybody in the queue goes one place back and the
   last of them comes to the front. Returns that member. */
static u16 last_member_first(void)
{
    for (u16 member = 0; member != MEMBERS; member++) {
        if (rd8(menu_queue_place + member) != NOT_QUEUED) {
            inc8(menu_queue_place + member);
        }
    }
    wr8(display_scratch_1, 0);
    wr16(display_scratch_2, 0);
    for (u16 member = 0; member != MEMBERS; member++) {
        u8 place = rd8(menu_queue_place + member);

        if (place != NOT_QUEUED && place >= rd8(display_scratch_1)) {
            wr8(display_scratch_1, place);
            wr16(display_scratch_2, member);
        }
    }
    return rd16(display_scratch_2);
}

/*
 * @routine C1:43DF BattleGfxFinishCommandMenu
 * WHAT IT DOES: Window command $22: the command menu is closed; settles whose turn at the
 * menu is next.
 * HOW: $7BCC says how the menu was left. 0: the member's order is given and he leaves the
 * queue. 2: back to the member before, that is the last in the queue. Anything else: on to
 * the next, the member goes to the end. Then the menu counts as closed and the enemy
 * window is brought up to date.
 * WAITS: a frame when the enemy window has changed.
 * Entry: nothing. Exit: A as the enemy window's update left it.
 */
u16 BattleGfxFinishCommandMenu(void)
{
    enum { LEFT_DONE = 0, LEFT_BACK = 2, PLACE_FIRST = 0, PLACE_LAST = 4 };
    u16 member = rd16(menu_member);
    u8 how = rd8(menu_left_how);
    u8 place;

    if (how == LEFT_DONE) {
        place = NOT_QUEUED;
    } else if (how == LEFT_BACK) {
        member = last_member_first();
        place = PLACE_FIRST;
    } else {
        place = PLACE_LAST;
    }
    wr8(display_scratch_3, place);
    if (rd8(menu_queue_place + member) != NOT_QUEUED) {
        wr8(menu_queue_place + member, rd8(display_scratch_3));
    }
    wr8(battle_menu_open, 0);
    wr8(menu_open, 0);
    wr8(menu_left_how, 0);
    (void)BattleGfxNextWindowCommand();
    return BattleGfxRequestUpdateEnemyWindow();
}
