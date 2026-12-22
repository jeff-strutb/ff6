/* Menu tasks that draw the four party members' portraits in the main menu. */
#include "ff6.h"

enum { FRONT_ROW_X = 0x0E, BACK_ROW_X = 0x1A };

/* States of a portrait's task. */
enum { STANDS = 1, SLIDES = 4 };

/* Starts the portrait of one member at a height, and notes its slot, which it hands back. */
static u16 start_portrait(u16 member, u32 slot_kept, u16 height)
{
    u16 task = MenuTaskStart(3, at_MenuPortraitTask).x;
    u16 x_place;

    wr8(slot_kept, LO(task));
    x_place = MenuPortraitRowPlace(task, member);
    (void)MenuPortraitPicture(x_place, task, member);
    wr16(menu_task_down + task, height);
    (void)MenuPicturesBegin(task);
    return task;
}

/*
 * @routine C3:0A22 MenuPortraitFirst
 * WHAT IT DOES: Starts the first party member's portrait.
 * HOW: A task in group 3 at height $15; its slot is kept at $60.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 MenuPortraitFirst(void)
{
    return start_portrait(rd16(zero_word), menu_portrait_slots, 0x0015);
}

/*
 * @routine C3:0A4B MenuPortraitSecond
 * WHAT IT DOES: Starts the second party member's portrait.
 * HOW: A task in group 3 at height $45; its slot is kept at $61.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 MenuPortraitSecond(void)
{
    return start_portrait(1, menu_portrait_slots + 1, 0x0045);
}

/*
 * @routine C3:0A76 MenuPortraitThird
 * WHAT IT DOES: Starts the third party member's portrait.
 * HOW: A task in group 3 at height $75; its slot is kept at $62.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 MenuPortraitThird(void)
{
    return start_portrait(2, menu_portrait_slots + 2, 0x0075);
}

/*
 * @routine C3:0AA1 MenuPortraitFourth
 * WHAT IT DOES: Starts the fourth party member's portrait.
 * HOW: A task in group 3 at height $A5; its slot is kept at $63.
 * WAITS: no.
 * Entry: nothing. Exit: X is the task's slot.
 */
u16 MenuPortraitFourth(void)
{
    return start_portrait(3, menu_portrait_slots + 3, 0x00A5);
}

/*
 * @routine C3:0ACC MenuPortraitPicture
 * WHAT IT DOES: Gives a portrait's task the picture of its party member.
 * HOW: Bits 3 and 4 of the member's byte at $75 are his place in the party, for which the
 * portraits were loaded; a table at C3:0AE9 has a picture list for each. A's high byte goes into
 * the index, so it has to be 0.
 * WAITS: no.
 * Entry: A's high byte is to be 0, X the task, Y the member. Exit: carry clear.
 */
bool MenuPortraitPicture(u16 a, u16 x, u16 y)
{
    enum { PLACE_IN_PARTY = 0x18 };
    u8 place = rd8(DP(menu_party_flags, y)) & PLACE_IN_PARTY;
    u16 index = W(HI(a), place >> 2);

    wr16(menu_task_animation + x, rd16(menu_portrait_pictures + index));
    wr8(menu_task_animation_bank + x, 0xC3);
    return false;
}

/*
 * @routine C3:0AF1 MenuPortraitRowPlace
 * WHAT IT DOES: Puts a portrait where the member's battle row has it: further right for the
 * back row.
 * HOW: Bit 5 of the member's byte at $75 is the back row. While bit 1 of $45 is set all stand
 * as in the back row.
 * WAITS: no.
 * Entry: X is the task, Y the member. Exit: A is the X place.
 */
u16 MenuPortraitRowPlace(u16 x, u16 y)
{
    enum { ALL_ALIKE = 0x02, BACK_ROW = 0x20 };
    u16 place = FRONT_ROW_X;

    if ((rd8(menu_mode_flags) & ALL_ALIKE) || (rd8(DP(menu_party_flags, y)) & BACK_ROW)) {
        place = BACK_ROW_X;
    }
    wr16(menu_task_across + x, place);
    return place;
}

/*
 * @routine C3:0B12 MenuPortraitTask
 * WHAT IT DOES: Task: one party member's portrait.
 * HOW: Jump table of five states: begin, stand, slide right, slide left, sliding.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuPortraitTask(u16 a)
{
    return MenuPortraitStateTable(a);
}

/*
 * @routine C3:0B20 MenuPortraitBegin
 * WHAT IT DOES: State 0 of a portrait: marks it as one that does not move with the layer, and
 * draws it.
 * HOW: Moves on to state 1.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuPortraitStand.
 */
bool MenuPortraitBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_look + task, 1);
    return MenuPortraitStand();
}

/*
 * @routine C3:0B2A MenuPortraitStand
 * WHAT IT DOES: State 1 of a portrait: draws it until somebody asks it to go.
 * HOW: The top bit of the task's byte at $35C9 is the asking.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuPortraitStand(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_task_own + task) & 0x80) {
        return false;
    }
    (void)MenuTaskDraw();
    return true;
}

/* Sets a portrait sliding: a step for each of the next twelve frames. */
static bool begin_slide(u16 step)
{
    u16 task = rd16(menu_task_slot);

    wr16(menu_task_bar_begin + task, step);
    wr16(menu_task_counter + task, BACK_ROW_X - FRONT_ROW_X);
    return MenuPortraitSlide();
}

/*
 * @routine C3:0B38 MenuPortraitSlideRight
 * WHAT IT DOES: State 2 of a portrait: sets it sliding to the back row's place.
 * HOW: Twelve steps of one dot to the right.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuPortraitSlide.
 */
bool MenuPortraitSlideRight(void)
{
    return begin_slide(0x0001);
}

/*
 * @routine C3:0B4C MenuPortraitSlideLeft
 * WHAT IT DOES: State 3 of a portrait: sets it sliding to the front row's place.
 * HOW: Twelve steps of one dot to the left.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as MenuPortraitSlide.
 */
bool MenuPortraitSlideLeft(void)
{
    return begin_slide(0xFFFF);
}

/*
 * @routine C3:0B5E MenuPortraitSlide
 * WHAT IT DOES: State 4 of a portrait: moves it one step and draws it; after the last step it
 * stands again.
 * HOW: The steps left are at $3349, the step at $34CA.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true, which keeps the task.
 */
bool MenuPortraitSlide(void)
{
    u16 task = rd16(menu_task_slot);

    wr8(menu_task_state + task, SLIDES);
    if (rd16(menu_task_counter + task) != 0) {
        u16 step = rd16(menu_task_bar_begin + task);

        wr16(menu_task_across + task, (u16)(step + rd16(menu_task_across + task)));
        (void)dec16(menu_task_counter + task);
    } else {
        wr8(menu_task_state + task, STANDS);
    }
    (void)MenuTaskDraw();
    return true;
}
