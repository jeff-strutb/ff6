/*
 * menu_touch.c: the menus on a touch screen. Whatever is on the screen is touched itself, and one touch does it. For
 * the steps a finger does what the hand and the buttons do, so that each of them stays as it is: it leads the hand to
 * the place it is on, and as it is lifted there A is pressed for it. One that ends beside all places chooses nothing.
 *
 *   held down               the hand goes along and shows what is there, as a sword's power beside the one worn
 *   a list that scrolls     goes along with the finger, or with the mark beside it
 *   two that change places  one is taken hold of and let go on the other; in the bag it is held for a moment first
 *   a swipe sideways        L and R: the next member, or the next page
 *   the settings            a value is touched itself, and the bars follow the finger
 *
 * What is to be seen but belongs to another step, as the words above the bag's list, is touched all the same: the
 * buttons that lead there are pressed, and the touch is kept until its step has come.
 */
#include <stdlib.h>

#include "input/touch.h"
#include "input/typing.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* ---- what each step has for a finger ---- */

typedef struct StepTouch {
    bool here;                          /* a step that waits for the player; the others only lead to one */
    bool looks_first;                   /* the first touch leads the hand to a place, the second does what A does */
    bool goes_sideways;                 /* a swipe is left or right, for what slides in from there, not L or R */
    bool has_pages;                     /* one below the other: a swipe up or down turns them */
    u8 above, high;                     /* a place's part of the picture: from so far above the hand, so many lines;
                                           high 0: half the way to the next places */
    s16 right;                          /* the column at which the places end; 0: at the windows' edge */
    s16 values;                         /* the column from which on a row has its values; 0: it has none */
    Buttons anywhere;                   /* what a touch on the picture is, where there is no hand to lead */
    MenuStep then;                      /* two change places here: the step in which the second one is chosen */
    MenuStep goes_on;                   /* the step in which the same touch counts once more */
    s16 goes_on_from;                   /* and the column from which on it does */
    u64 spots;                          /* a bit for each TouchSpot */
} StepTouch;

enum {
    BACK = 1 << SPOT_BACK, DONE = 1 << SPOT_DONE, ERASE = 1 << SPOT_ERASE,
    NEXT = 1 << SPOT_NEXT, ALL = 1 << SPOT_ALL, ONE = 1 << SPOT_ONE, COSTS = 1 << SPOT_COSTS,
    AMOUNT = BACK | DONE | 1 << SPOT_LESS | 1 << SPOT_MORE | 1 << SPOT_LESS_TEN | 1 << SPOT_MORE_TEN
};
enum { MEMBERS_END = 176, SKILLS_END = 80, ORDER_END = 128 };           /* columns */
enum { SETTINGS_VALUES = 104, PADS_VALUES = 88, BUTTONS_VALUES = 8, COMMANDS_FROM = 88 };

static const StepTouch step_touches[STEP_COUNT] = {
    [STEP_MAIN] = { .here = true, .goes_sideways = true, .spots = BACK },
    [STEP_MEMBER_CHOOSE] = { .here = true, .right = MEMBERS_END, .spots = BACK },
    [STEP_MEMBERS_ALL] = { .here = true, .right = MEMBERS_END, .anywhere = BUTTON_A, .spots = BACK },
    [STEP_ORDER_FIRST] = { .here = true, .goes_sideways = true, .right = MEMBERS_END, .then = STEP_ORDER_SECOND,
                           .spots = BACK },
    [STEP_ORDER_SECOND] = { .here = true, .right = MEMBERS_END, .spots = BACK },
    [STEP_BACK_ONLY] = { .here = true, .spots = BACK },
    [STEP_PARTY_GEAR] = { .here = true, .spots = BACK },

    [STEP_BAG_OPTIONS] = { .here = true, .spots = BACK },
    [STEP_ITEM] = { .here = true, .then = STEP_BAG_SECOND, .goes_on = STEP_BAG_SECOND, .spots = BACK },
    [STEP_BAG_SECOND] = { .here = true, .spots = BACK },
    [STEP_RARE_LIST] = { .here = true, .spots = BACK },
    [STEP_ITEM_USERS] = { .here = true, .goes_sideways = true, .anywhere = BUTTON_A, .spots = BACK },
    [STEP_ITEM_DETAILS] = { .here = true, .goes_sideways = true, .anywhere = BUTTON_B, .spots = BACK },
    [STEP_ITEM_USE] = { .here = true, .right = MEMBERS_END, .spots = BACK },

    [STEP_SKILLS] = { .here = true, .right = SKILLS_END, .spots = BACK },
    [STEP_MAGIC_LIST] = { .here = true, .spots = BACK | COSTS },
    [STEP_LORE_LIST] = { .here = true, .spots = BACK },
    [STEP_DANCE_LIST] = { .here = true, .spots = BACK },
    [STEP_RAGE_LIST] = { .here = true, .spots = BACK },
    [STEP_ESPER_LIST] = { .here = true, .spots = BACK },
    [STEP_ESPER_PAGE] = { .here = true, .spots = BACK },
    [STEP_BLITZ_LIST] = { .here = true, .spots = BACK },
    [STEP_SWORDTECH_LIST] = { .here = true, .spots = BACK },
    [STEP_SPELL_ON_ONE] = { .here = true, .right = MEMBERS_END, .spots = BACK },
    [STEP_SPELL_ON_ALL] = { .here = true, .right = MEMBERS_END, .anywhere = BUTTON_A, .spots = BACK | ONE },

    [STEP_STATUS] = { .here = true, .spots = BACK },
    [STEP_COMMAND_CHOICE] = { .here = true, .spots = BACK },
    [STEP_LOOK] = { .here = true, .spots = BACK },

    [STEP_EQUIP_OPTIONS] = { .here = true, .spots = BACK },
    [STEP_EQUIP_SLOT] = { .here = true, .spots = BACK },
    [STEP_REMOVE_SLOT] = { .here = true, .spots = BACK },
    [STEP_EQUIP_ITEM] = { .here = true, .spots = BACK },
    [STEP_RELIC_CHOICES] = { .here = true, .spots = BACK },
    [STEP_RELIC_SLOT] = { .here = true, .spots = BACK },
    [STEP_RELIC_REMOVE_SLOT] = { .here = true, .spots = BACK },
    [STEP_RELIC_ITEM] = { .here = true, .spots = BACK },
    [STEP_RELIC_NOTICE] = { .here = true, .anywhere = BUTTON_B, .spots = NEXT },

    [STEP_SETTINGS] = { .here = true, .looks_first = true, .has_pages = true, .above = 3, .high = 32,
                        .values = SETTINGS_VALUES, .spots = BACK },
    [STEP_ARRANGE_MEMBER] = { .here = true, .above = 8, .high = 48, .goes_on = STEP_ARRANGE_FIRST,
                              .goes_on_from = COMMANDS_FROM, .spots = BACK },
    [STEP_ARRANGE_FIRST] = { .here = true, .then = STEP_ARRANGE_SECOND, .spots = BACK },
    [STEP_ARRANGE_SECOND] = { .here = true, .spots = BACK },
    [STEP_PADS] = { .here = true, .values = PADS_VALUES, .spots = BACK },
    [STEP_BUTTONS] = { .here = true, .above = 2, .high = 24, .values = BUTTONS_VALUES, .spots = DONE },

    [STEP_SAVE_CHOOSE] = { .here = true, .above = 12, .high = 56, .spots = BACK },
    [STEP_SAVE_ASK] = { .here = true, .spots = BACK },
    [STEP_SAVE_ASK_AGAIN] = { .here = true, .spots = BACK },
    [STEP_LOAD_CHOOSE] = { .here = true, .above = 12, .high = 56 },
    [STEP_LOAD_ASK] = { .here = true, .spots = BACK },

    [STEP_SHOP_CHOICE] = { .here = true, .spots = BACK },
    [STEP_SHOP_BUY_LIST] = { .here = true, .spots = BACK },
    [STEP_SHOP_BUY_AMOUNT] = { .here = true, .spots = AMOUNT },
    [STEP_SHOP_SELL_CHOOSE] = { .here = true, .spots = BACK },
    [STEP_SHOP_SELL_NUMBER] = { .here = true, .spots = AMOUNT },

    [STEP_NAME] = { .here = true, .has_pages = true, .spots = ERASE | DONE },
    [STEP_SWORD_NAME_PLACE] = { .here = true, .has_pages = true, .spots = DONE },
    [STEP_SWORD_NAME_LETTER] = { .here = true, .has_pages = true, .spots = BACK | DONE },

    [STEP_GROUPS_FIRST] = { .here = true, .then = STEP_GROUPS_SECOND, .spots = DONE },
    [STEP_GROUPS_SECOND] = { .here = true, .spots = BACK },
    [STEP_BET] = { .here = true, .spots = BACK },
    [STEP_FIGHTER] = { .here = true, .above = 16, .high = 48 },
    [STEP_LAST_ORDER] = { .here = true, .right = ORDER_END, .spots = BACK | DONE }
};

static const StepTouch *step_touch(void)
{
    static const StepTouch none;

    return menu_step < STEP_COUNT ? &step_touches[menu_step] : &none;
}

/* ---- what the controls are to show ---- */

static bool menu_open;                  /* the ending has the same frame work */
static u64 spots_shown;

/* A name is given here, which can be typed. */
static bool takes_letters(void)
{
    return menu_step == STEP_NAME || menu_step == STEP_SWORD_NAME_PLACE || menu_step == STEP_SWORD_NAME_LETTER;
}

TouchGame MenuTouchGame(void)
{
    const StepTouch *step = step_touch();

    if (!menu_open) {
        return (TouchGame){ .layout = TOUCH_WATCH, .may_pass = true };
    }
    /* They stay as they are while one screen makes way for another. */
    if (step->here) {
        spots_shown = step->spots;
        if ((menu_step == STEP_MEMBER_CHOOSE && MenuGearOfAllOffered())
            || (menu_step == STEP_SPELL_ON_ONE && MenuSpellForAll())) {
            spots_shown |= ALL;
        }
        if (takes_letters() && typing_needs_keyboard()) {
            spots_shown |= SPOT_BIT(SPOT_TYPE);
        }
    }
    return (TouchGame){
        .layout = TOUCH_MENU, .spots = spots_shown,
        .done_confirms = menu_step == STEP_SHOP_BUY_AMOUNT || menu_step == STEP_SHOP_SELL_NUMBER
    };
}

/* ---- the finger ---- */

typedef struct MenuFinger {
    u8 number;                          /* TouchPoint's */
    bool on;                            /* on the picture */
    bool spent;                         /* it has done what it was for, or stopped a list */
    bool drags;                         /* it takes a list along */
    bool on_mark;                       /* by the mark beside it */
    bool looks;                         /* it stays on a list, and takes the hand along */
    bool leads_on;                      /* it has pressed what leads to another step */
    bool carries;                       /* it has taken hold of something that changes places */
    u8 carries_for;                     /* frames */
    s16 origin_column, origin_row;      /* where that was: the hand's column, and the list's row or the hand's line */
    bool placed;                        /* the hand has been led once; then `stood_there` is known */
    bool stood_there;                   /* the hand was at that place already */
    u8 frames;
    s16 from_column, from_line;         /* where it came down */
    s16 column, line;
    s16 rows;                           /* the list has been asked to go so far */
} MenuFinger;

/* The place on layer 1 to which the hand is to be led in this frame, whether what is there is chosen, and whether it is
   so to be carried somewhere else. */
typedef struct Wanted { bool there, chosen, carried; s16 column, line; } Wanted;

/* A touch on something that belongs to another step, until that has come. */
typedef struct Kept { u8 left; MenuStep until; s16 column, line; } Kept;       /* left: frames; 0: nothing is kept */

/* The mark beside a list: its column, the line it begins at and its way to the end. */
typedef struct Mark { bool there; s16 column, begins, way; } Mark;

static MenuFinger finger;
static Wanted wanted;
static Kept kept;
static MenuTouched value;
static Buttons asked;                   /* for the next frame */
static bool hand_moves;                 /* the step moves the hand now, and does not only put it somewhere */
static bool hand_moved;                 /* by a finger, in this frame */
static bool list_moves, in_list;        /* the hand is in a list that scrolls: in this frame, in the last one */
static s16 rows_left;                   /* the list has yet to go */
static s16 list_first_line, list_last_line;     /* the hand's, in the list */
static Mark mark;
static MenuStep bag_shows;              /* the step whose list is under the bag's words: STEP_ITEM or STEP_RARE_LIST */

void MenuTouchOpen(bool open)
{
    menu_open = open;
    spots_shown = 0;
    finger = (MenuFinger){ .number = touch_point().number };
    wanted = (Wanted){ 0 };
    kept = (Kept){ 0 };
    value = (MenuTouched){ 0 };
    asked = 0;
    rows_left = 0;
    mark.there = false;
    bag_shows = STEP_ITEM;
}

static void keep_until(MenuStep step, s16 column, s16 line)
{
    enum { MOMENT = 40 };

    kept = (Kept){ .left = MOMENT, .until = step, .column = column, .line = line };
}

/* As if it had just gone down on the pad. */
static void press(Buttons button)
{
    buttons.pressed |= button;
    buttons.repeating |= button;
}

/* ---- the hand's places ---- */

enum { FAR = 1000 };

/* The least distance between two places in a line, or between two lines of places; `other`: when there is only one. */
static int least_apart(const HandPlace *places, unsigned count, bool across, int other)
{
    int least = FAR;

    for (unsigned a = 0; a < count; a++) {
        for (unsigned b = 0; b < a; b++) {
            int beside = abs(places[a].x - places[b].x), below = abs(places[a].y - places[b].y);
            int apart = across ? beside : below;

            if (apart != 0 && apart < least && (!across || below == 0)) {
                least = apart;
            }
        }
    }
    return least == FAR ? other : least;
}

/* How far a line is from the middle of what a place names; FAR: it is another's, or nobody's. */
static int away_down(const HandPlace *place, int line, int apart)
{
    enum { TEXT_MIDDLE = 5 };           /* below the hand's own line */
    const StepTouch *step = step_touch();
    int from = line - (place->y - step->above), away = abs(line - (place->y + TEXT_MIDDLE));

    if (step->high != 0) {
        return from >= 0 && from < step->high ? from : FAR;
    }
    return away <= apart / 2 ? away : FAR;
}

/* The same for a column. What a place names begins right of the hand. Letters and figures stand close together, and the
   nearest counts; words reach as far as the next place, and the hand before them belongs to them. */
static int away_across(const HandPlace *place, int column, int apart, bool alone)
{
    enum { HAND_WIDE = 16, CLOSE = 40, FIGURE_MIDDLE = HAND_WIDE + 4, FIGURE_REACH = 16 };
    int from = column - place->x, away = abs(from - FIGURE_MIDDLE);

    if (step_touch()->values != 0) {    /* the hand stands between a setting's name and its values */
        return 0;
    }
    if (apart < CLOSE) {
        return away <= FIGURE_REACH ? away : FAR;
    }
    if (from < 0) {
        return from > -HAND_WIDE ? SCREEN_WIDTH - from : FAR;
    }
    return alone || from < apart + HAND_WIDE ? from : FAR;
}

/* The place a finger means; -1: none. */
static int place_at(const HandPlace *places, int column, int line)
{
    enum { WINDOWS_END = 248, ONE_LINE = 24 };
    const StepTouch *step = step_touch();
    s16 scrolled = picture.layer[LAYER_1].scroll_x;
    int right = step->right != 0 ? step->right : WINDOWS_END + (scrolled > 0 ? scrolled : 0);
    unsigned count = (unsigned)menu_hand.columns * menu_hand.rows;
    int across = least_apart(places, count, true, SCREEN_WIDTH), down = least_apart(places, count, false, ONE_LINE);
    int nearest = -1, least_down = FAR, least_across = FAR;

    if (column >= right) {
        return -1;
    }
    for (unsigned n = 0; n < count; n++) {
        int below = away_down(&places[n], line, down);
        int beside = away_across(&places[n], column, across, menu_hand.columns == 1);
        bool nobody = places == menu_all_hands && places[n].x == 0;

        if (nobody || below == FAR || beside == FAR) {
            continue;
        }
        if (below < least_down || (below == least_down && beside < least_across)) {
            nearest = (int)n;
            least_down = below;
            least_across = beside;
        }
    }
    return nearest;
}

void MenuTouchHandMoves(void)
{
    hand_moves = true;
}

/* Takes hold of what is at a place, or lets it go on another; on its own place, or beside all, it is given up. */
static Buttons carry_to(const HandPlace *to, u8 row)
{
    s16 at = list_moves ? (s16)(menu_list.first_row + row) : to->y;

    if (wanted.carried) {
        finger.origin_column = to->x;
        finger.origin_row = at;
        return BUTTON_A;
    }
    return to->x == finger.origin_column && at == finger.origin_row ? BUTTON_B : BUTTON_A;
}

/* What is at the place the hand has been led to is chosen. */
static void choose(const StepTouch *step, const HandPlace *to, u8 row)
{
    if (finger.carries) {
        asked = carry_to(to, row);
        return;
    }
    asked = BUTTON_A;
    if (step->goes_on != 0 && wanted.column >= step->goes_on_from) {
        keep_until(step->goes_on, wanted.column, wanted.line);
    }
}

void MenuTouchLead(const HandPlace *places)
{
    const StepTouch *step = step_touch();
    bool leads = hand_moves && wanted.there;
    bool here;
    u8 column, row;
    int place;

    hand_moves = false;
    if (list_moves) {
        list_first_line = places[0].y;
        list_last_line = places[(menu_hand.rows - 1) * menu_hand.columns].y;
    }
    if (!leads) {
        return;
    }
    wanted.there = false;
    place = place_at(places, wanted.column, wanted.line);
    if (place < 0) {
        if (wanted.carried) {           /* there is nothing to take hold of */
            finger.spent = true;
        } else if (wanted.chosen && finger.carries) {
            asked = BUTTON_B;
        }
        return;
    }
    column = (u8)(place % menu_hand.columns);
    row = (u8)(place / menu_hand.columns);
    here = column == menu_hand.column && row == menu_hand.row;
    if (!here) {
        menu_hand.column = column;
        menu_hand.row = row;
        MenuSoundHand();
        hand_moved = true;
    }
    if (list_moves) {
        menu_hand.list_column = column;
        menu_hand.list_row = (u8)(menu_list.first_row + row);
    }
    if (step->values != 0 && wanted.column >= step->values) {
        value = (MenuTouched){ .there = true, .begins = !finger.placed, .ends = wanted.chosen, .column = wanted.column,
                               .below = (s16)(wanted.line - places[place].y) };
    } else if (wanted.chosen && (!step->looks_first || (finger.placed ? finger.stood_there : here))) {
        choose(step, &places[place], row);
    }
    finger.stood_there = here && (finger.stood_there || !finger.placed);
    finger.placed = true;
}

bool MenuTouchHandMoved(void)
{
    return hand_moved;
}

bool MenuTouchLine(s16 *line)
{
    *line = wanted.line;
    return wanted.there;
}

MenuTouched MenuTouchValue(void)
{
    return value;
}

/* ---- lists ---- */

int MenuTouchListRows(void)
{
    int way = rows_left > 0 ? 1 : rows_left < 0 ? -1 : 0;

    rows_left = (s16)(rows_left - way);
    if (way != 0) {
        hand_moved = true;              /* there is something else under it */
    }
    return way;
}

void MenuTouchInList(void)
{
    list_moves = true;
}

void MenuTouchListEnds(void)
{
    rows_left = 0;
}

void MenuTouchMark(s16 column, s16 begins, s16 way)
{
    mark = (Mark){ .there = true, .column = column, .begins = begins, .way = way };
}

enum { MARK_MIDDLE = 4, MARK_MIDDLE_LINE = 8 };

static bool comes_down_on_mark(void)
{
    enum { REACH = 12 };
    int below = finger.line - (mark.begins + MARK_MIDDLE_LINE);

    return finger.frames == 1 && mark.there && mark.way != 0 && menu_list.last_first_row != 0
        && abs(finger.column - (mark.column + MARK_MIDDLE)) <= REACH && below >= -REACH && below <= mark.way + REACH;
}

/* The list goes to where the mark is under the finger: by pages while it is far, then by rows. */
static void drag_mark(void)
{
    int below = finger.line - (mark.begins + MARK_MIDDLE_LINE), last = menu_list.last_first_row, row, far;

    if (!mark.there || mark.way == 0) {
        return;
    }
    row = below <= 0 ? 0 : (below * last + mark.way / 2) / mark.way;
    far = (row > last ? last : row) - menu_list.first_row;
    if (abs(far) >= menu_list.page_rows && menu_step != STEP_BAG_SECOND) {
        rows_left = 0;
        press(far > 0 ? BUTTON_R : BUTTON_L);
        hand_moved = true;
    } else {
        rows_left = (s16)far;
    }
}

/* The hand goes along with a finger that stays on a list. Above its first row and below its last the list goes on. */
static void look_through_list(const StepTouch *step, bool lifted)
{
    enum { CARRIES_AFTER = 24, ABOVE = 4, BELOW = 14, FRAMES_A_ROW = 6 };
    bool still_there = finger.line >= finger.from_line - ABOVE && finger.line <= finger.from_line + ABOVE;
    int way = finger.line < list_first_line - ABOVE ? -1 : finger.line > list_last_line + BELOW ? 1 : 0;

    if (step->then != 0 && !finger.carries && !lifted && finger.frames >= CARRIES_AFTER && still_there) {
        finger.carries = true;
        wanted = (Wanted){ .there = true, .chosen = true, .carried = true, .column = finger.column,
                           .line = finger.line };
        return;
    }
    if (way != 0 && !lifted) {
        if (menu_blank_count % FRAMES_A_ROW == 0) {
            rows_left = (s16)way;
        }
        return;
    }
    rows_left = 0;
    if (lifted && menu_wait_frames != 0) {
        keep_until(menu_step, finger.column, finger.line);
        return;
    }
    wanted = (Wanted){ .there = true, .chosen = lifted, .column = finger.column, .line = finger.line };
}

/* The list goes a row for each row the finger goes. It takes some frames for one, and what a quick finger leaves it to
   do it does afterwards; behind a very quick one it goes on for a page. */
static void drag_list(const StepTouch *step, bool lifted)
{
    enum { BEGINS = 7, ROW_LINES = 12, QUICK = 5, FEW_FRAMES = 20, LOOKS_AFTER = 12 };
    int far = finger.from_line - finger.line;

    if (comes_down_on_mark()) {
        finger.drags = true;
        finger.on_mark = true;
    }
    if (finger.on_mark) {
        drag_mark();
        return;
    }
    if (!finger.drags && !finger.looks) {
        finger.drags = !finger.carries && abs(far) >= BEGINS;
        finger.looks = !finger.drags && finger.frames >= LOOKS_AFTER;
    }
    if (finger.looks || (lifted && !finger.drags)) {
        look_through_list(step, lifted);
    }
    if (!finger.drags) {
        return;
    }
    rows_left = (s16)(rows_left + far / ROW_LINES - finger.rows);
    finger.rows = (s16)(far / ROW_LINES);
    if (lifted && finger.frames <= FEW_FRAMES && abs(far) >= QUICK * finger.frames) {
        rows_left = (s16)(rows_left + (far > 0 ? menu_list.page_rows : -menu_list.page_rows));
    }
}

/* ---- swipes ---- */

static bool swipe(const StepTouch *step)
{
    enum { FAR_ENOUGH = 40, FRAMES = 15 };
    int across = finger.column - finger.from_column, down = finger.line - finger.from_line;

    if (finger.frames > FRAMES) {
        return false;
    }
    if (abs(across) >= FAR_ENOUGH && abs(across) > 2 * abs(down) && step->values == 0) {
        if (step->goes_sideways) {
            press(across > 0 ? BUTTON_LEFT : BUTTON_RIGHT);
        } else {
            press(across > 0 ? BUTTON_L : BUTTON_R);
        }
    } else if (abs(down) >= FAR_ENOUGH && abs(down) > 2 * abs(across) && step->has_pages
               && (JP || menu_step != STEP_NAME)) {     /* in English the letters have one page */
        press(BUTTON_R);                /* there are two, and it leads from either to the other */
    } else {
        return false;
    }
    hand_moved = true;
    return true;
}

/* ---- what belongs to another step ---- */

/* How to get there: by a button, or by one of the places the hand has now. */
typedef struct Way {
    Buttons button;
    s16 column, line;                   /* of that place, if there is no button */
    MenuStep until;                     /* the touch counts there; STEP_COUNT: the button was all */
    bool at_once;                       /* not only as the finger is lifted: a list is there to be dragged */
} Way;

typedef struct Area { s16 left, top, right, bottom; } Area;             /* the last two are outside */

static bool within_area(Area area, s16 column, s16 line)
{
    return column >= area.left && column < area.right && line >= area.top && line < area.bottom;
}

static bool on_members(s16 column, s16 line)
{
    return within_area((Area){ 8, 8, MEMBERS_END, 208 }, column, line);
}

/* The main menu's own list, while the members beside it are chosen from. */
static bool on_choices(s16 column, s16 line)
{
    return within_area((Area){ MEMBERS_END, 8, 248, 128 }, column, line);
}

/* Commands belong to the member in whose window they stand. */
static bool on_other_member(s16 line)
{
    enum { WINDOWS_FROM = 24, WINDOW_HIGH = 48 };

    return line < WINDOWS_FROM || (line - WINDOWS_FROM) / WINDOW_HIGH != menu_number_kept;
}

/* The way to what is touched, if the step that is there now has none of it. The words of the equipment, the relics and
   the bag are led to by the place beside the first of them, or beside Rare. */
static bool find_way(s16 column, s16 line, Way *way)
{
    enum { WORD = 20, WORD_LINE = 5 };  /* from the hand's place into its word */
    static const Area bag_words = { 56, 8, 248, 40 }, bag_list = { 8, 88, 248, 214 };
    static const Area slots = { 0, 40, 160, 92 }, relic_slots = { 0, 64, 160, 92 }, costs = { 176, 32, 248, 56 };
    static const Area next_page = { 112, 204, 144, 216 }, page_before = { 112, 24, 144, 38 };
    enum { BAG_USE = 64 + WORD, BAG_LINE = 22 + WORD_LINE };
    const int BAG_RARE = VER(176, 168) + WORD;
    enum { RELICS = 16 + WORD, GEAR_LINE = 16 + WORD_LINE };
    const int EQUIP = VER(0, 16) + WORD;

    *way = (Way){ .until = STEP_COUNT };
    switch (menu_step) {
    case STEP_MAIN:
        *way = (Way){ .button = BUTTON_LEFT, .until = STEP_ORDER_FIRST };
        return on_members(column, line);
    case STEP_MEMBER_CHOOSE:
        *way = (Way){ .button = BUTTON_B, .until = STEP_MAIN };
        return on_choices(column, line);
    case STEP_MEMBERS_ALL:
        *way = (Way){ .button = BUTTON_B, .until = STEP_MEMBER_CHOOSE };
        return on_choices(column, line);
    case STEP_ITEM:
    case STEP_RARE_LIST:
        *way = (Way){ .button = BUTTON_B, .until = STEP_BAG_OPTIONS };
        return within_area(bag_words, column, line);
    case STEP_BAG_SECOND:
        *way = (Way){ .button = BUTTON_B, .until = STEP_ITEM };
        return within_area(bag_words, column, line);
    case STEP_BAG_OPTIONS:
        *way = (Way){ .column = bag_shows == STEP_ITEM ? BAG_USE : BAG_RARE, .line = BAG_LINE, .until = bag_shows,
                      .at_once = true };
        return within_area(bag_list, column, line);
    case STEP_EQUIP_OPTIONS:
        *way = (Way){ .column = EQUIP, .line = GEAR_LINE, .until = STEP_EQUIP_SLOT };
        return within_area(slots, column, line);
    case STEP_EQUIP_ITEM:
        *way = (Way){ .button = BUTTON_B, .until = STEP_EQUIP_SLOT };
        return within_area(slots, column, line);
    case STEP_RELIC_CHOICES:
        *way = (Way){ .column = RELICS, .line = GEAR_LINE, .until = STEP_RELIC_SLOT };
        return within_area(relic_slots, column, line);
    case STEP_RELIC_ITEM:
        *way = (Way){ .button = BUTTON_B, .until = STEP_RELIC_SLOT };
        return within_area(relic_slots, column, line);
    case STEP_ARRANGE_FIRST:
        *way = (Way){ .button = BUTTON_B, .until = STEP_ARRANGE_MEMBER };
        return on_other_member(line);
    case STEP_ARRANGE_SECOND:
        *way = (Way){ .button = BUTTON_B, .until = STEP_ARRANGE_FIRST };
        return on_other_member(line);
    case STEP_MAGIC_LIST:               /* the window with the cost: all costs, or how far they are learnt */
        way->button = BUTTON_Y;
        return within_area(costs, column, line);
    case STEP_SETTINGS:                 /* the arrow that leads to the other page */
        way->button = BUTTON_R;
        return within_area(config_page == 0 ? next_page : page_before, column, line);
    default:
        return false;
    }
}

static void go_way(const Way *way)
{
    if (way->button != 0) {
        press(way->button);
    } else {
        wanted = (Wanted){ .there = true, .chosen = true, .column = way->column, .line = way->line };
    }
}

/* Where there is no hand to lead, a touch on the picture is a button. */
static void touch_anywhere(const StepTouch *step)
{
    s16 column = (s16)(finger.column - picture.layer[LAYER_1].scroll_x);

    if (column >= 0 && column < SCREEN_WIDTH && (step->right == 0 || on_members(finger.column, finger.line))) {
        press(step->anywhere);
    }
}

/* Whether the finger is on something the hand cannot reach now, or was and is on its way there. */
static bool goes_elsewhere(const StepTouch *step, bool lifted)
{
    Way way, from;
    bool there = find_way(finger.column, finger.line, &way)
        && find_way(finger.from_column, finger.from_line, &from);

    if (there && (lifted || way.at_once)) {
        if (!finger.leads_on) {
            go_way(&way);
            finger.leads_on = true;
        }
        if (lifted && way.until != STEP_COUNT) {
            keep_until(way.until, finger.column, finger.line);
        }
        return true;
    }
    if (lifted && step->anywhere != 0) {
        touch_anywhere(step);
        return true;
    }
    return false;
}

static void bring_kept(void)
{
    Way way;

    kept.left--;
    if (menu_step != kept.until || menu_wait_frames != 0) {
        return;
    }
    kept.left = 0;
    if (!find_way(kept.column, kept.line, &way)) {
        wanted = (Wanted){ .there = true, .chosen = true, .column = kept.column, .line = kept.line };
        return;
    }
    go_way(&way);                       /* it is further still */
    if (way.until != STEP_COUNT) {
        keep_until(way.until, kept.column, kept.line);
    }
}

/* ---- two that change places ---- */

/* The members stand in a column: a finger that carries one counts by its line alone. */
static s16 carried_column(const StepTouch *step)
{
    enum { ON_THEM = 40 };

    return step->right == MEMBERS_END ? ON_THEM : finger.column;
}

/* The finger takes hold of what it came down on once it leaves it. A member can be taken so in the main menu too, which
   goes over to the order first. True while the hand is not to follow. */
static bool takes_hold(const StepTouch *step, bool lifted)
{
    enum { FAR_ENOUGH = 10, REFUSED_AFTER = 8 };
    int across = abs(finger.column - finger.from_column), down = abs(finger.line - finger.from_line);
    bool leaves = down >= FAR_ENOUGH || (step->right != MEMBERS_END && across >= FAR_ENOUGH);

    if (menu_step == STEP_MAIN && !lifted && down >= FAR_ENOUGH && on_members(finger.from_column, finger.from_line)) {
        if (!finger.leads_on) {
            press(BUTTON_LEFT);
            finger.leads_on = true;
        }
        return true;
    }
    if (step->then == 0) {
        return false;
    }
    if (finger.carries) {               /* it was asked for; the next step has yet to come */
        if (lifted) {
            keep_until(step->then, carried_column(step), finger.line);
        } else if (++finger.carries_for > REFUSED_AFTER) {
            finger.spent = true;
        }
        return true;
    }
    if (lifted || !leaves) {
        return false;
    }
    finger.carries = true;
    wanted = (Wanted){ .there = true, .chosen = true, .carried = true, .column = finger.from_column,
                       .line = finger.from_line };
    return true;
}

/* ---- once a frame ---- */

/* What the finger is doing now. False when there is none. */
static bool follow_finger(bool *lifted)
{
    TouchPoint now = touch_point();
    s16 column = (s16)(now.column + picture.layer[LAYER_1].scroll_x);

    if (now.number != finger.number) {
        finger = (MenuFinger){ .number = now.number, .on = true, .from_column = column, .from_line = now.line,
                               .spent = rows_left != 0 };
        rows_left = 0;
        kept.left = 0;
    }
    if (now.given_up) {
        finger.on = false;
    }
    if (!finger.on) {
        return false;
    }
    finger.column = column;
    finger.line = now.line;
    finger.on = now.held;
    if (finger.frames != UINT8_MAX) {
        finger.frames++;
    }
    *lifted = !now.held;
    return !finger.spent;
}

/* The hand goes along with the finger. Among values it keeps to its row, and waits to see that this is no swipe; a
   finger that came down beside them does not get at them. */
static void lead_hand(const StepTouch *step, bool lifted)
{
    enum { STAYS = 10, MOVES = 8 };
    bool on_value = step->values != 0 && finger.from_column >= step->values;
    s16 column = finger.carries ? carried_column(step) : finger.column;

    if (on_value && !lifted && finger.frames < STAYS && abs(finger.column - finger.from_column) < MOVES) {
        return;
    }
    if (step->values != 0) {
        if (on_value && column < step->values) {
            column = step->values;
        } else if (!on_value && column >= step->values) {
            column = (s16)(step->values - 1);
        }
    }
    wanted = (Wanted){ .there = true, .chosen = lifted, .column = column,
                       .line = on_value ? finger.from_line : finger.line };
}

/* Which list is under the bag's words: Rare shows its own, Use and Arrange the bag's. */
static void see_bag_list(void)
{
    enum { ARRANGE = 1 };

    if (menu_step == STEP_RARE_LIST) {
        bag_shows = STEP_RARE_LIST;
    } else if (menu_step != STEP_BAG_OPTIONS || ((buttons.pressed & BUTTON_A) && menu_hand.number == ARRANGE)) {
        bag_shows = STEP_ITEM;
    }
}

/* Whether a quick finger may be a swipe: not where it takes hold of something and carries it across. */
static bool may_swipe(const StepTouch *step)
{
    return !finger.drags && !finger.looks && !finger.carries && !finger.leads_on
        && (step->then == 0 || step->goes_sideways || in_list);
}

/* A touch on a character's name brings the system's keyboard, or puts it away. */
static bool touches_name(bool lifted)
{
    const Area name = { 72, VER(40, 8), 232, VER(72, 40) };

    return menu_step == STEP_NAME && lifted && typing_needs_keyboard()
        && within_area(name, finger.column, finger.line) && within_area(name, finger.from_column, finger.from_line);
}

/* What the finger does in a step that waits for the player. */
static void act(const StepTouch *step, bool lifted)
{
    enum { TAP = 7 };
    bool free = menu_wait_frames == 0;

    if (menu_step == STEP_ITEM && !in_list) {           /* just come from the words above: the list is there next */
        if (lifted && abs(finger.line - finger.from_line) < TAP) {
            keep_until(STEP_ITEM, finger.column, finger.line);
        }
        return;
    }
    if (free && may_swipe(step) && swipe(step)) {
        finger.spent = true;
    } else if (touches_name(lifted)) {
        typing_switch_keyboard();
    } else if (free && !finger.drags && !finger.looks && !finger.carries && goes_elsewhere(step, lifted)) {
        return;
    } else if (in_list) {
        drag_list(step, lifted);
    } else if (free && !takes_hold(step, lifted)) {
        lead_hand(step, lifted);
    }
}

static void read_finger(void)
{
    const StepTouch *step = step_touch();
    bool lifted = false;

    in_list = list_moves;
    list_moves = false;
    hand_moves = false;
    hand_moved = false;
    wanted.there = false;
    value.there = false;
    press(asked);
    asked = 0;
    see_bag_list();
    if (!in_list) {
        rows_left = 0;
    }
    if (!follow_finger(&lifted)) {
        if (kept.left != 0) {
            bring_kept();
        }
        return;
    }
    if (step->here) {
        act(step, lifted);
    }
}

void MenuTouchRead(void)
{
    read_finger();
    mark.there = false;                 /* its task says so once a frame */
}
