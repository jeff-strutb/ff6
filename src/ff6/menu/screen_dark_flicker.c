/* Making the menu's picture dark, fading it and shaking it: the tasks for that and their starts. */
#include "ff6.h"

/* The screen's brightness, as $44 and INIDISP have it. */
enum { LOWEST_BRIGHTNESS = 1, FULL_BRIGHTNESS = 15 };

/*
 * @routine C3:304F MenuFadeOutStart
 * WHAT IT DOES: Starts the task that fades the menu's picture out.
 * HOW: MenuFadeOutTask, in group 0: brightness from 15 down by 2 a frame, while $20 counts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFadeOutStart(void)
{
    (void)MenuTaskStart(0, at_MenuFadeOutTask);
}

/*
 * @routine C3:3056 MenuFadeInStart
 * WHAT IT DOES: Starts the task that fades the menu's picture in.
 * HOW: MenuFadeInTask, in group 0: brightness from 1 up by 2 a frame, while $20 counts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFadeInStart(void)
{
    (void)MenuTaskStart(0, at_MenuFadeInTask);
}

/*
 * @routine C3:305D MenuFlickerStart
 * WHAT IT DOES: Starts the short blur of the picture that goes with a wrong choice.
 * HOW: MenuFlickerTask, in group 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFlickerStart(void)
{
    (void)MenuTaskStart(0, at_MenuFlickerTask);
}

/*
 * @routine C3:3064 MenuFlickerTask
 * WHAT IT DOES: Task: the short blur of the picture that goes with a wrong choice.
 * HOW: Jump table of two states. MenuFlickerStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuFlickerTask(u16 a)
{
    return MenuFlickerStateTable(a);
}

/*
 * @routine C3:306C MenuFlickerBegin
 * WHAT IT DOES: First state of the blur: eight frames are to come.
 * HOW: Step 0 at $33CA, frames left at $3349, then the next state at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFlickerStep.
 */
bool MenuFlickerBegin(void)
{
    enum { FRAMES = 8 };
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_across + task, 0);
    wr8(menu_task_counter + task, FRAMES);
    return MenuFlickerStep();
}

/*
 * @routine C3:3079 MenuFlickerStep
 * WHAT IT DOES: Second state of the blur: one frame of it.
 * HOW: The table at C3:3097 gives the mosaic size for each step, up and down again, for layers 1
 * to 3; the interrupt sends it from $B5.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuFlickerStep(void)
{
    u16 task = rd16(menu_task_slot);
    u16 step;

    if (rd8(menu_task_counter + task) == 0) {
        return false;
    }
    step = rd8(menu_task_across + task);
    wr8(menu_mosaic, rd8(flicker_mosaics + step));
    task = rd16(menu_task_slot);
    (void)inc8(menu_task_across + task);
    (void)dec8(menu_task_counter + task);
    return true;
}

/*
 * @routine C3:309F MenuFadeOutTask
 * WHAT IT DOES: Task: fades the menu's picture out.
 * HOW: Jump table of two states. MenuFadeOutStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuFadeOutTask(u16 a)
{
    return MenuFadeOutStateTable(a);
}

/*
 * @routine C3:30A7 MenuFadeOutBegin
 * WHAT IT DOES: First state of the fade out: begins at full brightness.
 * HOW: The brightness is kept at the task's $33CA; the next state runs at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFadeOutStep.
 */
bool MenuFadeOutBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_across + task, FULL_BRIGHTNESS);
    return MenuFadeOutStep();
}

/*
 * @routine C3:30B1 MenuFadeOutStep
 * WHAT IT DOES: Second state of the fade out: one frame of it, two steps darker each time.
 * HOW: The brightness goes to $44, which the wait for the vertical blank sends. The task ends when
 * the count at $20 is 0, and leaves the lowest brightness that still shows something, 1. Nothing
 * stops the brightness at 0: a count of more than eight frames would take it below.
 * WAITS: no.
 * Entry: the task at $2D, frames left at $20. Exit: true keeps the task, false ends it.
 */
bool MenuFadeOutStep(void)
{
    u16 task;

    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_brightness, LOWEST_BRIGHTNESS);
        return false;
    }
    task = rd16(menu_task_slot);
    wr8(menu_brightness, rd8(menu_task_across + task));
    (void)dec8(menu_task_across + task);
    (void)dec8(menu_task_across + task);
    return true;
}

/*
 * @routine C3:30CA MenuFadeInTask
 * WHAT IT DOES: Task: fades the menu's picture in.
 * HOW: Jump table of two states. MenuFadeInStart starts it.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuFadeInTask(u16 a)
{
    return MenuFadeInStateTable(a);
}

/*
 * @routine C3:30D2 MenuFadeInBegin
 * WHAT IT DOES: First state of the fade in: begins at the lowest brightness.
 * HOW: The brightness is kept at the task's $344A; the next state runs at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuFadeInStep.
 */
bool MenuFadeInBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_down + task, LOWEST_BRIGHTNESS);
    return MenuFadeInStep();
}

/*
 * @routine C3:30DC MenuFadeInStep
 * WHAT IT DOES: Second state of the fade in: one frame of it, two steps brighter each time.
 * HOW: The brightness goes to $44, which the wait for the vertical blank sends. The task ends when
 * the count at $20 is 0, and leaves full brightness. Nothing stops the brightness at 15: a count of
 * more than eight frames would take it above.
 * WAITS: no.
 * Entry: the task at $2D, frames left at $20. Exit: true keeps the task, false ends it.
 */
bool MenuFadeInStep(void)
{
    u16 task;

    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_brightness, FULL_BRIGHTNESS);
        return false;
    }
    task = rd16(menu_task_slot);
    wr8(menu_brightness, rd8(menu_task_down + task));
    (void)inc8(menu_task_down + task);
    (void)inc8(menu_task_down + task);
    return true;
}

/*
 * @routine C3:352F MenuScreenOff
 * WHAT IT DOES: Puts the screen out, so that everything can be sent to it, and ends all tasks.
 * HOW: Forced blank, then no vertical blank interrupt, transfers or line effects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuScreenOff(void)
{
    enum { FORCED_BLANK = 0x80 };

    wr8(INIDISP, FORCED_BLANK);
    MenuTasksClear();
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine C3:3541 MenuScreenOn
 * WHAT IT DOES: Puts the screen on again at its lowest brightness, for a fade in.
 * HOW: Brightness 1 at $44, which the wait for the vertical blank sends.
 * WAITS: one vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuScreenOn(void)
{
    wr8(menu_brightness, 1);
    MenuWaitVblank();
}

/*
 * @routine C3:354E MenuMainWindowEffect
 * WHAT IT DOES: Sets line effect 6 up for the main menu: which layers are shown can differ from
 * line to line.
 * HOW: 223 bytes of $17 in the table at $9A09; the effect reads its table by pointers from the
 * list at C3:357B and goes to register $212C, the layers on the main screen. $17 is all but
 * layer 4.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool MenuMainWindowEffect(void)
{
    enum { LINES = 0x00DF, ALL_LAYERS = 0x17, BY_POINTERS = 0x40, EFFECT_6 = 0x40 };
    enum { LINE_LIST = VER(0x357B, 0x3643), LIST_BANK = 0xC3, DATA_BANK = 0x7E };
    u16 line;

    for (line = rd16(zero_word); line != LINES; line++) {
        wr8(menu_layer_line_table + line, ALL_LAYERS);
    }
    wr8(DMAP6, BY_POINTERS);
    wr8(BBAD6, LO(TM));
    wr16(A1T6L, LINE_LIST);
    wr8(A1B6, LIST_BANK);
    wr8(DASB6, DATA_BANK);
    set8(menu_table_channels, EFFECT_6);
    return true;
}
