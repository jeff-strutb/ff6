/* touch.c: which controls the fingers hold, and where the controls are (touch.h). */
#include <math.h>

#include "input/touch.h"
#include "input/typing.h"
#include "system/settings.h"
#include "video/picture.h"
#include "video/view.h"

enum { FINGERS = COUNT(((nshvc_input *)0)->touch) };

/* What a finger is on. It keeps to that wherever it goes. */
typedef enum FingerOn { ON_NOTHING, ON_PAUSE, ON_STICK, ON_SPOT, ON_PICTURE } FingerOn;
typedef struct Finger {
    int32_t id;
    FingerOn on;
    TouchSpot spot;                     /* ON_SPOT; and SPOT_NEXT ON_PICTURE */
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
static TouchPoint point;                /* in a menu or a battle */
static int32_t point_finger;            /* whose it is */
static bool point_new;                  /* it has just come down */
static int point_from;                  /* on this line of the picture */
static TouchGame doing;                 /* what the controls go by now */
static u8 passing;                      /* updates that something else has gone on which may pass */
static TouchStick stick;
static TouchTap tap;
static Asked asked;
static s32 screen_wide, screen_high;    /* pixels, as the fingers were read last; 0: they have not been */

/* ---- where they are ---- */

/* In dots. All together they need so much room: the stick at one side and two buttons at the other, and three buttons one
   over the other. */
enum {
    EDGE = 6, GAP = 6, CAPTION_BELOW = 4,
    LARGE = 48, USUAL = 40, FLAT = 32, PAUSE = 24,
    ALL_WIDE = 2 * EDGE + TOUCH_STICK + USUAL + LARGE + 3 * GAP,
    ALL_HIGH = 2 * EDGE + 2 * (LARGE + CAPTION_BELOW) + USUAL + CAPTION_BELOW + 2 * GAP
};
/* A dot is as large as the picture's own where the game fills the screen's shorter side, but no more than so many of the
   system's points: on a tablet the thumbs still reach everything. */
#define DOT_MOST 2.3f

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
    room.dot = smaller(room.dot, smaller(window.width, window.height) / SCREEN_LINES);
    if (room.dot < 0) {
        room.dot = 0;
    }
    return room;
}

/* ---- where the buttons and the stick are ---- */

const char *touch_spot_word(TouchSpot spot)
{
    static const struct { const char *english, *japanese; } words[TOUCH_SPOTS] = {
        [SPOT_BOARD] = { "Board", "のる" }, [SPOT_MENU] = { "Menu", "メニュー" }, [SPOT_SAVE] = { "Save", "セーブ" },
        [SPOT_PARTY] = { "Party", "パーティ" }, [SPOT_MAP] = { "Map", "マップ" }, [SPOT_DASH] = { "Dash", "ダッシュ" },
        [SPOT_ALL] = { "All", "ぜんいん" }, [SPOT_ONE] = { "One", "ひとり" }, [SPOT_COSTS] = { "MP", "MP" },
        [SPOT_LESS_TEN] = { "-10", "-10" }, [SPOT_MORE_TEN] = { "+10", "+10" },
        [SPOT_RUN] = { "Run", "にげる" }, [SPOT_ROW] = { "Row", "チェンジ" }, [SPOT_DEFEND] = { "Def.", "ぼうぎょ" },
        [SPOT_ESPER] = { "Esper", "げんじゅう" }, [SPOT_HANDS] = { "Hands", "そうび" },
        [SPOT_STRIKE] = { "Hit", "はなつ" }, [SPOT_STOP] = { "Stop", "とめる" },
        [SPOT_FLY] = { "Fly", "とぶ" }, [SPOT_SLIDE] = { "Slide", "スライド" }, [SPOT_LAND] = { "Land", "おりる" },
        [SPOT_DECK] = { "Deck", "デッキ" }, [SPOT_RIDE] = { "Ride", "はしる" }, [SPOT_GET_OFF] = { "Off", "おりる" }
    };

    return VER(words[spot].english, words[spot].japanese);
}

/* What is done again and again has the largest. */
TouchShape touch_spot_shape(TouchSpot spot)
{
    switch (spot) {
    case SPOT_HAND:
        return (TouchShape){ LARGE, LARGE, false };
    case SPOT_MENU:
    case SPOT_BOARD:
    case SPOT_FLY:
    case SPOT_SLIDE:
    case SPOT_LAND:
    case SPOT_RIDE:
        return (TouchShape){ LARGE, LARGE, true };
    case SPOT_PAUSE:
        return (TouchShape){ PAUSE, PAUSE, false };
    case SPOT_TALK:
    case SPOT_OPEN:
        return (TouchShape){ TOUCH_PROMPT, TOUCH_PROMPT, false };
    case SPOT_NEXT:
        return (TouchShape){ USUAL, USUAL, false };
    case SPOT_BACK:
    case SPOT_DONE:
    case SPOT_ERASE:
    case SPOT_TYPE:
    case SPOT_COSTS:
    case SPOT_LESS:
    case SPOT_MORE:
    case SPOT_LESS_TEN:
    case SPOT_MORE_TEN:
        return (TouchShape){ USUAL, FLAT, false };
    default:
        return (TouchShape){ USUAL, USUAL, true };
    }
}

int touch_spot_wide(TouchSpot spot)
{
    enum { LETTER = 8, OUTLINE = 1 };
    TouchShape shape = touch_spot_shape(spot);
    int word = shape.captioned ? (int)touch_word_letters(spot) * LETTER + 2 * OUTLINE : 0;

    return word > shape.wide ? word : shape.wide;
}

int touch_spot_high(TouchSpot spot)
{
    TouchShape shape = touch_spot_shape(spot);

    return shape.high + (shape.captioned ? CAPTION_BELOW : 0);
}

unsigned touch_word_letters(TouchSpot spot)
{
    unsigned letters = 0;

    for (const char *at = touch_spot_word(spot); at != NULL && *at != '\0'; at++) {
        letters += ((u8)*at & 0xC0) != 0x80;    /* a kana is three bytes */
    }
    return letters;
}

/* How far a word hangs out over each side of its window. */
static int word_beyond(const Room *room, TouchSpot spot)
{
    return (touch_spot_wide(spot) - touch_spot_shape(spot).wide) / 2 * room->dot;
}

/* A button by its window's lower right corner, and by its lower left one: the windows stand in line, whatever is written
   on them. */
static TouchPlace place_by_right(const Room *room, TouchSpot spot, int right, int bottom)
{
    int wide = touch_spot_wide(spot) * room->dot, high = touch_spot_high(spot) * room->dot;

    return (TouchPlace){ right + word_beyond(room, spot) - wide, bottom - high, wide, high };
}

static TouchPlace place_by_left(const Room *room, TouchSpot spot, int left, int bottom)
{
    TouchPlace place = place_by_right(room, spot, 0, bottom);

    place.x = left - word_beyond(room, spot);
    return place;
}

/* Over another one, ending at the right where that does, and beside it at the left, standing as low. */
static TouchPlace place_over(const Room *room, TouchSpot spot, const TouchPlace places[TOUCH_SPOTS], TouchSpot other)
{
    int right = places[other].x + places[other].wide - word_beyond(room, other);

    return place_by_right(room, spot, right, places[other].y - GAP * room->dot);
}

static TouchPlace place_beside(const Room *room, TouchSpot spot, const TouchPlace places[TOUCH_SPOTS], TouchSpot other)
{
    int left = places[other].x + word_beyond(room, other);

    return place_by_right(room, spot, left - GAP * room->dot, places[other].y + places[other].high);
}

static bool is_prompt(TouchSpot spot)
{
    return spot == SPOT_TALK || spot == SPOT_OPEN;
}

/* The pixel where one of the game's columns or lines begins on the screen. The picture is as wide as that. */
static int column_at(int column)
{
    return (column + view.margin) * nshvc_display_info().width / (SCREEN_WIDTH + 2 * view.margin);
}

static int line_at(int line)
{
    return view.top + (line + picture_rows_above()) * view.high / (SCREEN_LINES + 2 * view.margin_rows);
}

/* A prompt stands on the picture, over what it is for, but stays inside what the screen leaves free. */
static TouchPlace prompt_place(const Room *room, TouchSpot spot)
{
    int dot = room->dot, wide = touch_spot_wide(spot) * dot, high = touch_spot_high(spot) * dot;
    int x = column_at(doing.prompt.x) - wide / 2, y = line_at(doing.prompt.y) - (doing.prompt.hangs ? 0 : high);
    int left = room->left + EDGE * dot, right = room->right - EDGE * dot - wide;
    int top = (int)nshvc_display_info().safe_top + EDGE * dot, bottom = room->bottom - EDGE * dot - high;

    return (TouchPlace){ x < left ? left : smaller(x, right), y < top ? top : smaller(y, bottom), wide, high };
}

/* A menu fills the middle of the picture, and the buttons are beside it: what leads back and makes less at the left,
   what goes on and makes more at the right. */
static void place_menu_spots(const Room *room, TouchPlace places[TOUCH_SPOTS])
{
    int dot = room->dot, left = room->left + EDGE * dot, right = room->right - EDGE * dot;
    int bottom = room->bottom - EDGE * dot, step = (FLAT + GAP) * dot;

    places[SPOT_BACK] = place_by_left(room, SPOT_BACK, left, bottom);
    places[SPOT_ERASE] = place_by_left(room, SPOT_ERASE, left, bottom);
    places[SPOT_LESS] = place_by_left(room, SPOT_LESS, left, bottom - step);
    places[SPOT_LESS_TEN] = place_by_left(room, SPOT_LESS_TEN, left, bottom - 2 * step);
    places[SPOT_DONE] = place_by_right(room, SPOT_DONE, right, bottom);
    places[SPOT_ALL] = place_by_right(room, SPOT_ALL, right, bottom);
    places[SPOT_ONE] = place_by_right(room, SPOT_ONE, right, bottom);
    places[SPOT_COSTS] = place_by_right(room, SPOT_COSTS, right, bottom);
    places[SPOT_MORE] = place_by_right(room, SPOT_MORE, right, bottom - step);
    places[SPOT_TYPE] = place_by_right(room, SPOT_TYPE, right, bottom - step);
    places[SPOT_MORE_TEN] = place_by_right(room, SPOT_MORE_TEN, right, bottom - 2 * step);
}

/* A battle's windows are at the foot of the picture, and it leaves them alone. The buttons stand in the ground beside
   them, or above them where there is too little room there. What leads back is at the left, under the one that is held to
   run. In a picture narrower than 4:3 all stand above the windows in one row, so that they cover little of the ground:
   from the left the one to run and what leads back, and what belongs to the open window at the right. */
static void place_battle_spots(const Room *room, TouchPlace places[TOUCH_SPOTS])
{
    enum { NEAR_EDGE = 2, WINDOWS_LEFT = 8, WINDOWS_TOP = 151 };
    static const TouchSpot in_corner[] = { SPOT_DEFEND, SPOT_ALL, SPOT_ONE, SPOT_STOP, SPOT_DONE, SPOT_NEXT };
    static const TouchSpot over_it[] = { SPOT_ROW, SPOT_ESPER, SPOT_HANDS, SPOT_STRIKE };
    bool upright = view.margin_rows > 0;
    int dot = room->dot, edge = (upright ? EDGE : NEAR_EDGE) * dot, left = room->left + edge;
    int right = room->right - edge, bottom = room->bottom - edge;

    if (column_at(WINDOWS_LEFT) < left + USUAL * dot) {
        bottom = line_at(WINDOWS_TOP + picture.lowered_by) - edge;
    }
    for (size_t i = 0; i < COUNT(in_corner); i++) {
        places[in_corner[i]] = place_by_right(room, in_corner[i], right, bottom);
    }
    for (size_t i = 0; i < COUNT(over_it); i++) {
        TouchPlace over = place_over(room, over_it[i], places, SPOT_DEFEND);

        places[over_it[i]] = upright ? place_by_right(room, over_it[i], right, bottom) : over;
    }
    places[SPOT_BACK] = place_by_left(room, SPOT_BACK, left, bottom);
    places[SPOT_RUN] = place_by_left(room, SPOT_RUN, left, places[SPOT_BACK].y - GAP * dot);
    if (upright) {
        places[SPOT_RUN] = place_by_left(room, SPOT_RUN, left, bottom);
        places[SPOT_BACK] = place_by_left(room, SPOT_BACK, left + places[SPOT_RUN].wide + GAP * dot, bottom);
        places[SPOT_ROW] = place_beside(room, SPOT_ROW, places, SPOT_DEFEND);
    }
}

/* Going on is under the right thumb, sliding beside it, and what ends the ride over them. */
static void place_ride_spots(const Room *room, TouchPlace places[TOUCH_SPOTS])
{
    int right = room->right - EDGE * room->dot, bottom = room->bottom - EDGE * room->dot;

    places[SPOT_FLY] = place_by_right(room, SPOT_FLY, right, bottom);
    places[SPOT_SLIDE] = place_beside(room, SPOT_SLIDE, places, SPOT_FLY);
    places[SPOT_LAND] = place_over(room, SPOT_LAND, places, SPOT_FLY);
    places[SPOT_DECK] = place_over(room, SPOT_DECK, places, SPOT_SLIDE);
    places[SPOT_RIDE] = place_by_right(room, SPOT_RIDE, right, bottom);
    places[SPOT_GET_OFF] = place_over(room, SPOT_GET_OFF, places, SPOT_RIDE);
}

static int pause_top(const Room *room)
{
    return (int)nshvc_display_info().safe_top + EDGE * room->dot;
}

int touch_rows_to_pause_end(void)
{
    Room room = find_room();

    return view_rows_of((float)(pause_top(&room) + PAUSE * room.dot - view.top));
}

int touch_rows_over_windows(void)
{
    return view_rows_of((float)((2 * EDGE + USUAL + CAPTION_BELOW) * find_room().dot));
}

/* On foot the hand, or the airship's button, is in the corner under the thumb; the menu and the saved games stand above
   it, always in the same place. Dashing is beside it, and the other party above that. The pause's button is in the upper
   left corner of the screen, whatever the game is doing. */
static void place_spots(const Room *room, TouchPlace places[TOUCH_SPOTS])
{
    int dot = room->dot, right = room->right - EDGE * dot, bottom = room->bottom - EDGE * dot;
    u64 there = doing.spots | SPOT_BIT(SPOT_PAUSE);

    places[SPOT_HAND] = place_by_right(room, SPOT_HAND, right, bottom);
    places[SPOT_BOARD] = place_by_right(room, SPOT_BOARD, right, bottom);
    places[SPOT_MENU] = place_over(room, SPOT_MENU, places, SPOT_BOARD);
    places[SPOT_SAVE] = place_over(room, SPOT_SAVE, places, SPOT_MENU);
    places[SPOT_DASH] = place_beside(room, SPOT_DASH, places, SPOT_HAND);
    places[SPOT_PARTY] = place_over(room, SPOT_PARTY, places, SPOT_DASH);
    places[SPOT_MAP] = place_by_right(room, SPOT_MAP, right, room->top + (EDGE + touch_spot_high(SPOT_MAP)) * dot);
    places[SPOT_PAUSE] = (TouchPlace){ room->left + EDGE * dot, pause_top(room), PAUSE * dot, PAUSE * dot };
    places[SPOT_NEXT] = place_by_right(room, SPOT_NEXT, right, bottom);
    places[SPOT_TALK] = prompt_place(room, SPOT_TALK);
    places[SPOT_OPEN] = prompt_place(room, SPOT_OPEN);
    place_ride_spots(room, places);
    if (doing.layout == TOUCH_BATTLE) {
        place_battle_spots(room, places);
    } else {
        place_menu_spots(room, places);
    }
    for (unsigned spot = 0; spot < TOUCH_SPOTS; spot++) {
        if (!(there >> spot & 1)) {
            places[spot] = (TouchPlace){ 0 };
        }
    }
}

static bool has_stick(void)
{
    return doing.layout == TOUCH_WALK || doing.layout == TOUCH_RIDE;
}

/* While no thumb is on it, it waits at the lower left. */
static TouchStick stick_at_rest(const Room *room)
{
    int middle = (EDGE + TOUCH_STICK / 2) * room->dot;
    float x = (float)(room->left + middle), y = (float)(room->bottom - middle);

    return (TouchStick){ .x = x, .y = y, .knob_x = x, .knob_y = y };
}

int touch_spot_places(TouchPlace places[TOUCH_SPOTS], TouchStick *shown)
{
    Room room = find_room();

    if (room.dot == 0) {
        return 0;
    }
    place_spots(&room, places);
    *shown = stick.held ? stick : stick_at_rest(&room);
    shown->there = has_stick();
    return room.dot;
}

/* ---- the stick ---- */

enum { STICK_REACH = (TOUCH_STICK - TOUCH_KNOB) / 2 };  /* dots: the ball stays inside the window */

static void move_stick(const Room *room, float x, float y)
{
    float reach = (float)(STICK_REACH * room->dot);
    float across = x - stick.x, down = y - stick.y, far = hypotf(across, down);

    if (far > reach) {
        stick.x += across * (far - reach) / far;
        stick.y += down * (far - reach) / far;
    }
    stick.knob_x = x;
    stick.knob_y = y;
}

enum { STICK_BEGINS = 9, STICK_ENDS = 6 };      /* dots from the middle */
enum { SIDEWAYS = 1u << ACTION_LEFT | 1u << ACTION_RIGHT, UPRIGHT = 1u << ACTION_UP | 1u << ACTION_DOWN };

/* One of the four ways. It is kept near the slanting lines between them, and near the middle, so that a thumb that
   trembles does not turn the party about. */
static u16 stick_points_one_way(const Room *room)
{
    const float kept = 1.4f;
    float across = stick.knob_x - stick.x, down = stick.knob_y - stick.y;
    float sideways = fabsf(across), upright = fabsf(down);

    if (fmaxf(sideways, upright) < (float)((stick.ways == 0 ? STICK_BEGINS : STICK_ENDS) * room->dot)) {
        return 0;
    }
    if (stick.ways != 0) {
        *(stick.ways & SIDEWAYS ? &sideways : &upright) *= kept;
    }
    if (sideways > upright) {
        return 1u << (across < 0 ? ACTION_LEFT : ACTION_RIGHT);
    }
    return 1u << (down < 0 ? ACTION_UP : ACTION_DOWN);
}

/* On a ride each axis counts for itself, but one that is far less than the other is not meant. All the way to a side is
   a quick turn. */
static u16 stick_points_two_ways(const Room *room)
{
    const float slant = 0.45f, all_the_way = 0.95f;
    float across = stick.knob_x - stick.x, down = stick.knob_y - stick.y;
    float sideways = fabsf(across), upright = fabsf(down);
    float least_across = (float)((stick.ways & SIDEWAYS ? STICK_ENDS : STICK_BEGINS) * room->dot);
    float least_down = (float)((stick.ways & UPRIGHT ? STICK_ENDS : STICK_BEGINS) * room->dot);
    u16 ways = 0;

    if (sideways >= least_across && sideways > slant * upright) {
        ways |= (u16)(1u << (across < 0 ? ACTION_LEFT : ACTION_RIGHT));
        if (sideways >= all_the_way * (float)(STICK_REACH * room->dot)) {
            ways |= (u16)(1u << (across < 0 ? ACTION_PREVIOUS : ACTION_NEXT));
        }
    }
    if (upright >= least_down && upright > slant * sideways) {
        ways |= (u16)(1u << (down < 0 ? ACTION_UP : ACTION_DOWN));
    }
    return ways;
}

static u16 stick_points(const Room *room)
{
    return doing.layout == TOUCH_RIDE ? stick_points_two_ways(room) : stick_points_one_way(room);
}

/* ---- the buttons ---- */

enum { MOMENT = 40, SHORTLY = 10 };     /* updates: a moment is more than a step on a tile takes */

/* What each does, how long a tap of it is kept in mind, whether the party stops for it, and whether it does it for as
   long as a finger is on it. A battle looks itself for its own (touch_tap). */
static const struct { Action action; u8 lasts; bool stops, as_long; } spot_works[TOUCH_SPOTS] = {
    [SPOT_HAND] = { ACTION_CONFIRM, SHORTLY, false, true }, [SPOT_BOARD] = { ACTION_CONFIRM, MOMENT, true, false },
    [SPOT_MENU] = { ACTION_MENU, MOMENT, true, false }, [SPOT_SAVE] = { ACTIONS, MOMENT, true, false },
    [SPOT_PARTY] = { ACTION_PARTY, MOMENT, true, false }, [SPOT_MAP] = { ACTION_MAP, MOMENT, false, false },
    [SPOT_DASH] = { ACTION_CANCEL, 0, false, true },
    [SPOT_TALK] = { ACTION_CONFIRM, SHORTLY, false, true }, [SPOT_OPEN] = { ACTION_CONFIRM, SHORTLY, false, true },
    [SPOT_PAUSE] = { ACTION_PAUSE, 0, false, false },
    [SPOT_NEXT] = { ACTION_CANCEL, 0, false, true },            /* a menu's notice; for a dialogue see came_down */
    [SPOT_BACK] = { ACTION_CANCEL, 0, false, true }, [SPOT_ERASE] = { ACTION_CANCEL, 0, false, true },
    [SPOT_DONE] = { ACTION_MAP, 0, false, true }, [SPOT_TYPE] = { ACTIONS, 0, false, false },
    [SPOT_COSTS] = { ACTION_PARTY, 0, false, true },
    [SPOT_ALL] = { ACTION_LEFT, 0, false, true }, [SPOT_ONE] = { ACTION_LEFT, 0, false, true },
    [SPOT_LESS] = { ACTION_LEFT, 0, false, true }, [SPOT_MORE] = { ACTION_RIGHT, 0, false, true },
    [SPOT_LESS_TEN] = { ACTION_DOWN, 0, false, true }, [SPOT_MORE_TEN] = { ACTION_UP, 0, false, true },
    [SPOT_FLY] = { ACTION_CONFIRM, SHORTLY, false, true }, [SPOT_SLIDE] = { ACTION_PARTY, SHORTLY, false, true },
    [SPOT_LAND] = { ACTION_CANCEL, SHORTLY, false, false }, [SPOT_DECK] = { ACTION_MENU, SHORTLY, false, false },
    [SPOT_RIDE] = { ACTION_CONFIRM, SHORTLY, false, true }, [SPOT_GET_OFF] = { ACTION_CANCEL, SHORTLY, false, false }
};

/* What a finger on a button holds. One that has gone meanwhile does nothing any more; but scripts on foot look for a
   button that is down, so there the hand's is as long as it is. Dash is only where it is offered: a finger may stay on
   it from one map to the world or to a scene. */
static u16 spot_holds(TouchSpot spot)
{
    if ((doing.layout != TOUCH_WALK || spot == SPOT_DASH) && !(doing.spots >> spot & 1)) {
        return 0;
    }
    if (doing.layout == TOUCH_BATTLE) {
        return 0;
    }
    if (spot == SPOT_DONE && doing.done_confirms) {
        return 1u << ACTION_CONFIRM;
    }
    return spot_works[spot].as_long ? (u16)(1u << spot_works[spot].action) : 0;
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
        bool shows_it = fingers[i].on == ON_SPOT || (fingers[i].on == ON_PICTURE && spot == SPOT_NEXT);

        if (shows_it && fingers[i].spot == spot) {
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

/* What a finger is on belongs to the controls that were there; only the thumbs stay on the stick and on Dash, for when
   the party can walk again. */
static void change_layout(TouchGame now)
{
    doing = now;
    forget_asked();
    give_point_up();
    for (unsigned i = 0; i < finger_count; i++) {
        bool dashes = fingers[i].on == ON_SPOT && fingers[i].spot == SPOT_DASH;

        if (fingers[i].on != ON_STICK && !dashes) {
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
        /* what they were for is being done */
        doing.spots &= ~(SPOT_BIT(SPOT_TALK) | SPOT_BIT(SPOT_OPEN) | SPOT_BIT(SPOT_NEXT));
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

const TouchGame *touch_doing(void)
{
    return &doing;
}

/* The game's dot under a place on the screen. */
static void find_dot(float x, float y, int *column, int *line)
{
    nshvc_display window = nshvc_display_info();
    float columns = (float)(SCREEN_WIDTH + 2 * view.margin), lines = (float)(SCREEN_LINES + 2 * view.margin_rows);

    *column = (int)floorf(x / (float)window.width * columns) - view.margin;
    *line = (int)floorf((y - (float)view.top) / (float)view.high * lines) - picture_rows_above();
}

static bool on_small_map(float x, float y)
{
    int column, line;

    find_dot(x, y, &column, &line);
    return doing.map.shown && column >= doing.map.x && column < doing.map.x + doing.map.side
        && line >= doing.map.y && line < doing.map.y + doing.map.side;
}

/* ---- what the fingers hold ---- */

/* The button that a place is on or right beside; TOUCH_SPOTS: none. */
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
        && y >= (float)(room->top + (EDGE + PAUSE) * room->dot);
}

static bool touches_picture_itself(void)
{
    return doing.layout == TOUCH_MENU || doing.layout == TOUCH_BATTLE;
}

static Finger came_down(const Room *room, int32_t id, float x, float y)
{
    Finger finger = { .id = id, .on = ON_NOTHING };
    TouchSpot spot = spot_at(room, x, y);

    if (spot == SPOT_PAUSE) {
        finger.on = ON_PAUSE;
    } else if (touches_picture_itself()) {
        finger.on = spot != TOUCH_SPOTS ? ON_SPOT : ON_PICTURE;
        finger.spot = spot;
        if (finger.on == ON_PICTURE) {
            point = (TouchPoint){ .number = (u8)(point.number + 1), .held = true };
            point_finger = id;
            point_new = true;
        } else {
            tap = (TouchTap){ .number = (u8)(tap.number + 1), .spot = spot };
            if (spot == SPOT_TYPE) {
                typing_switch_keyboard();
            }
        }
    } else if (!has_stick()) {
        finger.on = ON_PICTURE;         /* SPOT_NEXT too: it says what a touch anywhere does */
        finger.spot = spot;
        picture_tapped = true;
    } else if (spot != TOUCH_SPOTS) {
        finger.on = ON_SPOT;
        finger.spot = spot;
        ask(spot);
    } else if (on_small_map(x, y)) {
        ask(SPOT_MAP);
    } else if (!stick.held && on_stick_side(room, x, y)) {
        finger.on = ON_STICK;
        stick = (TouchStick){ .held = true, .x = x, .y = y, .knob_x = x, .knob_y = y };
    }
    return finger;
}

static u16 finger_holds(const Finger *finger, float x, float y)
{
    int column, line;

    switch (finger->on) {
    case ON_PAUSE:
        return 1u << ACTION_PAUSE;
    case ON_SPOT:
        return spot_holds(finger->spot);
    case ON_PICTURE:                    /* a menu, a battle, and a dialogue among answers look themselves for it */
        if (doing.choice || touches_picture_itself()) {
            return 0;
        }
        if (doing.layout == TOUCH_SIDES) {
            find_dot(x, y, &column, &line);
            return 1u << (column < SCREEN_WIDTH / 2 ? ACTION_LEFT : ACTION_RIGHT);
        }
        return 1u << ACTION_CONFIRM;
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

/* The line that a place on the picture stands for where some are seen further down (picture.lowered_by): their own there,
   and between them and those above none of either, but right below the last one that is still meant. */
static int line_meant(int line)
{
    enum { STILL_MEANT = 8, NOWHERE = -0x1000 };
    int first = picture.lowered_first;

    if (picture.lowered_by <= 0 || line < first) {
        return line;
    }
    if (line >= first + picture.lowered_by) {
        return line - picture.lowered_by;
    }
    return line < first + STILL_MEANT ? first - 1 : NOWHERE;
}

/* Where the finger on the picture is now; once it is gone it has been lifted where it was last. */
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
            if (point_new) {
                point_new = false;
                point_from = line;
            }
            point.held = true;
            point.column = (s16)column;
            point.line = (s16)line_meant(line);
            point.moved = (s16)(line - point_from);
        }
    }
}

TouchPoint touch_point(void)
{
    return point;
}

TouchTap touch_tap(void)
{
    return tap;
}

/* On a screen that has another size nothing is where it was, and neither is a finger that stayed on it: it does not
   count until it is lifted. */
static void follow_screen(void)
{
    nshvc_display window = nshvc_display_info();

    if (window.width <= 0 || window.height <= 0 || (window.width == screen_wide && window.height == screen_high)) {
        return;
    }
    if (screen_wide != 0) {
        touch_let_go();
    }
    screen_wide = window.width;
    screen_high = window.height;
}

void touch_read(const nshvc_input *input)
{
    Finger now[FINGERS];
    unsigned count = 0;
    bool on_stick = false, shown = shows;
    Room room = find_room();
    bool there = room.dot != 0;

    tapped = false;
    picture_tapped = false;
    follow_screen();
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
                finger = came_down(&room, finger.id, x, y);
            }
        }
        if (finger.on == ON_STICK) {
            on_stick = true;
            move_stick(&room, x, y);
            stick.ways = stick_points(&room);
        }
        finger.holds = there ? finger_holds(&finger, x, y) : 0;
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
    stick.ways = 0;
    forget_asked();
    give_point_up();
    tap.spot = TOUCH_SPOTS;             /* a battle that has not looked at it yet, or looks again, finds none */
}

u16 touch_held(void)
{
    bool stops = asked.left != 0 && spot_works[asked.spot].stops;
    u16 holds = asked_holds();

    if (has_stick() && !stops) {
        holds |= stick.ways;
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
