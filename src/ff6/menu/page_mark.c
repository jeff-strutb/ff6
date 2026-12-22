/* A small mark at the left edge of the pages that tell about an item. */
#include "ff6.h"

/*
 * @routine C3:7A19 MenuPageMarkTask
 * WHAT IT DOES: Task: the mark, which has two pictures.
 * HOW: Jump table of two states. The item screen starts it with $99 at 1.
 * WAITS: no.
 * Entry: A is twice the state. Exit: false when the task is finished.
 */
bool MenuPageMarkTask(u16 a)
{
    return MenuPageMarkStateTable(a);
}

/*
 * @routine C3:7A21 MenuPageMarkBegin
 * WHAT IT DOES: First state of the mark: its pictures and its place, eight dots from the left; then
 * draws.
 * HOW: The height was set by who started it. The next state draws.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuPageMarkDraw.
 */
bool MenuPageMarkBegin(void)
{
    enum { PICTURES = VER(0xEC6F, 0xECF9), PICTURES_BANK = 0xD8, LEFT = 0x0008 };
    u16 task = rd16(menu_task_slot);

    wr16(menu_task_animation + task, PICTURES);
    wr16(menu_task_across + task, LEFT);
    wr8(menu_task_animation_bank + task, PICTURES_BANK);
    (void)inc8(menu_task_state + task);
    (void)MenuPicturesBegin(task);
    return MenuPageMarkDraw();
}

/*
 * @routine C3:7A3E MenuPageMarkDraw
 * WHAT IT DOES: Second state of the mark: draws one of two pictures, or ends.
 * HOW: $99 is 0 for the first picture and above 0 for the second; with its top bit set the task ends.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false when the task is finished.
 */
bool MenuPageMarkDraw(void)
{
    enum { SECOND_PICTURE = 2 };
    u16 task = rd16(menu_task_slot);
    u8 shown = rd8(menu_screen_value_1);
    u16 picture = 0;

    if (shown & 0x80) {
        return false;
    }
    if (shown != 0) {
        picture = SECOND_PICTURE;
    }
    wr16(menu_task_animation + task, rd16(page_mark_pictures + picture));
    (void)MenuTaskDraw();
    return true;
}
