/* Palettes of sixteen colours, copied at once or faded into others by a task. */
#include "ff6.h"

/*
 * @routine C3:0F8E MenuPaletteCopy
 * WHAT IT DOES: Copies sixteen colours into bank $7E at once.
 * HOW: Word by word, by the pointers at $EB and $E7.
 * WAITS: no.
 * Entry: A is the source's bank, X its address, Y the address in bank $7E. Exit: nothing.
 */
void MenuPaletteCopy(u8 a, u16 x, u16 y)
{
    enum { PALETTE_BYTES = 0x20 };
    u16 at;

    wr8(menu_scratch_bank_2, a);
    wr16(menu_scratch_address_1, y);
    wr16(menu_scratch_address_2, x);
    wr8(menu_scratch_bank_1, 0x7E);
    at = rd16(zero_word);
    do {
        u16 colour = rd16(rd24(menu_scratch_address_2) + at);

        wr16(rd24(menu_scratch_address_1) + at, colour);
        at = (u16)(at + 2);
    } while (at != PALETTE_BYTES);
}

/*
 * @routine C3:0FAA MenuPaletteFadeStart
 * WHAT IT DOES: Starts a task that fades sixteen colours in bank $7E into sixteen others.
 * HOW: The task's slot keeps the two addresses and banks and the frames from step to step.
 * WAITS: no.
 * Entry: A is the number of frames between steps, X the address of the colours to
 * reach with their bank at $ED, Y that of the colours to change. Exit: nothing.
 */
void MenuPaletteFadeStart(u8 a, u16 x, u16 y)
{
    u16 slot;

    wr16(menu_scratch_address_1, y);
    wr16(menu_scratch_address_2, x);
    wr8(menu_scratch_bank_1, 0x7E);
    slot = MenuTaskStart(0, at_MenuPaletteFadeTask).x;
    wr8(menu_task_fade_frames + slot, a);
    wr8(menu_task_animation_step + slot, rd8(menu_scratch_bank_1));
    wr8(menu_task_step_frames + slot, rd8(menu_scratch_bank_2));
    wr16(menu_task_across_fine + slot, rd16(menu_scratch_address_1));
    wr16(menu_task_down_fine + slot, rd16(menu_scratch_address_2));
}

/*
 * @routine C3:0FDD MenuPaletteFadeTask
 * WHAT IT DOES: Task: fades one palette into another.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true keeps the task, false ends it.
 */
bool MenuPaletteFadeTask(u16 a)
{
    return MenuPaletteFadeStateTable(a);
}

/*
 * @routine C3:0FE5 MenuPaletteFadeBegin
 * WHAT IT DOES: First state of a fade: 31 steps are to come.
 * HOW: The count goes to $3349, its high byte is 0; next state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true, which keeps the task.
 */
bool MenuPaletteFadeBegin(void)
{
    enum { STEPS = 31 };
    u16 task = rd16(menu_task_slot);

    wr8(menu_task_counter + task, STEPS);
    wr8(menu_task_counter + 1 + task, rd8(zero_word));
    (void)inc8(menu_task_state + task);
    return true;
}

/*
 * @routine C3:0FF6 MenuPaletteFadeRun
 * WHAT IT DOES: Second state of a fade: takes one step each time its pause is over.
 * HOW: The pause is counted at $35C9 and begins again from $37CA. A step moves all sixteen
 * colours; the number of steps left at $3349 tells each part of a colour if it is time to
 * move. The task ends when no steps are left.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true keeps the task, false ends it.
 */
bool MenuPaletteFadeRun(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_task_own + task) == 0) {
        wr8(menu_task_own + task, rd8(menu_task_fade_frames + task));
        wr8(menu_scratch_byte_3, rd8(menu_task_animation_step + task));
        wr8(menu_scratch_entry, rd8(menu_task_step_frames + task));
        wr16(menu_scratch_byte_1, rd16(menu_task_across_fine + task));
        wr16(menu_scratch_byte_4, rd16(menu_task_down_fine + task));
        wr16(menu_scratch_word_1, rd16(menu_task_counter + task));
        MenuPaletteFadeStep();
        task = rd16(menu_task_slot);
        if (rd8(menu_task_counter + task) == 0) {
            return false;
        }
        if (dec8(menu_task_counter + task) == 0) {
            return false;
        }
    }
    (void)dec8(menu_task_own + task);
    return true;
}

/*
 * @routine C3:1037 MenuPaletteFadeStep
 * WHAT IT DOES: Moves sixteen colours one step towards sixteen others.
 * HOW: Each pair goes to $E7 and $E9, and the changed colour comes back at $E7.
 * WAITS: no.
 * Entry: pointers at $E0 (to change) and $E3 (to reach), steps left at $F1. Exit: nothing.
 */
void MenuPaletteFadeStep(void)
{
    enum { COLOURS = 16 };
    u16 at = rd16(zero_word);
    int left;

    for (left = COLOURS; left != 0; left--) {
        wr16(menu_scratch_address_1, rd16(rd24(menu_scratch_byte_1) + at));
        wr16(menu_scratch_bank_1, rd16(rd24(menu_scratch_byte_4) + at));
        MenuColourStep();
        wr16(rd24(menu_scratch_byte_1) + at, rd16(menu_scratch_address_1));
        at = (u16)(at + 2);
    }
}

/* One part of a colour, 5 bits from `shift` on, a step towards its goal; the result goes to
   `kept`. Down it goes at once, up only when the steps left are no more than the way to go. */
static void step_colour_part(u32 kept, unsigned shift)
{
    u16 mask = (u16)(0x1F << shift);
    u16 one = (u16)(1 << shift);
    u16 now, goal;

    wr16(kept, rd16(menu_scratch_address_1) & mask);
    goal = rd16(menu_scratch_bank_1) & mask;
    now = rd16(kept);
    if (goal < now) {
        wr16(kept, (u16)(rd16(kept) - one));
    } else if (goal > now && ((goal - now) >> shift) >= rd16(menu_scratch_word_1)) {
        wr16(kept, (u16)(rd16(kept) + one));
    }
}

/*
 * @routine C3:1051 MenuColourStep
 * WHAT IT DOES: Moves one colour a step towards another, red, green and blue each by itself.
 * HOW: A part that has to go down does so at each step until it is there. One that has to go up
 * waits until the steps left are no more than its distance, so all risers arrive together.
 * WAITS: no.
 * Entry: the colour at $E7, the goal at $E9, steps left at $F1. Exit: the colour at $E7.
 */
void MenuColourStep(void)
{
    u16 colour;

    step_colour_part(menu_scratch_address_2, 0);
    step_colour_part(menu_scratch_bank_2, 5);
    step_colour_part(menu_scratch_address_3, 10);
    colour = rd16(menu_scratch_address_2);
    colour |= rd16(menu_scratch_bank_2);
    colour |= rd16(menu_scratch_address_3);
    wr16(menu_scratch_address_1, colour);
}
