/*
 * A menu list sliding up or down by one row. The rows lie in video memory in a ring, and a
 * scroll value for every four lines, at $0102, says which row shows where. A slide gives
 * each row its neighbour's value, a few dots further.
 */
#include "ff6.h"

enum {
    ROW = 0x10,             /* one row of a list: four entries of four bytes */
    THREE_ROWS = 3 * ROW,
    TABLE_END = 0xC0,       /* the four rows that go into the display's table */
    BUTTON_R = 0x10,
    FRAMES_LEFT_FOR_HURRY = 3
};

/* The table as the display takes it. */
static void show_table(void)
{
    u8 row = 0;

    do {
        wr16(list_slide_shown + row, rd16(list_slide_table + row));
        wr16(list_slide_shown + 4 + row, rd16(list_slide_table + 4 + row));
        wr16(list_slide_shown + 8 + row, rd16(list_slide_table + 8 + row));
        wr16(list_slide_shown + 12 + row, rd16(list_slide_table + 12 + row));
        row += ROW;
    } while (row != TABLE_END);
}

static void set_row(u8 row, u16 scroll)
{
    wr16(list_slide_table + row, scroll);
    wr16(list_slide_table + 4 + row, scroll);
    wr16(list_slide_table + 8 + row, scroll);
    wr16(list_slide_table + 12 + row, scroll);
}

static void set_three_rows(u8 row, u16 scroll)
{
    wr16(list_slide_table + row, scroll);
    wr16(list_slide_table + 4 + row, scroll);
    wr16(list_slide_table + 8 + row, scroll);
    wr16(list_slide_table + 12 + row, scroll);
    wr16(list_slide_table + 16 + row, scroll);
    wr16(list_slide_table + 20 + row, scroll);
    wr16(list_slide_table + 24 + row, scroll);
    wr16(list_slide_table + 28 + row, scroll);
    wr16(list_slide_table + 32 + row, scroll);
    wr16(list_slide_table + 36 + row, scroll);
    wr16(list_slide_table + 40 + row, scroll);
    wr16(list_slide_table + 44 + row, scroll);
}

/* R held after the slide's first frame: the rest is done at once, and the directions that
   are held count as just pressed, so that the list goes straight on. */
static bool hurry_wanted(void)
{
    u8 held;

    if (!(rd8(battle_pad_held) & BUTTON_R)) {
        return false;
    }
    if (rd8(list_scroll_frames) != FRAMES_LEFT_FOR_HURRY) {
        return false;
    }
    wr8(battle_nmi_scratch_6, rd8(battle_pad_bare + 1) & 0x0F);
    held = rd8(battle_pad_repeating + 1) & 0xF0;
    wr8(battle_pad_repeating + 1, held | rd8(battle_nmi_scratch_6));
    return true;
}

/* Whether the cursor left on a chosen row slides along: not in the last frame. */
static bool kept_cursor_slides(void)
{
    if (rd8(held_mark_on) == 0) {
        return false;
    }
    return rd8(list_scroll_frames) != 1;
}

/* The slide is over: the menu takes its next step at once. */
static struct r_a16_c take_next_step(void)
{
    return BattleGfxMenuRunStep(BattleGfxStepNext().a);
}

/*
 * @routine C1:5B49 BattleGfxSlideText
 * WHAT IT DOES: Menu step $3E: slides the lines of a scene's text up by one line, four
 * dots a frame.
 * HOW: Each of 15 rows takes the value of the row after it, four dots further; the last
 * gets what the first had, less $3C, which brings the freed line in from below. The kept
 * cursor, if there is one, goes up too.
 * WAITS: no; it is run again every frame, as often as $7BA8 says.
 * Entry: nothing. Exit: 0 in A while it runs, else what the next step hands back.
 */
struct r_a16_c BattleGfxSlideText(void)
{
    u8 row = 0;

    if (kept_cursor_slides()) {
        wr16(held_mark_y, rd16(held_mark_y) - 4);
    }
    wr16(list_scroll_carried, rd16(list_slide_table + row));
    do {
        set_row(row, rd16(list_slide_table + 16 + row) + 4);
        row += ROW;
    } while (row != 0xF0);
    return BattleGfxSlideEnd(rd16(list_scroll_carried) - 0x3C, row);
}

/*
 * @routine C1:5B91 BattleGfxSlideListUpHurry
 * WHAT IT DOES: Finishes a slide towards the top of a list at once, 12 dots in one frame.
 * HOW: Takes the three frames left off $7BA8. The table is worked on in blocks of three
 * rows, from the last to the first: each takes the value of the block before it, less 12.
 * The first gets what the last had, $30 more. The kept cursor goes down by 8.
 * WAITS: no.
 * Entry: nothing. Exit: what the next step hands back.
 */
struct r_a16_c BattleGfxSlideListUpHurry(void)
{
    u8 row = THREE_ROWS * 3;

    dec8(list_scroll_frames);
    dec8(list_scroll_frames);
    dec8(list_scroll_frames);
    if (rd8(held_mark_on) != 0) {
        wr16(held_mark_y, rd16(held_mark_y) + 8);
    }
    wr16(list_scroll_carried, rd16(list_slide_table + 48 + row));
    do {
        u16 scroll = rd16(list_slide_table + row) - 12;

        wr16(list_slide_table + 92 + row, scroll);
        wr16(list_slide_table + 88 + row, scroll);
        wr16(list_slide_table + 84 + row, scroll);
        wr16(list_slide_table + 80 + row, scroll);
        wr16(list_slide_table + 76 + row, scroll);
        wr16(list_slide_table + 72 + row, scroll);
        wr16(list_slide_table + 68 + row, scroll);
        wr16(list_slide_table + 64 + row, scroll);
        wr16(list_slide_table + 60 + row, scroll);
        wr16(list_slide_table + 56 + row, scroll);
        wr16(list_slide_table + 52 + row, scroll);
        wr16(list_slide_table + 48 + row, scroll);
        row -= THREE_ROWS;
    } while (row != (u8)-THREE_ROWS);
    return BattleGfxSlideHurryEnd(rd16(list_scroll_carried) + 0x30, 0);
}

/*
 * @routine C1:5BEE BattleGfxSlideListDownHurry
 * WHAT IT DOES: Finishes a slide towards the end of a list at once, 12 dots in one frame.
 * HOW: Takes the three frames left off $7BA8. The table is worked on in blocks of three
 * rows, from the first on: each takes the value of the block after it, 12 more. The fifth
 * gets what the first had, less $30. The kept cursor goes up by 8.
 * WAITS: no.
 * Entry: nothing. Exit: what the next step hands back.
 */
struct r_a16_c BattleGfxSlideListDownHurry(void)
{
    u8 row = 0;

    dec8(list_scroll_frames);
    dec8(list_scroll_frames);
    dec8(list_scroll_frames);
    if (rd8(held_mark_on) != 0) {
        wr16(held_mark_y, rd16(held_mark_y) - 8);
    }
    wr16(list_scroll_carried, rd16(list_slide_table + row));
    do {
        set_three_rows(row, rd16(list_slide_table + 48 + row) + 12);
        row += THREE_ROWS;
    } while (row != 4 * THREE_ROWS);
    return BattleGfxSlideHurryEnd(rd16(list_scroll_carried) - 0x30, row);
}

/*
 * @routine C1:5C47 BattleGfxSlideHurryEnd
 * WHAT IT DOES: Puts in the rows that a hurried slide has freed, shows the new table, and
 * takes the menu's next step.
 * HOW: Twelve entries get the same value; the four rows of the table are copied to $4D83,
 * where the display takes them; then the step after this one runs in the same frame.
 * WAITS: no.
 * Entry: the scroll value and the offset of the rows it is for.
 * Exit: what the next step hands back.
 */
struct r_a16_c BattleGfxSlideHurryEnd(u16 scroll, u8 row)
{
    set_three_rows(row, scroll);
    show_table();
    return take_next_step();
}

/*
 * @routine C1:5C8E BattleGfxSlideListDown
 * WHAT IT DOES: Menu step $17: the cursor has gone past the last row in the window: slides
 * the list up by a row, four dots a frame.
 * HOW: Each of 14 rows takes the value of the row after it, four dots further; the
 * fifteenth gets what the first had, less $38. The kept cursor goes up too. With R held
 * the rest of the slide is done at once after its first frame.
 * WAITS: no; it is run again every frame, as often as $7BA8 says.
 * Entry: nothing. Exit: 0 in A while it runs, else what the next step hands back.
 */
struct r_a16_c BattleGfxSlideListDown(void)
{
    u8 row = 0;

    if (hurry_wanted()) {
        return BattleGfxSlideListDownHurry();
    }
    if (kept_cursor_slides()) {
        wr16(held_mark_y, rd16(held_mark_y) - 4);
    }
    wr16(list_scroll_carried, rd16(list_slide_table + row));
    do {
        set_row(row, rd16(list_slide_table + 16 + row) + 4);
        row += ROW;
    } while (row != 0xE0);
    return BattleGfxSlideEnd(rd16(list_scroll_carried) - 0x38, row);
}

/*
 * @routine C1:5CF4 BattleGfxSlideListUp
 * WHAT IT DOES: Menu step $18: the cursor has gone past the first row in the window: slides
 * the list down by a row, four dots a frame.
 * HOW: From the end of the table back, each of 14 rows takes the value of the row before
 * it, less 4; the first gets what the last had, $38 more. The kept cursor goes down too.
 * With R held the rest of the slide is done at once after its first frame.
 * WAITS: no; it is run again every frame, as often as $7BA8 says.
 * Entry: nothing. Exit: 0 in A while it runs, else what the next step hands back.
 */
struct r_a16_c BattleGfxSlideListUp(void)
{
    u8 at = 0xDC;           /* the last entry of the fourteenth row */

    if (hurry_wanted()) {
        return BattleGfxSlideListUpHurry();
    }
    if (kept_cursor_slides()) {
        wr16(held_mark_y, rd16(held_mark_y) + 4);
    }
    wr16(list_scroll_carried, rd16(list_slide_table + 4 + at));
    do {
        u16 scroll = rd16(list_slide_table + at) - 4;

        wr16(list_slide_table + 16 + at, scroll);
        wr16(list_slide_table + 12 + at, scroll);
        wr16(list_slide_table + 8 + at, scroll);
        wr16(list_slide_table + 4 + at, scroll);
        at -= ROW;
    } while (at != 0xFC);
    return BattleGfxSlideEnd(rd16(list_scroll_carried) + 0x38, 0);
}

/*
 * @routine C1:5D59 BattleGfxSlideEnd
 * WHAT IT DOES: Puts in the row that a slide has freed and shows the new table. After the
 * slide's last frame it takes the menu's next step.
 * HOW: Four entries get the same value; the four rows of the table are copied to $4D83,
 * where the display takes them. $7BA8 counts the frames; the step after this one runs in
 * the same frame.
 * WAITS: no.
 * Entry: the scroll value and the offset of the row it is for.
 * Exit: 0 in A and carry set while the slide goes on, else what the next step hands back.
 */
struct r_a16_c BattleGfxSlideEnd(u16 scroll, u8 row)
{
    wr16(list_slide_table + 12 + row, scroll);
    wr16(list_slide_table + 8 + row, scroll);
    wr16(list_slide_table + 4 + row, scroll);
    wr16(list_slide_table + row, scroll);
    show_table();
    if (dec8(list_scroll_frames) != 0) {
        return (struct r_a16_c){ 0, true };
    }
    return take_next_step();
}
