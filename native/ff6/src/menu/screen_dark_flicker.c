/* screen_dark_flicker.c: making the menu's picture dark, fading it and blurring it. */
#include "menu/ending_scenes.h"

enum { LOWEST_BRIGHTNESS = 1, FULL_BRIGHTNESS = 15, FADE_STEP = 2 };

/*
 * @routine C3:309F MenuFadeOutTask
 * @routine C3:30A7 MenuFadeOutBegin
 * @routine C3:30B1 MenuFadeOutStep
 * WHAT IT DOES: Task: fades the picture out while menu_wait_frames runs, and leaves the lowest brightness that still
 * shows something.
 */
static bool MenuFadeOutTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state++;
        task->own.light.level = FULL_BRIGHTNESS;
    }
    if (menu_wait_frames == 0) {
        picture.brightness = LOWEST_BRIGHTNESS;
        return false;
    }
    picture.brightness = task->own.light.level;
    if (task->own.light.level > LOWEST_BRIGHTNESS) {
        task->own.light.level -= FADE_STEP;
    }
    return true;
}

/*
 * @routine C3:30CA MenuFadeInTask
 * @routine C3:30D2 MenuFadeInBegin
 * @routine C3:30DC MenuFadeInStep
 * WHAT IT DOES: Task: fades the picture in while menu_wait_frames runs, and leaves it at full brightness.
 */
static bool MenuFadeInTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state++;
        task->own.light.level = LOWEST_BRIGHTNESS;
    }
    if (menu_wait_frames == 0) {
        picture.brightness = FULL_BRIGHTNESS;
        return false;
    }
    picture.brightness = task->own.light.level;
    if (task->own.light.level < FULL_BRIGHTNESS) {
        task->own.light.level += FADE_STEP;
    }
    return true;
}

/*
 * @routine C3:3064 MenuFlickerTask
 * @routine C3:306C MenuFlickerBegin
 * @routine C3:3079 MenuFlickerStep
 * WHAT IT DOES: Task: layers 1 to 3 in blocks that grow and shrink again.
 */
static bool MenuFlickerTask(MenuTask *task)
{
    static const u8 blocks[] = { 2, 3, 4, 5, 4, 3, 2, 1 };      /* dots, frame by frame */

    if (task->state == sizeof blocks) {
        return false;
    }
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        picture.layer[layer].mosaic = blocks[task->state];
    }
    task->state++;
    return true;
}

/*
 * @routine C3:304F MenuFadeOutStart
 * WHAT IT DOES: Starts the task that fades the menu's picture out.
 */
void MenuFadeOutStart(void)
{
    MenuTaskStart(TASKS_FRONT, MenuFadeOutTask);
}

/*
 * @routine C3:3056 MenuFadeInStart
 * WHAT IT DOES: Starts the task that fades the menu's picture in.
 */
void MenuFadeInStart(void)
{
    MenuTaskStart(TASKS_FRONT, MenuFadeInTask);
}

/*
 * @routine C3:305D MenuFlickerStart
 * WHAT IT DOES: Starts the short blur of the picture that goes with a wrong choice.
 */
void MenuFlickerStart(void)
{
    MenuTaskStart(TASKS_FRONT, MenuFlickerTask);
}

/*
 * @routine C3:352F MenuScreenOff
 * WHAT IT DOES: Puts the screen out, so that everything in it can change, and ends all tasks.
 */
void MenuScreenOff(void)
{
    picture.off = true;
    MenuTasksClear();
}

/*
 * @routine C3:3541 MenuScreenOn
 * WHAT IT DOES: Puts the screen on again at its lowest brightness, for a fade in. The new screen is shown for a frame
 * before its tasks run.
 */
void MenuScreenOn(void)
{
    picture.off = false;
    picture.brightness = LOWEST_BRIGHTNESS;
    menu_show_first = true;
}

/*
 * @routine C3:354E MenuMainWindowEffect
 * WHAT IT DOES: Has every line of the main menu show all three layers and the sprites.
 */
void MenuMainWindowEffect(void)
{
    picture_line_sets_off(LINE_SET_MAIN);
    picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
}
