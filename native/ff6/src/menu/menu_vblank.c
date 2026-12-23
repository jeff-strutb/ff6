/* menu_vblank.c: what every frame of the menus and of the ending does by itself, the clock, and the end of a frame. */
#include "field/field.h"
#include "menu/ending_figures.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"

/*
 * @routine C3:134D MenuFrameEnd
 * WHAT IT DOES: Ends a frame of the menu, once it is shown: a list that slides goes on, and the buttons and the finger
 * are read. While menu_wait_frames runs no new button counts.
 */
void MenuFrameEnd(void)
{
    if (menu_hands_shown & LIST_SLIDES) {
        MenuListSlide();
    }
    MenuPadsRead();
    MenuTouchRead();
    if (menu_wait_frames != 0) {
        buttons.pressed = 0;
        buttons.repeating = 0;
    }
}

/*
 * @routine C3:1387 MenuVblankInterrupt
 * WHAT IT DOES: The frame work of the menus and of the ending: the wait timer, the event timers and the play time run
 * on.
 */
void MenuVblankInterrupt(void)
{
    ending_scene_frame++;
    if (menu_wait_frames != 0) {
        menu_wait_frames--;
    }
    FieldDoorTimers();
    MenuPlayTimeFrame();
    menu_blank_count++;
    menu_sound_forget();
}

/*
 * @routine C3:13C8 MenuPlayTimeFrame
 * WHAT IT DOES: Lets the play time go on by one frame; it stops at 99 hours 59 minutes.
 */
void MenuPlayTimeFrame(void)
{
    enum { FRAMES = 60, LAST = 59, MOST_HOURS = 99 };

    if (game.frames == FRAMES) {
        game.frames = 0;
        if (game.seconds != LAST) {
            game.seconds++;
        } else {
            game.seconds = 0;
            if (game.minutes != LAST) {
                game.minutes++;
            } else {
                game.minutes = 0;
                if (game.hours != MOST_HOURS) {
                    game.hours++;
                }
            }
        }
    }
    if (game.hours == MOST_HOURS && game.minutes == LAST) {
        game.seconds = 0;
    }
    game.frames++;
}
