/*
 * touch_draw.c: the touch controls over the picture (touch.h). Each is a small window in the player's own design and
 * colours with the menus' letters, their hand or an arrow on it, drawn as the pause screen is (pause/pause_art.h): the
 * game's own dots, each a square of whole pixels. What is not held lets the picture through.
 *
 * Nothing here is the game's state (NOT_STATE in CMakeLists.txt).
 */
#include <stdlib.h>
#include <string.h>

#include "input/touch.h"
#include "pause/pause_art.h"
#include "system/game.h"

enum { FIRST_OVERLAY = 1 };             /* the pause screen has the one before */
#define SEEN_THROUGH 0.6f

/* All that is drawn; a later one lies over those before it. */
enum {
    DRAWN_STICK = TOUCH_BUTTONS,        /* after the pad's, by Action */
    DRAWN_KNOB,
    DRAWN_SPOTS,                        /* by TouchSpot */
    DRAWN = DRAWN_SPOTS + TOUCH_SPOTS
};

/* The pad is never there with the rest, so these have the same overlays. */
static unsigned overlay_of(unsigned which)
{
    return FIRST_OVERLAY + (which < TOUCH_BUTTONS ? which : which - TOUCH_BUTTONS);
}
_Static_assert(FIRST_OVERLAY + DRAWN - TOUCH_BUTTONS <= NSHVC_OVERLAYS, "an overlay for each");

/* Each one's window on the screen they are drawn on, in tiles: one screen for the pad, one for what there is on foot,
   one for the menus' buttons. They lie close together, so that all have much the same light, and are as large as
   touch.h has them. */
enum { STICK_TILES = TOUCH_STICK / LETTER_DOTS, KNOB_TILES = TOUCH_KNOB / LETTER_DOTS };
enum { HAND_TILES = TOUCH_HAND / LETTER_DOTS, PAUSE_TILES = TOUCH_PAUSE / LETTER_DOTS, SECOND_ROW = 8 + HAND_TILES };
enum { THIRD_ROW = SECOND_ROW + TOUCH_WORD_ROWS + 2, PROMPT_ROWS = TOUCH_PROMPT_HIGH / LETTER_DOTS - 2 };
enum { MENU_SECOND_ROW = 8 + TOUCH_WORD_ROWS + 2 };
static const struct { MenuBox box; const char *text; } looks[DRAWN] = {
    [ACTION_UP] = { { 0, 8, 1, 1 }, NULL },        [ACTION_DOWN] = { { 3, 8, 1, 1 }, NULL },
    [ACTION_LEFT] = { { 6, 8, 1, 1 }, NULL },      [ACTION_RIGHT] = { { 9, 8, 1, 1 }, NULL },
    [ACTION_CONFIRM] = { { 12, 8, 1, 1 }, "A" },   [ACTION_CANCEL] = { { 15, 8, 1, 1 }, "B" },
    [ACTION_MENU] = { { 18, 8, 1, 1 }, "X" },      [ACTION_PARTY] = { { 21, 8, 1, 1 }, "Y" },
    [ACTION_PREVIOUS] = { { 24, 8, 2, 1 }, "L" },  [ACTION_NEXT] = { { 28, 8, 2, 1 }, "R" },
    [ACTION_MAP] = { { 0, 11, 5, 1 }, "START" },   [ACTION_PAUSE] = { { 7, 11, 5, 1 }, "PAUSE" },

    [DRAWN_STICK] = { { 0, 8, STICK_TILES - 2, STICK_TILES - 2 }, NULL },
    [DRAWN_KNOB] = { { 9, 8, KNOB_TILES - 2, KNOB_TILES - 2 }, NULL },
    [DRAWN_SPOTS + SPOT_HAND] = { { 12, 8, HAND_TILES - 2, HAND_TILES - 2 }, NULL },
    [DRAWN_SPOTS + SPOT_PAUSE] = { { 16, 8, PAUSE_TILES - 2, PAUSE_TILES - 2 }, NULL },
    [DRAWN_SPOTS + SPOT_BOARD] = { { 19, 8, VER(5, 2), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_MENU] = { { 26, 8, 4, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_SAVE] = { { 9, SECOND_ROW, VER(4, 3), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_PARTY] = { { 15, SECOND_ROW, VER(5, 4), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_MAP] = { { 22, SECOND_ROW, 3, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_TALK] = { { 9, THIRD_ROW, VER(4, 3), PROMPT_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_OPEN] = { { 15, THIRD_ROW, VER(4, 3), PROMPT_ROWS }, NULL },

    [DRAWN_SPOTS + SPOT_BACK] = { { 0, 8, VER(4, 3), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_DONE] = { { 6, 8, VER(4, 3), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_ERASE] = { { 12, 8, VER(5, 2), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_ALL] = { { 19, 8, VER(3, 4), TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_ONE] = { { 25, 8, 3, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_COSTS] = { { 0, MENU_SECOND_ROW, 2, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_LESS] = { { 4, MENU_SECOND_ROW, 1, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_MORE] = { { 7, MENU_SECOND_ROW, 1, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_LESS_TEN] = { { 10, MENU_SECOND_ROW, 3, TOUCH_WORD_ROWS }, NULL },
    [DRAWN_SPOTS + SPOT_MORE_TEN] = { { 15, MENU_SECOND_ROW, 3, TOUCH_WORD_ROWS }, NULL }
};

typedef struct ButtonImage {
    nshvc_image image;
    int wide, high;                     /* the image's pixels; the window takes the upper left of them */
    bool drawn;                         /* on the screen now */
} ButtonImage;

/* What the pictures were made from. */
typedef struct Made {
    int dot;
    u8 design;
    u16 text, colours[7];
} Made;

static ButtonImage pictures[DRAWN];
static Made made;

/* ---- the pictures ---- */

static void draw_pad(ArtScreen *screen)
{
    art_clear(screen);
    for (unsigned i = 0; i < TOUCH_BUTTONS; i++) {
        const MenuBox *box = &looks[i].box;
        int x = (box->x + 1) * LETTER_DOTS, y = (box->y + 1) * LETTER_DOTS;

        art_window(screen, box, 0);
        if (looks[i].text == NULL) {
            art_arrow(screen, x, y, (ArtWay)(i - ACTION_UP));
        } else {
            x += (box->width - (int)strlen(looks[i].text)) * LETTER_DOTS / 2;
            art_text(screen, x, y, looks[i].text, LETTERS_WHITE);
        }
    }
}

/* The stick's window has an arrow at the middle of each side, and the thumb's goes about among them. */
static void draw_stick(ArtScreen *screen)
{
    const MenuBox *box = &looks[DRAWN_STICK].box;
    int left = box->x * LETTER_DOTS, top = box->y * LETTER_DOTS;
    int middle = (TOUCH_STICK - LETTER_DOTS) / 2, first = LETTER_DOTS, last = TOUCH_STICK - 2 * LETTER_DOTS;

    art_window(screen, box, 0);
    art_arrow(screen, left + middle, top + first, WAY_UP);
    art_arrow(screen, left + middle, top + last, WAY_DOWN);
    art_arrow(screen, left + first, top + middle, WAY_LEFT);
    art_arrow(screen, left + last, top + middle, WAY_RIGHT);
    art_window(screen, &looks[DRAWN_KNOB].box, 0);
}

static void draw_spots(ArtScreen *screen, unsigned first, unsigned end)
{
    for (unsigned spot = first; spot < end; spot++) {
        const MenuBox *box = &looks[DRAWN_SPOTS + spot].box;
        int x = (box->x + 1) * LETTER_DOTS, y = (box->y + 1) * LETTER_DOTS;

        art_window(screen, box, 0);
        if (spot == SPOT_HAND) {        /* two letters wide, and drawn from where the text would begin */
            art_hand(screen, x + 2 * LETTER_DOTS, y + 1);
        } else if (spot == SPOT_PAUSE) {
            art_pause(screen, x, y);
        } else {                        /* on the last row: the marks of the kana stand over it */
            art_text(screen, x, y + (box->height - 1) * LETTER_DOTS, touch_spot_words[spot], LETTERS_WHITE);
        }
    }
}

/* One window as an image, every dot a square of pixels. An image that was made larger stays, and the rest of it is
   see-through. */
static bool enlarge(const ArtScreen *screen, unsigned which, int dot)
{
    const MenuBox *box = &looks[which].box;
    ButtonImage *picture = &pictures[which];
    int wide = (box->width + 2) * LETTER_DOTS * dot, high = (box->height + 2) * LETTER_DOTS * dot;
    u32 *pixels;

    if (wide > picture->wide || high > picture->high) {
        nshvc_image image = nshvc_image_create((u32)wide, (u32)high, NSHVC_IMAGE_RGBA);

        if (image.id == 0) {
            return false;
        }
        picture->image = image;
        picture->wide = wide;
        picture->high = high;
    }
    pixels = calloc((size_t)picture->wide * (size_t)picture->high, sizeof *pixels);
    if (pixels == NULL) {
        return false;
    }
    for (int y = 0; y < high; y++) {
        for (int x = 0; x < wide; x++) {
            int line = box->y * LETTER_DOTS + y / dot, across = box->x * LETTER_DOTS + x / dot;

            pixels[y * picture->wide + x] = screen->dots[line][across];
        }
    }
    nshvc_image_write(picture->image, pixels);
    free(pixels);
    return true;
}

/* They are made anew when the player has chosen another design or colour, or the screen another size of them. */
static bool follow_settings(int dot)
{
    static ArtScreen screen;
    const Settings *settings = &game.settings;
    Made now;

    memset(&now, 0, sizeof now);
    now.dot = dot;
    now.design = settings->window_design;
    now.text = settings->text_colour;
    memcpy(now.colours, settings->window_colours[settings->window_design], sizeof now.colours);
    if (memcmp(&now, &made, sizeof now) == 0) {
        return true;
    }
    draw_pad(&screen);
    for (unsigned i = 0; i < DRAWN; i++) {
        if (i == TOUCH_BUTTONS) {
            art_clear(&screen);
            draw_stick(&screen);
            draw_spots(&screen, 0, SPOT_BACK);
        } else if (i == DRAWN_SPOTS + SPOT_BACK) {
            art_clear(&screen);
            draw_spots(&screen, SPOT_BACK, TOUCH_SPOTS);
        }
        if (!enlarge(&screen, i, dot)) {
            return false;
        }
    }
    made = now;
    return true;
}

/* ---- on the screen ---- */

static void show_at(unsigned which, float left, float top, bool held)
{
    ButtonImage *picture = &pictures[which];

    nshvc_overlay_set(overlay_of(which), picture->image,
                      (const float[]){ left, top, left + (float)picture->wide, top, left, top + (float)picture->high },
                      held ? 1 : SEEN_THROUGH);
    picture->drawn = true;
}

static void put_away(unsigned which)
{
    if (pictures[which].drawn) {
        nshvc_overlay_set(overlay_of(which), (nshvc_image){ 0 }, NULL, 0);
        pictures[which].drawn = false;
    }
}

static void put_away_from(unsigned first, unsigned end)
{
    for (unsigned i = first; i < end; i++) {
        put_away(i);
    }
}

static void show_pad(const TouchButton places[TOUCH_BUTTONS])
{
    u16 held = touch_held();

    put_away_from(TOUCH_BUTTONS, DRAWN);
    for (unsigned i = 0; i < TOUCH_BUTTONS; i++) {
        show_at(i, (float)places[i].x, (float)places[i].y, held >> i & 1);
    }
}

/* A window by its middle, on a whole pixel, so that its dots stay as sharp as the others'. */
static void show_about(unsigned which, float x, float y, int side, bool held)
{
    show_at(which, (float)((int)x - side / 2), (float)((int)y - side / 2), held);
}

static void show_spots(const TouchPlace places[TOUCH_SPOTS], const TouchStick *stick, int dot)
{
    put_away_from(0, TOUCH_BUTTONS);
    if (stick->there) {
        show_about(DRAWN_STICK, stick->x, stick->y, TOUCH_STICK * dot, false);
        show_about(DRAWN_KNOB, stick->knob_x, stick->knob_y, TOUCH_KNOB * dot, stick->held);
    } else {
        put_away_from(DRAWN_STICK, DRAWN_SPOTS);
    }
    for (unsigned spot = 0; spot < TOUCH_SPOTS; spot++) {
        if (places[spot].wide != 0) {
            show_at(DRAWN_SPOTS + spot, (float)places[spot].x, (float)places[spot].y, touch_spot_held((TouchSpot)spot));
        } else {
            put_away(DRAWN_SPOTS + spot);
        }
    }
}

void touch_draw(bool show)
{
    TouchButton pad[TOUCH_BUTTONS];
    TouchPlace spots[TOUCH_SPOTS];
    TouchStick stick;
    bool is_pad = touch_layout() == TOUCH_PAD;
    int dot = !show ? 0 : is_pad ? touch_places(pad) : touch_spot_places(spots, &stick);

    if (dot == 0 || !follow_settings(dot)) {
        put_away_from(0, DRAWN);
    } else if (is_pad) {
        show_pad(pad);
    } else {
        show_spots(spots, &stick, dot);
    }
}
