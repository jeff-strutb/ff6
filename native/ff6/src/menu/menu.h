/*
 * menu.h: the menus and the ending. In front, what the rest of the game calls;
 * behind it, what the seven parts of the area share: how a menu runs, its
 * tasks and their pictures, texts, numbers and windows, the hand, lists, the
 * party as the menu has it, and what is in the picture.
 *
 * Who has what (each part's own header is menu/<part>.h):
 *
 *     menu_core        this header; opening, steps, tasks, texts, numbers, windows, hand, lists, portraits, figures,
 *                      sounds, the buttons (button_layout.c), saved games (saved_games.c, save_memory.c)
 *     menu_items       the bag, the skills, magic used in the menu, descriptions, built texts (MenuBuiltText)
 *     menu_gear        equipment, relics, status, the members' panels and names (MenuNameDraw), sword names
 *     menu_shops       shops, saving and loading (save_choice.c, save_screen.c), names, colosseum, command order
 *     menu_party       main menu, settings, parties, the party's list (party_list.c), the last battle's order
 *     ending_figures   the ending's steps, cast, credits and figures
 *     ending_scenes    its scenes, ground and flight; the screen's fades (screen_dark_flicker.c); THE END
 *
 * A frame of a menu: the step (menu_step) runs, all tasks run and give the sprites, the frame ends (MenuFrameEnd) and
 * the picture is shown; then the buttons are read. Everything is written where it is shown: scrolls, colours,
 * brightness and lines into `picture`, letters into the maps below, tiles into the sets below. What the record does to
 * send any of these on (MenuSend..., MenuAsk..., the channels that send tables) has no native form and no calls, but
 * for the few that load something and are declared (MenuSendPortraits, MenuAskMemberPortrait, MenuGroupAskPortrait).
 * Only where it draws something and sends it frames later, and that shows, does the step draw it later.
 */
#ifndef FF6_MENU_H
#define FF6_MENU_H

#include "input/pads.h"
#include "system/flow.h"
#include "system/game.h"
#include "video/picture.h"

/* ==== for the rest of the game ==== */

/* menu_request.which */
typedef enum MenuMode {
    MENU_MODE_MAIN,                     /* operand: MENU_MAY_ bits */
    MENU_MODE_NAME,                     /* operand: the character's record, 0 to 15 */
    MENU_MODE_LOAD,
    MENU_MODE_SHOP,                     /* operand: the shop; operand_second: the leader's pictures */
    MENU_MODE_PARTIES,        /* operand: how many, bit 7 all are out first; operand_second: a bit for each character */
    MENU_MODE_PORTRAIT,                 /* one character's portrait; nothing asks for it */
    MENU_MODE_SWORD_NAME,               /* operand: the technique */
    MENU_MODE_COLOSSEUM,
    MENU_MODE_LAST_BATTLE,
    MENU_MODE_9                         /* loaded like the parties' menu; nothing asks for it */
} MenuMode;
enum { MENU_MAY_X_ZONE = 0x01, MENU_MAY_WARP = 0x02, MENU_MAY_SAVE = 0x80 };    /* the last: a tent may be used too */

/* menu_request.answer of the main menu; for the others see field/event_screens.c */
enum {
    MENU_ANSWER_NONE = 0, MENU_ANSWER_TENT = 2, MENU_ANSWER_WARP = 3, MENU_ANSWER_X_ZONE = 4,
    MENU_ANSWER_TIME_UP = 5,            /* the event timer that may close the menu ran out */
    MENU_ANSWER_RENAME = 0xFE,         /* inside the menu: a character is to be named, then the main menu opens again */
    MENU_ANSWER_SWORD_NAME = 0xFF       /* the same for a sword technique */
};

Flow MenuDoorOpen(void);                /* the menu of menu_request, until it is left; the screen is off after it */
void MenuDoorButtonsSetup(void);        /* repeat times, and the button layout by the settings */
void MenuDoorButtonsRead(void);         /* `buttons` from the first pad, without repeats: field and world */
void MenuDoorButtonsMember(u8 member);  /* `buttons` from the pad of who steers party member 0 to 3, with repeats:
                                           battle */
Buttons MenuPadsWork(Buttons button);   /* what a button of the pad does, by the player's own layout if he has one */
void MenuDoorPlayTime(void);            /* once a frame: the clock of `game` goes on; it stops at 99:59 */
const Game *saved_game(u8 place);       /* 1 to 3, to look at; NULL when there is no good one */
void menu_clock_from_save(u8 place);    /* the clock as it was saved */
void MenuDoorReload(void);       /* the game last saved or loaded comes back; menu_request.answer 0, or 0xFF for none */
void game_without_shoes(Game *of);      /* takes out of an older saved game what is no more */
void saved_games_read_again(void);      /* a quick save has them as they were when it was made */
void menu_game_came_back(void);  /* after a quick save took the place of `game`: buttons, stereo or mono, cursors */
void MenuDoorEquipMember(void);     /* the character menu_request.operand, if in the party, puts on the best there is */

/* The order of fighters chosen for the last battle: characters, NOTHING behind the last. The battle takes from it as
   places become free. menu_party's. */
enum { LAST_BATTLE_FIGHTERS = 12 };
extern u8 last_battle_order[LAST_BATTLE_FIGHTERS];      /* $0205, over the answer in the original */

/* ==== how a menu runs ==== */

/* The steps. menu_step is the one that runs each frame until it names another. After a fade comes menu_step_next. A
   step that is reached in one version only has that said. */
typedef enum MenuStep {
    STEP_FADE_OUT, STEP_FADE_IN, STEP_FADE_WAIT,
    STEP_MAIN_AGAIN, STEP_MAIN_OPEN, STEP_MAIN, STEP_MEMBER_CHOOSE,
    STEP_ITEM_OPEN, STEP_ITEM,
    STEP_SKILLS_OPEN, STEP_SKILLS,
    STEP_STATUS_OPEN, STEP_STATUS,
    STEP_CONFIG_OPEN, STEP_SETTINGS,
    STEP_ORDER_FIRST, STEP_ORDER_SECOND, STEP_ORDER_SWAP, STEP_ORDER_ROW,
    STEP_SAVE_OPEN, STEP_SAVE_CHOOSE, STEP_SAVE_ASK_OPEN, STEP_SAVE_ASK,
    STEP_BAG_OPTIONS, STEP_RARE_LIST, STEP_BAG_SECOND,
    STEP_MAGIC_LIST, STEP_LORE_LIST, STEP_DANCE_LIST, STEP_RAGE_LIST, STEP_ESPER_LIST,
    STEP_SAVE_ASK_AGAIN,                /* 0x1F, the same routine as STEP_SAVE_ASK */
    STEP_LOAD_OPEN, STEP_LOAD_CHOOSE, STEP_LOAD_ASK_OPEN, STEP_LOAD_ASK,
    STEP_SHOP_OPEN, STEP_SHOP_CHOICE, STEP_SHOP_BUY_LIST, STEP_SHOP_BUY_AMOUNT, STEP_SHOP_BOUGHT,
    STEP_SHOP_SELL_CHOOSE, STEP_SHOP_SELL_NUMBER, STEP_SHOP_SOLD,
    STEP_GROUPS_OPEN, STEP_GROUPS_FIRST, STEP_GROUPS_SECOND, STEP_GROUPS_PORTRAIT,
    STEP_BLITZ_LIST = 0x33, STEP_ESPER_REFUSED,     /* 0x30 to 0x32 are never reached */
    STEP_EQUIP_OPEN, STEP_EQUIP_OPTIONS,
    STEP_MEMBERS_ALL, STEP_PARTY_GEAR_OPEN, STEP_PARTY_GEAR,
    STEP_MAGIC_ON_MEMBER, STEP_SPELL_ON_ONE, STEP_MAGIC_BACK, STEP_SPELL_ON_ALL,
    STEP_SWORDTECH_LIST,
    STEP_SWORD_NAME_OPEN, STEP_SWORD_NAME_PLACE, STEP_SWORD_NAME_LETTER,        /* in Japanese */
    STEP_LOOK_OPEN, STEP_LOOK,
    STEP_ARRANGE_OPEN = 0x47, STEP_ARRANGE_MEMBER,  /* 0x44 to 0x46 are never reached */
    STEP_PADS_OPEN, STEP_BUTTONS, STEP_PADS_OPEN_OWN,           /* STEP_BUTTONS: in Japanese */
    STEP_PADS,
    STEP_ESPER_PAGE,
    STEP_SWORD_NAME_SCROLL_DOWN, STEP_SWORD_NAME_SCROLL_UP,     /* in Japanese */
    STEP_CONFIG_SCROLL_DOWN, STEP_CONFIG_SCROLL_UP,
    STEP_SAVED_FADE_IN, STEP_SAVED_FADE_OUT, STEP_SAVED_FADE_WAIT,
    STEP_EQUIP_SLOT, STEP_REMOVE_SLOT, STEP_EQUIP_ITEM,
    STEP_RELIC_OPEN, STEP_RELIC_CHOICES, STEP_RELIC_SLOT, STEP_RELIC_ITEM, STEP_RELIC_REMOVE_SLOT,
    STEP_NAME_OPEN,
    STEP_ITEM_DETAILS,
    STEP_NAME, STEP_NAME_PAGE_DOWN, STEP_NAME_PAGE_UP,          /* the pages: in Japanese */
    STEP_ARRANGE_FIRST, STEP_ARRANGE_SECOND,
    STEP_ITEM_USERS, STEP_SLIDE_ACROSS,
    STEP_GROUPS_FADE_IN, STEP_GROUPS_FADE_OUT, STEP_GROUPS_FADE_WAIT, STEP_GROUPS_MESSAGE,
    STEP_COMMAND_CHOICE,
    STEP_BACK_ONLY,
    STEP_RELIC_NOTICE,
    STEP_EQUIP_BEST_OPEN, STEP_EQUIP_EMPTY_OPEN,
    STEP_ITEM_USE_OPEN, STEP_ITEM_USE,
    STEP_BET_OPEN, STEP_BET,
    STEP_LAST_ORDER_OPEN, STEP_LAST_ORDER,
    STEP_FIGHTER_OPEN, STEP_FIGHTER,
    STEP_ITEM_REOPEN,
    STEP_RELIC_SLOTS_OPEN = 0x79, STEP_RELIC_REMOVE_OPEN,
    STEP_LAST_ORDER_REOPEN,             /* not the original's: with the order made so far (menu_language.c) */
    STEP_GROUPS_REOPEN = 0x7D, STEP_EQUIP_SLOTS_OPEN, STEP_REMOVE_SLOTS_OPEN,
    STEP_COUNT,
    STEP_LEAVE = 0xFF                   /* the menu is over */
} MenuStep;

extern MenuStep menu_step;              /* $26 */
extern MenuStep menu_step_next;         /* $27: after the fade that menu_step is, or begins */

/* A step is `void MenuStepX(void)`. One that waits in its middle is `Flow MenuStepX(void)`; menu_run.c's table calls
   either. Inside such a step the record's MenuWaitVblank is `return flow_wait()`: a frame that shows what is drawn so
   far, with no tasks run unless the step runs them itself (MenuTasksRun) and no buttons read. These wait:

       menu_items    MenuStepBagOptions, MenuStepMagicBack, MenuStepItemUsers, MenuStepEsperList, MenuStepSwdTechList,
                     MenuStepEsperPage, MenuStepEsperRefused
       menu_gear     MenuStepEquipSlot, MenuStepRelicSlot, the steps that call MenuStatusRedraw
       menu_shops    MenuStepBetOpen, ShopStepSellChoose, the steps that call ShopBackToChoice
       menu_party    MenuStepOrderSwap

   A header that declares a step says by its type which kind it is; the table is made from the headers. */

extern u16 menu_wait_frames;           /* $20: counts down each frame; the menu reads no new button while it is not 0 */
extern u8 menu_blank_count;             /* $23: goes round, one more each frame, for what blinks */

/* A frame has to be shown before the tasks of the screen just opened run. MenuScreenOn (ending_scenes, declared in
   ending_scenes.h) sets it, with the brightness at 1; it is the last thing an opening step does. The loop clears it. */
extern bool menu_show_first;

/* What a screen lets the shared routines do: $45, bit by bit. */
typedef struct MenuShows {
    bool one_column;                    /* bit 1: all portraits stand where the back row does */
    bool hand;                          /* bit 2: the hand is drawn */
    bool no_description;                /* bit 4: the description of the item under the hand is held back */
    bool description_goes_on;           /* bit 5: moving the hand does not begin it anew */
    bool members_for_use;           /* bit 6: the members are there to use something on: the hand's place is not kept */
} MenuShows;
extern MenuShows menu_shows;            /* begins with the hand alone */

/* Which hands and marks are there: $46. Their tasks end when their bit goes. */
enum {
    HAND_CHOSEN = 0x01,                 /* the blinking hand on a first choice */
    HAND_MAIN = 0x02, HAND_SECOND = 0x04, HAND_ANY = 0x06,      /* the hand goes while either is set */
    HAND_ALL_MEMBERS = 0x08,
    HAND_MEMBER_MOVES = 0x10,           /* the hand beside the members goes by the buttons */
    LIST_SLIDES = 0x20,                 /* MenuListSlide (menu_items) is called each frame */
    ARROW_UP = 0x40, ARROW_DOWN = 0x80, ARROWS = 0xC0           /* the mark beside a list, and where it can still go */
};
extern u8 menu_hands_shown;

/* What one screen leaves for the next. */
extern u8 menu_chosen_number;       /* $28: what was chosen first: a member's place, a place in a list, a shop's line */
extern u8 menu_main_choice;             /* $25: the line of the main menu chosen */
extern u8 menu_row_kept;             /* $5F: the hand's row while it is elsewhere: the slot being filled, the setting */
extern u8 menu_member_row_kept;         /* $5E: its row among the members */
extern u8 menu_number_kept;             /* $64: the member or command slot being changed, or how many are in the bag */
extern u8 menu_saved_place;             /* $66: which saved game is meant, 1 to 3; 0 a new game */
extern MenuStep menu_step_after_status; /* $4C: where the status screen goes back to when it was not the main menu's */
extern MenuStep menu_step_saved;        /* $9E: after a save */
extern MenuStep menu_step_save_left;    /* $9F: after saving is given up */
extern u8 menu_next_operand;    /* $0206: what the menu that opens next works on: a character's record or a technique */
/* The other places the record shares between screens ($22, $5D, $9B to $9F, $B0, the lists from $9D89 on, the text at
   $9E89) hold something else for each: every part has variables of its own for them. */

/* ==== the party ==== */

enum { MENU_MEMBERS = 4 };
typedef struct MenuMember {
    Character *character;               /* NULL: nobody in this place */
    u8 number;                          /* his record's number; NOTHING */
    bool back_row;
    u8 slot;                            /* his place when the menu was opened: whose portrait tiles he has */
} MenuMember;
extern MenuMember menu_party[MENU_MEMBERS];     /* $69, $6D, $75. MenuListParty fills it (menu_party) */
extern Character *menu_member;          /* $67: the character the screen shows */

/* ==== the hand ==== */

/* What there is to choose from. */
typedef struct HandLayout {
    bool stops_across, stops_down;      /* the hand does not go round at the edges */
    u8 column, row;                     /* where it begins */
    u8 columns, rows;
} HandLayout;
_Static_assert(sizeof(HandLayout) == 6, "HandLayout");
/* Where on the screen it stands for each. */
typedef struct HandPlace { u8 x, y; } HandPlace;
_Static_assert(sizeof(HandPlace) == 2, "HandPlace");
/* A choice as it is kept for the next time. */
typedef struct HandChoice { u8 column, row; } HandChoice;

typedef struct Hand {
    bool stops_across, stops_down;      /* $59 */
    u8 column, row;                     /* $4D, $4E: on the screen */
    u8 columns, rows;                   /* $53, $54 */
    u8 list_column, list_row;           /* $4F, $50: in the whole of a list that scrolls */
    u8 number;                          /* $4B: the choice as one number */
    u8 x, y;                            /* $55, $57 */
} Hand;
extern Hand menu_hand;

/* Where the hand stood, for the setting that remembers it: $022B on. MenuForgetCursors empties it. */
typedef struct HandsKept {
    HandChoice main;                    /* $022B: the main menu's lines */
    HandChoice members;                 /* $022D */
    HandChoice bag;                     /* $022F */
    u8 bag_first_row;                   /* $0231 */
    HandChoice rare;                    /* $0232: the list of rare items */
    HandChoice bag_option;              /* $0234 */
    HandChoice skills[MENU_MEMBERS];    /* $0236: each member's kind of skill */
    HandChoice list[MENU_MEMBERS];      /* $023E: and place in his list of spells */
    u8 list_first_row[MENU_MEMBERS];    /* $0246 */
} HandsKept;
extern HandsKept hands_kept;

/* Beside each member, for something used on all: $85. menu_gear's member_hands.c gives it; x 0: nobody there. */
extern HandPlace menu_all_hands[MENU_MEMBERS];

void MenuHandLayout(const HandLayout *layout);          /* stands for MenuHandLayoutHere as well */
void MenuHandMove(void);                             /* by the direction pressed, with its sound; then place it again */
/* Work out number, x and y of menu_hand. A column or row past the last counts as the last for the place. */
void MenuHandPlaceAcrossFirst(const HandPlace *places); /* numbered along the rows; MenuHandPlaceAcrossAgain too */
void MenuHandPlaceDownFirst(const HandPlace *places);   /* numbered down the columns */
void MenuHandPlaceInList(const HandPlace *places);      /* placed by the screen's row, numbered in the whole list */
void MenuHandFirstMember(void);                         /* down to the first member who is there */
void MenuHandRecallMember(void);                        /* back to hands_kept, for the member menu_chosen_number */
void MenuHandRecallMemberList(void);
void MenuHandRecallShared(void);                        /* the bag's */
void MenuHandSwapMembers(void);                         /* two members change places: their kept hands too */

/* ==== lists ==== */

typedef enum MenuListKind { LIST_ITEMS, LIST_MAGIC, LIST_LORES, LIST_RAGES, LIST_ESPERS, LIST_GEAR } MenuListKind;
typedef struct MenuList {
    MenuListKind kind;                  /* $2A: who draws its rows */
    u8 first_row, last_first_row;       /* $4A, $5C: shown at the top, and the furthest that can be */
    u8 page_rows, columns;              /* $5A, $5B */
    u8 map_row;                 /* $49: which line of the map the first row is on, two map rows a line; it goes round */
} MenuList;
extern MenuList menu_list;
extern s16 menu_list_moved;           /* $41: how far the list slides in this frame, for the hand left on a row of it */

/* A list's row, drawn at the next line of the map that comes free: `entry` is its first entry's number in the list,
   `row` the map row, 0 to 31. menu_items has `void X(u16 entry, u8 row)` for the kinds up to LIST_ESPERS, menu_gear for
   LIST_GEAR. */
typedef struct MenuListRow { u16 entry; u8 row; } MenuListRow;
MenuListRow MenuListFirstRow(void);     /* of the first row shown */
void MenuListScrollOn(void);            /* one row on: draws the new one and starts the slide */
void MenuListScrollBack(void);
bool MenuListTurnPage(void);       /* by L and R; true if the hand or the page moved, and then the list is drawn anew */

/* ==== the menus' sounds ==== */

void MenuSoundHand(void);               /* the hand moves; once a frame */
void MenuSoundHandAlways(void);
void MenuSoundChosen(void);
void MenuSoundWrong(void);
void MenuSoundEquip(void);              /* bought and sold */
void MenuSound24(void);                 /* a shop's step alone has it */
void MenuEffect(u8 effect);             /* a sound effect, in the middle */
void MenuEffectBF(void);                /* the shop's */
void MenuEffectC5(void);                /* something used on the party */

/* ==== tasks ==== */

/* 64 small routines, each run once a frame, in the order of their places, which is also the order in front. A task's
   routine draws it (MenuTaskDraw) and returns true to go on, false to end. */
typedef struct MenuTask MenuTask;
typedef bool MenuTaskRoutine(MenuTask *task);

/* The pictures of the menus' sprites, a set for each part, made by tools/convert/menu_core.py. */
typedef struct MenuPiece {
    u16 tile;                           /* among the sprites' tiles */
    u8 x, y;                            /* from the task's place; the sum goes round at 256 */
    u8 palette, priority;
    bool large, hflip, vflip;           /* large: 16 dots square, else 8 */
} MenuPiece;
_Static_assert(sizeof(MenuPiece) == 10, "MenuPiece");
typedef struct MenuPicture { u16 first, count; } MenuPicture;                   /* its pieces */
_Static_assert(sizeof(MenuPicture) == 4, "MenuPicture");
typedef struct MenuFrame { u16 picture; u8 frames; } MenuFrame;                 /* FRAMES_HOLD and FRAMES_AGAIN too */
_Static_assert(sizeof(MenuFrame) == 4, "MenuFrame");
enum { FRAMES_HOLD = 0xFE, FRAMES_AGAIN = 0xFF };       /* this picture stays; the list begins anew */
typedef struct MenuPictures {
    const u16 *lists;                   /* by a list's number: its first frame */
    const MenuFrame *frames;
    const MenuPicture *pictures;
    const MenuPiece *pieces;
} MenuPictures;
void menu_pictures_bind(MenuPictures *pictures, const char *name, u32 lists);   /* for data/<part>_tables.c */

struct MenuTask {
    MenuTaskRoutine *run;               /* NULL: the place is free */
    u8 state;
    s32 across, down;                   /* 1/256 dots; use the helpers below for whole dots */
    s16 speed_across, speed_down;       /* 1/256 dots a frame; the task's routine adds them */
    u16 counter;
    bool ends;                          /* somebody asks it to go: portraits, signs of ailments */
    u8 who;                             /* a character's number, a line, a leg: whose picture or which of several */
    bool with_layer;                    /* it goes along with layer 1 across */
    bool turned;                        /* its sprites are mirrored, each in its place */
    bool own_palette;
    u8 palette;                         /* in place of the pictures' */

    const MenuPictures *pictures;
    u16 list;                           /* its list of frames; may be changed while the frame number stays */
    u8 frame, frames_left;              /* which of the list, and for how long; both may be set by the task */

    MenuTask *started_by;               /* the task that ran when it was started; NULL for a step */

    u16 *fade_colours;                  /* of a fade, which goes by own.fade: pointers are in no union (system/state.h) */
    const u16 *fade_goal;

    /* what only some kinds have */
    union {
        struct { u8 every, pause; } fade;           /* one step each `every` frames */
        struct { u16 step; u8 begin; } bar;         /* the mark beside a list: begin + row * step / 256 */
        struct { s16 step; } slide;                 /* whole dots a frame */
        struct { s16 middle_across, middle_down; u8 angle; } sway;      /* about a middle, in whole dots */
        struct { u8 level; } light;                 /* the screen's fades */
        struct { u16 rest_list; } figure;           /* the list it stands in after its act */
        s32 values[4];                           /* for a kind that has none of these: its part names them by an enum */
    } own;
};

/* Whole dots. Below 0 and past 255 they go round when drawn, as the original's sprites do. */
static inline s16 menu_task_x(const MenuTask *task) { return (s16)(task->across >> 8); }
static inline s16 menu_task_y(const MenuTask *task) { return (s16)(task->down >> 8); }
/* The part of a dot stays as it is. */
static inline void menu_task_place_x(MenuTask *task, s32 x) { task->across = x * 256 + (task->across & 0xFF); }
static inline void menu_task_place_y(MenuTask *task, s32 y) { task->down = y * 256 + (task->down & 0xFF); }
static inline void menu_task_place(MenuTask *task, s32 x, s32 y)
{
    menu_task_place_x(task, x);
    menu_task_place_y(task, y);
}
static inline void menu_task_move(MenuTask *task)
{
    task->across += task->speed_across;
    task->down += task->speed_down;
}

/* The first free place from a group's own on, 8 to each group (0, 8, 16, 24), and past them into the next group's when
   these are taken: a lower place is in front. A task
   started by a task in a group behind its own runs in the same frame. What the last task in the place left stays, but
   for state, with_layer, turned, ends, who, own palette and started_by: set all that the kind uses. */
enum { TASKS_FRONT, TASKS_HANDS, TASKS_FIGURES, TASKS_BEHIND };
MenuTask *MenuTaskStart(u8 group, MenuTaskRoutine *run);
void MenuTasksClear(void);              /* no tasks, no sprites; all of every place empty */
void MenuTasksRun(void);                /* and the frame's sprites from them */
void MenuPicturesBegin(MenuTask *task); /* the first frame of its list */
void MenuPicturesStep(MenuTask *task);  /* a frame on */
void MenuTaskDraw(MenuTask *task);      /* a frame on, and its sprites into the picture */

/* Tasks that several parts start. */
void MenuHandTaskStart(void);           /* the hand at menu_hand's place */
void MenuAllHandsStart(void);           /* one beside each member of menu_all_hands */
MenuTaskRoutine MenuChosenHandTask, MenuAllHandsTask, MenuPortraitTask;
/* menu_gear's status_sprites.c or menu_party's: MenuFigureGroupTask, MenuFigureUpperTask; menu_items': the
   description's */
MenuTask *MenuListArrowStart(void);     /* the mark beside a list; give own.bar */
MenuTask *MenuListArrowStartMiddle(void);       /* for a list in the left half */

/* Colours by sixteens: at once, or by a task a step towards the goal each `every` frames, 31 steps. */
void MenuPaletteCopy(u16 *colours, const u16 *from);
void MenuPaletteFadeStart(u16 *colours, const u16 *goal, u8 every);

/* ==== texts, numbers, windows ==== */

/* A finger on a value beside the hand's place (menu_touch.c). */
typedef struct MenuTouched {
    bool there;
    bool begins, ends;                  /* the finger has just come to it; it is lifted */
    s16 column;
    s16 below;                          /* lines below the hand's own */
} MenuTouched;

/* A place in a layer's map: column and row, 0 to 63. The record's addresses from $7E3849 on are these: a layer has
   $2000 of them, layer 1 first, in four screens of $800 (left, right, left below, right below), a row $40. */
typedef struct MenuPlace { u8 layer, x, y; } MenuPlace;         /* LAYER_1 to LAYER_3 */
#define MENU_PLACE(layer_, x_, y_) ((MenuPlace){ (layer_), (x_), (y_) })

/* The colour of letters: the palette of their cells. The numbers mean other colours on layer 3 than on layer 1. */
enum {
    LETTERS_WHITE = 0,
    LETTERS_1_BLUE = 1, LETTERS_1_GREY = 2,                             /* layer 1 */
    LETTERS_3_GREY = 1, LETTERS_3_YELLOW = 2, LETTERS_3_BLUE = 3        /* layer 3 */
};

/* A part's texts, each with its place, made by tools/convert/menu_core.py. A letter is its tile's number; 0 ends the
   text. */
typedef struct PlacedText {
    u32 first;                          /* its first letter in the set's letters */
    u8 layer, x, y;
    bool tall;                       /* in Japanese: two tiles a letter, the upper its mark; letter 1 a new line */
} PlacedText;
_Static_assert(sizeof(PlacedText) == 8, "PlacedText");
typedef struct MenuTexts { const PlacedText *texts; const u8 *letters; } MenuTexts;
void menu_texts_bind(MenuTexts *texts, const char *name, u32 count);            /* for data/<part>_tables.c */

/* A text of a set at its own place. For MenuTextHere, and MenuFrameTilesOrText where it has a text. */
void MenuTextHere(const MenuTexts *set, unsigned n, u8 colour);
/* `count` of them, one after the other in the set. For MenuTextList and MenuTextListTall. */
void MenuTextList(const MenuTexts *set, unsigned first, unsigned count, u8 colour);
/* Letters up to a 0, from anywhere, one tile each. */
void MenuText(MenuPlace place, const u8 *letters, u8 colour);
void MenuTextTall(MenuPlace place, const u8 *letters, u8 colour);       /* two tiles each: `place` is the upper one's */
/* What is built from a name in the cartridge or the game goes by MenuBuiltText(place, letters, colour), which
   menu_items declares: plain in English, tall in Japanese. */

enum { LETTER_EMPTY = 0xFF };
#define LETTER_ZERO VER(0xB4, 0x53)

/* A number's last `digits` digits. Leading zeros are left empty, but not the last digit; `zeros` keeps them. The record
   makes a byte into 3 digits, a word into 5, a long one into 8 and writes the last so many of these. */
void MenuNumber(MenuPlace place, u32 value, u8 digits, u8 colour);
void MenuNumberZeros(MenuPlace place, u32 value, u8 digits, u8 colour);
/* The same as letters, for a text that is being built. */
void MenuNumberLetters(u8 *letters, u32 value, u8 digits, bool zeros);

/* A window of layer 2: the place of its upper left corner, and what is inside its frame. */
typedef struct MenuBox { u8 x, y, width, height; } MenuBox;
_Static_assert(sizeof(MenuBox) == 4, "MenuBox");
/* Whose design a window has: the player's, or a saved game's on the screens that show them. */
typedef enum MenuFrameLook { FRAME_OWN, FRAME_SAVED_1, FRAME_SAVED_2, FRAME_SAVED_3 } MenuFrameLook;
void MenuFrameTiles(MenuFrameLook look);        /* for the windows drawn from now on */
void MenuWindow(const MenuBox *box);            /* MenuWindowHere too */

/* Emptying a layer's map: which of its four screens. Cells of tile 0. */
enum { SCREEN_FIRST, SCREEN_RIGHT, SCREEN_BELOW, SCREEN_BELOW_RIGHT };
void MenuClearMap(u8 layer, u8 screen);      /* MenuClearLayer1, MenuClearLayer1Second, ...Third, ...Fourth and so on */

/* Letters of their own width, drawn dot by dot into tiles of layer 3, a shadow behind them. The pen makes columns of
   two tiles, upper and lower, one after the other from `first` on. */
typedef struct LetterPen {
    TileSet *tiles;                     /* menu_letters_3, but in the ending's cast */
    u16 first;
    u16 across;                         /* dots */
    u8 width;                           /* in Japanese: of every letter */
} LetterPen;
extern LetterPen menu_pen;
void MenuLettersBegin(TileSet *tiles, u16 first);        /* the pen to a new line's begin; the width is 12 */
/* A letter by its number in dialog_font (the record's battle_letters begin at 0x20 there; its Japanese extra sets at
   0x200, 0x300 and 0x400), and the pen on. True when the pen has passed 255 dots. */
bool MenuLetterJoin(u16 letter);
void MenuLettersClear(TileSet *tiles, u16 first, u16 count);     /* MenuLetterStripClear, MenuSmallTextWipe */
/* `count` cells of layer 3's map showing every second tile from `first` on: one of a line's two rows. */
void MenuTileRow(u8 x, u8 y, u8 count, u16 first, u8 palette);
/* Where a set of letters begins in dialog_font: the record's battle_letters, the Japanese version's further ones. */
enum { LETTER_SET_1 = 0x020, LETTER_SET_2 = 0x200, LETTER_SET_3 = 0x300, LETTER_SET_4 = 0x400 };
enum { DESCRIPTION_LINE_TILES = 56 };           /* a line of 28 columns; the second begins that far behind the first */

/* ==== from line to line ==== */

/* A line table: so many lines with a value, and so on; 0 lines end it. */
typedef struct LineRun { u8 lines; s16 value; } LineRun;
_Static_assert(sizeof(LineRun) == 4, "LineRun");
void menu_lines(nshvc_line_field field, const LineRun *runs);   /* the last value goes on to the screen's end */
/* Where the record clears its bits of the channels: 0xC0 both scrolls of layer 1, 0x20 layer 3's scroll down, or what
   else the screen gave that channel. The screen that ends an effect calls picture_lines_off for the fields it is
   about. Layer 3's scroll down, layer 1's (all members' gear, the parties) and window 2's edges (settings, pads) share
   one channel there: whoever sets one of them line by line turns the other two off. */
/* A scroll down that has lines, brought round at 32 rows: for a list, whose rows go round there though the map has 64.
   */
void menu_lines_go_round(nshvc_line_field field);

/* ==== what is in the picture ====
 *
 * In the menus, mode 1 with layer 3 in front (MenuScreenRegisters):
 *
 *     layer 1    menu_maps[LAYER_1]    menu_letters_1    16 colours
 *         8 plain tiles, then the letters; in the colosseum the monster in their place (menu_shops)
 *     layer 2    menu_maps[LAYER_2]    menu_windows      16 colours
 *         the windows' tiles; the colosseum's arena (menu_shops)
 *     layer 3    menu_maps[LAYER_3]    menu_letters_3    4 colours
 *         the letters; from LETTERS_3_STRIP on letters of their own width (menu_items, menu_gear)
 *     sprites                          menu_sprites      16 colours
 *         the places below
 *
 * A layer's map is 64 by 64 here. The original changes its shape by screen: 64 by 32, and then what is scrolled down
 * goes round at 32 rows (menu_lines_go_round); or 32 by 64 (BG1SC or BG3SC with 2 at its end: settings, all members'
 * gear, the last battle's order, layer 3 in the equipment screen), and then what the record writes to the second screen
 * shows below the first: it goes to rows 32 to 63 here, and clearing that screen is SCREEN_BELOW.
 *
 * The ending's flat scenes use the same three maps and sprites with tiles of their own (ending_figures, ending_scenes),
 * as EndingPlainSceneRegisters is told.
 */
extern TileMap menu_maps[3];            /* 64 by 64, by layer */
extern TileSet menu_letters_1;          /* 256 */
extern TileSet menu_windows;            /* WINDOWS_TILES */
extern TileSet menu_letters_3;          /* 1024 */
extern TileSet menu_sprites;            /* 512 */

/* places in menu_windows: the record's tile numbers */
enum {
    WINDOWS_ARENA = 0x080, WINDOWS_ARENA_MORE = 0x100,
    WINDOWS_OWN = 0x180, WINDOWS_SAVED_1 = 0x1A0, WINDOWS_SAVED_2 = 0x1C0, WINDOWS_SAVED_3 = 0x1E0, /* 28 tiles each */
    WINDOWS_ARENA_BESIDE = 0x200,       /* the arena past its picture: 176 tiles beside, 384 above (arena_sides.h) */
    WINDOWS_TILES = 0x430
};
/* places in menu_letters_3 */
enum {
    LETTERS_3_STRIP = 0x100,            /* a description: two lines */
    LETTERS_3_SMALL = 0x180,            /* the signs of the elements (owned_word), or the sword techniques' names */
    LETTERS_3_SWORD = 0x200, LETTERS_3_SWORD_MORE = 0x280  /* in Japanese: the technique being named (menu_gear) */
};
/* places in menu_sprites */
enum {
    SPRITES_MARKS = 0x000,              /* hands, arrows, signs */
    SPRITES_PORTRAITS = 0x060, SPRITES_PORTRAIT_STEP = 0x20,    /* 25 tiles for each member's slot */
    SPRITES_FIGURES = 0x100           /* the characters as they are on the map; in a shop another arrangement of them */
};
/* the colours in picture.colours */
enum {
    COLOURS_WINDOWS = 0x40,      /* palettes 4 to 7: saved games 3, 2, 1 and the player's own, 7 colours from entry 1 */
    COLOURS_PORTRAITS = 0x80,        /* a palette for each slot from here; COLOURS_SECOND in a mode with no portraits */
    COLOURS_SECOND = 0x90,
    COLOURS_FIGURES = 0xA0,
    COLOURS_HAND = 0xEC, COLOURS_LAST = 0xFC
};

#endif
