/*
 * menu_touch.c: the menus on a touch screen. A finger does what the hand and the buttons do, so that every step stays
 * as it is: it leads the hand to the place it is on, and as it is lifted there A is pressed for it. A finger that
 * slides takes the hand along, and one that ends beside all places chooses nothing.
 *
 *   a list that scrolls     goes along with the finger; what is only tapped is chosen
 *   a swipe sideways        L and R: the next member, or the next page
 *   the settings            a value is touched itself, and the bars follow the finger
 *
 * Where the hand's place shows something to weigh up, as a sword's power beside the one worn, the first touch only
 * leads the hand there; a second one, or the button with the hand on it, chooses.
 */
#include <stdlib.h>

#include "input/touch.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/* ---- what each step has for a finger ---- */

typedef struct StepTouch {
    bool here;                          /* a step that waits for the player; the others only lead to one */
    bool looks_first;                   /* the first touch leads the hand to a place, the second chooses it */
    bool goes_sideways;                 /* a swipe is left or right, for what slides in from there, not L or R */
    bool has_pages;                     /* one below the other: a swipe up or down turns them */
    u8 above, high;                     /* a place's part of the picture: from so far above the hand, so many lines;
                                           high 0: half the way to the next places */
    s16 right;                          /* the column at which the places end; 0: at the windows' edge */
    s16 values;                         /* the column from which on a row has its values; 0: it has none */
    Buttons anywhere;                   /* what a touch on the picture is, where there is no hand to lead */
    u32 spots;                          /* a bit for each TouchSpot */
} StepTouch;

enum {
    BACK = 1 << SPOT_BACK, DONE = 1 << SPOT_DONE, ERASE = 1 << SPOT_ERASE, HAND = 1 << SPOT_HAND,
    ALL = 1 << SPOT_ALL, ONE = 1 << SPOT_ONE, COSTS = 1 << SPOT_COSTS,
    AMOUNT = BACK | DONE | 1 << SPOT_LESS | 1 << SPOT_MORE | 1 << SPOT_LESS_TEN | 1 << SPOT_MORE_TEN
};
enum { MEMBERS_END = 176, SKILLS_END = 80, ORDER_END = 128 };           /* columns */
enum { SETTINGS_VALUES = 104, PADS_VALUES = 88, BUTTONS_VALUES = 8 };

static const StepTouch step_touches[STEP_COUNT] = {
    [STEP_MAIN] = { .here = true, .goes_sideways = true, .spots = BACK },
    [STEP_MEMBER_CHOOSE] = { .here = true, .right = MEMBERS_END, .spots = BACK },
    [STEP_MEMBERS_ALL] = { .here = true, .right = MEMBERS_END, .anywhere = BUTTON_A, .spots = BACK },
    [STEP_ORDER_FIRST] = { .here = true, .goes_sideways = true, .right = MEMBERS_END, .spots = BACK },
    [STEP_ORDER_SECOND] = { .here = true, .right = MEMBERS_END, .spots = BACK },
    [STEP_BACK_ONLY] = { .here = true, .spots = BACK },
    [STEP_PARTY_GEAR] = { .here = true, .spots = BACK },

    [STEP_BAG_OPTIONS] = { .here = true, .spots = BACK },
    [STEP_ITEM] = { .here = true, .spots = BACK },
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
    [STEP_EQUIP_ITEM] = { .here = true, .looks_first = true, .spots = BACK | HAND },
    [STEP_RELIC_CHOICES] = { .here = true, .spots = BACK },
    [STEP_RELIC_SLOT] = { .here = true, .spots = BACK },
    [STEP_RELIC_REMOVE_SLOT] = { .here = true, .spots = BACK },
    [STEP_RELIC_ITEM] = { .here = true, .looks_first = true, .spots = BACK | HAND },
    [STEP_RELIC_NOTICE] = { .here = true, .anywhere = BUTTON_B },

    [STEP_SETTINGS] = { .here = true, .looks_first = true, .has_pages = true, .above = 3, .high = 32,
                        .values = SETTINGS_VALUES, .spots = BACK },
    [STEP_ARRANGE_MEMBER] = { .here = true, .above = 8, .high = 48, .spots = BACK },
    [STEP_ARRANGE_FIRST] = { .here = true, .spots = BACK },
    [STEP_ARRANGE_SECOND] = { .here = true, .spots = BACK },
    [STEP_PADS] = { .here = true, .values = PADS_VALUES, .spots = BACK },
    [STEP_BUTTONS] = { .here = true, .above = 2, .high = 24, .values = BUTTONS_VALUES, .spots = DONE },

    [STEP_SAVE_CHOOSE] = { .here = true, .above = 12, .high = 56, .spots = BACK },
    [STEP_SAVE_ASK] = { .here = true, .spots = BACK },
    [STEP_SAVE_ASK_AGAIN] = { .here = true, .spots = BACK },
    [STEP_LOAD_CHOOSE] = { .here = true, .above = 12, .high = 56 },
    [STEP_LOAD_ASK] = { .here = true, .spots = BACK },

    [STEP_SHOP_CHOICE] = { .here = true, .spots = BACK },
    [STEP_SHOP_BUY_LIST] = { .here = true, .looks_first = true, .spots = BACK | HAND },
    [STEP_SHOP_BUY_AMOUNT] = { .here = true, .spots = AMOUNT },
    [STEP_SHOP_SELL_CHOOSE] = { .here = true, .spots = BACK },
    [STEP_SHOP_SELL_NUMBER] = { .here = true, .spots = AMOUNT },

    [STEP_NAME] = { .here = true, .has_pages = JP, .spots = ERASE | DONE },
    [STEP_SWORD_NAME_PLACE] = { .here = true, .has_pages = true, .spots = DONE },
    [STEP_SWORD_NAME_LETTER] = { .here = true, .has_pages = true, .spots = BACK | DONE },

    [STEP_GROUPS_FIRST] = { .here = true, .spots = DONE },
    [STEP_GROUPS_SECOND] = { .here = true, .spots = BACK },
    [STEP_BET] = { .here = true, .looks_first = true, .spots = BACK | HAND },
    [STEP_FIGHTER] = { .here = true, .looks_first = true, .above = 16, .high = 48, .spots = HAND },
    [STEP_LAST_ORDER] = { .here = true, .right = ORDER_END, .spots = BACK | DONE }
};

static const StepTouch *step_touch(void)
{
    static const StepTouch none;

    return menu_step < STEP_COUNT ? &step_touches[menu_step] : &none;
}

/* ---- what the controls are to show ---- */

static bool menu_open;                  /* the ending has the same frame work */
static u32 spots_shown;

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
    bool placed;                        /* the hand has been led once; then `stood_there` is known */
    bool stood_there;                   /* the hand was at that place already */
    u8 frames;
    s16 from_column, from_line;         /* where it came down */
    s16 column, line;
    s16 rows;                           /* the list has been asked to go so far */
} MenuFinger;

/* The place on layer 1 to which the hand is to be led in this frame, and whether what is there is chosen. */
typedef struct Wanted { bool there, chosen; s16 column, line; } Wanted;

/* A touch on something for which the hand has to go to another part of the main menu first. */
typedef struct Kept { u8 left; MenuStep until; s16 column, line; } Kept;       /* left: frames; 0: nothing is kept */

static MenuFinger finger;
static Wanted wanted;
static Kept kept;
static MenuTouched value;
static Buttons asked;                   /* for the next frame */
static bool hand_moves;                 /* the step moves the hand now, and does not only put it somewhere */
static bool hand_moved;                 /* by a finger, in this frame */
static bool list_moves, in_list;        /* the hand is in a list that scrolls: in this frame, in the last one */
static s16 rows_left;                   /* the list has yet to go */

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

void MenuTouchLead(const HandPlace *places)
{
    const StepTouch *step = step_touch();
    bool leads = hand_moves && wanted.there;
    bool here;
    u8 column, row;
    int place;

    hand_moves = false;
    if (!leads) {
        return;
    }
    wanted.there = false;
    place = place_at(places, wanted.column, wanted.line);
    if (place < 0) {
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
        asked = BUTTON_A;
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

/* The list goes a row for each row the finger goes. It takes some frames for one, and what a quick finger leaves it to
   do it does afterwards; behind a very quick one it goes on for a page. */
static void drag_list(bool lifted)
{
    enum { BEGINS = 7, ROW_LINES = 12, QUICK = 5, FEW_FRAMES = 20 };
    int far = finger.from_line - finger.line;

    if (!finger.drags && abs(far) >= BEGINS) {
        finger.drags = true;
    }
    if (!finger.drags) {
        if (lifted && menu_wait_frames == 0) {
            wanted = (Wanted){ .there = true, .chosen = true, .column = finger.column, .line = finger.line };
        }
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
    } else if (abs(down) >= FAR_ENOUGH && abs(down) > 2 * abs(across) && step->has_pages) {
        press(BUTTON_R);                /* there are two, and it leads from either to the other */
    } else {
        return false;
    }
    hand_moved = true;
    return true;
}

/* ---- from one part of the main menu to another ---- */

static void keep_until(MenuStep step)
{
    enum { MOMENT = 40 };

    kept = (Kept){ .left = MOMENT, .until = step, .column = finger.column, .line = finger.line };
}

/* A finger is lifted from what the hand cannot reach now. A member touched in the main menu is taken hold of, as Order
   does it, and while a member is to be chosen another line of the menu can be touched all the same. */
static bool goes_elsewhere(const StepTouch *step)
{
    enum { MEMBERS_FROM = 8, MEMBERS_LAST_LINE = 207 };
    bool on_members = finger.column >= MEMBERS_FROM && finger.column < MEMBERS_END
        && finger.from_column < MEMBERS_END && finger.line >= MEMBERS_FROM && finger.line <= MEMBERS_LAST_LINE;

    if (step->anywhere != 0) {
        s16 column = (s16)(finger.column - picture.layer[LAYER_1].scroll_x);

        if (column >= 0 && column < SCREEN_WIDTH && (step->right == 0 || on_members)) {
            press(step->anywhere);
        }
        return true;
    }
    if (menu_step == STEP_MAIN && on_members) {
        press(BUTTON_LEFT);
        keep_until(STEP_ORDER_FIRST);
        return true;
    }
    if (menu_step == STEP_MEMBER_CHOOSE && finger.column >= MEMBERS_END && finger.from_column >= MEMBERS_END) {
        press(BUTTON_B);
        keep_until(STEP_MAIN);
        return true;
    }
    return false;
}

static void bring_kept(void)
{
    kept.left--;
    if (menu_step == kept.until && menu_wait_frames == 0) {
        kept.left = 0;
        wanted = (Wanted){ .there = true, .chosen = true, .column = kept.column, .line = kept.line };
    }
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
    s16 column = finger.column;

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

void MenuTouchRead(void)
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
    if (!in_list) {
        rows_left = 0;
    }
    if (!follow_finger(&lifted)) {
        if (kept.left != 0) {
            bring_kept();
        }
        return;
    }
    if (!step->here) {
        return;
    }
    if (menu_wait_frames == 0 && !finger.drags && swipe(step)) {
        finger.spent = true;
    } else if (in_list) {
        drag_list(lifted);
    } else if (menu_wait_frames == 0 && !(lifted && goes_elsewhere(step))) {
        lead_hand(step, lifted);
    }
}
