/*
 * btlgfx_targets.h: whom a command is for: the cursor among the figures, the hands that point at them, the hand that
 * picks by chance; the texts of the battle's windows, drawn into cells that are ready to be put into a map; the
 * letters of the battle's messages and the page of its dialogue.
 *
 * Enemies are 0 to 5 here and members 0 to 3, each side in a set of its own (u8, bit n for the nth). Where the two
 * sides stand on the screen, in four columns from left to right, is target_columns (btlgfx_acts.h).
 */
#ifndef FF6_BTLGFX_TARGETS_H
#define FF6_BTLGFX_TARGETS_H

#include "battle/battle_commands.h"
#include "btlgfx/btlgfx.h"
#include "btlgfx/btlgfx_acts.h"
#include "data/battle_rules_tables.h"
#include "data/btlgfx_targets_tables.h"

/* All of this part's state as at a battle's start. */
void BattleGfxTargetsStart(void);

/* ==== choosing targets ==== */

/* How the chosen command is aimed: the aiming byte of its attack or item (AIM_ bits of data/battle_rules_tables.h) and
   these. A menu sets it before it calls BattleGfxOpenTargets. */
enum {
    AIM_MAY_MOVE = 0x01,                /* the player may move the cursor */
    AIM_AT_ONCE = 0x10,                 /* taken without asking him */
    AIM_GOES_ROUND = 0x80               /* the cursor runs by itself until he stops it */
};
extern u8 target_aim;                   /* $7A84 */

extern u8 target_members;               /* $7B7D: chosen so far */
extern u8 target_enemies;               /* $7B7E */
extern bool several_targets_chosen;     /* $7B7F: a whole group; hands at members and enemies then take turns */
extern bool first_target_taken;         /* $7AE9: of the two that two_targets_wanted asks for one is in the record */
extern u8 column_masks[TARGET_COLUMNS]; /* $7B79: for each column the set of who is in it; an enemy's place 5 may stand
                                           for a member who fights on their side (acts and party write it) */

/* The menu's next step is the choice, with the first target chosen: BattleGfxOpenFightTargets for Fight, during which
   the clock goes on; BattleGfxOpenBlitzInput for the buttons of a Blitz. */
void BattleGfxOpenTargets(void);
void BattleGfxOpenFightTargets(void);
void BattleGfxOpenBlitzInput(void);
void BattleGfxStepChooseTarget(void);   /* that step, once a frame */

/* The choice is forgotten and the menu goes on at the step it had before. Also when a Blitz is entered or given up; who
   gives up clears first_target_taken besides. */
void BattleGfxForgetTargets(void);

/* The record of menu_commands (battle_commands.h) that the menus fill next. */
MenuChoice *BattleGfxCommandRecord(void);

/* ==== hands ==== */

void BattleGfxDrawHands(void);          /* every frame: the menus' pointers and marks (btlgfx_menus.h), the hands at the
                                           targets, and the arrow over the member whose menu is open */

/* The hand that jumps from figure to figure and stops at one by chance; then roulette_target has the battler. */
void BattleGfxStartRoulette(void);
void BattleGfxRunRoulette(void);        /* a frame of it */

/* ==== texts of the windows ====
 *
 * Each is drawn into cells of its own, two rows to a line: the letters in the lower one and in the upper one the marks
 * that some Japanese letters have. Tiles are those of battle_letters. Who has a map puts the cells into it. A line is
 * one of the party window, not a member's number (party_window_order).
 */
enum {
    TEXT_WHITE = 0, TEXT_GREY = 1, TEXT_YELLOW = 2,     /* palettes of the small letters */
    TEXT_GAUGE = 5, TEXT_GAUGE_MORPH = 6
};
enum { WINDOW_TEXT_LINES = 4, WINDOW_TEXT_ROWS = 2 * WINDOW_TEXT_LINES };
extern Cell drawn_enemy_names[WINDOW_TEXT_ROWS][12];    /* $5AD5 */
extern Cell drawn_party_names[WINDOW_TEXT_ROWS][7];     /* $5B95 */
extern Cell drawn_party_hp[WINDOW_TEXT_ROWS][4];        /* $5C05 */
extern Cell drawn_party_gauges[WINDOW_TEXT_ROWS][6];    /* $5C45: or the most hit points */
extern Cell drawn_party_mp[WINDOW_TEXT_ROWS + 2][7];    /* $5CA5: magic points and the most of them (the record calls it
                                                           drawn_party_both_hp); one more line stays empty, for who is
                                                           on none: NO_ACTING_LINE (windows) */
extern Cell drawn_word_row[5][WINDOW_WORD_LETTERS];     /* $5D31: the word in rows 1 and 2 */
extern Cell drawn_word_defend[5][WINDOW_WORD_LETTERS];  /* $5D77 */
extern Cell drawn_tech_scale[6][12];    /* $5DBD: the numbers 1 to 8 from column 2 of row 1 on ($5DD9), the empty bar in
                                           row 3, its eight pieces from column 2 on */
extern Cell drawn_conditions[WINDOW_TEXT_ROWS][10];             /* $5ECD: STATE_NAME_LETTERS of them */

/* What the gauges are drawn from; windows takes them over line by line (BattleGfxTakeLineGauge). */
extern u8 shown_wait_gauge[MEMBERS];    /* $619E: by member */
extern u8 shown_morph_gauge[MEMBERS];   /* $61A2 */

void BattleGfxDrawFixedTexts(void);     /* all but the conditions */
void BattleGfxDrawEnemyNames(void);     /* from enemy_lines */
void BattleGfxDrawPartyNames(void);     /* from party_window_order */
void BattleGfxDrawConditions(void);
/* One line of the party window. (Texts 0x0A to 0x19 of BattleGfxDrawText in the record.) */
void BattleGfxDrawLineHp(u8 line);
void BattleGfxDrawLineMp(u8 line);
void BattleGfxDrawLineGauge(u8 line, bool morph);       /* the Morph gauge, or the waiting one */

/* Texts drawn straight into who calls' own map, 32 cells wide. */
enum { WINDOW_CELLS = 32 };
typedef enum {
    COMMANDS_LISTED,                    /* one below the other */
    COMMANDS_CROSS,                     /* up, left, right, down: the short command window */
    COMMANDS_CONTROLLED                 /* the attacks of a monster, one below the other */
} CommandsShape;
/* `map` is its upper left cell; rows 0 to 7, from column VER(2, 3) on. Barred ones are grey. */
void BattleGfxDrawCommandNames(CommandsShape shape, const MemberCommand commands[MENU_COMMANDS], Cell *map);
void BattleGfxDrawHandsHeading(Cell *map);      /* rows 0 and 1 (menus: list_row) */
void BattleGfxClearNameRows(Cell *at);  /* 18 blanks in each of eight rows, `at` being the first cell (the record's text
                                           0x22) */

/* ==== messages ====
 *
 * A message is letters and codes, ended by 0. It is drawn dot by dot into a picture of one line, which goes to
 * battle_letters. Who shows one sets message_text, has the map laid out and calls BattleGfxMessageRun.
 */
enum { MESSAGE_TILES = 64, MESSAGE_ROWS = 2, MESSAGE_COLUMNS = 32, DIALOGUE_LINES = 4 };
typedef struct MessageText {
    bool dialogue;                      /* $E9C3 bit 7: four lines that slide up; off: one line that rolls */
    bool at_once;                       /* $62AC: all letters together, else one after the other */
    u16 first_tile;                     /* $E9BF: where in battle_letters the line's 64 tiles go: 0 for the message
                                           line, LETTERS_FONT and 64 for each line for a dialogue */
    u8 line_next;                       /* $E9C1: which of the four lines comes next */
    u8 lines_full;                      /* $E9C2: up to 2; from then on a new line slides the others up */
    bool waited;                        /* $E9F5: the text had a wait of its own */
    bool waits;                         /* it is in one now, until A is pressed */
    u8 width;                           /* $7A: dots drawn so far in this line, at the end that of the text */
} MessageText;
extern MessageText message_text;
extern Cell message_map[MESSAGE_ROWS][MESSAGE_COLUMNS]; /* $E73F: BattleGfxClearMessageMap (windows) empties it */

/* Shows the text to its end. `text` must stay as it is until then; the names it mentions come from message_values. */
Flow BattleGfxMessageRun(const u8 *text);
void BattleGfxMessageClearPicture(void);
Flow BattleGfxMessageSendPicture(void); /* to message_text.first_tile */
Flow BattleGfxMessageMapNumbered(void); /* the map for a long text in the message line, sent */
Flow BattleGfxMessageMapSend(void);     /* message_map into rows 2 and 3 of layer 3, and the text's colours */

/* The names that are in none of the lists a text can reach: the kind of name BattleGfxCommandName was given. */
enum { SPECIAL_NAME_LETTERS = 13 };
void BattleGfxTextSummonName(u8 esper, u8 into[SPECIAL_NAME_LETTERS]);          /* what the esper does; ends with 0 */
void BattleGfxTextSwordtechName(u8 technique, u8 into[SPECIAL_NAME_LETTERS]);

/* ==== the page of a dialogue ==== */

Flow BattleGfxOpenDialogue(void);       /* closes the menus, if it is not open yet, and clears the page */
Flow BattleGfxClearDialogue(void);      /* letters and map anew, colours */
Flow BattleGfxEmptyDialogueMap(void);

/* ==== shared by the files of this part ==== */

extern u8 cursor_column;                /* $7ACE: the one of target_columns the cursor is in */
extern u8 cursor_place;                 /* $7ACF: and its place there */
extern u8 step_after_targets;           /* $7A83: the menu's step (btlgfx_menus.h) to go back to */

/* Each file's own state as at a battle's start. */
void target_round_start(void);          /* target_choose.c: the cursor that goes round; also for each new choice */
void target_hands_start(void);          /* target_cursors.c */
void window_text_start(void);
void message_text_start(void);          /* message_script.c */

u8 BattleGfxFigureAtCursor(void);       /* target_steps.c: whose number stands there, NOBODY for none */
void BattleGfxTargetUp(void);           /* target_steps.c */
void BattleGfxTargetDown(void);
void BattleGfxTargetLeft(void);         /* target_sideways.c */
void BattleGfxTargetRight(void);

typedef enum { WAY_UP, WAY_DOWN, WAY_LEFT, WAY_RIGHT } CursorWay;
u8 BattleGfxNearestEnemy(CursorWay way);        /* target_nearest.c: a place of the cursor's column, or NOBODY */
bool BattleGfxChooseNearest(CursorWay way);     /* target_steps.c: chooses that enemy; false when there is none */

/* target_search.c: the first figure that is in a column and can be chosen. */
typedef struct FoundTarget { u8 bit, place; } FoundTarget;      /* bit: the set of him alone */
bool BattleGfxFindInLeftEnemies(EnemyOrder order, FoundTarget *found);
bool BattleGfxFindInRightEnemies(EnemyOrder order, FoundTarget *found);
bool BattleGfxFindInLeftMembers(FoundTarget *found);
bool BattleGfxFindInRightMembers(FoundTarget *found);

void BattleGfxChooseColumn(u8 column);  /* target_choose.c: everybody in it, and nobody else */

/* target_sides.c: he becomes the only target. */
void BattleGfxChooseEnemy(FoundTarget found, u8 column);
void BattleGfxChooseMember(FoundTarget found, u8 column);
typedef void SidewaysMove(void);        /* one for each way the sides can stand */
SidewaysMove BattleGfxTargetRightFromParty, BattleGfxTargetRightFromPartySplit;
SidewaysMove BattleGfxTargetLeftFromParty, BattleGfxTargetLeftFromPartySplit;
SidewaysMove BattleGfxTargetRightFromEnemiesNone, BattleGfxTargetRightFromEnemies;
SidewaysMove BattleGfxTargetRightFromEnemiesPincer, BattleGfxTargetRightFromEnemiesSplit;

/* Where the next letter of a window's text goes. */
typedef struct TextPen {
    Cell *at;                           /* the upper of the two cells */
    u8 row_cells;                       /* from there to the lower one */
    u8 palette;
} TextPen;
void BattleGfxPutTile(TextPen *pen, u8 tile);           /* menu_text.c: a tile as it is, nothing over it */
void BattleGfxPutLetter(TextPen *pen, u8 letter);       /* a letter; in Japanese with its mark */
void BattleGfxTextBlanks(TextPen *pen, u8 count);
void BattleGfxTextLetters(TextPen *pen, const u8 *letters, u8 count);

void BattleGfxTextMonsterName(TextPen *pen, u8 line);   /* menu_text_names.c */
void BattleGfxTextCommandName(TextPen *pen, u8 command);
void BattleGfxTextAttackName(TextPen *pen, u8 attack);
void BattleGfxTextMonsterCountJp(TextPen *pen, u8 line);

typedef enum { SHOWS_NAME, SHOWS_HP, SHOWS_GAUGE, SHOWS_MP, SHOWS_MOST_MP, SHOWS_MORPH_GAUGE } MemberText;
void BattleGfxTextPartyLine(TextPen *pen, u8 line, MemberText what);    /* menu_text_party.c */

Flow BattleGfxMessagePutLetter(u16 letter);     /* message_letters.c: by its number in dialog_font */
void BattleGfxMessageRollUp(void);      /* message_letters.c: the picture up by one dot */
void BattleGfxMessageColours(void);     /* message_line.c: the text's three */

#endif
