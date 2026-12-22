/*
 * btlgfx_windows.h: the windows of the battle's lower rows: their look and
 * frames, how they are put together, sent, opened and closed; the party
 * window's hit points and gauges; and the battle's messages.
 *
 * battle_main_layers, battle_sub_layers, menu_main_layers, menu_sub_layers and window_motion_fast (btlgfx.h) are
 * defined here. The motion of a window is planned here and done by menus (window_scroll, window_outline in
 * btlgfx_menus.h); the list of window jobs, menu_jobs, is there too.
 */
#ifndef FF6_BTLGFX_WINDOWS_H
#define FF6_BTLGFX_WINDOWS_H

#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "data/btlgfx_windows_tables.h"

/* ==== setting up ==== */

void BattleGfxWindowsStart(void);       /* all of this part's state as at a battle's start (window_look.c) */
void BattleGfxLoadWindows(void);        /* the look's tiles, the letters and their colours, while the screen is off */
void BattleGfxDrawWindowFrames(void);   /* the frames of all windows into battle_map_1 and battle_map_2, likewise */
void BattleGfxLoadTextColours(void);    /* the 12 of COLOURS_TEXT_BLOCK */
void BattleGfxBlackGreys(void);         /* the 8 of COLOURS_GREY_BLOCK */

/* ==== maps of windows ==== */

/* The drawn texts (targets) are put together here: the main window and the command window in the first, the windows
   beside the commands and that of the conditions in the second. A window is eight rows. */
enum { PARTY_MAP_ROWS = 10, SIDE_MAP_ROWS = 8 };
extern Cell party_window_map[PARTY_MAP_ROWS][SCREEN_COLUMNS];   /* $5855 */
extern Cell side_window_map[SIDE_MAP_ROWS][SCREEN_COLUMNS];     /* $8D53 */

void BattleGfxClearPartyMap(void);
void BattleGfxFillPartyMap(Cell cell);

/* These put a window together and ask for it to be sent (window_send in btlgfx_party.h). None waits: a window that is
   still on its way then goes to its end at once. */
void BattleGfxLayoutPartyMap(void);     /* enemies, names, hit points and gauges */
void BattleGfxDrawCommandWindow(void);  /* the commands of open_menu_member */

/* ==== jobs of windows ==== */

/* The first of menu_jobs, once a frame, unless a window is on its way (window_send.rows_left). */
Flow BattleGfxWindowCommandStep(void);

void BattleGfxCopyMenuScroll(void);     /* the lists' lines as at first, and list_ring_row */
void BattleGfxResetMenuScroll(void);    /* the same for a dialogue */

/* ==== the party window, a piece in each frame ==== */

extern bool party_window_held;          /* $7B98: a menu opens (menus): hit points are not brought up to date */
void BattleGfxPartyWindowStep(void);    /* the main program: draws a gauge, and a line of hit points now and then */
void BattleGfxSendPartyWindow(void);    /* the frame's work: shows what that has drawn, name_line_cells,
                                           number_line_cells and the SwdTech bar */

/* The bar under the figures of the SwdTech window ($7A73). Whoever draws the bar, or the figures in row 1 of
   drawn_tech_scale, sets the second ($7B81), and both go to the screen in the next frame. */
enum { SWORDTECH_CELLS = 8, SWORDTECH_COLUMN = 2 };
extern Cell swordtech_bar_lower[SWORDTECH_CELLS];
extern bool swordtech_bar_send;

/* The line of the party window that open_menu_member is on, 0 to 3, or NO_ACTING_LINE. That one is a line of
   drawn_party_mp (targets) too, and always empty. */
enum { NO_ACTING_LINE = WINDOW_TEXT_LINES };
u8 BattleGfxFindActingLine(void);

/* ==== a row of a list ==== */

/* Two lines of `width` cells from `cells` on: the marks, then the letters. The text ends with 0. */
void BattleGfxRowTextWrite(const u8 *text, Cell *cells, u8 width, u8 palette);
void BattleGfxRowTextPutTile(RowPen *pen, u8 tile);     /* with nothing over it */
void BattleGfxRowTextPutLetter(RowPen *pen, u8 letter); /* with its mark in the Japanese version */

/* ==== messages ==== */

/* Orders of the display; shown_order (acts) is the order. */
Flow BattleGfxCommandName(void);        /* SHOW_NAME */
Flow BattleGfxCommandMessage(void);
Flow BattleGfxCommandDialogue(void);
Flow BattleGfxCommandEnemyText(void);
Flow BattleGfxCommandEnemyAttackName(void);

/* Commands of a scene (enemies). text: a number of the scenes' texts. */
Flow BattleGfxSceneMessage(u8 text);
Flow BattleGfxSceneDialogue(u8 text);
Flow BattleGfxSceneOpenDialogue(void);
Flow BattleGfxSceneCloseDialogue(void);

Flow BattleGfxCloseMessageLine(void);   /* does nothing unless the line is open */
void BattleGfxClearMessageMap(void);    /* both rows of message_map (targets) */

/* ==== shared by the files of this part ==== */

/* window_look.c */
Flow BattleGfxQueueWindowTiles(void);

/* window_frames.c. kind: a number of the frames; map: rows of FRAME_MAP_COLUMNS cells */
enum { FRAME_LONG_MESSAGE = 0x0B, FRAME_SHORT_MESSAGE = 0x0C };
void BattleGfxDrawFrameHighTiles(u8 kind, Cell (*map)[FRAME_MAP_COLUMNS]);
typedef enum { READY_MAP_SHORT, READY_MAP_USUAL, READY_MAP_CONTROL, READY_MAPS } ReadyMap;
void window_ready_map_ask(ReadyMap map);        /* a command window's frame: ready_map_send (party) */
void window_frames_start(void);

/* window_layout.c */
void BattleGfxMarkActingName(u8 palette, u8 line);
void BattleGfxLayoutTechWindow(void);
void BattleGfxLayoutRowWindow(void);
void BattleGfxLayoutDefendWindow(void);
void BattleGfxResetSideMap(void);
void window_conditions_layout(void);
void BattleGfxSetMenuColorMath(u8 layers);      /* SHOW_ bits: those darkened in the windows' rows */
void window_layout_start(void);

/* window_motion.c */
/* Rows of scroll_motions. */
typedef enum {
    SCROLL_COMMANDS_CLOSE, SCROLL_COMMANDS_OPEN, SCROLL_SLOTS_OPEN, SCROLL_LIST_OPEN, SCROLL_MAGIC_OPEN,
    SCROLL_HANDS_OPEN, SCROLL_LIST_CLOSE, SCROLL_HANDS_CLOSE, SCROLL_COST_OPEN, SCROLL_COST_CLOSE,
    SCROLL_SIDE_OPEN = 0x0A,            /* four: level with each of the commands */
    SCROLL_SIDE_CLOSE = 0x0E,           /* four */
    SCROLL_SWORDTECH_OPEN = 0x12, SCROLL_SWORDTECH_CLOSE, SCROLL_DIALOGUE_OPEN, SCROLL_DIALOGUE_CLOSE,
    SCROLL_COMMANDS_OPEN_SHORT,         /* with the short form of the command window; so are the next two */
    SCROLL_SIDE_OPEN_SHORT, SCROLL_SIDE_CLOSE_SHORT,
    SCROLL_CONDITIONS_OPEN, SCROLL_CONDITIONS_CLOSE     /* two: by the list behind, ListBehind */
} ScrollMotionNumber;
void BattleGfxPlanScrollMotion(u8 motion, bool closing, bool layer_1);  /* ScrollMotionNumber */
typedef enum {
    OUTLINE_COMMANDS, OUTLINE_LIST, OUTLINE_COST, OUTLINE_HANDS, OUTLINE_SWORDTECH, OUTLINE_CONDITIONS,
    OUTLINE_SIDE,                       /* four: level with each of the commands */
    WINDOW_OUTLINES = OUTLINE_SIDE + MENU_COMMANDS
} OutlineMotion;
void BattleGfxPlanOutlineMotion(u8 motion, bool closing);       /* OutlineMotion */
void BattleGfxSetMenuScroll(s16 x, s16 y);
void BattleGfxStartOpening(void);
void BattleGfxStartClosing(void);
void window_motion_start(void);

/* window_commands.c */
void BattleGfxOpenCommandWindow(void);
void BattleGfxCloseCommandWindow(void);
void BattleGfxOpenConditionsWindow(void);
void BattleGfxCloseConditionsWindow(void);
void BattleGfxOpenTechWindow(void);
void BattleGfxCloseTechWindow(void);
void BattleGfxOpenRowWindow(void);
void BattleGfxOpenDefendWindow(void);
void BattleGfxCloseSideWindow(void);
void BattleGfxOpenCostWindow(void);
void BattleGfxCloseCostWindow(void);
void BattleGfxOpenHandsWindow(void);
void BattleGfxCloseHandsWindow(void);
void BattleGfxOpenSlotWindow(void);
void BattleGfxCloseSlotWindow(void);
void BattleGfxOpenDialogueWindow(void);
void BattleGfxCloseDialogueWindow(void);
void BattleGfxOpenListWindow(void);
void BattleGfxOpenMagicWindow(void);
void BattleGfxCloseListWindow(void);
void window_commands_start(void);

/* party_window.c, party_window_send.c, battle_messages.c */
typedef struct PartyWindowShare {
    u8 hp_step;                         /* $7B99: which of eight steps comes next for the hit points */
    u8 gauge_line;                      /* $7B9A: the line whose gauge was drawn last */
    bool hp_send;                       /* $7B9C: the hit points of hp_line are to be sent */
    u8 hp_line;                         /* $7B9D: the line whose hit points were drawn last */
} PartyWindowShare;
extern PartyWindowShare party_window_share;
void party_window_start(void);
void battle_messages_start(void);

/* The windows' ground as it is inside a frame: the cell at a row and a column of its pattern of four by four. */
Cell window_ground_cell(unsigned row, unsigned column);

#endif
