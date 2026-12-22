/*
 * The lists a battle menu shows: items, spells, lores, rages, dances and the rest. Before
 * a list's window opens, its rows are written and sent to video memory one a frame.
 */
#include "ff6.h"

enum {
    ROWS_BEGUN = 0x80,      /* in $7BA5, whose low bits count the rows done */
    ROWS_DONE = ROWS_BEGUN + 4,
    NO_ITEM = 0xFF,
    ITEM_SIZE = 5,          /* one entry of the member's items at $2686 */
    KEPT_SIZE = 3,          /* one entry of the picked out items at $4005 */
    ITEMS_A_FRAME = 64,
    FOR_THROW = 0x20,       /* bits of an item's flags */
    FOR_TOOLS = 0x40
};

/* Before the first row: empties the row and starts at the top line of the list, which each
   member has his own of. */
static u16 begin_rows(u32 top_line)
{
    u16 a = BattleGfxClearListRow();
    u16 member = rd16(menu_member);

    wr8(list_next_row, rd8(top_line + member));
    wr8(list_rows_count, ROWS_BEGUN);
    return a;
}

/* The same for a list too short to scroll. */
static u16 begin_short_rows(void)
{
    u16 a = BattleGfxClearListRow();

    wr8(list_next_row, 0);
    wr8(list_rows_count, ROWS_BEGUN);
    return a;
}

/* Rows are left to do: the step stays. A holds the count of rows then. */
static struct r_a16_c more_rows(u16 a)
{
    return (struct r_a16_c){ W(HI(a), rd8(list_rows_count)), false };
}

/* All rows are done: the main loop opens the window, and the list's own steps follow. */
static struct r_a16_c open_window(u16 a, u8 job, u8 steps)
{
    bool carry;

    wr8(menu_jobs, job);
    carry = BattleGfxMenuSetSteps(W(HI(a), steps));
    return (struct r_a16_c){ W(HI(a), rd8(menu_steps + 3)), carry };
}

/*
 * @routine C1:5726 BattleGfxListRowDone
 * WHAT IT DOES: Has the row just written sent to video memory and counts it.
 * HOW: The low two bits of the count at $7BA5 pick the row's place from four addresses at
 * C1:828E. $7BA9 asks the interrupt to send it. After the fourth row the count is cleared.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index.
 * Exit: true when that was the last row.
 */
bool BattleGfxListRowDone(u16 a)
{
    u16 row = W(HI(a), (rd8(list_rows_count) & 3) << 1);

    wr8(list_row_vram, rd8(list_ring_vram + row));
    wr8(list_row_vram + 1, rd8(list_ring_vram + 1 + row));
    inc8(list_row_send);
    inc8(list_next_row);
    inc8(list_rows_count);
    if (rd8(list_rows_count) != ROWS_DONE) {
        return false;
    }
    wr8(list_rows_count, 0);
    return true;
}

/*
 * @routine C1:5766 BattleGfxListItems
 * WHAT IT DOES: Menu step 9, and the command Item: writes the rows of the item list, one a
 * frame, and has its window opened.
 * HOW: Sets itself as the step, starts at the member's top line at $8947, and after four
 * rows gives job 7 and the item list's steps.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListItems(u16 a)
{
    u8 rows;

    wr8(item_held, 0);
    wr8(list_shows_pairs, 0);
    wr8(menu_steps, 0x09);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        a = begin_rows(item_menu_top);
    }
    a = BattleGfxDrawItemRow(W(HI(a), rd8(list_next_row)));
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x07, 0x02);
}

/*
 * @routine C1:579D BattleGfxListSpells
 * WHAT IT DOES: Menu step $0D, and the command Magic: writes the rows of the spell list,
 * one a frame, and has its window opened.
 * HOW: As the item list, with the member's top line at $8913. Before the first row the
 * cost of the spell under the cursor goes to $6178. Then job $0B and the spell list's
 * steps.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListSpells(u16 a)
{
    u8 rows;

    wr8(menu_steps, 0x0D);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        struct r_a16_x16_c spell = BattleGfxPlaceOfSpell(W(HI(a), rows));

        wr8(cost_shown, rd8(spell_entries + VER(3, -213) + spell.x));
        a = begin_rows(spell_list_top);
    }
    a = W(HI(a), rd8(list_next_row));
#if JP
    a = BattleGfxDrawSpellTripleRow(a);
#else
    a = BattleGfxDrawSpellRow(a);
#endif
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x0B, 0x04);
}

/*
 * @routine C1:57EB BattleGfxPickItems
 * WHAT IT DOES: Picks the items that can be thrown, or used as tools, out of a part of the
 * member's items.
 * HOW: An item whose flags have the bit in $7BA4 is written to the list at $4005: its
 * number, how many there are, and its place among the items. $7BA1 and $7B9F keep where
 * reading and writing have got to, $7BA3 counts the places, and $7B9E goes on to the next
 * part for the coming frame.
 * WAITS: no.
 * Entry: the offset at which this part ends. Exit: the end of the picked out list so
 * far, carry set.
 */
struct r_x16_c BattleGfxPickItems(u16 end)
{
    u16 to, from;

    wr16(battle_nmi_scratch_6, end);
    wr8(battle_nmi_scratch_7, rd8(pick_items_flag));
    wr8(battle_nmi_scratch_7 + 1, rd8(pick_items_place));
    to = rd16(VER(pick_items_to, jp_pick_items_to));
    from = rd16(pick_items_from);
    do {
        u8 flags = rd8(battle_inventory + 1 + from);

        if (flags & rd8(battle_nmi_scratch_7)) {
            wr8(picked_items + to, rd8(battle_inventory + from));
            wr8(picked_items + 1 + to, rd8(battle_inventory + 3 + from));
            wr8(picked_items + 2 + to, rd8(battle_inventory + 2 + from));
            to += KEPT_SIZE;
        }
        inc8(battle_nmi_scratch_7 + 1);
        from += ITEM_SIZE;
    } while (from != rd16(battle_nmi_scratch_6));
    wr16(VER(pick_items_to, jp_pick_items_to), to);
    wr16(pick_items_from, from);
    inc8(pick_items_part);
    wr8(pick_items_place, rd8(battle_nmi_scratch_7 + 1));
    return (struct r_x16_c){ to, true };
}

/*
 * @routine C1:5833 BattleGfxPickTools
 * WHAT IT DOES: Starts picking out the tools, first of four frames.
 * HOW: Bit 6 of an item's flags marks a tool.
 * WAITS: no.
 * Entry: nothing. Exit: the place count in A, carry set.
 */
struct r_a16_c BattleGfxPickTools(void)
{
    return BattleGfxPickItemsFirst(FOR_TOOLS);
}

/*
 * @routine C1:5837 BattleGfxPickThrown
 * WHAT IT DOES: Starts picking out what can be thrown, first of four frames.
 * HOW: Bit 5 of an item's flags marks it.
 * WAITS: no.
 * Entry: nothing. Exit: the place count in A, carry set.
 */
struct r_a16_c BattleGfxPickThrown(void)
{
    return BattleGfxPickItemsFirst(FOR_THROW);
}

/*
 * @routine C1:5839 BattleGfxPickItemsFirst
 * WHAT IT DOES: Goes through the first 64 of the member's items for a picked out list.
 * HOW: Keeps the bit looked for, sets all places to the start and does the first part.
 * WAITS: no.
 * Entry: the bit of the items' flags to look for.
 * Exit: the place count in A, carry set.
 */
struct r_a16_c BattleGfxPickItemsFirst(u8 flag)
{
    bool carry;

    wr8(pick_items_flag, flag);
    wr16(VER(pick_items_to, jp_pick_items_to), 0);
    wr16(pick_items_from, 0);
    wr8(pick_items_place, 0);
    carry = BattleGfxPickItems(ITEMS_A_FRAME * ITEM_SIZE).c;
    return (struct r_a16_c){ rd8(pick_items_place), carry };
}

/*
 * @routine C1:584D BattleGfxPickItemsSecond
 * WHAT IT DOES: Goes through the second 64 of the member's items, on the next frame.
 * HOW: As the first part, up to offset $0280.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool BattleGfxPickItemsSecond(void)
{
    return BattleGfxPickItems(2 * ITEMS_A_FRAME * ITEM_SIZE).c;
}

/*
 * @routine C1:5853 BattleGfxPickItemsThird
 * WHAT IT DOES: Goes through the third 64 of the member's items, on the frame after.
 * HOW: As the first part, up to offset $03C0.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool BattleGfxPickItemsThird(void)
{
    return BattleGfxPickItems(3 * ITEMS_A_FRAME * ITEM_SIZE).c;
}

/*
 * @routine C1:5859 BattleGfxPickItemsLast
 * WHAT IT DOES: Goes through the last 64 of the member's items and marks the rest of the
 * picked out list as empty.
 * HOW: Writes number $FF and count 0 up to the 256th entry.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool BattleGfxPickItemsLast(void)
{
    u16 at = BattleGfxPickItems(4 * ITEMS_A_FRAME * ITEM_SIZE).x;

    while (at != 256 * KEPT_SIZE) {
        wr8(picked_items + at, NO_ITEM);
        wr8(picked_items + 1 + at, 0);
        at += KEPT_SIZE;
    }
    return true;
}

/*
 * @routine C1:5872 BattleGfxListThrow
 * WHAT IT DOES: Menu step $2B, and the command Throw: gathers what can be thrown, then
 * shows the list of it.
 * HOW: Sets itself as the step. $7B9E says which of five parts comes: four frames pick out
 * the items, then the rows are written.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0, goes into the index. Exit: what the part hands back.
 */
struct r_a16_c BattleGfxListThrow(u16 a)
{
    u16 index;

    wr8(menu_steps, 0x2B);
    index = W(HI(a), rd8(pick_items_part) << 1);
    return BattleGfxListThrowStepTable(index, index);
}

/*
 * @routine C1:587F BattleGfxListThrowRows
 * WHAT IT DOES: Writes the rows of the list of things to throw, one a frame, and has its
 * window opened.
 * HOW: As the item list, with the member's top line at $8953. The US version shows the
 * kind of each thing in a row of its own, the Japanese one two things to a row. Then job
 * $1D and the list's steps, and the gathering is set back to its first part.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListThrowRows(u16 a)
{
    u8 rows = rd8(list_rows_count);

    if (!(rows & ROWS_BEGUN)) {
        a = begin_rows(throw_list_top);
    }
    a = W(HI(a), rd8(list_next_row));
#if JP
    a = BattleGfxDrawToolPairRow(a);
#else
    a = BattleGfxDrawCountedRow(a);
#endif
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    wr8(pick_items_part, 0);
    return open_window(a, 0x1D, 0x0E);
}

/*
 * @routine C1:58AE BattleGfxListTools
 * WHAT IT DOES: Menu step $2E, and the command Tools: gathers the tools, then shows the
 * list of them.
 * HOW: Sets itself as the step. $7B9E says which of five parts comes: four frames pick out
 * the tools, then the rows are written.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0, goes into the index. Exit: what the part hands back.
 */
struct r_a16_c BattleGfxListTools(u16 a)
{
    u16 index;

    wr8(menu_steps, 0x2E);
    index = W(HI(a), rd8(pick_items_part) << 1);
    return BattleGfxListToolsStepTable(index, index);
}

/*
 * @routine C1:58BB BattleGfxListToolsRows
 * WHAT IT DOES: Writes the rows of the list of tools, one a frame, and has its window
 * opened.
 * HOW: As the item list, with the member's top line at $895F and two tools to a row. Then
 * job $20 and the list's steps, and the gathering is set back to its first part.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListToolsRows(u16 a)
{
    u8 rows = rd8(list_rows_count);

    if (!(rows & ROWS_BEGUN)) {
        a = begin_rows(tools_list_top);
    }
    a = BattleGfxDrawToolPairRow(W(HI(a), rd8(list_next_row)));
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    wr8(pick_items_part, 0);
    return open_window(a, 0x20, 0x0F);
}

/*
 * @routine C1:58EA BattleGfxListLore
 * WHAT IT DOES: Menu step $19, and the command Lore: writes the rows of the list of lores,
 * one a frame, and has its window opened.
 * HOW: As the spell list, with the member's top line at $891F. The cost of the lore under
 * the cursor goes to $6178 first. Then job $11 and the list's steps.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListLore(u16 a)
{
    u8 rows;

    wr8(menu_steps, 0x19);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        struct r_a16_x16_c lore = BattleGfxPlaceOfLore(W(HI(a), rows));

        wr8(cost_shown, rd8(lore_entries + 3 + lore.x));
        a = begin_rows(lore_list_top);
    }
    a = BattleGfxDrawLoreRow(W(HI(a), rd8(list_next_row)));
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x11, 0x07);
}

/*
 * @routine C1:5924 BattleGfxListRage
 * WHAT IT DOES: Menu step $1C, and the command Rage: writes the rows of the list of rages,
 * one a frame, and has its window opened.
 * HOW: As the item list, with the member's top line at $892B, then job $13 and the list's
 * steps.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListRage(u16 a)
{
    u8 rows;

    wr8(menu_steps, 0x1C);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        a = begin_rows(rage_list_top);
    }
    a = BattleGfxDrawRageRow(W(HI(a), rd8(list_next_row)));
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x13, 0x09);
}

/*
 * @routine C1:5955 BattleGfxListDance
 * WHAT IT DOES: Menu step $1F, and the command Dance: writes the four rows of dances, one
 * a frame, and has the window opened.
 * HOW: The list does not scroll, so it starts at line 0. Then job $15 and the list's
 * steps.
 * WAITS: no; it is run again every frame.
 * Entry: the high byte of A, always 0.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListDance(u16 a)
{
    u8 rows;

    wr8(menu_steps, 0x1F);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        a = begin_short_rows();
    }
    a = BattleGfxDrawDanceRow(W(HI(a), rd8(list_next_row)));
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x15, 0x0A);
}

/*
 * @routine C1:5980 BattleGfxListMagitek
 * WHAT IT DOES: Menu step $28, and the command of a member in Magitek armor: writes the
 * four rows of its attacks, one a frame, and has the window opened.
 * HOW: The list does not scroll, so it starts at line 0. Then job $1B and the list's
 * steps.
 * WAITS: no; it is run again every frame.
 * Entry: nothing.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListMagitek(void)
{
    u16 a;
    u8 rows;

    wr8(menu_steps, 0x28);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        (void)begin_short_rows();
    }
    a = BattleGfxDrawMagitekRow(rd8(list_next_row));
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x1B, 0x0D);
}

/*
 * @routine C1:59AB BattleGfxListSlots
 * WHAT IT DOES: Menu step 6, and the command Slot: sends four empty rows, one a frame, and
 * has the slot machine's window opened over them.
 * HOW: Clears 16 bytes of colours at $7E50 each time, empties the row once and sends it
 * four times. Then job 4 and the steps of the slot machine.
 * WAITS: no; it is run again every frame.
 * Entry: nothing.
 * Exit: carry set once the window is asked for; the last value in A.
 */
struct r_a16_c BattleGfxListSlots(void)
{
    struct r_a16_c cleared = BattleGfxBlackGreys();
    u16 a = cleared.a;
    u8 rows;

    wr8(menu_steps, 0x06);
    rows = rd8(list_rows_count);
    if (!(rows & ROWS_BEGUN)) {
        a = begin_short_rows();
    }
    if (!BattleGfxListRowDone(a)) {
        return more_rows(a);
    }
    return open_window(a, 0x04, 0x01);
}

/*
 * @routine C1:5A14 BattleGfxClearListRow
 * WHAT IT DOES: Empties the row of a list that is written next.
 * HOW: Puts the empty tile $01FF into all 64 tiles at $5E4D, two lines of 32.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearListRow(void)
{
    u16 at = rd16(zero_word);

    do {
        wr16(list_row_tiles + at, 0x01FF);
        at += 2;
    } while (at != 0x80);
    return 0;
}

/*
 * @routine C1:5D96 BattleGfxSendListRow
 * WHAT IT DOES: Sends the finished row of a list to video memory during the vertical
 * blank, if one is waiting, and then this frame's share of the party window.
 * HOW: 128 bytes from $5E4D to the place at $7BAA. While $6285 has its top bit set, which
 * is the picture shaking sideways, the party window is left out.
 * WAITS: no.
 * Entry: the high byte of A, handed back when the party window is left out.
 * Exit: the last value.
 */
u16 BattleGfxSendListRow(u16 a)
{
    u8 shake;

    if (rd8(list_row_send) != 0) {
        wr16(battle_nmi_scratch_6, 0x0080);
        BattleGfxSendToVideo(0x7E, PTR(list_row_tiles), rd16(list_row_vram));
        wr8(list_row_send, 0);
    }
    shake = rd8(screen_shake);
    if (shake & 0x80) {
        return W(HI(a), shake);
    }
    return BattleGfxSendPartyWindow();
}
