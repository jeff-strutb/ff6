/*
 * touch_draw.c: the touch controls over the picture (touch.h). Each is a small window in the player's own design and
 * colours with the menus' letters on it, drawn as the pause screen is (pause/pause_art.h): the game's own dots, each a
 * square of whole pixels. What is not held lets the picture through.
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

/* Each one's window on the screen they are drawn on, in tiles. They lie side by side, so that all have the same light,
   and are as wide as touch_places has them. */
static const struct { MenuBox box; const char *text; } looks[TOUCH_BUTTONS] = {
    [ACTION_UP] = { { 0, 8, 1, 1 }, NULL },        [ACTION_DOWN] = { { 3, 8, 1, 1 }, NULL },
    [ACTION_LEFT] = { { 6, 8, 1, 1 }, NULL },      [ACTION_RIGHT] = { { 9, 8, 1, 1 }, NULL },
    [ACTION_CONFIRM] = { { 12, 8, 1, 1 }, "A" },   [ACTION_CANCEL] = { { 15, 8, 1, 1 }, "B" },
    [ACTION_MENU] = { { 18, 8, 1, 1 }, "X" },      [ACTION_PARTY] = { { 21, 8, 1, 1 }, "Y" },
    [ACTION_PREVIOUS] = { { 24, 8, 2, 1 }, "L" },  [ACTION_NEXT] = { { 28, 8, 2, 1 }, "R" },
    [ACTION_MAP] = { { 0, 11, 5, 1 }, "START" },   [ACTION_PAUSE] = { { 7, 11, 5, 1 }, "PAUSE" }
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

static ButtonImage pictures[TOUCH_BUTTONS];
static Made made;
static bool drawn;

static void draw_windows(ArtScreen *screen)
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

/* One window as an image, every dot a square of pixels. An image that was made larger stays, and the rest of it is
   see-through. */
static bool enlarge(const ArtScreen *screen, const TouchButton *place, unsigned which, int dot)
{
    const MenuBox *box = &looks[which].box;
    ButtonImage *picture = &pictures[which];
    u32 *pixels;

    if (place->wide > picture->wide || place->high > picture->high) {
        nshvc_image image = nshvc_image_create((u32)place->wide, (u32)place->high, NSHVC_IMAGE_RGBA);

        if (image.id == 0) {
            return false;
        }
        *picture = (ButtonImage){ image, place->wide, place->high };
    }
    pixels = calloc((size_t)picture->wide * (size_t)picture->high, sizeof *pixels);
    if (pixels == NULL) {
        return false;
    }
    for (int y = 0; y < place->high; y++) {
        for (int x = 0; x < place->wide; x++) {
            int line = box->y * LETTER_DOTS + y / dot, across = box->x * LETTER_DOTS + x / dot;

            pixels[y * picture->wide + x] = screen->dots[line][across];
        }
    }
    nshvc_image_write(picture->image, pixels);
    free(pixels);
    return true;
}

/* They are made anew when the player has chosen another design or colour, or the screen another size of them. */
static bool follow_settings(const TouchButton places[TOUCH_BUTTONS], int dot)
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
    draw_windows(&screen);
    for (unsigned i = 0; i < TOUCH_BUTTONS; i++) {
        if (!enlarge(&screen, &places[i], i, dot)) {
            return false;
        }
    }
    made = now;
    return true;
}

static void put_away(void)
{
    for (unsigned i = 0; i < TOUCH_BUTTONS && drawn; i++) {
        nshvc_overlay_set(FIRST_OVERLAY + i, (nshvc_image){ 0 }, NULL, 0);
    }
    drawn = false;
}

void touch_draw(bool show)
{
    TouchButton places[TOUCH_BUTTONS];
    int dot = show ? touch_places(places) : 0;
    u16 held = touch_held();

    if (dot == 0 || !follow_settings(places, dot)) {
        put_away();
        return;
    }
    for (unsigned i = 0; i < TOUCH_BUTTONS; i++) {
        const ButtonImage *picture = &pictures[i];
        float left = (float)places[i].x, top = (float)places[i].y;

        nshvc_overlay_set(FIRST_OVERLAY + i, picture->image,
                          (const float[]){ left, top, left + (float)picture->wide, top, left,
                                           top + (float)picture->high },
                          held >> i & 1 ? 1 : SEEN_THROUGH);
    }
    drawn = true;
}
