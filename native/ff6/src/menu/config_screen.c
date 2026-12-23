/* The settings screen: drawing its two pages, going from one to the other, its arrow. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"

u8 config_page;

/* Where layer 1 stands for each page, and how fast it goes from one to the other. */
enum { PAGE_ONE_DOWN = -5, PAGE_TWO_DOWN = 251, PAGE_DOTS_A_FRAME = 16 };

/*
 * @routine C3:3950 MenuConfigColourBarFrames
 * WHAT IT DOES: Draws the frames of the three colour bars, empty.
 */
void MenuConfigColourBarFrames(void)
{
    enum { LETTERS_BARS = 4 };

    MenuTextList(&party_texts, PARTY_TEXT_COLOUR_BARS, 3, LETTERS_BARS);
}

/*
 * @routine C3:3980 MenuConfigArrowTask
 * @routine C3:3988 MenuConfigArrowStart
 * @routine C3:39AB MenuConfigArrowGoOn
 * WHAT IT DOES: Task: the blinking arrow that points to the other page: at the bottom on the first page, at the top on
 * the second.
 * HOW: The two lists of pictures know themselves where they are drawn, so the arrow's own place never changes.
 */
static bool page_arrow(MenuTask *task)
{
    enum { ACROSS = 0x78, DOWN = 0x18 };

    if (task->state == 0) {
        task->state = 1;
        task->pictures = &party_pictures;
        task->list = PARTY_PICTURES_PAGE_DOWN;
        task->with_layer = false;
        task->turned = false;
        menu_task_place(task, ACROSS, DOWN);
        MenuPicturesBegin(task);
    }
    task->list = config_page != 0 ? PARTY_PICTURES_PAGE_UP : PARTY_PICTURES_PAGE_DOWN;
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:395E MenuConfigBarColours
 * WHAT IT DOES: Puts the 16 colours of the settings screen's bars into the first of the windows' palettes.
 */
static void set_bar_colours(void)
{
    MenuPaletteCopy(&picture.colours[COLOURS_WINDOWS], config_bar_colours);
}

/*
 * @routine C3:389E MenuConfigDraw
 * WHAT IT DOES: Draws both pages of the settings: windows, headings, every choice as it is set, the colour bars, and
 * starts the arrow that shows there is another page.
 * HOW: The second page lies below the first in layer 1's map. The Japanese version has one setting more, what the
 * buttons do.
 */
void MenuConfigDraw(void)
{
    config_page = 0;
    picture.layer[LAYER_3].scroll_y = PAGE_ONE_DOWN;
    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuWindow(&party_boxes[PARTY_BOX_CONFIG]);
    MenuWindow(&party_boxes[PARTY_BOX_CONFIG + 1]);
    set_bar_colours();
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);

    MenuTextHere(&party_texts, PARTY_TEXT_CONFIG_TITLE, LETTERS_3_BLUE);
    MenuTextList(&party_texts, PARTY_TEXT_CONFIG_NAMES, 9, LETTERS_1_BLUE);
    MenuTextList(&party_texts, PARTY_TEXT_FAST, 2, LETTERS_WHITE);
    MenuConfigShowBattleMode();
    MenuConfigShowBattleSpeed();
    MenuConfigShowMessageSpeed();
    MenuConfigShowCommandSet();
    MenuConfigShowGauge();
    MenuConfigShowSound();
    MenuConfigShowCursor();
    MenuConfigShowReequip();
    if (JP) {
        MenuConfigShowButtons();
    }
    MenuConfigShowPads();

    MenuTextList(&party_texts, PARTY_TEXT_CONFIG_TWO_NAMES, 3, LETTERS_1_BLUE);
    MenuConfigColourBarFrames();
    MenuTextList(&party_texts, PARTY_TEXT_COLOUR_LETTERS, 6, LETTERS_WHITE);
    MenuConfigShowMagicOrder();
    MenuConfigShowDesign();
    MenuConfigShowColourChoice();
    MenuConfigShowColour();
    MenuConfigShowPageOne();
    MenuTaskStart(TASKS_HANDS, page_arrow);
}

/*
 * @routine C3:39EA MenuConfigShowPageTwo
 * WHAT IT DOES: Shows the second page of the settings, with the hand laid out for it.
 */
void MenuConfigShowPageTwo(void)
{
    picture.layer[LAYER_1].scroll_y = PAGE_TWO_DOWN;
    MenuConfigTwoHandLayout();
    MenuConfigTwoHandPlace();
}

/*
 * @routine C3:39F5 MenuConfigShowPageOne
 * WHAT IT DOES: Shows the first page of the settings, with the hand laid out for it.
 */
void MenuConfigShowPageOne(void)
{
    picture.layer[LAYER_1].scroll_y = PAGE_ONE_DOWN;
    MenuConfigHandLayout();
    MenuConfigHandPlace();
}

/*
 * @routine C3:3A00 MenuStepConfigScrollDown
 * WHAT IT DOES: Scrolls from the first page of the settings to the second; at the end that is shown at its exact place.
 */
void MenuStepConfigScrollDown(void)
{
    if (menu_wait_frames != 0) {
        if (config_page == 0) {
            picture.layer[LAYER_1].scroll_y += PAGE_DOTS_A_FRAME;
            return;
        }
    } else {
        config_page = 1;
        MenuConfigShowPageTwo();
    }
    menu_step = STEP_SETTINGS;
}

/*
 * @routine C3:3A21 MenuStepConfigScrollUp
 * WHAT IT DOES: Scrolls from the second page of the settings back to the first, where the hand comes to stand at the
 * last row.
 */
void MenuStepConfigScrollUp(void)
{
    if (menu_wait_frames != 0) {
        if (config_page != 0) {
            picture.layer[LAYER_1].scroll_y -= PAGE_DOTS_A_FRAME;
            return;
        }
    } else {
        config_page = 0;
        picture.layer[LAYER_1].scroll_y = PAGE_ONE_DOWN;
        MenuConfigHandLayout();
        menu_hand.row = CONFIG_ROWS - 1;
        MenuConfigHandPlace();
    }
    menu_step = STEP_SETTINGS;
}

/* Gives window 2 other edges from line to line, so that nothing shows outside of a screen's window; the last ones go on
   to the screen's end. What moved other layers by lines on the screen before ends. */
void config_mask(const MaskRun *runs)
{
    s32 *left, *right;
    unsigned line = 0, end = 0;

    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_3);
    left = picture_lines(NSHVC_LINE_WIN2_LEFT);
    right = picture_lines(NSHVC_LINE_WIN2_RIGHT);
    for (; runs->lines != 0; runs++) {
        end = runs[1].lines != 0 ? end + runs->lines : SCREEN_LINES;
        for (; line < end && line < SCREEN_LINES; line++) {
            left[line] = runs->left;
            right[line] = runs->right;
        }
    }
}

/*
 * @routine C3:3A4C MenuConfigMaskOn
 * WHAT IT DOES: Keeps the settings from being seen outside of their window while they scroll.
 */
void MenuConfigMaskOn(void)
{
    config_mask(config_mask_lines);
}

/*
 * @routine C3:3A6B MenuConfigMaskOff
 * WHAT IT DOES: Takes that effect away and gives window 2 its usual edges.
 */
void MenuConfigMaskOff(void)
{
    enum { LEFT = 8, RIGHT = 247 };

    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_3);
    picture.window[1] = (nshvc_window){ LEFT, RIGHT };
}
