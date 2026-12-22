/*
 * menu_list_scroll.c: a menu's list sliding up or down by one line. Its rows lie in the map in a ring, and list_slide
 * says for each line of the screen which of them shows there. A slide gives the lines the scroll of those further on,
 * a few dots more.
 */
#include "btlgfx/btlgfx_menus.h"
#include "input/pads.h"

s16 list_slide[LIST_SLIDE_LINES];

/* A frame moves everything by four dots; a hurried slide does the rest of its twelve in one. */
enum { SLIDE_STEP = 4, HURRIED_STEP = 12, LIST_RING_LINES = LIST_RING_ROWS * LIST_ROW_LINES };

/* The part that is seen goes into the lines of the text layer. */
void list_slide_show(void)
{
    for (u8 line = 0; line < LIST_LINES_SHOWN; line++) {
        layer_3_lines[LIST_FIRST_LINE + line].y = list_slide[line];
    }
}

/* The first `lines` of list_slide go up by `step`; those that leave at the top come in again below. */
static void slide_up(u8 lines, u8 step)
{
    s16 first = list_slide[0];
    u8 rest = (u8)(lines - step);

    for (u8 line = 0; line < rest; line++) {
        list_slide[line] = (s16)(list_slide[line + step] + step);
    }
    for (u8 line = rest; line < lines; line++) {
        list_slide[line] = (s16)(first - rest);
    }
}

/* The same down. */
static void slide_down(u8 lines, u8 step)
{
    u8 rest = (u8)(lines - step);
    s16 last = list_slide[rest];

    for (u8 line = (u8)(lines - 1); line >= step; line--) {
        list_slide[line] = (s16)(list_slide[line - step] - step);
    }
    for (u8 line = 0; line < step; line++) {
        list_slide[line] = (s16)(last + rest);
    }
}

/* R held after the slide's first frame: the rest is done at once, and the directions that are held count as just
   pressed, so that the list goes straight on. */
static bool hurry_wanted(void)
{
    enum { FRAMES_LEFT_FOR_HURRY = 3 };

    if (!(buttons.held & BUTTON_R) || list_scroll_frames != FRAMES_LEFT_FOR_HURRY) {
        return false;
    }
    buttons.repeating = (Buttons)((buttons.repeating & ~BUTTONS_DIRECTIONS) | (buttons.bare & BUTTONS_DIRECTIONS));
    return true;
}

/* The hand that marks a held item goes with the list. Its first step was made when the slide was asked for: so it
   stands still in the last frame, and a hurried slide leaves it two steps. */
static void slide_held_mark(int dots)
{
    if (held_mark.shown) {
        held_mark.y = (s16)(held_mark.y + dots);
    }
}

/*
 * @routine C1:5D59 BattleGfxSlideEnd
 * @routine C1:5C47 BattleGfxSlideHurryEnd
 * WHAT IT DOES: Shows the lines as they are now, `frames` further on. When the slide is over the
 * menu takes its next step in the same frame.
 */
static void BattleGfxSlideEnd(u8 frames)
{
    list_slide_show();
    list_scroll_frames = (u8)(list_scroll_frames - frames);
    if (list_scroll_frames == 0) {
        BattleGfxStepNext();
        BattleGfxMenuRunStep();
    }
}

/*
 * @routine C1:5B49 BattleGfxSlideText
 * WHAT IT DOES: Slides the lines of a scene's text up by one line, four dots a frame.
 */
void BattleGfxSlideText(void)
{
    if (list_scroll_frames != 1) {
        slide_held_mark(-SLIDE_STEP);
    }
    slide_up(LIST_SLIDE_LINES, SLIDE_STEP);
    BattleGfxSlideEnd(1);
}

/*
 * @routine C1:5C8E BattleGfxSlideListDown
 * @routine C1:5BEE BattleGfxSlideListDownHurry
 * WHAT IT DOES: The cursor has gone past the last row in the window: slides the list up by a row,
 * four dots a frame. With R held it is done at once.
 */
void BattleGfxSlideListDown(void)
{
    if (hurry_wanted()) {
        slide_held_mark(-2 * SLIDE_STEP);
        slide_up(LIST_RING_LINES, HURRIED_STEP);
        BattleGfxSlideEnd(list_scroll_frames);
        return;
    }
    if (list_scroll_frames != 1) {
        slide_held_mark(-SLIDE_STEP);
    }
    slide_up(LIST_RING_LINES, SLIDE_STEP);
    BattleGfxSlideEnd(1);
}

/*
 * @routine C1:5CF4 BattleGfxSlideListUp
 * @routine C1:5B91 BattleGfxSlideListUpHurry
 * WHAT IT DOES: The cursor has gone past the first row in the window: slides the list down by a
 * row, four dots a frame. With R held it is done at once.
 */
void BattleGfxSlideListUp(void)
{
    if (hurry_wanted()) {
        slide_held_mark(2 * SLIDE_STEP);
        slide_down(LIST_RING_LINES, HURRIED_STEP);
        BattleGfxSlideEnd(list_scroll_frames);
        return;
    }
    if (list_scroll_frames != 1) {
        slide_held_mark(SLIDE_STEP);
    }
    slide_down(LIST_RING_LINES, SLIDE_STEP);
    BattleGfxSlideEnd(1);
}
