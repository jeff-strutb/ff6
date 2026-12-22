/*
 * The steps a battle menu goes through. The interrupt runs one step a frame, the first of
 * a short list at $7BC2. What takes longer, such as drawing and opening a window, is a job
 * at $7BF0 for the main loop, and step 1 waits until the jobs are done.
 */
#include "ff6.h"

/* Jobs of the main loop, as $7BF0 has them. */
enum {
    JOB_OPEN_COMMANDS = 0x03,
    JOB_CLOSE_COMMANDS = 0x05,
    JOB_CLOSE_SLOTS = 0x06,
    JOB_CLOSE_ITEMS = 0x08,
    JOB_OPEN_HANDS = 0x09,
    JOB_CLOSE_HANDS = 0x0A,
    JOB_CLOSE_SPELLS = 0x0C,
    JOB_OPEN_ESPER = 0x0D,
    JOB_CLOSE_ESPER = 0x0E,
    JOB_CLOSE_LORE = 0x12,
    JOB_CLOSE_RAGE = 0x14,
    JOB_CLOSE_DANCE = 0x16,
    JOB_OPEN_ROW = 0x17,
    JOB_CLOSE_ROW = 0x18,
    JOB_OPEN_DEFEND = 0x19,
    JOB_CLOSE_DEFEND = 0x1A,
    JOB_CLOSE_MAGITEK = 0x1C,
    JOB_CLOSE_THROW = 0x1E,
    JOB_1F = 0x1F,
    JOB_CLOSE_TOOLS = 0x21,
    JOB_MENU_DONE = 0x22,
    JOB_OPEN_SWDTECH = 0x25,
    JOB_CLOSE_SWDTECH = 0x26,
    JOB_27 = 0x27,
    JOB_28 = 0x28,
    JOB_29 = 0x29,
    JOB_2A = 0x2A,
    JOB_OPEN_NAMES = 0x2B,
    JOB_CLOSE_NAMES = 0x2C
};

/* Lists of steps in the table at C2:E348, four to a list. All but one start with the wait. */
enum {
    THEN_COMMANDS = 0x00,
    THEN_ITEMS = 0x02,
    THEN_HANDS = 0x03,
    THEN_SPELLS = 0x04,
    THEN_MENU_DONE = 0x05,
    THEN_ESPER = 0x06,
    THEN_ITEMS_AGAIN = 0x08,
    THEN_ROW = 0x0B,
    THEN_DEFEND = 0x0C,
    THEN_SWDTECH = 0x10,
    THEN_NOTHING = 0x11,
    THEN_TARGET = 0x12
};

enum { STEPS = 8, STEPS_IN_LIST = 4 };

/* Gives the main loop a job and sets the steps for when it is done. */
static bool job_then(u16 a, u8 job, u8 steps)
{
    wr8(menu_jobs, job);
    return BattleGfxMenuSetSteps(W(HI(a), steps));
}

/* What A holds after a list of steps was copied: its last step. */
static u16 last_step(u16 a)
{
    return W(HI(a), rd8(menu_steps + 3));
}

/* The same, for the steps that hand A back. */
static struct r_a16_c job_then_last(u16 a, u8 job, u8 steps)
{
    bool carry = job_then(a, job, steps);

    return (struct r_a16_c){ last_step(a), carry };
}

/*
 * @routine C1:5521 BattleGfxMenuRunStep
 * WHAT IT DOES: Runs the battle menu's present step, once a frame.
 * HOW: The step's number at $7BC2, doubled, picks one of 66 routines.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index.
 * Exit: what the step hands back.
 */
struct r_a16_c BattleGfxMenuRunStep(u16 a)
{
    u8 step = rd8(menu_steps);
    u16 index = W(HI(a), step << 1);

    return BattleGfxMenuStepTable(index, index, step >> 7);
}

/*
 * @routine C1:55AD BattleGfxStepOpenTargetNames
 * WHAT IT DOES: Menu step $3F: opens the window of names for the choice of a target.
 * HOW: Job $2B, then the list of steps that ends in the choice of a target.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepOpenTargetNames(u16 a)
{
    return job_then(a, JOB_OPEN_NAMES, THEN_TARGET);
}

/*
 * @routine C1:55B7 BattleGfxStepCloseTargetNames
 * WHAT IT DOES: Menu step $40: closes the window of target names and goes back to the
 * list it was opened from.
 * HOW: $ECBA is 0 for the items and 1 for the spells, whose lists of steps are 2 and 4.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepCloseTargetNames(u16 a)
{
    wr8(menu_jobs, JOB_CLOSE_NAMES);
    return BattleGfxMenuSetSteps(W(HI(a), rd8(target_list_behind) * 2 + THEN_ITEMS));
}

/*
 * @routine C1:55C6 BattleGfxStepSetUpSlots
 * WHAT IT DOES: Menu step $32: gets the display ready for the slot machine.
 * HOW: Fills three groups of four table entries with $4C, asks for new tables for HDMA
 * channels 3 and 6, sets the opening's size to $80, which means not begun, and clears the
 * nine bytes from $7B8C on that the reels run by. Then it goes on to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: what taking the next step hands back; carry set.
 */
struct r_a16_c BattleGfxStepSetUpSlots(void)
{
    for (u16 i = 0; i != 8; i += 2) {
        wr8(column_scroll_table + 80 + i, 0x4C);
        wr8(VER(column_scroll_table + 90, jp_column_scroll_table + 90) + i, 0x4C);
        wr8(column_scroll_table + 100 + i, 0x4C);
    }
    wr8(hdma3_asked, 1);
    wr8(hdma6_asked, 1);
    wr8(slots_display_on, 1);
    wr8(menu_sub_layers, 1);
    wr8(colour_fade_taken, 0x80);
    wr8(scroll_table_choice + 2, rd8(scroll_table_choice + 2) & 0x7F);
    wr8(layer3_scroll_table_add, 0x0C);
    wr8(slot_reel_stopped, 0);
    wr8(slot_reel_stopped + 1, 0);
    wr8(slot_reel_stopped + 2, 0);
    wr8(slot_reel_place, 0);
    wr8(slot_reel_place + 1, 0);
    wr8(slot_reel_place + 2, 0);
    wr8(slot_reel_asked, 0);
    wr8(slot_reel_asked + 1, 0);
    wr8(slot_reel_asked + 2, 0);
    return BattleGfxStepNext();
}

/*
 * @routine C1:5618 BattleGfxStepOpenSwdTech
 * WHAT IT DOES: Menu step $35, and the command SwdTech: opens the gauge that counts up
 * through the eight techniques.
 * HOW: Starts the gauge, $7B82, at 0; job $25, then the steps of the gauge.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepOpenSwdTech(u16 a)
{
    wr8(swordtech_bar, 0);
    return job_then(a, JOB_OPEN_SWDTECH, THEN_SWDTECH);
}

/*
 * @routine C1:5625 BattleGfxStepCloseSwdTech
 * WHAT IT DOES: Menu step $36: closes the SwdTech gauge and goes back to the commands.
 * HOW: Job $26, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseSwdTech(void)
{
    return job_then_last(0, JOB_CLOSE_SWDTECH, THEN_COMMANDS);
}

/*
 * @routine C1:562E BattleGfxStepOpenRow
 * WHAT IT DOES: Menu step $22, and the command to change rows: opens its small window.
 * HOW: Job $17, then the steps that look for a button.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepOpenRow(u16 a)
{
    return job_then(a, JOB_OPEN_ROW, THEN_ROW);
}

/*
 * @routine C1:5638 BattleGfxStepOpenDefend
 * WHAT IT DOES: Menu step $25, and the command to defend: opens its small window.
 * HOW: Job $19, then the steps that look for a button.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepOpenDefend(u16 a)
{
    return job_then(a, JOB_OPEN_DEFEND, THEN_DEFEND);
}

/*
 * @routine C1:5642 BattleGfxStepOpenHands
 * WHAT IT DOES: Menu step $0B: opens the window with what the member holds in both hands,
 * over the list of items.
 * HOW: Writes the row of text, has it sent to $7E40 of video memory, then job 9 and the
 * steps of that window.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepOpenHands(void)
{
    u16 a = BattleGfxDrawHandsRow();

    wr16(list_row_vram, 0x7E40);
    inc8(list_row_send);
    return job_then_last(a, JOB_OPEN_HANDS, THEN_HANDS);
}

/*
 * @routine C1:5658 BattleGfxStepMenuDone
 * WHAT IT DOES: Menu step $10, after the command menu has closed: tidies up.
 * HOW: Drops the wish to close the menu, gives job $22 and waits for it with step 1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStepMenuDone(void)
{
    wr8(menu_close_asked, 0);
    wr8(menu_jobs, JOB_MENU_DONE);
    wr8(menu_steps, 1);
}

/*
 * @routine C1:5666 BattleGfxStepCloseHands
 * WHAT IT DOES: Menu step $13: closes the window of the two hands and goes back to the
 * list of items.
 * HOW: Job $0A, then the item list's steps.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepCloseHands(u16 a)
{
    return job_then(a, JOB_CLOSE_HANDS, THEN_ITEMS_AGAIN);
}

/*
 * @routine C1:5670 BattleGfxStepCloseDefend
 * WHAT IT DOES: Menu step $26: closes the window for defending and goes back to the
 * commands.
 * HOW: Job $1A, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseDefend(void)
{
    return job_then_last(0, JOB_CLOSE_DEFEND, THEN_COMMANDS);
}

/*
 * @routine C1:5679 BattleGfxStepCloseRow
 * WHAT IT DOES: Menu step $23: closes the window for changing rows and goes back to the
 * commands.
 * HOW: Job $18, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseRow(void)
{
    return job_then_last(0, JOB_CLOSE_ROW, THEN_COMMANDS);
}

/*
 * @routine C1:5682 BattleGfxStepCloseCommands
 * WHAT IT DOES: Menu step $0F: closes the command menu itself.
 * HOW: Clears $632F, gives jobs 5 and $2A one after the other, then the step that tidies
 * up.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepCloseCommands(u16 a)
{
    wr8(menu_arrow_on, 0);
    wr8(menu_jobs, JOB_CLOSE_COMMANDS);
    wr8(menu_jobs + 1, JOB_2A);
    return BattleGfxMenuSetSteps(W(HI(a), THEN_MENU_DONE));
}

/*
 * @routine C1:5694 BattleGfxStepCloseTools
 * WHAT IT DOES: Menu step $2F: closes the list of tools and goes back to the commands.
 * HOW: Job $21, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseTools(void)
{
    return job_then_last(0, JOB_CLOSE_TOOLS, THEN_COMMANDS);
}

/*
 * @routine C1:569D BattleGfxStepShutSlots
 * WHAT IT DOES: Menu step 7: starts putting the slot machine away.
 * HOW: Three steps: $3A shuts the picture bit by bit, 1 waits for the jobs, $34 clears up.
 * $7B83 at $80 tells step $3A that it has not begun.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStepShutSlots(void)
{
    wr8(colour_fade_taken, 0x80);
    wr8(menu_steps, 0x3A);
    wr8(menu_steps + 1, 0x01);
    wr8(menu_steps + 2, 0x34);
}

/*
 * @routine C1:56B2 BattleGfxStepClearSlots
 * WHAT IT DOES: Menu step $34: takes the slot machine off the display, before its window
 * closes.
 * HOW: Puts back the 24 bytes of colours, clears 16 more, asks for the usual tables for
 * HDMA channels 3 and 6 with the value 2, and goes on to step $33.
 * WAITS: no.
 * Entry: nothing. Exit: the new value of $800E in A; carry set.
 */
struct r_a16_c BattleGfxStepClearSlots(void)
{
    struct r_a16_c cleared;
    u8 flags;

    BattleGfxLoadTextColours();
    cleared = BattleGfxBlackGreys();
    wr8(menu_steps, 0x33);
    wr8(hdma3_asked, 2);
    wr8(hdma6_asked, 2);
    wr8(slots_display_on, 0);
    flags = rd8(scroll_table_choice + 2) & 0x7F;
    wr8(scroll_table_choice + 2, flags);
    wr8(layer3_scroll_table_add, 0);
    return (struct r_a16_c){ W(HI(cleared.a), flags), cleared.c };
}

/*
 * @routine C1:56D4 BattleGfxStepCloseSlots
 * WHAT IT DOES: Menu step $33: closes the slot machine's window and goes back to the
 * commands.
 * HOW: Job 6, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseSlots(void)
{
    return job_then_last(0, JOB_CLOSE_SLOTS, THEN_COMMANDS);
}

/*
 * @routine C1:56DD BattleGfxStepCloseThrow
 * WHAT IT DOES: Menu step $2C: closes the list of things to throw and goes back to the
 * commands.
 * HOW: Job $1E, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseThrow(void)
{
    return job_then_last(0, JOB_CLOSE_THROW, THEN_COMMANDS);
}

/*
 * @routine C1:56E6 BattleGfxStepCloseSpells
 * WHAT IT DOES: Menu step $14: closes the list of spells and goes back to the commands.
 * HOW: Job $0C, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseSpells(void)
{
    return job_then_last(0, JOB_CLOSE_SPELLS, THEN_COMMANDS);
}

/*
 * @routine C1:56EF BattleGfxStepCloseItems
 * WHAT IT DOES: Menu step $12: closes the list of items and goes back to the commands.
 * HOW: Job 8, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseItems(void)
{
    return job_then_last(0, JOB_CLOSE_ITEMS, THEN_COMMANDS);
}

/*
 * @routine C1:56F8 BattleGfxStepCloseLore
 * WHAT IT DOES: Menu step $1A: closes the list of lores and goes back to the commands.
 * HOW: Job $12, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseLore(void)
{
    return job_then_last(0, JOB_CLOSE_LORE, THEN_COMMANDS);
}

/*
 * @routine C1:5701 BattleGfxStepCloseRage
 * WHAT IT DOES: Menu step $1D: closes the list of rages and goes back to the commands.
 * HOW: Job $14, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseRage(void)
{
    return job_then_last(0, JOB_CLOSE_RAGE, THEN_COMMANDS);
}

/*
 * @routine C1:570A BattleGfxStepCloseDance
 * WHAT IT DOES: Menu step $20: closes the list of dances and goes back to the commands.
 * HOW: Job $16, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseDance(void)
{
    return job_then_last(0, JOB_CLOSE_DANCE, THEN_COMMANDS);
}

/*
 * @routine C1:5713 BattleGfxStepCloseMagitek
 * WHAT IT DOES: Menu step $29: closes the list of Magitek attacks and goes back to the
 * commands.
 * HOW: Job $1C, then the command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepCloseMagitek(void)
{
    return job_then_last(0, JOB_CLOSE_MAGITEK, THEN_COMMANDS);
}

/*
 * @routine C1:571C BattleGfxStepCloseEsper
 * WHAT IT DOES: Menu step $15: closes the esper's window and goes back to the list of
 * spells.
 * HOW: Job $0E, then the spell list's steps.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepCloseEsper(u16 a)
{
    return job_then(a, JOB_CLOSE_ESPER, THEN_SPELLS);
}

/*
 * @routine C1:5752 BattleGfxStepRunJob27
 * WHAT IT DOES: Menu step $3B: opens an empty window at the start of a scene that has text
 * in the place of the menu.
 * HOW: Job $27, which keeps the table of the menu's rows, then no further step.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepRunJob27(u16 a)
{
    return job_then(a, JOB_27, THEN_NOTHING);
}

/*
 * @routine C1:575C BattleGfxStepRunJob28
 * WHAT IT DOES: Menu step $3C: closes the window that step $3B opened.
 * HOW: Job $28, which puts the table of the menu's rows back, then no further step.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: carry set.
 */
bool BattleGfxStepRunJob28(u16 a)
{
    return job_then(a, JOB_28, THEN_NOTHING);
}

/*
 * @routine C1:59D3 BattleGfxStepOpenCommands
 * WHAT IT DOES: Menu step 4: opens the command menu for the member whose turn it is.
 * HOW: Unless the player's settings ask to keep the cursors ($1D4E bit 6), all the lists'
 * cursors are cleared, 92 bytes from $890F on. Then three jobs, $29, 3 and $1F, and the
 * command menu's steps.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxStepOpenCommands(void)
{
    enum { KEEP_CURSORS = 0x40, CURSORS_SIZE = 0x5C };
    bool carry;

    if (!(rd8(config_display) & KEEP_CURSORS)) {
        for (u16 i = 0; i != CURSORS_SIZE; i++) {
            wr8(command_cursor + i, 0);
        }
    }
    wr8(menu_arrow_on, 1);
    wr8(menu_jobs, JOB_29);
    wr8(menu_jobs + 1, JOB_OPEN_COMMANDS);
    wr8(menu_jobs + 2, JOB_1F);
    carry = BattleGfxMenuSetSteps(THEN_COMMANDS);
    return (struct r_a16_c){ last_step(0), carry };
}

/*
 * @routine C1:59FE BattleGfxOpenEsper
 * WHAT IT DOES: Opens the window of the member's esper, above the list of spells.
 * HOW: Writes the row of text, has it sent to $7B80 of video memory, then job $0D and the
 * steps of that window.
 * WAITS: no.
 * Entry: nothing. Exit: the last step of the list, carry set.
 */
struct r_a16_c BattleGfxOpenEsper(void)
{
    u16 a = BattleGfxDrawEsperRow();

    wr16(list_row_vram, 0x7B80);
    inc8(list_row_send);
    return job_then_last(a, JOB_OPEN_ESPER, THEN_ESPER);
}

/*
 * @routine C1:5A29 BattleGfxMenuSetSteps
 * WHAT IT DOES: Sets the menu's next four steps.
 * HOW: Copies one list of four from the table at C2:E348 to $7BC2.
 * WAITS: no.
 * Entry: which list; the high byte of A, always 0, goes into the index.
 * Exit: true.
 */
bool BattleGfxMenuSetSteps(u16 list)
{
    u16 from = W(HI(list), LO(list) << 2);
    u16 to = rd16(zero_word);

    do {
        wr8(menu_steps + to, rd8(menu_step_lists + from));
        from++;
        to++;
    } while (to != STEPS_IN_LIST);
    return true;
}

/*
 * @routine C1:5A3D BattleGfxStepNothing
 * WHAT IT DOES: Menu steps 0, 3 and $11: nothing.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStepNothing(void)
{
}

/*
 * @routine C1:5A3E BattleGfxStepWaitJobs
 * WHAT IT DOES: Menu step 1: stays until the main loop has done its jobs, then goes on to
 * the next step.
 * HOW: Looks at the first job, $7BF0, which is 0 when none is left.
 * WAITS: not itself; it is run again every frame.
 * Entry: the high byte of A and the carry, handed back while a job is left.
 * Exit: the job, or what taking the next step hands back.
 */
struct r_a16_c BattleGfxStepWaitJobs(u16 a, bool carry)
{
    u8 job = rd8(menu_jobs);

    if (job != 0) {
        return (struct r_a16_c){ W(HI(a), job), carry };
    }
    return BattleGfxStepNext();
}

/*
 * @routine C1:5A47 BattleGfxStepNext
 * WHAT IT DOES: Menu step 2: drops the present step, so that the next one runs from the
 * coming frame on.
 * HOW: Moves the list at $7BC2 one place down and puts a 0 in at its end.
 * WAITS: no.
 * Entry: nothing. Exit: the step moved last, which is that 0; carry set.
 */
struct r_a16_c BattleGfxStepNext(void)
{
    u8 step = 0;

    wr8(menu_steps + 7, 0);
    for (u16 i = 0; i != STEPS - 1; i++) {
        step = rd8(menu_steps + 1 + i);
        wr8(menu_steps + i, step);
    }
    return (struct r_a16_c){ step, true };
}
