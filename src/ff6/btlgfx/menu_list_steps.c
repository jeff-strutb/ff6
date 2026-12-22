/* The cursor in the battle menu's lists, and the lists' scrolling by a row. */
#include "ff6.h"

/*
 * A list shows four rows, but its window holds five in a ring in video memory ($7AFD is the next
 * one to be drawn). To scroll, the row that comes into view is drawn there, and for three frames
 * the window moves by four lines in a menu state of its own, after which the list's state is
 * back.
 */
enum {
    MENU_SCROLL_DOWN = 0x17,
    MENU_SCROLL_UP = 0x18,
    MENU_SPELLS = 0x0E,
    MENU_LORES = 0x1B,
    MENU_RAGES = 0x1E,
    MENU_THROW = 0x2D,
    SCROLL_FRAMES = 3,
    LAST_ROW_SHOWN = 3,
    LAST_RING_ROW = 4
};

typedef u16 row_drawer(u16 a);

/* Draws the row below the ones on show. A is the list's new top row; hands back A, of which only
   the high byte counts. */
static u16 scroll_down(row_drawer *draw, u16 a)
{
    u16 drawn = draw(W(HI(a), LO(a) + LAST_ROW_SHOWN));
    u8 ring_row;

    wr8(menu_steps, MENU_SCROLL_DOWN);
    (void)BattleGfxSendRingRow(drawn);
    ring_row = rd8(list_ring_row);
    if (ring_row == LAST_RING_ROW) {
        drawn = 0;
        ring_row = 0;
    } else {
        ring_row++;
    }
    wr8(list_ring_row, ring_row);
    return drawn;
}

/* Draws the new top row, above the ones on show. */
static u16 scroll_up(row_drawer *draw, u16 a)
{
    u16 drawn = draw(a);
    u8 ring_row;

    wr8(menu_steps, MENU_SCROLL_UP);
    (void)BattleGfxSendRingRow(drawn);
    ring_row = rd8(list_ring_row);
    if (ring_row != 0) {
        ring_row--;
    } else {
        ring_row = LAST_RING_ROW;
    }
    wr8(list_ring_row, ring_row);
    return drawn;
}

/* The frames the scrolling takes, and the state that follows it. */
static void scroll_then(u8 state)
{
    wr8(list_scroll_frames, SCROLL_FRAMES);
    wr8(menu_steps + 1, state);
}

/*
 * @routine C1:80D8 BattleGfxMoveListCursor
 * WHAT IT DOES: Moves the cursor of a list by the pad, and says when the list must scroll.
 * HOW: Four rows, and as many columns as the list has. Left from the first column goes to the
 * last one of the row above, right from the last to the first one of the row below. Only one
 * direction at a time counts. $0094 asks for the cursor's sound. The place before the move is
 * kept in $003A, which nothing here uses.
 * WAITS: no.
 * Entry: $0036 the column, $0037 the row, $0039 the last column; the carry comes back if the pad
 * is untouched.
 * Exit: $0036 and $0037 the new place. $003C 0 for no scrolling, 1 for down, $FF for up, $BF for up
 * by going left. The carry is that of the last compare.
 */
bool BattleGfxMoveListCursor(bool c)
{
    enum { UP = 8, DOWN = 4, LEFT = 2, RIGHT = 1, LAST_ROW = 3, UP_BY_LEFT = 0xBF };
    u8 pad;
    u8 row;
    u8 column;

    wr16(battle_nmi_scratch_8, rd16(battle_nmi_scratch_6));
    wr8(battle_nmi_scratch_9, 0);
    pad = rd8(battle_pad_repeating + 1) & 0x0F;
    switch (pad) {
    case 0:
        return c;
    case UP:
        if (rd8(battle_nmi_scratch_6 + 1) == 0) {
            dec8(battle_nmi_scratch_9);
        } else {
            inc8(sound_hand_moves_asked);
            dec8(battle_nmi_scratch_6 + 1);
        }
        return true;
    case DOWN:
        row = rd8(battle_nmi_scratch_6 + 1);
        if (row == LAST_ROW) {
            inc8(battle_nmi_scratch_9);
        } else {
            inc8(sound_hand_moves_asked);
            inc8(battle_nmi_scratch_6 + 1);
        }
        return row >= LAST_ROW;
    case LEFT:
        if (rd8(battle_nmi_scratch_6) != 0) {
            inc8(sound_hand_moves_asked);
            dec8(battle_nmi_scratch_6);
            return true;
        }
        wr8(battle_nmi_scratch_6, rd8(battle_nmi_scratch_7 + 1));
        if (rd8(battle_nmi_scratch_6 + 1) == 0) {
            wr8(battle_nmi_scratch_9, UP_BY_LEFT);
        } else {
            inc8(sound_hand_moves_asked);
            dec8(battle_nmi_scratch_6 + 1);
        }
        return true;
    case RIGHT: {
        u8 last_column;

        column = rd8(battle_nmi_scratch_6);
        last_column = rd8(battle_nmi_scratch_7 + 1);
        if (column != last_column) {
            inc8(sound_hand_moves_asked);
            inc8(battle_nmi_scratch_6);
            return column >= last_column;
        }
        wr8(battle_nmi_scratch_6, 0);
        row = rd8(battle_nmi_scratch_6 + 1);
        if (row == LAST_ROW) {
            inc8(battle_nmi_scratch_9);
        } else {
            inc8(sound_hand_moves_asked);
            inc8(battle_nmi_scratch_6 + 1);
        }
        return row >= LAST_ROW;
    }
    default:
        return true;
    }
}

/*
 * @routine C1:8225 BattleGfxScrollSpellsDown
 * WHAT IT DOES: Scrolls the spell list down by a row.
 * HOW: See the head of this file. The two versions draw their rows with routines of their own,
 * of two spells and of three.
 * WAITS: no.
 * Entry: A the new top row. Exit: A the state stored last, its high byte that of the drawing.
 */
u16 BattleGfxScrollSpellsDown(u16 a)
{
#if JP
    u16 drawn = scroll_down(BattleGfxDrawSpellTripleRow, a);
#else
    u16 drawn = scroll_down(BattleGfxDrawSpellRow, a);
#endif

    BattleGfxScrollThenSpells();
    return W(HI(drawn), MENU_SPELLS);
}

/*
 * @routine C1:8243 BattleGfxScrollSpellsUp
 * WHAT IT DOES: Scrolls the spell list up by a row.
 * HOW: See the head of this file.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollSpellsUp(u16 a)
{
#if JP
    u16 drawn = scroll_up(BattleGfxDrawSpellTripleRow, a);
#else
    u16 drawn = scroll_up(BattleGfxDrawSpellRow, a);
#endif

    BattleGfxScrollThenSpells();
    return W(HI(drawn), MENU_SPELLS);
}

/*
 * @routine C1:825B BattleGfxScrollThenSpells
 * WHAT IT DOES: Sets how long the list scrolls and that the spell list goes on afterwards.
 * HOW: Two stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScrollThenSpells(void)
{
    scroll_then(MENU_SPELLS);
}

/*
 * @routine C1:8266 BattleGfxSendRingRow
 * WHAT IT DOES: Asks the frame interrupt to send the drawn row to its place in the window's ring.
 * HOW: The place in video memory comes from a table of five by $7AFD.
 * WAITS: no.
 * Entry: the high byte of A goes into the index. Exit: the top bit of $7AFD, always clear.
 */
bool BattleGfxSendRingRow(u16 a)
{
    u8 ring_row = rd8(list_ring_row);
    u16 index = W(HI(a), ring_row << 1);

    wr8(list_row_vram, rd8(list_ring_vram + index));
    wr8(list_row_vram + 1, rd8(list_ring_vram + 1 + index));
    inc8(list_row_send);
    return ring_row >> 7;
}

/*
 * @routine C1:83B3 BattleGfxScrollLoresDown
 * WHAT IT DOES: Scrolls the Lore list down by a row.
 * HOW: See the head of this file.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollLoresDown(u16 a)
{
    u16 drawn = scroll_down(BattleGfxDrawLoreRow, a);

    BattleGfxScrollThenLores();
    return W(HI(drawn), MENU_LORES);
}

/*
 * @routine C1:83D1 BattleGfxScrollLoresUp
 * WHAT IT DOES: Scrolls the Lore list up by a row.
 * HOW: See the head of this file.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollLoresUp(u16 a)
{
    u16 drawn = scroll_up(BattleGfxDrawLoreRow, a);

    BattleGfxScrollThenLores();
    return W(HI(drawn), MENU_LORES);
}

/*
 * @routine C1:83E9 BattleGfxScrollThenLores
 * WHAT IT DOES: Sets how long the list scrolls and that the Lore list goes on afterwards.
 * HOW: Two stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScrollThenLores(void)
{
    scroll_then(MENU_LORES);
}

/*
 * @routine C1:8570 BattleGfxScrollRagesDown
 * WHAT IT DOES: Scrolls the Rage list down by a row.
 * HOW: See the head of this file.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollRagesDown(u16 a)
{
    u16 drawn = scroll_down(BattleGfxDrawRageRow, a);

    BattleGfxScrollThenRages();
    return W(HI(drawn), MENU_RAGES);
}

/*
 * @routine C1:858E BattleGfxScrollRagesUp
 * WHAT IT DOES: Scrolls the Rage list up by a row.
 * HOW: See the head of this file.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollRagesUp(u16 a)
{
    u16 drawn = scroll_up(BattleGfxDrawRageRow, a);

    BattleGfxScrollThenRages();
    return W(HI(drawn), MENU_RAGES);
}

/*
 * @routine C1:85A6 BattleGfxScrollThenRages
 * WHAT IT DOES: Sets how long the list scrolls and that the Rage list goes on afterwards.
 * HOW: Two stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScrollThenRages(void)
{
    scroll_then(MENU_RAGES);
}

/*
 * @routine C1:8759 BattleGfxScrollThrowDown
 * WHAT IT DOES: Scrolls the list of things to throw down by a row.
 * HOW: See the head of this file. The versions differ in how a row is drawn.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollThrowDown(u16 a)
{
#if JP
    u16 drawn = scroll_down(BattleGfxDrawToolPairRow, a);
#else
    u16 drawn = scroll_down(BattleGfxDrawCountedRow, a);
#endif

    BattleGfxScrollThenThrow();
    return W(HI(drawn), MENU_THROW);
}

/*
 * @routine C1:8777 BattleGfxScrollThrowUp
 * WHAT IT DOES: Scrolls the list of things to throw up by a row.
 * HOW: See the head of this file. The versions differ in how a row is drawn.
 * WAITS: no.
 * Entry: A the new top row. Exit: as C1:8225.
 */
u16 BattleGfxScrollThrowUp(u16 a)
{
#if JP
    u16 drawn = scroll_up(BattleGfxDrawToolPairRow, a);
#else
    u16 drawn = scroll_up(BattleGfxDrawCountedRow, a);
#endif

    BattleGfxScrollThenThrow();
    return W(HI(drawn), MENU_THROW);
}

/*
 * @routine C1:878F BattleGfxScrollThenThrow
 * WHAT IT DOES: Sets how long the list scrolls and that the throwing list goes on afterwards.
 * HOW: Two stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScrollThenThrow(void)
{
    scroll_then(MENU_THROW);
}
