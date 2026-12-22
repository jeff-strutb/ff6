/* The credits shown over the march: which page is due, and writing it into the text layer's map. */
#include "ff6.h"

/*
 * A page of credits: the address of its first cell in the map, two bytes; the attributes of all its cells;
 * the number of the set of offsets for its lines; then tiles up to a $00, where $FE goes two rows down and
 * $FF one row, back to the first column.
 */
enum {
    LETTERS_ROW = 0x3000,
    CREDIT_COLOURS = VER(0x6400, 0x63AB),
    BLACK_COLOURS = VER(0x7465, 0x73F1),
    LIST_END = 0xFE
};

/* Fades the text's colours towards those at `target`, a shade every other frame. */
static void fade_text(u16 target)
{
    CutsceneFadeStart(1, LETTERS_ROW, target);
}

/* A byte of the page being written, whose address is at $E7. */
static u8 page_byte(u16 place)
{
    return rd8(AT(0x7E, rd16(cutscene_source)) + place);
}

/* Writes a byte into the row being written, whose address is at $EB. */
static void put_cell_byte(u16 place, u8 value)
{
    wr8(AT(0x7E, rd16(cutscene_target)) + place, value);
}

/*
 * @routine F0:5CE2 CutsceneCreditsTask
 * WHAT IT DOES: The task that shows the credits, page after page.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneCreditsTask(u16 state)
{
    return CutsceneCreditsStateTable(state);
}

/*
 * @routine F0:5CEA CutsceneCreditsStart
 * WHAT IT DOES: First frame of the credits: takes up the list of pages.
 * HOW: The list has an address and a number of frames for each entry, $FE at its end. Goes to the next state
 * and runs on into it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: as the next state.
 */
bool CutsceneCreditsStart(void)
{
    enum { PAGE_LIST = VER(0x5D47, 0x5CFB) };
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr16(cutscene_task_list + task, PAGE_LIST);
    CutscenePicturesBegin(task);
    return CutsceneCreditsStep();
}

/*
 * @routine F0:5CFC CutsceneCreditsStep
 * WHAT IT DOES: Shows the credits' page of the moment and fades it in and out.
 * HOW: When an entry has one frame left the colours start to fade in, when it has 32 left they start to fade
 * to black. The pages come in threes: a heading for one frame, the names for 139 frames, and an empty page
 * for 94 that wipes the map while the colours are dark. The page is written into the map anew each frame.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false once the list is at its end.
 */
bool CutsceneCreditsStep(void)
{
    u8 task;
    u8 entry;

    if (rd8(task_list_frames + rd16(cutscene_task_now)) == 1) {
        fade_text(CREDIT_COLOURS);
    }
    if (rd8(task_list_frames + rd16(cutscene_task_now)) == 0x20) {
        fade_text(BLACK_COLOURS);
    }
    if (rd8(task_list_frames + rd16(cutscene_task_now)) == LIST_END) {
        return false;
    }
    task = CutscenePicturesStep();
    entry = rd8(cutscene_task_list_place + task);
    wr16(cutscene_source, rd16(AT(0x7E, rd16(cutscene_target)) + entry));
    CutsceneCreditsWritePage();
    return true;
}

/*
 * @routine F0:5E8B CutsceneCreditsWritePage
 * WHAT IT DOES: Writes a page of credits into the text layer's map.
 * HOW: The page's first word is where it goes, the next byte the attributes, the one after the set of
 * offsets for the lines; the rest are tiles up to a 0. $FE goes on two rows down, $FF one row, both at the
 * column the row began in.
 * WAITS: no.
 * Entry: the page's address at $E7. Exit: nothing.
 */
void CutsceneCreditsWritePage(void)
{
    enum { ONE_ROW = 0x40, TWO_ROWS = 0x80, NEXT_BUT_ONE = 0xFE, NEXT_ROW = 0xFF };
    u16 cell = rd16(zero_word);
    u16 place = cell;
    u8 tile;

    wr16(cutscene_target, rd16(AT(0x7E, rd16(cutscene_source))));
    inc16(cutscene_source);
    inc16(cutscene_source);
    wr8(credits_attributes, page_byte(place));
    place++;
    CutsceneCreditsCentre(page_byte(place));
    place++;
    while ((tile = page_byte(place)) != 0) {
        if (tile == NEXT_BUT_ONE || tile == NEXT_ROW) {
            u16 row;

            wr16(cutscene_scratch_1, tile == NEXT_BUT_ONE ? TWO_ROWS : ONE_ROW);
            row = rd16(cutscene_target);
            wr16(cutscene_target, (u16)(row + rd16(cutscene_scratch_1)));
            cell = 0;
        } else {
            put_cell_byte(cell, tile);
            cell++;
            put_cell_byte(cell, rd8(credits_attributes));
            cell++;
        }
        place++;
    }
}

/*
 * @routine F0:5EDF CutsceneCreditsCentre
 * WHAT IT DOES: Moves each of four text lines half a letter to the side or not, so that they stand in the
 * middle.
 * HOW: A table of eight sets of four offsets, 0 or 4. Turned over they go into the list of the transfer
 * that scrolls layer 3 line by line, as the scroll of each part.
 * WAITS: no.
 * Entry: the set's number in the low byte; the high byte counts too and is 0. Exit: nothing.
 */
void CutsceneCreditsCentre(u16 set)
{
    u16 entry = W(HI(set), (u8)(set << 2));

    wr8(credits_scroll_table + 1, (u8)~rd8(credits_line_offsets + entry));
    wr8(credits_scroll_table + 4, (u8)~rd8(credits_line_offsets + 1 + entry));
    wr8(credits_scroll_table + 7, (u8)~rd8(credits_line_offsets + 2 + entry));
    wr8(credits_scroll_table + 10, (u8)~rd8(credits_line_offsets + 3 + entry));
}
