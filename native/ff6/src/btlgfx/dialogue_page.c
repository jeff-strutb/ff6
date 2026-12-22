/* dialogue_page.c: the page the battle's dialogue is drawn on: making way for it, clearing it, laying it out. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"

/*
 * @routine C1:43A9 BattleGfxSendDialogueRows
 * WHAT IT DOES: Sends the two rows of cells in message_map to a line of the page's map.
 */
static Flow BattleGfxSendDialogueRows(u8 line)
{
    enum { PAGE_COLUMN = 32 };          /* the page lies beside the windows' texts */

    return BattleGfxSendCells(&battle_map_3, PAGE_COLUMN, (u8)(WINDOW_ROWS + line * MESSAGE_ROWS), MESSAGE_COLUMNS,
                              MESSAGE_ROWS, &message_map[0][0]);
}

/*
 * @routine C1:4392 BattleGfxLayOutDialogueLine
 * WHAT IT DOES: Lays the map for one line of speech and sends it: 26 columns, two tiles high, numbered down each column
 * first. Each line has tiles of its own.
 */
static Flow BattleGfxLayOutDialogueLine(u8 line)
{
    enum { LAYING_OUT, SENDING };
    enum { FIRST_COLUMN = 3, COLUMNS = 26, PALETTE = 4 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LAYING_OUT:
        for (u8 tile = 0; tile < MESSAGE_ROWS * COLUMNS; tile++) {
            message_map[tile % MESSAGE_ROWS][FIRST_COLUMN + tile / MESSAGE_ROWS] = (Cell){
                .tile = (u16)(LETTERS_FONT + line * MESSAGE_TILES + tile), .palette = PALETTE, .priority = 1
            };
        }
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxSendDialogueRows(line) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/* Empties the letters of one line. */
static Flow clear_line(u8 line)
{
    enum { CHOOSING, SENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CHOOSING:
        message_text.first_tile = (u16)(LETTERS_FONT + line * MESSAGE_TILES);
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:42E1 BattleGfxClearDialogue
 * @routine C1:436A BattleGfxLayOutDialogueMap
 * WHAT IT DOES: Empties the page the battle's speech is drawn on, letters and map, and sets its colours.
 */
Flow BattleGfxClearDialogue(void)
{
    enum { STARTING, CLEARING, LAYING_OUT };
    struct { u8 line; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case STARTING:
        BattleGfxMessageClearPicture();
        step->at = CLEARING;
        // fall through
    case CLEARING:
        while (k->line < DIALOGUE_LINES) {
            if (clear_line(k->line) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->line++;
        }
        BattleGfxClearMessageMap();
        k->line = 0;
        step->at = LAYING_OUT;
        // fall through
    case LAYING_OUT:
        while (k->line < DIALOGUE_LINES) {
            if (BattleGfxLayOutDialogueLine(k->line) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->line++;
        }
        BattleGfxMessageColours();
    }
    return flow_done();
}

/* Nobody stays in line for the command menu; true while one is still open. */
static bool menu_still_open(void)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        menu_queue_place[member] = NOT_QUEUED;
    }
    return menu_open;
}

static bool page_still_opening(void)
{
    return menu_jobs[0] != MENU_JOB_NONE || menu_steps[0] != MENU_STEP_NOTHING;
}

/* Frame by frame as long as `goes_on` says so. */
static Flow wait_while(bool (*goes_on)(void))
{
    enum { ASKING, WAITING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case ASKING:
        if (!goes_on()) {
            break;
        }
        step->at = WAITING;
        // fall through
    case WAITING:
        do {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        } while (goes_on());
    }
    return flow_done();
}

/*
 * @routine C1:430F BattleGfxOpenDialogue
 * WHAT IT DOES: Makes way for speech in the battle: closes the command menus and gets the page ready, if that has not
 * been done yet.
 */
Flow BattleGfxOpenDialogue(void)
{
    enum { CLOSING_MENU, EMPTYING, OPENING, CLEARING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case CLOSING_MENU:
        if (wait_while(menu_still_open) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (dialogue_open) {
            break;
        }
        step->at = EMPTYING;
        // fall through
    case EMPTYING:
        if (BattleGfxEmptyDialogueMap() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        dialogue_open = true;
        menu_steps[1] = MENU_STEP_OPEN_DIALOGUE;
        menu_steps[0] = MENU_STEP_WAIT_JOBS;
        step->at = OPENING;
        // fall through
    case OPENING:
        if (wait_while(page_still_opening) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = CLEARING;
        // fall through
    case CLEARING:
        if (BattleGfxClearDialogue() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:4348 BattleGfxEmptyDialogueMap
 * WHAT IT DOES: Fills the ten rows of the map the page of speech lies on with the empty cell.
 */
Flow BattleGfxEmptyDialogueMap(void)
{
    enum { STARTING, SENDING };
    enum { PAIRS_OF_ROWS = 5 };
    struct { u8 pair; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case STARTING:
        BattleGfxClearMessageMap();
        step->at = SENDING;
        // fall through
    case SENDING:
        while (k->pair < PAIRS_OF_ROWS) {
            if (BattleGfxSendDialogueRows(k->pair) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->pair++;
        }
    }
    return flow_done();
}
