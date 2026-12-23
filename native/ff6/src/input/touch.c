/* touch.c: which controls the fingers hold, and where the controls are (touch.h). */
#include <math.h>

#include "input/touch.h"
#include "system/settings.h"
#include "video/picture.h"
#include "video/view.h"

enum { FINGERS = COUNT(((nshvc_input *)0)->touch) };

/* What a finger is on. It keeps to the cross or the stick it came down on wherever it goes, and slides from one of the
   pad's buttons to the next, but not to the pause screen. */
typedef enum FingerOn { ON_NOTHING, ON_CROSS, ON_BUTTONS, ON_PAUSE, ON_STICK, ON_SPOT, ON_PICTURE } FingerOn;
typedef struct Finger {
    int32_t id;
    FingerOn on;
    TouchSpot spot;                     /* ON_SPOT */
    u16 holds;                          /* a bit for each Action */
} Finger;

/* A tap on a button beside the stick, kept in mind until the game has answered it or the time is up. */
typedef struct Asked {
    TouchSpot spot;
    u8 left;                            /* updates; 0: nothing is asked */
    bool map_shown;                     /* as they were: once they are not, it is answered */
    u8 party;
} Asked;

static Finger fingers[FINGERS];
static unsigned finger_count;
static bool shows, was_read;
static bool tapped;
static float tap_x, tap_y;
static bool picture_tapped;
static TouchPoint point;                /* in a menu */
static int32_t point_finger;            /* whose it is */
static TouchGame doing;                 /* what the controls go by now */
static u8 passing;                      /* updates that something else has gone on which may pass */
static TouchStick stick = { .way = ACTIONS };
static Asked asked;

/* ---- where they are ---- */

/* In dots. */
enum {
    EDGE = 6, GAP = 6, SMALL = 24, SHOULDER_WIDE = 32, WORD_WIDE = 56, CLUSTER = 3 * SMALL,
    ALL_WIDE = 2 * (EDGE + CLUSTER) + 2 * GAP + GAP, ALL_HIGH = 2 * EDGE + 2 * SMALL + 3 * GAP + CLUSTER
};
/* A dot is at most so many of the system's points, and as large as it can be up to that: the size of a fingertip. */
#define DOT_MOST 2.6f

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

/* The part of the screen they have, and the pixels of a dot. */
typedef struct Room { int left, top, right, bottom, dot; } Room;

static Room find_room(void)
{
    nshvc_display window = nshvc_display_info();
    Room room = {
        .left = (int)window.safe_left, .top = (int)window.safe_top,
        .right = window.width - (int)window.safe_right, .bottom = window.height - (int)window.safe_bottom
    };
    int wide = room.right - room.left, high = room.bottom - room.top;
    int most = (int)(DOT_MOST * (window.scale > 0 ? window.scale : 1));

    room.dot = smaller(smaller(wide / ALL_WIDE, high / ALL_HIGH), most > 1 ? most : 1);
    if (room.dot < 0) {
        room.dot = 0;
    }
    /* A screen held upright has the upper ones right above the others, within reach. */
    if (high > wide) {
        room.top = room.bottom - ALL_HIGH * room.dot;
    }
    return room;
}

int touch_places(TouchButton places[TOUCH_BUTTONS])
{
    Room room = find_room();
    int left = room.left, top = room.top, right = room.right, bottom = room.bottom, dot = room.dot;

    if (dot == 0) {
        return 0;
    }

    int cross_x = left + EDGE * dot, face_x = right - (EDGE + CLUSTER) * dot, low_y = bottom - (EDGE + CLUSTER) * dot;
    int first_y = top + EDGE * dot, second_y = first_y + (SMALL + GAP) * dot, step = SMALL * dot;
    const TouchButton all[TOUCH_BUTTONS] = {
        [ACTION_UP] = { ACTION_UP, cross_x + step, low_y, SMALL, SMALL },
        [ACTION_DOWN] = { ACTION_DOWN, cross_x + step, low_y + 2 * step, SMALL, SMALL },
        [ACTION_LEFT] = { ACTION_LEFT, cross_x, low_y + step, SMALL, SMALL },
        [ACTION_RIGHT] = { ACTION_RIGHT, cross_x + 2 * step, low_y + step, SMALL, SMALL },
        [ACTION_CONFIRM] = { ACTION_CONFIRM, face_x + 2 * step, low_y + step, SMALL, SMALL },
        [ACTION_CANCEL] = { ACTION_CANCEL, face_x + step, low_y + 2 * step, SMALL, SMALL },
        [ACTION_MENU] = { ACTION_MENU, face_x + step, low_y, SMALL, SMALL },
        [ACTION_PARTY] = { ACTION_PARTY, face_x, low_y + step, SMALL, SMALL },
        [ACTION_PREVIOUS] = { ACTION_PREVIOUS, cross_x, first_y, SHOULDER_WIDE, SMALL },
        [ACTION_NEXT] = { ACTION_NEXT, right - (EDGE + SHOULDER_WIDE) * dot, first_y, SHOULDER_WIDE, SMALL },
        [ACTION_MAP] = { ACTION_MAP, right - (EDGE + WORD_WIDE) * dot, second_y, WORD_WIDE, SMALL },
        [ACTION_PAUSE] = { ACTION_PAUSE, cross_x, second_y, WORD_WIDE, SMALL }
    };

    for (unsigned i = 0; i < TOUCH_BUTTONS; i++) {
        places[i] = all[i];
        places[i].wide *= dot;
        places[i].high *= dot;
    }
    return dot;
}

/* ---- on foot and in the menus: where the buttons and the stick are ---- */

const char *const touch_spot_words[TOUCH_SPOTS] = {
    [SPOT_BOARD] = VER("Board", "のる"), [SPOT_MENU] = VER("Menu", "メニュー"), [SPOT_SAVE] = VER("Save", "セーブ"),
    [SPOT_PARTY] = VER("Party", "パーティ"), [SPOT_MAP] = VER("Map", "マップ"),
    [SPOT_TALK] = VER("Talk", "はなす"), [SPOT_OPEN] = VER("Open", "あける"),
    [SPOT_BACK] = VER("Back", "もどる"), [SPOT_DONE] = VER("Done", "おわり"), [SPOT_ERASE] = VER("Erase", "けす"),
    [SPOT_ALL] = VER("All", "ぜんいん"), [SPOT_ONE] = VER("One", "ひとり"), [SPOT_COSTS] = "MP",
    [SPOT_LESS] = "-", [SPOT_MORE] = "+", [SPOT_LESS_TEN] = "-10", [SPOT_MORE_TEN] = "+10"
};

unsigned touch_word_letters(TouchSpot spot)
{
    unsigned letters = 0;

    for (const char *at = touch_spot_words[spot]; at != NULL && *at != '\0'; at++) {
        letters += ((u8)*at & 0xC0) != 0x80;    /* a kana is three bytes */
    }
    return letters;
}

static TouchPlace word_place(const Room *room, TouchSpot spot, int right, int bottom)
{
    int wide = ((int)touch_word_letters(spot) + 2) * 8 * room->dot, high = TOUCH_WORD_HIGH * room->dot;

    return (TouchPlace){ right - wide, bottom - high, wide, high };
}

static TouchPlace word_place_left(const Room *room, TouchSpot spot, int left, int bottom)
{
    TouchPlace place = word_place(room, spot, 0, bottom);

    place.x = left;
    return place;
}

static bool is_prompt(TouchSpot spot)
{
    return spot == SPOT_TALK || spot == SPOT_OPEN;
}

/* A prompt stands on the picture, over what it is for, but stays inside what the screen leaves free. */
static TouchPlace prompt_place(const Room *room, TouchSpot spot)
{
    nshvc_display window = nshvc_display_info();
    int dot = room->dot, wide = ((int)touch_word_letters(spot) + 2) * 8 * dot, high = TOUCH_PROMPT_HIGH * dot;
    int columns = SCREEN_WIDTH + 2 * view.margin, lines = SCREEN_LINES + 2 * view.margin_rows;
    int x = (doing.prompt.x + view.margin) * window.width / columns - wide / 2;
    int y = (doing.prompt.y + picture_rows_above()) * window.height / lines - (doing.prompt.hangs ? 0 : high);
    int left = room->left + EDGE * dot, right = room->right - EDGE * dot - wide;
    int top = (int)window.safe_top + EDGE * dot, bottom = room->bottom - EDGE * dot - high;

    return (TouchPlace){ x < left ? left : smaller(x, right), y < top ? top : smaller(y, bottom), wide, high };
}

/* A menu fills the middle of the picture. On a screen that lies the buttons are beside it, on one held upright they are
   below it: what leads back and makes less at the left, what goes on and makes more at the right. */
static void place_menu_spots(const Room *room, TouchPlace places[TOUCH_SPOTS])
{
    int dot = room->dot, left = room->left + EDGE * dot, right = room->right - EDGE * dot;
    int bottom = room->bottom - EDGE * dot, step = (TOUCH_WORD_HIGH + GAP) * dot, pause = TOUCH_PAUSE * dot;

    places[SPOT_BACK] = word_place_left(room, SPOT_BACK, left, bottom);
    places[SPOT_ERASE] = word_place_left(room, SPOT_ERASE, left, bottom);
    places[SPOT_LESS] = word_place_left(room, SPOT_LESS, left, bottom - step);
    places[SPOT_LESS_TEN] = word_place_left(room, SPOT_LESS_TEN, left, bottom - 2 * step);
    places[SPOT_DONE] = word_place(room, SPOT_DONE, right, bottom);
    places[SPOT_ALL] = word_place(room, SPOT_ALL, right, bottom);
    places[SPOT_ONE] = word_place(room, SPOT_ONE, right, bottom);
    places[SPOT_COSTS] = word_place(room, SPOT_COSTS, right, bottom);
    places[SPOT_MORE] = word_place(room, SPOT_MORE, right, bottom - step);
    places[SPOT_MORE_TEN] = word_place(room, SPOT_MORE_TEN, right, bottom - 2 * step);
    if (view.margin_rows > 0) {         /* the upper corner of their room is on the menu */
        places[SPOT_PAUSE] = (TouchPlace){ (room->left + room->right - pause) / 2, bottom - pause, pause, pause };
    }
}

/* On foot the hand, or the airship's button, is in the corner under the thumb; the menu and the saved games stand above
   it, always in the same place, and the other party beside it. */
static void place_spots(const Room *room, TouchPlace places[TOUCH_SPOTS])
{
    int dot = room->dot, right = room->right - EDGE * dot, bottom = room->bottom - EDGE * dot;
    int beside = right - (TOUCH_HAND + GAP) * dot, above = bottom - (TOUCH_HAND + GAP) * dot;
    int pause = TOUCH_PAUSE * dot;
    bool has_spots = doing.layout == TOUCH_WALK || doing.layout == TOUCH_MENU;
    u32 there = (has_spots ? doing.spots : 0) | 1u << SPOT_PAUSE;

    places[SPOT_HAND] = (TouchPlace){ right - TOUCH_HAND * dot, bottom - TOUCH_HAND * dot, TOUCH_HAND * dot,
                                      TOUCH_HAND * dot };
    places[SPOT_BOARD] = word_place(room, SPOT_BOARD, right, bottom);
    places[SPOT_MENU] = word_place(room, SPOT_MENU, right, above);
    places[SPOT_SAVE] = word_place(room, SPOT_SAVE, right, above - (TOUCH_WORD_HIGH + GAP) * dot);
    places[SPOT_PARTY] = word_place(room, SPOT_PARTY, beside, bottom);
    places[SPOT_MAP] = word_place(room, SPOT_MAP, right, room->top + (EDGE + TOUCH_WORD_HIGH) * dot);
    places[SPOT_PAUSE] = (TouchPlace){ room->left + EDGE * dot, room->top + EDGE * dot, pause, pause };
    places[SPOT_TALK] = prompt_place(room, SPOT_TALK);
    places[SPOT_OPEN] = prompt_place(room, SPOT_OPEN);
    if (doing.layout == TOUCH_MENU) {
        place_menu_spots(room, places);
    }
    for (unsigned spot = 0; spot < TOUCH_SPOTS; spot++) {
        if (!(there >> spot & 1)) {
            places[spot] = (TouchPlace){ 0 };
        }
    }
}

/* While no thumb is on it, it waits at the lower left. */
static TouchStick stick_at_rest(const Room *room)
{
    int middle = (EDGE + TOUCH_STICK / 2) * room->dot;
    float x = (float)(room->left + middle), y = (float)(room->bottom - middle);

    return (TouchStick){ .way = ACTIONS, .x = x, .y = y, .knob_x = x, .knob_y = y };
}

int touch_spot_places(TouchPlace places[TOUCH_SPOTS], TouchStick *shown)
{
    Room room = find_room();

    if (room.dot == 0 || doing.layout == TOUCH_PAD) {
        return 0;
    }
    place_spots(&room, places);
    *shown = stick.held ? stick : stick_at_rest(&room);
    shown->there = doing.layout == TOUCH_WALK;
    return room.dot;
}

/* ---- on foot: the stick ---- */

static void move_stick(const Room *room, float x, float y)
{
    enum { REACH = (TOUCH_STICK - TOUCH_KNOB) / 2 };    /* the inner window stays inside the other */
    float reach = (float)(REACH * room->dot);
    float across = x - stick.x, down = y - stick.y, far = hypotf(across, down);

    if (far > reach) {
        stick.x += across * (far - reach) / far;
        stick.y += down * (far - reach) / far;
    }
    stick.knob_x = x;
    stick.knob_y = y;
}

/* One of the four ways. It is kept near the slanting lines between them, and near the middle, so that a thumb that
   trembles does not turn the party about. */
static Action stick_points(const Room *room)
{
    enum { BEGINS = 8, ENDS = 5 };      /* dots from the middle */
    const float kept = 1.4f;
    float across = stick.knob_x - stick.x, down = stick.knob_y - stick.y;
    float sideways = fabsf(across), upright = fabsf(down);
    bool was_sideways = stick.way == ACTION_LEFT || stick.way == ACTION_RIGHT;

    if (fmaxf(sideways, upright) < (float)((stick.way == ACTIONS ? BEGINS : ENDS) * room->dot)) {
        return ACTIONS;
    }
    if (stick.way != ACTIONS) {
        *(was_sideways ? &sideways : &upright) *= kept;
    }
    if (sideways > upright) {
        return across < 0 ? ACTION_LEFT : ACTION_RIGHT;
    }
    return down < 0 ? ACTION_UP : ACTION_DOWN;
}

/* ---- on foot and in the menus: the buttons ---- */

enum { MOMENT = 40 };                   /* updates: more than a step on a tile takes */

/* What each does, how long a tap of it is kept in mind, and whether the party stops for it. In a menu it does it for as
   long as a finger is on it. */
static const struct { Action action; u8 lasts; bool stops; } spot_works[TOUCH_SPOTS] = {
    [SPOT_HAND] = { ACTION_CONFIRM, 10, false }, [SPOT_BOARD] = { ACTION_CONFIRM, MOMENT, true },
    [SPOT_MENU] = { ACTION_MENU, MOMENT, true }, [SPOT_SAVE] = { ACTIONS, MOMENT, true },
    [SPOT_PARTY] = { ACTION_PARTY, MOMENT, true }, [SPOT_MAP] = { ACTION_MAP, MOMENT, false },
    [SPOT_TALK] = { ACTION_CONFIRM, 10, false }, [SPOT_OPEN] = { ACTION_CONFIRM, 10, false },
    [SPOT_PAUSE] = { ACTION_PAUSE, 0, false },
    [SPOT_BACK] = { ACTION_CANCEL, 0, false }, [SPOT_ERASE] = { ACTION_CANCEL, 0, false },
    [SPOT_DONE] = { ACTION_MAP, 0, false }, [SPOT_COSTS] = { ACTION_PARTY, 0, false },
    [SPOT_ALL] = { ACTION_LEFT, 0, false }, [SPOT_ONE] = { ACTION_LEFT, 0, false },
    [SPOT_LESS] = { ACTION_LEFT, 0, false }, [SPOT_MORE] = { ACTION_RIGHT, 0, false },
    [SPOT_LESS_TEN] = { ACTION_DOWN, 0, false }, [SPOT_MORE_TEN] = { ACTION_UP, 0, false }
};

/* A menu's button that has gone while a finger is on it does nothing any more. */
static u16 menu_spot_holds(TouchSpot spot)
{
    bool confirms = spot == SPOT_DONE && doing.done_confirms;

    if (!(doing.spots >> spot & 1)) {
        return 0;
    }
    return (u16)(1u << (confirms ? ACTION_CONFIRM : spot_works[spot].action));
}

static void ask(TouchSpot spot)
{
    asked = (Asked){ .spot = spot, .left = spot_works[spot].lasts, .map_shown = doing.map.shown,
                     .party = doing.party };
}

/* What the asked button holds in this update. Where only a new press counts it is let go and pressed again, a few
   updates each, until it is answered. */
static u16 asked_holds(void)
{
    enum { PRESS = 4 };

    if (asked.left == 0 || spot_works[asked.spot].action == ACTIONS) {
        return 0;
    }
    if (doing.new_presses_only && spot_works[asked.spot].stops && (MOMENT - asked.left) / PRESS % 2 != 0) {
        return 0;
    }
    return (u16)(1u << spot_works[asked.spot].action);
}

bool touch_wants_saves(void)
{
    return asked.left != 0 && asked.spot == SPOT_SAVE;
}

bool touch_spot_held(TouchSpot spot)
{
    if (is_prompt(spot)) {
        return true;                    /* it is there to be read, so nothing is seen through it */
    }
    if (asked.left != 0 && asked.spot == spot) {
        return true;
    }
    for (unsigned i = 0; i < finger_count; i++) {
        if (fingers[i].on == ON_SPOT && fingers[i].spot == spot) {
            return true;
        }
    }
    return false;
}

/* ---- what the game is doing ---- */

static void forget_asked(void)
{
    asked = (Asked){ 0 };
}

static void give_point_up(void)
{
    point.held = false;
    point.given_up = true;
}

/* What a finger is on belongs to the controls that were there; only the thumb stays on the stick, for when the party
   can walk again. */
static void change_layout(TouchGame now)
{
    doing = now;
    forget_asked();
    give_point_up();
    for (unsigned i = 0; i < finger_count; i++) {
        if (fingers[i].on != ON_STICK) {
            fingers[i].on = ON_NOTHING;
        }
        fingers[i].holds = 0;
    }
}

static void follow_game(void)
{
    enum { PASSES = 24 };               /* updates */
    TouchGame now = touch_game();

    if (now.layout == doing.layout) {
        doing = now;
        passing = 0;
    } else if (now.may_pass && passing < PASSES) {
        passing++;
        doing.spots &= ~(1u << SPOT_TALK | 1u << SPOT_OPEN);        /* what they were for is being done */
    } else {
        change_layout(now);
        passing = 0;
    }
    if (asked.left != 0) {
        asked.left--;
    }
    if (asked.map_shown != doing.map.shown || asked.party != doing.party) {
        forget_asked();
    }
}

TouchLayout touch_layout(void)
{
    return doing.layout;
}

/* The game's dot under a place on the screen, which the picture fills. */
static void find_dot(float x, float y, int *column, int *line)
{
    nshvc_display window = nshvc_display_info();
    float columns = (float)(SCREEN_WIDTH + 2 * view.margin), lines = (float)(SCREEN_LINES + 2 * view.margin_rows);

    *column = (int)floorf(x / (float)window.width * columns) - view.margin;
    *line = (int)floorf(y / (float)window.height * lines) - picture_rows_above();
}

static bool on_small_map(float x, float y)
{
    int column, line;

    find_dot(x, y, &column, &line);
    return doing.map.shown && column >= doing.map.x && column < doing.map.x + doing.map.side
        && line >= doing.map.y && line < doing.map.y + doing.map.side;
}

/* ---- what the fingers hold ---- */

/* The directions from the cross's middle. The four are wide and those between them narrow, so that a hand on a menu
   does not go astray. */
static u16 cross_at(const TouchButton places[TOUCH_BUTTONS], float x, float y)
{
    const float slant = 0.58f;          /* 30 degrees */
    const TouchButton *up = &places[ACTION_UP], *side = &places[ACTION_LEFT];
    float across = x - (float)(up->x + up->wide / 2), down = y - (float)(side->y + side->high / 2);
    float idle = (float)up->wide / 4;
    u16 holds = 0;

    if (across * across + down * down < idle * idle) {
        return 0;
    }
    if (fabsf(across) > slant * fabsf(down)) {
        holds |= (u16)(1u << (across < 0 ? ACTION_LEFT : ACTION_RIGHT));
    }
    if (fabsf(down) > slant * fabsf(across)) {
        holds |= (u16)(1u << (down < 0 ? ACTION_UP : ACTION_DOWN));
    }
    return holds;
}

/* The button whose middle is nearest of those the place is on or right beside; ACTIONS: none. */
static Action button_at(const TouchButton places[TOUCH_BUTTONS], float x, float y)
{
    Action nearest = ACTIONS;
    float least = 0;

    for (unsigned i = ACTION_CONFIRM; i < TOUCH_BUTTONS; i++) {
        const TouchButton *button = &places[i];
        float across = fabsf(x - ((float)button->x + (float)button->wide / 2));
        float down = fabsf(y - ((float)button->y + (float)button->high / 2));
        float beside = (float)button->high / 6;
        float away = across * across + down * down;

        if (across <= (float)button->wide / 2 + beside && down <= (float)button->high / 2 + beside
            && (nearest == ACTIONS || away < least)) {
            nearest = button->action;
            least = away;
        }
    }
    return nearest;
}

/* The button on foot or in a menu that a place is on or right beside; TOUCH_SPOTS: none. */
static TouchSpot spot_at(const Room *room, float x, float y)
{
    TouchPlace places[TOUCH_SPOTS];
    float beside = (float)(GAP / 2 * room->dot);

    place_spots(room, places);
    for (unsigned spot = 0; spot < TOUCH_SPOTS; spot++) {
        const TouchPlace *place = &places[spot];

        if (place->wide != 0 && x >= (float)place->x - beside && x < (float)(place->x + place->wide) + beside
            && y >= (float)place->y - beside && y < (float)(place->y + place->high) + beside) {
            return (TouchSpot)spot;
        }
    }
    return TOUCH_SPOTS;
}

/* The left thumb's part of the screen, under the pause's button. */
static bool on_stick_side(const Room *room, float x, float y)
{
    const float share = 0.45f;

    return x < (float)room->left + share * (float)(room->right - room->left)
        && y >= (float)(room->top + (EDGE + TOUCH_PAUSE) * room->dot);
}

static bool on_cross(const TouchButton places[TOUCH_BUTTONS], float x, float y)
{
    float reach = (float)places[ACTION_LEFT].wide / 4;

    return x >= (float)places[ACTION_LEFT].x - reach && y >= (float)places[ACTION_UP].y - reach
        && x < (float)(places[ACTION_RIGHT].x + places[ACTION_RIGHT].wide) + reach
        && y < (float)(places[ACTION_DOWN].y + places[ACTION_DOWN].high) + reach;
}

/* A finger comes down where there is no pad. */
static Finger came_down_freely(const Room *room, int32_t id, float x, float y)
{
    Finger finger = { .id = id, .on = ON_NOTHING };
    TouchSpot spot = spot_at(room, x, y);

    if (spot == SPOT_PAUSE) {
        finger.on = ON_PAUSE;
    } else if (doing.layout == TOUCH_MENU) {
        finger.on = spot != TOUCH_SPOTS ? ON_SPOT : ON_PICTURE;
        finger.spot = spot;
        if (finger.on == ON_PICTURE) {
            point = (TouchPoint){ .number = (u8)(point.number + 1), .held = true };
            point_finger = id;
        }
    } else if (doing.layout != TOUCH_WALK) {
        finger.on = ON_PICTURE;
        picture_tapped = true;
    } else if (spot != TOUCH_SPOTS) {
        finger.on = ON_SPOT;
        finger.spot = spot;
        ask(spot);
    } else if (on_small_map(x, y)) {
        ask(SPOT_MAP);
    } else if (!stick.held && on_stick_side(room, x, y)) {
        finger.on = ON_STICK;
        stick = (TouchStick){ .held = true, .way = ACTIONS, .x = x, .y = y, .knob_x = x, .knob_y = y };
    }
    return finger;
}

static Finger came_down(const TouchButton places[TOUCH_BUTTONS], int32_t id, float x, float y)
{
    Action button = button_at(places, x, y);
    FingerOn on = button == ACTION_PAUSE ? ON_PAUSE : button != ACTIONS ? ON_BUTTONS : ON_NOTHING;

    if (on == ON_NOTHING && on_cross(places, x, y)) {
        on = ON_CROSS;
    }
    return (Finger){ .id = id, .on = on };
}

static u16 finger_holds(const TouchButton places[TOUCH_BUTTONS], const Finger *finger, float x, float y)
{
    Action button;

    switch (finger->on) {
    case ON_CROSS:
        return cross_at(places, x, y);
    case ON_BUTTONS:
        button = button_at(places, x, y);
        return button == ACTIONS || button == ACTION_PAUSE ? 0 : (u16)(1u << button);
    case ON_PAUSE:
        return 1u << ACTION_PAUSE;
    case ON_SPOT:
        if (doing.layout == TOUCH_MENU) {
            return menu_spot_holds(finger->spot);
        }
        /* scripts look for a button that is down, so the hand's is as long as it is */
        return finger->spot == SPOT_HAND || is_prompt(finger->spot) ? 1u << ACTION_CONFIRM : 0;
    case ON_PICTURE:                    /* a menu, and a dialogue among answers, look themselves for what was touched */
        return doing.choice || doing.layout == TOUCH_MENU ? 0 : 1u << ACTION_CONFIRM;
    case ON_STICK:
    case ON_NOTHING:
        break;
    }
    return 0;
}

static const Finger *find_finger(const Finger *of, unsigned count, int32_t id)
{
    for (unsigned i = 0; i < count; i++) {
        if (of[i].id == id) {
            return &of[i];
        }
    }
    return NULL;
}

/* Where the finger on a menu is now; once it is gone it has been lifted where it was last. */
static void follow_point(const nshvc_input *input)
{
    int column, line;

    if (!point.held) {
        return;
    }
    point.held = false;
    for (unsigned i = 0; i < input->touches && i < FINGERS; i++) {
        if (input->touch[i].id == point_finger) {
            find_dot(input->touch[i].x, input->touch[i].y, &column, &line);
            point.held = true;
            point.column = (s16)column;
            point.line = (s16)line;
        }
    }
}

TouchPoint touch_point(void)
{
    return point;
}

void touch_read(const nshvc_input *input)
{
    TouchButton places[TOUCH_BUTTONS];
    Finger now[FINGERS];
    unsigned count = 0;
    bool there, on_stick = false, shown = shows;
    Room room = find_room();

    tapped = false;
    picture_tapped = false;
    follow_game();
    if (!was_read) {
        was_read = true;
        shows = !settings_has_window();
    }
    if (input->touches == 0) {
        finger_count = 0;
        stick = stick_at_rest(&room);
        follow_point(input);
        return;
    }
    there = touch_places(places) != 0;
    for (unsigned i = 0; i < input->touches && i < FINGERS; i++) {
        const Finger *before = find_finger(fingers, finger_count, input->touch[i].id);
        float x = input->touch[i].x, y = input->touch[i].y;
        Finger finger = { .id = input->touch[i].id };

        if (before != NULL) {
            finger = *before;
        } else {
            tapped = true;
            tap_x = x;
            tap_y = y;
            shows = true;
            /* The touch that brings the controls up is not on any of them yet. */
            if (there && shown) {
                finger = doing.layout == TOUCH_PAD ? came_down(places, finger.id, x, y)
                    : came_down_freely(&room, finger.id, x, y);
            }
        }
        if (finger.on == ON_STICK) {
            on_stick = true;
            move_stick(&room, x, y);
            stick.way = stick_points(&room);
        }
        finger.holds = there ? finger_holds(places, &finger, x, y) : 0;
        now[count++] = finger;
    }
    for (unsigned i = 0; i < count; i++) {
        fingers[i] = now[i];
    }
    finger_count = count;
    follow_point(input);
    if (!on_stick) {
        stick = stick_at_rest(&room);
    }
}

void touch_let_go(void)
{
    for (unsigned i = 0; i < finger_count; i++) {
        fingers[i].on = ON_NOTHING;
        fingers[i].holds = 0;
    }
    stick.held = false;
    stick.way = ACTIONS;
    forget_asked();
    give_point_up();
}

u16 touch_held(void)
{
    bool stops = asked.left != 0 && spot_works[asked.spot].stops;
    u16 holds = asked_holds();

    if (doing.layout == TOUCH_WALK && stick.way != ACTIONS && !stops) {
        holds |= (u16)(1u << stick.way);
    }
    for (unsigned i = 0; i < finger_count; i++) {
        holds |= fingers[i].holds;
    }
    return holds;
}

bool touch_shows(void)
{
    return shows;
}

void touch_put_away(void)
{
    shows = false;
}

bool touch_tapped(float *x, float *y)
{
    *x = tap_x;
    *y = tap_y;
    return tapped;
}

bool touch_tapped_picture(int *column, int *line)
{
    if (picture_tapped) {
        find_dot(tap_x, tap_y, column, line);
    }
    return picture_tapped;
}
