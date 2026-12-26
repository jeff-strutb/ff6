/*
 * touch_draw.c: the touch controls over the picture (touch.h). Each is a window in the player's own design and colours
 * with one of the game's own pictures on it (touch_art.h), in dots as large as each other: each a square of whole
 * pixels. What is not held lets a little of the game through.
 *
 * Nothing here is the game's state (NOT_STATE in CMakeLists.txt).
 */
#include <stdlib.h>
#include <string.h>

#include "input/touch.h"
#include "input/touch_art.h"
#include "system/game.h"

enum { FIRST_OVERLAY = 1 };             /* the pause screen has the one before */
#define SEEN_THROUGH 0.85f

/* All that is drawn; a later one lies over those before it. */
enum { DRAWN_STICK, DRAWN_KNOB, DRAWN_SPOTS /* by TouchSpot */, DRAWN = DRAWN_SPOTS + TOUCH_SPOTS };

typedef struct Control {
    nshvc_image image;
    int wide, high;                     /* the image's pixels; the control takes the upper left of them */
    TouchLook look;                     /* what it was drawn from; dot 0: it has not been */
    float left, top;                    /* on the screen */
    float alpha;
} Control;

static Control controls[DRAWN];
static unsigned shown;                  /* overlays in use, from FIRST_OVERLAY on */
static u32 clock_now;                   /* draws */

/* ---- the pictures ---- */

static void find_size(unsigned which, int *wide, int *high)
{
    if (which >= DRAWN_SPOTS) {
        *wide = touch_spot_wide((TouchSpot)(which - DRAWN_SPOTS));
        *high = touch_spot_high((TouchSpot)(which - DRAWN_SPOTS));
    } else {
        *wide = *high = which == DRAWN_STICK ? TOUCH_STICK : TOUCH_KNOB;
    }
}

/* Every dot a square of pixels. An image that was made larger stays, and the rest of it is see-through. */
static bool enlarge(const ArtScreen *screen, Control *control, int dots_wide, int dots_high, int dot)
{
    int wide = dots_wide * dot, high = dots_high * dot;
    u32 *pixels;

    if (wide > control->wide || high > control->high) {
        nshvc_image image;

        wide = wide > control->wide ? wide : control->wide;
        high = high > control->high ? high : control->high;
        image = nshvc_image_create((u32)wide, (u32)high, NSHVC_IMAGE_RGBA);
        if (image.id == 0) {
            return false;
        }
        control->image = image;
        control->wide = wide;
        control->high = high;
    }
    pixels = calloc((size_t)control->wide * (size_t)control->high, sizeof *pixels);
    if (pixels == NULL) {
        return false;
    }
    for (int y = 0; y < dots_high * dot; y++) {
        for (int x = 0; x < dots_wide * dot; x++) {
            pixels[y * control->wide + x] = screen->dots[TOUCH_ART_Y + y / dot][TOUCH_ART_X + x / dot];
        }
    }
    nshvc_image_write(control->image, pixels);
    free(pixels);
    return true;
}

/* What is on a button besides its window goes by what the game is doing. */
static void look_at_spot(TouchSpot spot, TouchLook *look)
{
    const TouchGame *now = touch_doing();

    look->held = touch_spot_held(spot) && spot != SPOT_TALK && spot != SPOT_OPEN;
    look->beat = touch_art_beat(spot, look->held, clock_now);
    switch (spot) {
    case SPOT_HAND:
        look->figure = now->faced;
        look->opens = (now->spots & SPOT_BIT(SPOT_OPEN)) != 0;
        if (!look->figure.there) {
            look->beat = 0;
        }
        break;
    case SPOT_OPEN:
        look->opens = !now->prompt.hangs;
        break;
    case SPOT_PARTY:
        look->figure = now->next_leader;
        break;
    case SPOT_MENU:
    case SPOT_DASH:
    case SPOT_RUN:
    case SPOT_ROW:
    case SPOT_DECK:
    case SPOT_GET_OFF:
        look->figure = now->leader;
        look->figure.pose = 0;          /* these have poses of their own */
        break;
    case SPOT_STOP:
        look->reels = now->reels;
        break;
    case SPOT_MAP:
    case SPOT_BOARD:
    case SPOT_FLY:
    case SPOT_SLIDE:
    case SPOT_LAND:
        look->world = now->world;
        break;
    default:
        break;
    }
}

static TouchLook look_at(unsigned which, const TouchStick *stick, int dot)
{
    const Settings *settings = &game.settings;
    TouchLook look;

    memset(&look, 0, sizeof look);      /* all of it, as it is compared byte for byte */
    look.dot = dot;
    look.japanese = JP;
    look.design = settings->window_design;
    look.text = settings->text_colour;
    memcpy(look.colours, settings->window_colours[settings->window_design], sizeof look.colours);
    if (which == DRAWN_STICK) {
        look.ways = stick->held ? stick->ways : 0;
    } else if (which == DRAWN_KNOB) {
        look.held = stick->held;
    } else {
        look_at_spot((TouchSpot)(which - DRAWN_SPOTS), &look);
    }
    return look;
}

/* It is drawn anew only when something it shows has changed. */
static bool draw_control(unsigned which, const TouchStick *stick, int dot)
{
    static ArtScreen screen;
    Control *control = &controls[which];
    TouchLook look = look_at(which, stick, dot);
    int wide, high;

    if (memcmp(&look, &control->look, sizeof look) == 0) {
        return true;
    }
    art_clear(&screen);
    if (which == DRAWN_STICK) {
        touch_art_stick(&screen, &look);
    } else if (which == DRAWN_KNOB) {
        touch_art_knob(&screen, &look);
    } else {
        touch_art_spot(&screen, (TouchSpot)(which - DRAWN_SPOTS), &look);
    }
    find_size(which, &wide, &high);
    if (!enlarge(&screen, control, wide, high, dot)) {
        return false;
    }
    control->look = look;
    return true;
}

/* ---- on the screen ---- */

/* In the next overlay. There are never nearly as many at once as there is room for. */
static void lay(const Control *control)
{
    float right = control->left + (float)control->wide, bottom = control->top + (float)control->high;

    if (FIRST_OVERLAY + shown >= NSHVC_OVERLAYS) {
        return;
    }
    nshvc_overlay_set(FIRST_OVERLAY + shown, control->image,
                      (const float[]){ control->left, control->top, right, control->top, control->left, bottom },
                      control->alpha);
    shown++;
}

/* By its upper left corner, on a whole pixel, so that its dots stay as sharp as the others'. */
static bool find_place(unsigned which, const TouchPlace places[TOUCH_SPOTS], const TouchStick *stick, int dot,
                       Control *control)
{
    if (which >= DRAWN_SPOTS) {
        const TouchPlace *place = &places[which - DRAWN_SPOTS];

        if (place->wide == 0) {
            return false;
        }
        control->left = (float)place->x;
        control->top = (float)place->y;
        return true;
    }
    if (!stick->there) {
        return false;
    }
    if (which == DRAWN_STICK) {
        control->left = (float)((int)stick->x - TOUCH_STICK * dot / 2);
        control->top = (float)((int)stick->y - TOUCH_STICK * dot / 2);
    } else {
        control->left = (float)((int)stick->knob_x - TOUCH_KNOB * dot / 2);
        control->top = (float)((int)stick->knob_y - TOUCH_KNOB * dot / 2);
    }
    return true;
}

static float full_alpha(unsigned which, const TouchStick *stick)
{
    if (which >= DRAWN_SPOTS) {
        return touch_spot_held((TouchSpot)(which - DRAWN_SPOTS)) ? 1 : SEEN_THROUGH;
    }
    return which == DRAWN_KNOB && stick->held ? 1 : SEEN_THROUGH;
}

/* A control comes at once and goes in a few draws, so that one that is needed again right away does not flicker. */
static void show_all(const TouchPlace places[TOUCH_SPOTS], const TouchStick *stick, int dot)
{
    const float step = 1.0f / 8;

    for (unsigned which = 0; which < DRAWN; which++) {
        Control *control = &controls[which];

        if (find_place(which, places, stick, dot, control) && draw_control(which, stick, dot)) {
            control->alpha = full_alpha(which, stick);
        } else {
            control->alpha = control->alpha > step && control->look.dot == dot ? control->alpha - step : 0;
        }
        if (control->alpha > 0) {
            lay(control);
        }
    }
}

static void hide_all(void)
{
    for (unsigned which = 0; which < DRAWN; which++) {
        controls[which].alpha = 0;
    }
}

void touch_draw(bool show)
{
    TouchPlace places[TOUCH_SPOTS];
    TouchStick stick;
    unsigned before = shown;
    int dot = show ? touch_spot_places(places, &stick) : 0;

    clock_now++;
    shown = 0;
    if (dot != 0) {
        show_all(places, &stick, dot);
    } else {
        hide_all();
    }
    for (unsigned i = shown; i < before; i++) {
        nshvc_overlay_set(FIRST_OVERLAY + i, (nshvc_image){ 0 }, NULL, 0);
    }
}
