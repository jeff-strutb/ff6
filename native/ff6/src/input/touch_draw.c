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
enum { DRAWN_STICK, DRAWN_KNOB, DRAWN_SPOTS /* by TouchSpot */, DRAWN = DRAWN_SPOTS + TOUCH_SPOTS };

/* Each one's window on the screen they are drawn on, in tiles: one screen for what there is on foot, one for the menus'
   buttons, one for a battle's and the rides'. They lie close together, so that all have much the same light, and are as
   large as touch.h has them. */
enum { STICK_TILES = TOUCH_STICK / LETTER_DOTS, KNOB_TILES = TOUCH_KNOB / LETTER_DOTS };
enum { HAND_TILES = TOUCH_HAND / LETTER_DOTS, PAUSE_TILES = TOUCH_PAUSE / LETTER_DOTS, SECOND_ROW = 8 + HAND_TILES };
enum { THIRD_ROW = SECOND_ROW + TOUCH_WORD_ROWS + 2, PROMPT_ROWS = TOUCH_PROMPT_HIGH / LETTER_DOTS - 2 };
enum { WORDS_SECOND_ROW = 8 + TOUCH_WORD_ROWS + 2, WORDS_THIRD_ROW = WORDS_SECOND_ROW + TOUCH_WORD_ROWS + 2 };
#define WORD(column, row, letters) { column, row, letters, TOUCH_WORD_ROWS }
static const MenuBox boxes[DRAWN] = {
    [DRAWN_STICK] = { 0, 8, STICK_TILES - 2, STICK_TILES - 2 },
    [DRAWN_KNOB] = { 9, 8, KNOB_TILES - 2, KNOB_TILES - 2 },
    [DRAWN_SPOTS + SPOT_HAND] = { 12, 8, HAND_TILES - 2, HAND_TILES - 2 },
    [DRAWN_SPOTS + SPOT_PAUSE] = { 16, 8, PAUSE_TILES - 2, PAUSE_TILES - 2 },
    [DRAWN_SPOTS + SPOT_BOARD] = WORD(19, 8, VER(5, 2)),
    [DRAWN_SPOTS + SPOT_MENU] = WORD(26, 8, 4),
    [DRAWN_SPOTS + SPOT_SAVE] = WORD(9, SECOND_ROW, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_PARTY] = WORD(15, SECOND_ROW, VER(5, 4)),
    [DRAWN_SPOTS + SPOT_MAP] = WORD(22, SECOND_ROW, 3),
    [DRAWN_SPOTS + SPOT_TALK] = { 9, THIRD_ROW, VER(4, 3), PROMPT_ROWS },
    [DRAWN_SPOTS + SPOT_OPEN] = { 15, THIRD_ROW, VER(4, 3), PROMPT_ROWS },
    [DRAWN_SPOTS + SPOT_NEXT] = { 22, THIRD_ROW, HAND_TILES - 2, HAND_TILES - 2 },
    [DRAWN_SPOTS + SPOT_DASH] = WORD(26, THIRD_ROW, 4),

    [DRAWN_SPOTS + SPOT_BACK] = WORD(0, 8, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_DONE] = WORD(6, 8, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_ERASE] = WORD(12, 8, VER(5, 2)),
    [DRAWN_SPOTS + SPOT_ALL] = WORD(19, 8, VER(3, 4)),
    [DRAWN_SPOTS + SPOT_ONE] = WORD(25, 8, 3),
    [DRAWN_SPOTS + SPOT_COSTS] = WORD(0, WORDS_SECOND_ROW, 2),
    [DRAWN_SPOTS + SPOT_LESS] = WORD(4, WORDS_SECOND_ROW, 1),
    [DRAWN_SPOTS + SPOT_MORE] = WORD(7, WORDS_SECOND_ROW, 1),
    [DRAWN_SPOTS + SPOT_LESS_TEN] = WORD(10, WORDS_SECOND_ROW, 3),
    [DRAWN_SPOTS + SPOT_MORE_TEN] = WORD(15, WORDS_SECOND_ROW, 3),
    [DRAWN_SPOTS + SPOT_TYPE] = WORD(20, WORDS_SECOND_ROW, 4),

    [DRAWN_SPOTS + SPOT_RUN] = WORD(0, 8, 3),
    [DRAWN_SPOTS + SPOT_ROW] = WORD(6, 8, VER(3, 4)),
    [DRAWN_SPOTS + SPOT_DEFEND] = WORD(12, 8, 4),
    [DRAWN_SPOTS + SPOT_STOP] = WORD(19, 8, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_FLY] = WORD(26, 8, VER(3, 2)),
    [DRAWN_SPOTS + SPOT_STRIKE] = WORD(0, WORDS_SECOND_ROW, VER(6, 3)),
    [DRAWN_SPOTS + SPOT_ESPER] = WORD(9, WORDS_SECOND_ROW, 5),
    [DRAWN_SPOTS + SPOT_HANDS] = WORD(17, WORDS_SECOND_ROW, VER(5, 3)),
    [DRAWN_SPOTS + SPOT_LAND] = WORD(25, WORDS_SECOND_ROW, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_SLIDE] = WORD(0, WORDS_THIRD_ROW, VER(5, 4)),
    [DRAWN_SPOTS + SPOT_DECK] = WORD(8, WORDS_THIRD_ROW, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_RIDE] = WORD(15, WORDS_THIRD_ROW, VER(4, 3)),
    [DRAWN_SPOTS + SPOT_GET_OFF] = WORD(22, WORDS_THIRD_ROW, VER(7, 3))
};

typedef struct ButtonImage {
    nshvc_image image;
    int wide, high;                     /* the image's pixels; the window takes the upper left of them */
} ButtonImage;

/* What the pictures were made from. */
typedef struct Made {
    int dot;
    u8 design;
    u16 text, colours[7];
} Made;

static ButtonImage pictures[DRAWN];
static Made made;
static unsigned shown;                  /* overlays in use, from FIRST_OVERLAY on */

/* ---- the pictures ---- */

/* The first design's border is round, and its corners have three dots of the ground outside it. In a menu they go on in
   the ground beside the window; a button stands alone, so there they are see-through. The other designs are square. */
static void draw_window(ArtScreen *screen, const MenuBox *box)
{
    enum { ROUND_DESIGN = 0 };
    static const struct { u8 x, y; } outside[] = { { 0, 0 }, { 1, 0 }, { 0, 1 } };
    int left = box->x * LETTER_DOTS, right = left + (box->width + 2) * LETTER_DOTS - 1;
    int top = box->y * LETTER_DOTS, bottom = top + (box->height + 2) * LETTER_DOTS - 1;

    art_window(screen, box, 0);
    if (game.settings.window_design != ROUND_DESIGN) {
        return;
    }
    for (size_t i = 0; i < COUNT(outside); i++) {
        int x = outside[i].x, y = outside[i].y;

        screen->dots[top + y][left + x] = screen->dots[top + y][right - x] = 0;
        screen->dots[bottom - y][left + x] = screen->dots[bottom - y][right - x] = 0;
    }
}

/* The stick's window has an arrow at the middle of each side, and the thumb's goes about among them. */
static void draw_stick(ArtScreen *screen)
{
    const MenuBox *box = &boxes[DRAWN_STICK];
    int left = box->x * LETTER_DOTS, top = box->y * LETTER_DOTS;
    int middle = (TOUCH_STICK - LETTER_DOTS) / 2, first = LETTER_DOTS, last = TOUCH_STICK - 2 * LETTER_DOTS;

    draw_window(screen, box);
    art_arrow(screen, left + middle, top + first, WAY_UP);
    art_arrow(screen, left + middle, top + last, WAY_DOWN);
    art_arrow(screen, left + first, top + middle, WAY_LEFT);
    art_arrow(screen, left + last, top + middle, WAY_RIGHT);
    draw_window(screen, &boxes[DRAWN_KNOB]);
}

static void draw_spots(ArtScreen *screen, unsigned first, unsigned end)
{
    for (unsigned spot = first; spot < end; spot++) {
        const MenuBox *box = &boxes[DRAWN_SPOTS + spot];
        int x = (box->x + 1) * LETTER_DOTS, y = (box->y + 1) * LETTER_DOTS;

        draw_window(screen, box);
        if (spot == SPOT_HAND) {        /* two letters wide, and drawn from where the text would begin */
            art_hand(screen, x + 2 * LETTER_DOTS, y + 1);
        } else if (spot == SPOT_PAUSE) {
            art_pause(screen, x, y);
        } else if (spot == SPOT_NEXT) {
            art_next(screen, x, y);
        } else {                        /* on the last row: the marks of the kana stand over it */
            art_text(screen, x, y + (box->height - 1) * LETTER_DOTS, touch_spot_words[spot], LETTERS_WHITE);
        }
    }
}

/* One window as an image, every dot a square of pixels. An image that was made larger stays, and the rest of it is
   see-through. */
static bool enlarge(const ArtScreen *screen, unsigned which, int dot)
{
    const MenuBox *box = &boxes[which];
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
    for (unsigned i = 0; i < DRAWN; i++) {
        if (i == DRAWN_STICK) {
            art_clear(&screen);
            draw_stick(&screen);
            draw_spots(&screen, 0, SPOT_BACK);
        } else if (i == DRAWN_SPOTS + SPOT_BACK) {
            art_clear(&screen);
            draw_spots(&screen, SPOT_BACK, SPOT_RUN);
        } else if (i == DRAWN_SPOTS + SPOT_RUN) {
            art_clear(&screen);
            draw_spots(&screen, SPOT_RUN, TOUCH_SPOTS);
        }
        if (!enlarge(&screen, i, dot)) {
            return false;
        }
    }
    made = now;
    return true;
}

/* ---- on the screen ---- */

/* In the next overlay. There are never nearly as many at once as there is room for. */
static void show_at(unsigned which, float left, float top, bool held)
{
    const ButtonImage *picture = &pictures[which];

    if (FIRST_OVERLAY + shown >= NSHVC_OVERLAYS) {
        return;
    }
    nshvc_overlay_set(FIRST_OVERLAY + shown, picture->image,
                      (const float[]){ left, top, left + (float)picture->wide, top, left, top + (float)picture->high },
                      held ? 1 : SEEN_THROUGH);
    shown++;
}

/* A window by its middle, on a whole pixel, so that its dots stay as sharp as the others'. */
static void show_about(unsigned which, float x, float y, int side, bool held)
{
    show_at(which, (float)((int)x - side / 2), (float)((int)y - side / 2), held);
}

static void show_all(const TouchPlace places[TOUCH_SPOTS], const TouchStick *stick, int dot)
{
    if (stick->there) {
        show_about(DRAWN_STICK, stick->x, stick->y, TOUCH_STICK * dot, false);
        show_about(DRAWN_KNOB, stick->knob_x, stick->knob_y, TOUCH_KNOB * dot, stick->held);
    }
    for (unsigned spot = 0; spot < TOUCH_SPOTS; spot++) {
        if (places[spot].wide != 0) {
            show_at(DRAWN_SPOTS + spot, (float)places[spot].x, (float)places[spot].y, touch_spot_held((TouchSpot)spot));
        }
    }
}

void touch_draw(bool show)
{
    TouchPlace places[TOUCH_SPOTS];
    TouchStick stick;
    unsigned before = shown;
    int dot = show ? touch_spot_places(places, &stick) : 0;

    shown = 0;
    if (dot != 0 && follow_settings(dot)) {
        show_all(places, &stick, dot);
    }
    for (unsigned i = shown; i < before; i++) {
        nshvc_overlay_set(FIRST_OVERLAY + i, (nshvc_image){ 0 }, NULL, 0);
    }
}
