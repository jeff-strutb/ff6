/* touch.c: which controls the fingers hold, and where the controls are (touch.h). */
#include <math.h>

#include "input/touch.h"
#include "system/settings.h"

enum { FINGERS = COUNT(((nshvc_input *)0)->touch) };

/* What a finger is on. It keeps to the cross it came down on wherever it goes, and slides from one button to the next,
   but not to the pause screen. */
typedef enum FingerOn { ON_NOTHING, ON_CROSS, ON_BUTTONS, ON_PAUSE } FingerOn;
typedef struct Finger {
    int32_t id;
    FingerOn on;
    u16 holds;                          /* a bit for each Action */
} Finger;

static Finger fingers[FINGERS];
static unsigned finger_count;
static bool shows, was_read;
static bool tapped;
static float tap_x, tap_y;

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

int touch_places(TouchButton places[TOUCH_BUTTONS])
{
    nshvc_display window = nshvc_display_info();
    int left = (int)window.safe_left, top = (int)window.safe_top;
    int right = window.width - (int)window.safe_right, bottom = window.height - (int)window.safe_bottom;
    int dot = smaller((right - left) / ALL_WIDE, (bottom - top) / ALL_HIGH);
    int most = (int)(DOT_MOST * (window.scale > 0 ? window.scale : 1));

    dot = smaller(dot, most > 1 ? most : 1);
    if (dot <= 0) {
        return 0;
    }
    /* A screen held upright has the upper ones right above the others, within reach. */
    if (bottom - top > right - left) {
        top = bottom - ALL_HIGH * dot;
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

static bool on_cross(const TouchButton places[TOUCH_BUTTONS], float x, float y)
{
    float reach = (float)places[ACTION_LEFT].wide / 4;

    return x >= (float)places[ACTION_LEFT].x - reach && y >= (float)places[ACTION_UP].y - reach
        && x < (float)(places[ACTION_RIGHT].x + places[ACTION_RIGHT].wide) + reach
        && y < (float)(places[ACTION_DOWN].y + places[ACTION_DOWN].high) + reach;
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

static u16 finger_holds(const TouchButton places[TOUCH_BUTTONS], FingerOn on, float x, float y)
{
    Action button;

    switch (on) {
    case ON_CROSS:
        return cross_at(places, x, y);
    case ON_BUTTONS:
        button = button_at(places, x, y);
        return button == ACTIONS || button == ACTION_PAUSE ? 0 : (u16)(1u << button);
    case ON_PAUSE:
        return 1u << ACTION_PAUSE;
    default:
        return 0;
    }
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

void touch_read(const nshvc_input *input)
{
    TouchButton places[TOUCH_BUTTONS];
    Finger now[FINGERS];
    unsigned count = 0;
    bool room, shown = shows;

    tapped = false;
    if (!was_read) {
        was_read = true;
        shows = !settings_has_window();
    }
    if (input->touches == 0) {
        finger_count = 0;
        return;
    }
    room = touch_places(places) != 0;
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
            if (room && shown) {
                finger = came_down(places, finger.id, x, y);
            }
        }
        finger.holds = room ? finger_holds(places, finger.on, x, y) : 0;
        now[count++] = finger;
    }
    for (unsigned i = 0; i < count; i++) {
        fingers[i] = now[i];
    }
    finger_count = count;
}

void touch_let_go(void)
{
    for (unsigned i = 0; i < finger_count; i++) {
        fingers[i].on = ON_NOTHING;
        fingers[i].holds = 0;
    }
}

u16 touch_held(void)
{
    u16 holds = 0;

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
