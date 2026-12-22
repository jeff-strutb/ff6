/* The settings screen: drawing its two pages, going from one to the other, its arrow. */
#include "ff6.h"

enum { BLUE = 0x24, WHITE = 0x20, TITLE = 0x2C, BARS = 0x30 };
enum { STEP_CONFIG = 0x0E, PAGE_ONE_TOP = 0xFFFB, PAGE_TWO_TOP = 0x00FB };

/* A list of texts, two bytes for each, in one palette. */
static void draw_texts(u8 attribute, u16 list, u16 bytes)
{
    wr8(menu_text_attribute, attribute);
    (void)MenuTextList(list, bytes);
}

/* The same for a list whose Japanese letters may carry voicing marks. */
static void draw_texts_marked(u8 attribute, u16 list, u16 bytes)
{
    wr8(menu_text_attribute, attribute);
#if JP
    (void)MenuTextListTall(list, bytes);
#else
    (void)MenuTextList(list, bytes);
#endif
}

/*
 * @routine C3:389E MenuConfigDraw
 * WHAT IT DOES: Draws both pages of the settings: windows, headings, every choice as it is set,
 * the colour bars, and starts the arrow that shows there is another page.
 * HOW: Clears the maps, draws the frames and sends them, writes the texts by palette, has each
 * setting drawn by its own routine and sends the two text maps. The hand is laid out for the
 * first page. The Japanese version has one setting more, the button layout.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigDraw(void)
{
    wr8(BG1SC, 0x02);
    wr16(menu_layer3_down, PAGE_ONE_TOP);
    (void)MenuClearLayer2();
    (void)MenuWindowHere(VER(0x39E2, 0x3AB6));
    (void)MenuWindowHere(VER(0x39E6, 0x3ABA));
    MenuSendLayer2();
    MenuConfigBarColours();
    MenuClearLayer1();
    MenuClearLayer1Second();
    MenuClearLayer3();
    MenuClearLayer3Second();

    wr8(menu_text_attribute, TITLE);
#if JP
    (void)MenuFrameTilesOrText(0x4E8F, false);
#else
    (void)MenuTextHere(0x49A1);
#endif
    draw_texts_marked(BLUE, VER(0x4993, 0x4E81), 14);
    draw_texts(BLUE, VER(0x4903, 0x4DF5), 4);
    draw_texts(WHITE, VER(0x4907, 0x4DF9), 4);
    MenuConfigShowBattleMode();
    MenuConfigShowBattleSpeed();
    MenuConfigShowMessageSpeed();
    MenuConfigShowCommandSet();
    MenuConfigShowGauge();
    MenuConfigShowSound();
    MenuConfigShowCursor();
    MenuConfigShowReequip();
#if JP
    MenuConfigShowButtons();
#endif
    MenuConfigShowPads();

    draw_texts_marked(BLUE, VER(0x4A1C, 0x4EF4), 6);
    MenuConfigColourBarFrames();
    draw_texts(WHITE, VER(0x4A28, 0x4F00), 12);
    MenuConfigShowMagicOrder();
    MenuConfigShowDesign();
    MenuConfigShowColourChoice();
    MenuConfigShowColour();
    MenuConfigShowPageOne();
    MenuSendLayer1();
    MenuSendLayer3();
    (void)MenuTaskStart(1, at_MenuConfigArrowTask);
}

/*
 * @routine C3:3950 MenuConfigColourBarFrames
 * WHAT IT DOES: Draws the frames of the three colour bars, empty.
 * HOW: A list of three texts in the bars' own palette.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigColourBarFrames(void)
{
    draw_texts(BARS, VER(0x4A22, 0x4EFA), 6);
}

/*
 * @routine C3:395E MenuConfigBarColours
 * WHAT IT DOES: Puts the 16 colours of the settings screen's bars into colour memory, from
 * colour 64 on, and into the copy in work RAM.
 * HOW: Each word goes to the copy and then to the colour port, low byte first.
 * WAITS: no; the screen is dark.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigBarColours(void)
{
    enum { FIRST_COLOUR = 0x40, BYTES = 0x20 };
    u16 at = rd16(zero_word);

    wr8(CGADD, FIRST_COLOUR);
    do {
        u16 colour = rd16(config_bar_colours + at);

        wr16(colosseum_arena_colours + at, colour);
        wr8(CGDATA, LO(colour));
        wr8(CGDATA, HI(colour));
        at = (u16)(at + 2);
    } while (at != BYTES);
}

/*
 * @routine C3:3980 MenuConfigArrowTask
 * WHAT IT DOES: Task of the arrow that points to the other page of the settings.
 * HOW: Jump table by the task's state: set up, then go on.
 * WAITS: no.
 * Entry: A twice the state. Exit: carry set, the task goes on.
 */
bool MenuConfigArrowTask(u16 state)
{
    return MenuConfigArrowStateTable(state, state);
}

/*
 * @routine C3:3988 MenuConfigArrowStart
 * WHAT IT DOES: First round of the arrow's task: gives the arrow its place in the middle and
 * begins its pictures, which know themselves if they are drawn at the bottom or at the top.
 * HOW: Picture list, place and bank go into the task's row; the state goes up by one and the
 * same round goes on with the second state's work. The list's address leaves its high byte in
 * A, so on page two the index of that work would be wrong; the task always starts on page one.
 * WAITS: no.
 * Entry: the task at $2D. Exit: carry set, the task goes on.
 */
bool MenuConfigArrowStart(void)
{
    enum { PICTURES = VER(0x39CB, 0x3A9F), ACROSS = 0x78, DOWN = 0x18 };
    u16 task = rd16(menu_task_slot);

    wr16(menu_task_animation + task, PICTURES);
    wr16(menu_task_across + task, ACROSS);
    wr16(menu_task_down + task, DOWN);
    wr8(menu_task_animation_bank + task, 0xC3);
    (void)inc8(menu_task_state + task);
    return MenuConfigArrowGoOn(MenuPicturesBegin(task));
}

/*
 * @routine C3:39AB MenuConfigArrowGoOn
 * WHAT IT DOES: Shows the blinking arrow: at the bottom on the first page, at the top on the second.
 * HOW: Picks one of two picture lists by the page at $4A and has it drawn.
 * WAITS: no.
 * Entry: A, whose high byte is 0 when the task's own table came here; the task at $2D.
 * Exit: carry set, the task goes on.
 */
bool MenuConfigArrowGoOn(u16 a)
{
    u16 task = rd16(menu_task_slot);
    u16 which = 0;

    if (rd8(menu_list_first_row) != 0) {
        which = W(HI(a), 2);
    }
    wr16(menu_task_animation + task, rd16(config_arrow_pictures + which));
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine C3:39EA MenuConfigShowPageTwo
 * WHAT IT DOES: Shows the second page of the settings, with the hand laid out for it.
 * HOW: The text layer is scrolled down by one page.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowPageTwo(void)
{
    wr16(menu_layer1_down, PAGE_TWO_TOP);
    MenuConfigTwoHandLayout();
    MenuConfigTwoHandPlace();
}

/*
 * @routine C3:39F5 MenuConfigShowPageOne
 * WHAT IT DOES: Shows the first page of the settings, with the hand laid out for it.
 * HOW: The text layer is scrolled to its top.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowPageOne(void)
{
    wr16(menu_layer1_down, PAGE_ONE_TOP);
    MenuConfigHandLayout();
    MenuConfigHandPlace();
}

/*
 * @routine C3:3A00 MenuStepConfigScrollDown
 * WHAT IT DOES: Step $50 of the menu loop: scrolls from the first page of the settings to the second.
 * HOW: 16 dots a frame while the time at $20 runs; then the page is shown at its exact place and
 * the settings step comes next. On the second page already, only the step is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepConfigScrollDown(void)
{
    if (rd8(menu_wait_frames) != 0) {
        if (rd8(menu_list_first_row) == 0) {
            wr16(menu_layer1_down, (u16)(rd16(menu_layer1_down) + 16));
            return;
        }
    } else {
        wr8(menu_list_first_row, 1);
        MenuConfigShowPageTwo();
    }
    wr8(menu_step, STEP_CONFIG);
}

/*
 * @routine C3:3A21 MenuStepConfigScrollUp
 * WHAT IT DOES: Step $51 of the menu loop: scrolls from the second page of the settings back to
 * the first, where the hand comes to stand at the last row.
 * HOW: 16 dots a frame while the time at $20 runs; then the page is shown at its exact place.
 * On the first page already, only the step is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepConfigScrollUp(void)
{
    enum { LAST_ROW = VER(8, 9) };

    if (rd8(menu_wait_frames) != 0) {
        if (rd8(menu_list_first_row) != 0) {
            wr16(menu_layer1_down, (u16)(rd16(menu_layer1_down) - 16));
            return;
        }
    } else {
        wr8(menu_list_first_row, 0);
        wr16(menu_layer1_down, PAGE_ONE_TOP);
        MenuConfigHandLayout();
        wr8(menu_hand_row, LAST_ROW);
        MenuConfigHandPlace();
    }
    wr8(menu_step, STEP_CONFIG);
}

/*
 * @routine C3:3A4C MenuConfigMaskOn
 * WHAT IT DOES: Sets up the line by line effect that keeps the settings from being seen outside
 * of their window while they scroll.
 * HOW: Transfer channel 5 writes the left and right edge of the second mask window from the
 * table at C3:3A7A; the channel's bit is added to those the vertical blank switches on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigMaskOn(void)
{
    enum { TWO_PLACES = 0x01, TO_WH2 = 0x28, CHANNEL_5 = 0x20 };

    wr8(DMAP5, TWO_PLACES);
    wr8(BBAD5, TO_WH2);
    wr16(A1T5L, VER(0x3A7A, 0x3B4E));
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
}

/*
 * @routine C3:3A6B MenuConfigMaskOff
 * WHAT IT DOES: Takes that effect away and gives the second mask window its usual edges.
 * HOW: Drops channel 5 from the channels to switch on; the edges are 8 and 247.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigMaskOff(void)
{
    enum { CHANNEL_5 = 0x20, LEFT = 8, RIGHT = 0xF7 };

    clear8(menu_table_channels, CHANNEL_5);
    wr8(WH2, LEFT);
    wr8(WH3, RIGHT);
}
