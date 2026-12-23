/* cutscene_setup.c: the picture all cutscenes begin with, and the title's scrolling line by line. */
#include "cutscene/scenes.h"

/*
 * @routine F0:7711 CutsceneScreenSetup
 * WHAT IT DOES: Empties the picture and makes the settings that all cutscenes begin with: three layers of tiles and
 * the sprites, the third layer added to the second at half strength.
 */
void CutsceneScreenSetup(void)
{
    picture_reset();
    picture.wide = true;
    picture.tall = true;
    picture.mode = 1;
    picture.sprite_small = 16;
    picture.sprite_large = 32;
    picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
    picture.sub = SHOW_3;
    picture.math_with_sub = true;
    picture.math_half = true;
    picture.math_layers = SHOW_2;
}

/* The same value on a number of lines. */
static void fill_lines(nshvc_line_field field, unsigned first, unsigned count, s32 value)
{
    s32 *lines = picture_lines(field);

    for (unsigned line = first; line < first + count; line++) {
        lines[line] = value;
    }
}

/*
 * @routine F0:7870 CutsceneFirstLayerLines
 * WHAT IT DOES: Sets the first layer's scroll for each line: how far down for the whole picture, and a band of lines
 * moved across, to where the logo is.
 */
static void CutsceneFirstLayerLines(void)
{
    enum { SKY_DOWN = 0x011F, BAND_FIRST = 63, LOGO_ACROSS = TITLE_LOGO_COLUMN * 8 };
    const int BAND_LINES = VER(65, 49);

    fill_lines(NSHVC_LINE_SCROLL_X + LAYER_1, 0, SCREEN_LINES, 0);
    fill_lines(NSHVC_LINE_SCROLL_Y + LAYER_1, 0, SCREEN_LINES, SKY_DOWN);
    fill_lines(NSHVC_LINE_SCROLL_X + LAYER_1, BAND_FIRST, BAND_LINES, LOGO_ACROSS);
    if (JP) {
        /* the row under the logo, which is there from the start and comes up cell by cell */
        fill_lines(NSHVC_LINE_SCROLL_Y + LAYER_1, 104, 8, 0);
    }
}

/*
 * @routine F0:7864 CutsceneLineTablesClear
 * @routine F0:7897 CutsceneLineScrollOn
 * WHAT IT DOES: From now on the three layers scroll line by line; the second and the third stand still until their
 * waves begin.
 */
void CutsceneLineScrollOn(void)
{
    CutsceneFirstLayerLines();
    for (unsigned layer = LAYER_2; layer <= LAYER_3; layer++) {
        fill_lines((nshvc_line_field)(NSHVC_LINE_SCROLL_X + layer), 0, SCREEN_LINES, 0);
        fill_lines((nshvc_line_field)(NSHVC_LINE_SCROLL_Y + layer), 0, SCREEN_LINES, 0);
    }
}
