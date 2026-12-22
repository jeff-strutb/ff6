/* The queue of party members whose turn has come and who wait for the command menu. */
#include "ff6.h"

enum {
    QUEUE_PLACES = 4,
    QUEUE_EMPTY = 0xFF
};

/*
 * @routine C1:024C BattleGfxRequestDropMenu
 * WHAT IT DOES: Request 3: takes a party member out of the menu queue. A menu open for
 * that member closes because of it.
 * HOW: Writes $FF at the member's own place.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index; $0010 the member.
 * Exit: nothing.
 */
void BattleGfxRequestDropMenu(u16 a)
{
    u16 member = W(HI(a), rd8(display_scratch_1) & 3);

    wr8(menu_queue_place + member, QUEUE_EMPTY);
}

/*
 * @routine C1:0257 BattleGfxRequestQueueMenu
 * WHAT IT DOES: Request 2: a party member's turn has come; puts the member last in the
 * queue for the command menu.
 * HOW: Each member has a byte at $4001 with his place in the queue, 0 for the first and
 * $FF for not in it. The places are closed up, then the member gets the last, 3. Bit 7
 * of the number asks for the other kind of menu and is kept at $62CC. Nothing is done
 * while $628B is set, or for a member already in the queue.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index; $0010 the member.
 * Exit: the last value looked at, or 3.
 */
u16 BattleGfxRequestQueueMenu(u16 a)
{
    u8 v = rd8(menus_forbidden);
    u16 member;

    if (v != 0) {
        return W(HI(a), v);
    }
    wr8(display_scratch_2, rd8(display_scratch_1) >> 7);
    member = W(HI(a), rd8(display_scratch_1) & 3);
    wr8(menu_kind + member, rd8(display_scratch_2));
    v = rd8(menu_queue_place + member);
    if (v != QUEUE_EMPTY) {
        return W(HI(a), v);
    }
    wr8(menu_queue_member, LO(member));
    a = BattleGfxPackMenuQueue();
    member = W(HI(a), rd8(menu_queue_member));
    wr8(menu_queue_place + member, QUEUE_PLACES - 1);
    return W(HI(a), QUEUE_PLACES - 1);
}

/*
 * @routine C1:0286 BattleGfxPackMenuQueue
 * WHAT IT DOES: Closes the gaps in the menu queue, so that its places run from 0 up.
 * HOW: Goes through the places 0 to 4 in $0010; whoever holds one gets the next free
 * place in $0012. A second pass marks the places past the last as empty.
 * WAITS: no.
 * Entry: nothing. Exit: 5.
 */
u16 BattleGfxPackMenuQueue(void)
{
    enum { PLACES_END = QUEUE_PLACES + 1 };

    wr8(display_scratch_1, 0);
    wr8(display_scratch_2, 0);
    do {
        if (BattleGfxRenumberQueuePlace().c) {
            inc8(display_scratch_2);
        }
        inc8(display_scratch_1);
    } while (rd8(display_scratch_1) != PLACES_END);

    wr8(display_scratch_1, rd8(display_scratch_2));
    while (rd8(display_scratch_1) != PLACES_END) {
        wr8(display_scratch_2, QUEUE_EMPTY);
        (void)BattleGfxRenumberQueuePlace();
        inc8(display_scratch_1);
    }
    return PLACES_END;
}

/*
 * @routine C1:02B2 BattleGfxRenumberQueuePlace
 * WHAT IT DOES: Finds the party member who holds one place in the menu queue and gives
 * him another.
 * HOW: Looks through the four bytes at $4001 for $0010 and writes $0012 over the first
 * that matches.
 * WAITS: no.
 * Entry: $0010 the place looked for, $0012 the new one.
 * Exit: carry set if somebody held it; the last value looked at or written.
 */
struct r_a16_c BattleGfxRenumberQueuePlace(void)
{
    u8 place = 0;

    for (u16 member = 0; member != QUEUE_PLACES; member++) {
        place = rd8(menu_queue_place + member);
        if (place == rd8(display_scratch_1)) {
            place = rd8(display_scratch_2);
            wr8(menu_queue_place + member, place);
            return (struct r_a16_c){ place, true };
        }
    }
    return (struct r_a16_c){ place, false };
}

/*
 * @routine C1:02CA BattleGfxOpenNextMenu
 * WHAT IT DOES: Opens the command menu for the first party member in the queue, if the
 * display is free for it.
 * HOW: Closes up the queue and looks for place 0. Any of six flags (menus forbidden, a
 * menu moving or open, a window on its way to video memory) puts it off to a later
 * frame.
 * WAITS: no.
 * Entry: nothing. Exit: the last value looked at, or what opening the menu hands back.
 */
u16 BattleGfxOpenNextMenu(void)
{
    u8 v = 0;
    u16 member = 0;

    (void)BattleGfxPackMenuQueue();
    while (member != QUEUE_PLACES) {
        v = rd8(menu_queue_place + member);
        if (v == 0) {
            break;
        }
        member++;
    }
    if (member == QUEUE_PLACES) {
        return v;
    }
    v = rd8(menu_open_forbidden);
    v |= rd8(menu_jobs);
    v |= rd8(menus_forbidden);
    v |= rd8(menu_open);
    v |= rd8(window_send_asked);
    v |= rd8(menu_left_how);
    if (v != 0) {
        return v;
    }
    wr8(menu_close_asked, 0);
    wr16(menu_member, member);
    return BattleGfxOpenCommandMenu(0);
}
