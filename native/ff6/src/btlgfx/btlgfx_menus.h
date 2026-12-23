/*
 * btlgfx_menus.h: the battle's menus: who gets the command window, the commands
 * and the lists behind them, the reels, the SwdTech bar, the two hands, and the
 * steps all this goes through.
 *
 * menu_queue_place, open_menu_member, menu_open, menu_close_asked, menus_forbidden, menu_open_forbidden,
 * menu_controls_enemy, slots_open and layer_2_lines (btlgfx.h) are defined here; so are BattleGfxRequestCommandWindow,
 * BattleGfxRequestCloseCommandWindow and BattleGfxTakeItemChanges (battle.h).
 */
#ifndef FF6_BTLGFX_MENUS_H
#define FF6_BTLGFX_MENUS_H

#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "btlgfx/btlgfx.h"
#include "data/btlgfx_menus_tables.h"

void BattleGfxMenusStart(void);         /* all of this part's state as at a battle's start (menu_setup.c) */

/* ==== the steps of the menus ====
 *
 * The frame's work runs one a frame: the first of a short list. What takes longer, drawing a window and moving it, is a
 * job for the main program (windows), and MENU_STEP_WAIT_JOBS waits until none is left. The numbers are those of
 * menu_step_lists.
 */
typedef enum {
    MENU_STEP_NOTHING, MENU_STEP_WAIT_JOBS, MENU_STEP_NEXT, MENU_STEP_NOTHING_3, MENU_STEP_OPEN_COMMANDS,
    MENU_STEP_COMMANDS, MENU_STEP_LIST_SLOTS, MENU_STEP_SHUT_SLOTS, MENU_STEP_SLOTS, MENU_STEP_LIST_ITEMS,
    MENU_STEP_ITEMS, MENU_STEP_OPEN_HANDS, MENU_STEP_HANDS, MENU_STEP_LIST_SPELLS, MENU_STEP_SPELLS,
    MENU_STEP_CLOSE_COMMANDS, MENU_STEP_MENU_DONE, MENU_STEP_NOTHING_11, MENU_STEP_CLOSE_ITEMS, MENU_STEP_CLOSE_HANDS,
    MENU_STEP_CLOSE_SPELLS, MENU_STEP_CLOSE_ESPER, MENU_STEP_ESPER, MENU_STEP_SLIDE_DOWN, MENU_STEP_SLIDE_UP,
    MENU_STEP_LIST_LORES, MENU_STEP_CLOSE_LORES, MENU_STEP_LORES, MENU_STEP_LIST_RAGES, MENU_STEP_CLOSE_RAGES,
    MENU_STEP_RAGES, MENU_STEP_LIST_DANCES, MENU_STEP_CLOSE_DANCES, MENU_STEP_DANCES, MENU_STEP_OPEN_ROW,
    MENU_STEP_CLOSE_ROW, MENU_STEP_ROW, MENU_STEP_OPEN_DEFEND, MENU_STEP_CLOSE_DEFEND, MENU_STEP_DEFEND,
    MENU_STEP_LIST_MAGITEK, MENU_STEP_CLOSE_MAGITEK, MENU_STEP_MAGITEK, MENU_STEP_LIST_THROW, MENU_STEP_CLOSE_THROW,
    MENU_STEP_THROW, MENU_STEP_LIST_TOOLS, MENU_STEP_CLOSE_TOOLS, MENU_STEP_TOOLS, MENU_STEP_REDRAW_ITEMS,
    MENU_STEP_SET_UP_SLOTS, MENU_STEP_CLOSE_SLOTS, MENU_STEP_CLEAR_SLOTS, MENU_STEP_OPEN_SWORDTECH,
    MENU_STEP_CLOSE_SWORDTECH, MENU_STEP_SWORDTECH,
    MENU_STEP_CHOOSE_TARGET,                    /* targets */
    MENU_STEP_FADE_IN, MENU_STEP_FADE_OUT,      /* effects */
    MENU_STEP_OPEN_DIALOGUE, MENU_STEP_CLOSE_DIALOGUE,
    MENU_STEP_ENTER_BLITZ,                      /* party */
    MENU_STEP_SLIDE_TEXT, MENU_STEP_OPEN_TARGET_NAMES, MENU_STEP_CLOSE_TARGET_NAMES, MENU_STEP_TARGETS_BY_NAME,
    MENU_STEP_LIST_BLITZES, MENU_STEP_CLOSE_BLITZES, MENU_STEP_BLITZES,         /* this version's own: see below */
    MENU_STEPS
} BattleMenuStep;
enum { MENU_STEPS_WAITING = 8 };
extern u8 menu_steps[MENU_STEPS_WAITING];       /* $7BC2: MENU_STEP_; the present one first, then those that follow */
void BattleGfxMenuRunStep(void);        /* the present one: the frame's work calls it */
void BattleGfxStepNext(void);           /* drops the present one: the next runs in the coming frame */

/* Jobs of the main program: windows runs them, the first of the list, and takes them off it. */
typedef enum {
    MENU_JOB_NONE, MENU_JOB_WAIT_THEN_FREE, MENU_JOB_WAIT, MENU_JOB_OPEN_COMMANDS, MENU_JOB_OPEN_SLOTS,
    MENU_JOB_CLOSE_COMMANDS, MENU_JOB_CLOSE_SLOTS, MENU_JOB_OPEN_ITEMS, MENU_JOB_CLOSE_ITEMS, MENU_JOB_OPEN_HANDS,
    MENU_JOB_CLOSE_HANDS, MENU_JOB_OPEN_SPELLS, MENU_JOB_CLOSE_SPELLS, MENU_JOB_OPEN_ESPER, MENU_JOB_CLOSE_ESPER,
    MENU_JOB_NONE_0F, MENU_JOB_NEXT, MENU_JOB_OPEN_LORES, MENU_JOB_CLOSE_LORES, MENU_JOB_OPEN_RAGES,
    MENU_JOB_CLOSE_RAGES, MENU_JOB_OPEN_DANCES, MENU_JOB_CLOSE_DANCES, MENU_JOB_OPEN_ROW, MENU_JOB_CLOSE_ROW,
    MENU_JOB_OPEN_DEFEND, MENU_JOB_CLOSE_DEFEND, MENU_JOB_OPEN_MAGITEK, MENU_JOB_CLOSE_MAGITEK, MENU_JOB_OPEN_THROW,
    MENU_JOB_CLOSE_THROW, MENU_JOB_RESET_SIDE_MAP, MENU_JOB_OPEN_TOOLS, MENU_JOB_CLOSE_TOOLS, MENU_JOB_MENU_DONE,
    MENU_JOB_NONE_23, MENU_JOB_NONE_24, MENU_JOB_OPEN_SWORDTECH, MENU_JOB_CLOSE_SWORDTECH, MENU_JOB_OPEN_DIALOGUE,
    MENU_JOB_CLOSE_DIALOGUE, MENU_JOB_COMMAND_FRAME, MENU_JOB_USUAL_FRAME, MENU_JOB_OPEN_NAMES, MENU_JOB_CLOSE_NAMES,
    MENU_JOBS
} MenuJob;
enum { MENU_JOBS_WAITING = 16 };
extern u8 menu_jobs[MENU_JOBS_WAITING]; /* $7BF0: MENU_JOB_; the present one first */

/* How the command window was left, for MENU_JOB_MENU_DONE. For the other language it is only closed for a moment. */
typedef enum { MENU_LEFT_WITH_ORDER, MENU_LEFT_FOR_NEXT, MENU_LEFT_FOR_BEFORE, MENU_LEFT_FOR_LANGUAGE } MenuLeft;
extern MenuLeft menu_left_how;          /* $7BCC */

bool BattleGfxFollowLanguage(void);     /* battle_language.c: true while no menu may open because of it */
void BattleGfxOpenNextMenu(void);       /* menu_queue.c: for the first in line, if the display is free for it */

/* ==== what the player has chosen so far ==== */

extern u16 chosen_action;               /* $7A85: the spell, item, attack... that goes with the command; NOTHING */
extern bool item_from_hand;             /* $7A1E: the item is one out of the member's hand */
extern bool two_targets_wanted;         /* $7AE8: X-Magic: two choices, each with its targets */
extern u8 command_records_filled;       /* $7B80: counts; its low two bits say which of menu_commands is filled next */
typedef enum { BEHIND_NAMES_ITEMS, BEHIND_NAMES_SPELLS } ListBehind;
extern ListBehind target_list_behind;   /* $ECBA: the list behind the window of the targets' names */
extern bool menu_arrow_on;              /* $632F: the arrow over the member whose menu is open */
extern u8 cost_shown;                   /* $6178: magic points of what is under the cursor; 0 for nothing to show */

/* ==== the cursors, for each member ==== */

typedef struct ListCursor { u8 top, column, row; } ListCursor;  /* the line at the window's top, and the place in it */
typedef struct MenuCursors {
    u8 command;                         /* $890F: which of the four commands */
    ListCursor spells, lores, rages;    /* $8913, $891F, $892B */
    ListCursor dances, magitek;         /* $8937, $893F: these two do not scroll */
    ListCursor items;                   /* $8947: with the pointer on the two hands, .column is the hand */
    ListCursor throwing, tools;         /* $8953, $895F */
} MenuCursors;
extern MenuCursors menu_cursors[MEMBERS];
void BattleGfxSaveCursors(void);        /* cursor_memory.c: for the next battle, by character */
void BattleGfxForgetCursors(void);      /* all of them, of this battle too */
void BattleGfxRestoreCursors(void);

/* ==== the pointers and marks of the menus: targets draws them (BattleGfxDrawHands) ====
 *
 * They are the first four of the record's hand_cursors. All places are the screen's.
 */
typedef struct MenuPointer { bool shown; u8 x; s16 y; } MenuPointer;
extern MenuPointer battle_menu_hand;    /* $88E3: the hand on what would be chosen */
extern MenuPointer held_mark;           /* $7BAF: a second hand on the held item in the list; it moves with the list and
                                           is seen from list_top_line to MARK_LAST_LINE */
extern s16 list_top_line;               /* $7BB3 */
enum { MARK_LAST_LINE = 0xC9 };
extern MenuPointer hand_mark;           /* $7BB5: a third one on the member's own hand that was chosen */
typedef enum { BAR_BETWEEN, BAR_AT_HEAD, BAR_AT_END } ListBarKind;
typedef struct ListBar { bool shown; u8 x, y; ListBarKind kind; } ListBar;
extern ListBar list_bar;                /* $88EF: the mark that says how far a list is scrolled */

/* ==== a list's rows ====
 *
 * A list's window shows four lines and has five in the map, which are used round and round: list_ring_row is the one to
 * be drawn next. list_slide has the scroll down of the lines they are seen in, twelve to a row; the first
 * LIST_LINES_SHOWN are the screen's from LIST_FIRST_LINE on. A dialogue slides the same way, with all 64.
 */
enum { LIST_RING_ROWS = 5, LIST_ROW_LINES = 12, LIST_LINES_SHOWN = 48, LIST_SLIDE_LINES = 64, LIST_FIRST_LINE = 163 };
extern u8 list_ring_row;                /* $7AFD */
extern s16 list_slide[LIST_SLIDE_LINES];        /* $0102 */
extern u8 list_scroll_frames;           /* $7BA8: frames the slide still takes */
void list_slide_show(void);             /* the lines seen into layer_3_lines */

/* The row being drawn: two lines of cells, the upper one for the marks of Japanese letters. With `send` the next
   frame's work puts it into battle_map_3. */
enum { LIST_ROW_CELLS = 32, LIST_ROW_LETTER_LINES = 2 };
typedef struct ListRow {
    Cell cells[LIST_ROW_LETTER_LINES][LIST_ROW_CELLS];  /* $5E4D */
    bool send;                          /* $7BA9 */
    u8 column, row;                     /* $7BAA: the place in battle_map_3 */
} ListRow;
extern ListRow list_row;
void BattleGfxSendListRow(void);        /* menu_list_rows.c: that, the reels, and then the party window's turn */
void list_row_send(u8 column, u8 row);  /* asks for it to go there */
void BattleGfxSendRingRow(u8 ring_row); /* and to one of the five */
enum { HANDS_ROW_COLUMN = 32, HANDS_ROW = WINDOW_ROWS + 18 };   /* where the member's two hands are */

/* ---- texts of rows ----
 *
 * A row's text is letters and codes (below 0x20) and ends with 0. windows has the codes; those that stand for the names
 * below are here. The pen is where the next letter goes.
 *
 * A letter's colours are its palette on layer 3. The operand of code 4 is such a palette: the converter made it one.
 */
enum { ROW_WHITE = 0, ROW_GRAY = 1, ROW_MARKED = 2 };
typedef struct RowPen {
    const u16 *text;                    /* $4F: the letter or code at work */
    Cell *lower, *upper;                /* $51, $53: where the next letter goes, and its mark */
    u8 palette;                         /* ROW_WHITE and the like */
} RowPen;
/* windows (menu_row_text.c) gives these:
 *     void BattleGfxRowTextWrite(const u16 *text, Cell *cells, u8 width, u8 palette);      two lines of `width` cells
 *     void BattleGfxRowTextPutLetter(RowPen *pen, u8 letter);     with its mark in Japanese
 */
void BattleGfxListDanceName(RowPen *pen);       /* the pen's text is at the code; it is left at the operand */
void BattleGfxListMonsterName(RowPen *pen);
void BattleGfxListLoreName(RowPen *pen);
void BattleGfxListEsperName(RowPen *pen);
void BattleGfxListBlanks(RowPen *pen, u8 count);

static inline u8 BattleGfxGrayBit(bool barred) { return barred ? ROW_GRAY : ROW_WHITE; }

/* ==== windows opening and closing: planned by windows, done here once a frame ==== */

/* Shows a window that lies elsewhere in its map, four lines further up and four further down each step, by giving the
   lines their scroll. */
enum { WINDOW_STEP_LINES = 4 };
typedef struct WindowScroll {
    bool moving;                        /* $7BD1 */
    bool layer_1;                       /* $7BDB: in layer_1_lines, else in layer_2_lines */
    LineScroll scroll;                  /* $7BD2, $7BD4 */
    s16 up_line, down_line;             /* $7BD7, $7BD9: the first of the four lines the next step writes */
    u8 steps_left;                      /* $7BD6 */
} WindowScroll;
extern WindowScroll window_scroll;
void BattleGfxWindowScrollStep(void);

/* Gives the text layer's lines those of a prepared table, in the same way, all but the first and last four of `lines`.
   At the end what the shown ones were is in the prepared ones. */
typedef struct WindowOutline {
    bool moving;                        /* $7BDD */
    bool wait_step;                     /* $7BEE: the next step is left out */
    bool kept;                          /* $7BEB: set it false; the lines to be covered are put aside at step one */
    LineScroll *from, *to;              /* the prepared table and its place in layer_3_lines */
    u8 lines;                           /* 8 for each step that outline_motions gives */
    s16 up_line, down_line;             /* $7BDE to $7BE5: the next pieces of four, counted from `from` and `to` */
    u8 steps_left;                      /* $7BE6 */
} WindowOutline;
extern WindowOutline window_outline;
void BattleGfxWindowMoveLines(void);

/* A window's frame and ground, on a map 32 cells wide. `look` has palette, priority, mirroring and, as its tile, what
   is added to every tile number: 0, or 0x80 for the second kind ($7C, $7BAE). */
enum { FRAME_MAP_COLUMNS = 32 };
void BattleGfxFrameFillRow(Cell *cells, u8 width, const u8 pattern[4], Cell look);      /* its four tiles in turn */
void BattleGfxFrameDrawSide(Cell *top, u8 height, const u8 pattern[2], Cell look);      /* its two in turn, downwards */
void BattleGfxFramePutTile(Cell *cell, u8 tile, Cell look);

/* ==== what is drawn once, and the dialogue ==== */

void BattleGfxDrawSlotAndLabels(void);
/* The seven cells of the name and of the number that show with cost_shown, as the labels leave them; their tiles count
   from battle_tiles' start. party writes the name and the figures over them. */
enum { LABEL_CELLS = 7 };
extern Cell name_line_cells[LABEL_CELLS];       /* $5D15 */
extern Cell number_line_cells[LABEL_CELLS];     /* $5D23 */

extern bool dialogue_open;              /* $64D5: the page of the battle's dialogue is set up */
Flow BattleGfxRestoreSmallFont(void);
Flow BattleGfxCloseDialogue(void);

/* ==== changes of the bag that wait ==== */

enum { ITEM_CHANGES = 16 };
extern BattleItem item_change_queue[ITEM_CHANGES];      /* $602D: a ring; item NOTHING for a free place. acts puts them
                                                           in, from place 0 on */

/* ==== the reels ====
 *
 * While slots_open the windows' rows 12 to 59 (lines 163 to 210) show layer 1 from map column REEL_COLUMNS on, each
 * column with a scroll of its own: anim_screen gives those lines mode 2 and scroll_x 8 * REEL_COLUMNS. slot_reels_show
 * puts the columns' scrolls into picture.layer[LAYER_1] itself.
 */

/* ==== shared by the files of this part ==== */

/* menu_steps.c */
typedef enum {
    THEN_COMMANDS, THEN_SLOTS, THEN_ITEMS, THEN_HANDS, THEN_SPELLS, THEN_MENU_DONE, THEN_ESPER, THEN_LORES,
    THEN_ITEMS_AGAIN, THEN_RAGES, THEN_DANCES, THEN_ROW, THEN_DEFEND, THEN_MAGITEK, THEN_THROW, THEN_TOOLS,
    THEN_SWORDTECH, THEN_NOTHING, THEN_TARGET
} StepsThen;                            /* a list of menu_step_lists */
void BattleGfxMenuSetSteps(StepsThen list);
void menu_job_then(MenuJob job, StepsThen list);        /* the job, and those steps after it */
void menu_step_now(BattleMenuStep step);
void BattleGfxStepOpenTargetNames(void);        /* then the choice of targets */
void BattleGfxStepOpenHands(void);
void BattleGfxStepOpenRow(void);
void BattleGfxStepOpenDefend(void);
void BattleGfxStepOpenSwdTech(void);
void BattleGfxOpenEsper(void);

/* menu_commands.c */
void BattleGfxCommandMenu(void);
void BattleGfxDefendWindow(void);
void BattleGfxRowWindow(void);
void menu_order_given(void);            /* the member's number goes into the command, by which the battle takes it */

/* menu_list_rows.c: lists being put together, row by row; each is a command too */
void BattleGfxListItems(void);
void BattleGfxListSpells(void);
void BattleGfxListThrow(void);
void BattleGfxListTools(void);
void BattleGfxListLore(void);
void BattleGfxListRage(void);
void BattleGfxListDance(void);
void BattleGfxListMagitek(void);
void BattleGfxListSlots(void);
/* A Blitz is entered with the pad's buttons. Whoever plays by touch has none: he chooses it by its name, out of a list
   of those that are known. */
void BattleGfxListBlitzes(void);
u8 BattleGfxBlitzAt(u8 place);          /* the known one at a place of that list; NOTHING for none */
void BattleGfxClearListRow(void);
typedef struct PickedItem { u16 item; u8 count, aim; } PickedItem;      /* item NOTHING behind the last */
extern PickedItem picked_items[BAG_PLACES];     /* $4005: what can be thrown, or the tools */
void menu_list_rows_start(void);

/* menu_list_windows.c: one frame of each list */
int BattleGfxSpellListLastTop(void);    /* the first row shown when the list is at its end */
void BattleGfxSpellList(void);
void BattleGfxEsperWindow(void);
void BattleGfxLoreList(void);
void BattleGfxRageList(void);
void BattleGfxDanceList(void);
void BattleGfxMagitekList(void);
void BattleGfxThrowList(void);
void BattleGfxToolList(void);
void BattleGfxBlitzList(void);
extern ListCursor blitz_cursor;

/* menu_list_places.c: what the cursor of the open menu's member is on */
const SpellListEntry *BattleGfxEsperOfMember(void);
const SpellListEntry *BattleGfxPlaceOfSpell(void);
const SpellListEntry *BattleGfxPlaceOfLore(void);
u8 BattleGfxPlaceOfRage(void);
u8 BattleGfxPlaceOfDance(void);
u8 BattleGfxPlaceOfMagitek(void);
const PickedItem *BattleGfxPlaceOfThrow(void);
const PickedItem *BattleGfxPlaceOfTool(void);

/* list_rows.c: each draws a line of its list into list_row */
typedef void ListDrawer(u8 line);
ListDrawer BattleGfxDrawToolPairRow, BattleGfxDrawThrowRow, BattleGfxDrawItemRow, BattleGfxDrawRageRow,
    BattleGfxDrawDanceRow, BattleGfxDrawBlitzRow, BattleGfxDrawMagitekRow, BattleGfxDrawLoreRow, BattleGfxDrawSpellRow;
void BattleGfxDrawHandsRow(void);
void BattleGfxDrawEsperRow(void);
const u8 *magitek_attacks_of(u8 member);        /* eight; NOTHING for none */

/* menu_list_steps.c, menu_list_scroll.c, item_list_rows.c */
typedef enum { SCROLL_NOT, SCROLL_DOWN, SCROLL_UP, SCROLL_UP_BY_LEFT } ListScroll;
ListScroll BattleGfxMoveListCursor(ListCursor *cursor, u8 last_column);      /* .top stays as it is */
void list_scroll_down(ListDrawer *draw, u8 top, BattleMenuStep then);         /* the line that comes in; the slide */
void list_scroll_up(ListDrawer *draw, u8 top, BattleMenuStep then);
void BattleGfxSlideText(void);
void BattleGfxSlideListDown(void);
void BattleGfxSlideListUp(void);
void BattleGfxPlaceListBar(u8 top, u8 last_top, u16 line_height);       /* line_height in 256ths of a dot */
void BattleGfxItemListDown(u8 top);
void BattleGfxItemListUp(u8 top);
void BattleGfxItemListRedraw(BattleMenuStep then);
void BattleGfxItemListRedrawLine(void);

/* item_menu.c, hand_menu.c */
typedef enum { HELD_FROM_LIST, HELD_FROM_RIGHT, HELD_FROM_LEFT } HeldFrom;
typedef struct HeldItem {
    bool held;                          /* $7B02: an item is held to be moved */
    HeldFrom from;                      /* $7B00 */
    u8 place;                           /* $7B03: in battle_items, when from the list */
    bool shows_pairs;                   /* $890C: the list shows what goes with the member's other hand */
    u16 other_item;                     /* $890D: what that one holds */
    u8 other_flags;                     /* $890E */
} HeldItem;
extern HeldItem held_item;
void held_item_drop(void);              /* nothing is held; the marks go */
void BattleGfxItemMenu(void);
void BattleGfxHandMenu(void);
void BattleGfxItemToHand(u8 hand);      /* the item held from the list, into the hand of the open menu's member */
BattleItem *BattleGfxFindItem(u16 item);  /* its place in the battle's bag, NULL for none */
BattleItem *BattleGfxFindEmptyItemPlace(void);  /* NULL when the bag is full */

/* menu_slot_reels.c, menu_swordtech.c, slot_outcome.c */
void BattleGfxSlotReels(void);
void slot_reels_start(void);            /* all three turn again, from their first place */
bool slot_reels_asked(void);            /* one has been told to stop: the menu cannot be left any more */
bool slot_reels_stand(void);             /* all three: what they show can be taken */
void slot_reels_show(void);             /* the frame's work: the part of the reels that is seen */
void BattleGfxSwordTechBar(void);
void swordtech_bar_start(void);
u8 BattleGfxSlotOutcome(u8 first, u8 second, u8 third);

/* battle_touch.c: the menus by touch */
void battle_touch_start(void);
void BattleTouchRead(void);             /* what the finger does goes to `buttons` and the cursors: behind the pad */

#endif
