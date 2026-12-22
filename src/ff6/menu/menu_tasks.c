/* The menu's tasks: up to 64 small routines that each run once a frame and draw their sprite. */
#include "ff6.h"

/*
 * A task's slot is a word in each of a row of tables of $80 bytes, and is named by its offset in
 * them. $3249: the routine, 0 for a free slot. $3649: its state. $33CA and $344A: its place.
 * $32C9 and $35CA: its list of pictures and that list's bank. $36C9: the place in the list.
 * $36CA: frames until the next picture.
 */
enum { SLOT_BYTES = 0x80 };

/*
 * @routine C3:1114 MenuTasksClear
 * WHAT IT DOES: Forgets all tasks and hides all sprites.
 * HOW: Clears the running slot at $2D and the count at $2F, the sprite list, and eight of the
 * slot tables.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTasksClear(void)
{
    u16 zero = rd16(zero_word);
    u16 slot;

    wr16(menu_task_slot, zero);
    wr16(menu_task_count, zero);
    MenuSpritesHide();
    for (slot = 0; slot != SLOT_BYTES; slot = (u16)(slot + 2)) {
        wr16(menu_task_routines + slot, 0);
        wr16(menu_task_state + slot, 0);
        wr16(menu_task_own + slot, 0);
        wr16(menu_task_palette + slot, 0);
        wr16(menu_task_across_fine + slot, 0);
        wr16(menu_task_down_fine + slot, 0);
        wr16(menu_task_speed_across + slot, 0);
        wr16(menu_task_speed_down + slot, 0);
    }
}

/*
 * @routine C3:114E MenuSpritesHide
 * WHAT IT DOES: Puts all 128 sprites below the picture.
 * HOW: Each gets X 1, Y $E0, tile 1 and no attributes in the list at $0300; the 32 bytes of
 * high bits at $0500 are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSpritesHide(void)
{
    enum { SPRITE_BYTES = 0x200, HIGH_BYTES = 0x20, BELOW_PICTURE = 0xE001, TILE_1 = 0x0001 };
    u16 at = rd16(zero_word);
    u16 zero;

    do {
        wr16(sprite_table + at, BELOW_PICTURE);
        at = (u16)(at + 2);
        wr16(sprite_table + at, TILE_1);
        at = (u16)(at + 2);
    } while (at != SPRITE_BYTES);
    zero = rd16(zero_word);
    at = zero;
    do {
        wr16(the_end_random_place + at, zero);
        at = (u16)(at + 2);
    } while (at != HIGH_BYTES);
}

/*
 * @routine C3:1173 MenuTaskStart
 * WHAT IT DOES: Starts a task.
 * HOW: Finds a slot, notes in it at $374A which task was running, and counts it at $2F.
 * WAITS: no, unless every slot is taken: see MenuTaskFindSlot.
 * Entry: A is the group, Y the task's address in this bank. Exit: X is the slot; carry as the
 * search leaves it.
 */
struct r_x16_c MenuTaskStart(u8 a, u16 y)
{
    struct r_x16_c task = MenuTaskFindSlot(a, y);
    u8 running = rd8(menu_task_slot);

    wr8(menu_task_started_by + task.x, running);
    (void)inc8(menu_task_count);
    return task;
}

/*
 * @routine C3:118B MenuTaskFindSlot
 * WHAT IT DOES: Finds the first free slot from a group's place on and puts a task into it.
 * HOW: The groups begin eight slots apart, and tasks run in slot order, so a lower group's
 * sprites lie in front.
 * WAITS: no; but if no slot is free the task goes into the last one and the original stops
 * there for good in a loop, a trap for its makers.
 * Entry: A is the group, Y the task's address. Exit: X is the slot; carry is clear for any group
 * below 16.
 */
struct r_x16_c MenuTaskFindSlot(u8 a, u16 y)
{
    u16 slot = (u8)(a << 4);
    bool c = (a & 0x10) != 0;

    while (rd16(menu_task_routines + slot) != 0) {
        slot = (u16)(slot + 2);
        c = slot >= SLOT_BYTES;
        if (slot == SLOT_BYTES) {
            wr16(menu_task_routines + (SLOT_BYTES - 2), y);
            for (;;) {
            }
        }
    }
    wr16(menu_task_routines + slot, y);
    return (struct r_x16_c){ slot, c };
}

/*
 * @routine C3:11B0 MenuTasksRun
 * WHAT IT DOES: Runs all tasks once and builds the frame's sprite list from what they draw.
 * HOW: Sets the pointers into the sprite list ($0E) and its high bits ($10, with the group of
 * four at $33 and $34) and the number of sprites free ($31). Each task's address goes to $2B,
 * its slot to $2D, and it is called with twice its state. A task that comes back with false is
 * over: its words at $3249, $3649, $35C9 and $3749 are cleared, which frees the slot, and it is
 * counted off at $2F. At the end the sprites not used are hidden.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool MenuTasksRun(void)
{
    u16 slot;

    wr16(menu_sprite_place, PTR(sprite_table));
    wr16(menu_sprite_bits_place, PTR(the_end_random_place));
    wr8(menu_sprite_bits_turn, 3);
    wr8(menu_sprite_bits, 0);
    wr16(menu_sprites_left, SLOT_BYTES);
    slot = rd16(zero_word);
    do {
        u16 routine = rd16(menu_task_routines + slot);

        if (routine != 0) {
            u8 state;

            wr16(menu_task_slot, slot);
            wr16(menu_task_routine, routine);
            state = rd8(menu_task_state + slot);
            if (!MenuTaskCall((u8)(state << 1))) {
                wr16(menu_task_routines + slot, 0);
                wr16(menu_task_state + slot, 0);
                wr16(menu_task_own + slot, 0);
                wr16(menu_task_palette + slot, 0);
                (void)dec16(menu_task_count);
            }
        }
        slot = (u16)(slot + 2);
    } while (slot != SLOT_BYTES);
    MenuSpritesHideRest();
    return true;
}

/*
 * @routine C3:1203 MenuTaskCall
 * WHAT IT DOES: Calls the task whose address is at $2B.
 * HOW: A jump through the pointer, so what the task hands back comes back from here.
 * WAITS: no.
 * Entry: A is twice the task's state. Exit: true if the task goes on, false when it is over.
 */
bool MenuTaskCall(u16 a)
{
    return MenuTaskJump(rd16(menu_task_routine), a);
}

/*
 * @routine C3:1206 MenuPicturesBegin
 * WHAT IT DOES: Starts a task's list of pictures from its first one.
 * HOW: An entry is a word with the picture's address and a byte with the frames it stays; that
 * byte goes to the task's counter.
 * WAITS: no.
 * Entry: X is the task's slot, with the list set. Exit: A's low byte is the frames, its high
 * byte that of the list's address.
 */
u16 MenuPicturesBegin(u16 x)
{
    enum { FRAMES = 2 };
    u16 list;
    u8 frames;

    wr8(menu_task_animation_step + x, 0);
    list = rd16(menu_task_animation + x);
    wr16(menu_scratch_address_2, list);
    wr8(menu_scratch_bank_2, rd8(menu_task_animation_bank + x));
    frames = rd8(rd24(menu_scratch_address_2) + FRAMES);
    wr8(menu_task_step_frames + x, frames);
    return W(HI(list), frames);
}

/*
 * @routine C3:1221 MenuTaskDraw
 * WHAT IT DOES: Moves a task's list of pictures on by a frame and draws the picture.
 * HOW: The two halves, one after the other.
 * WAITS: no.
 * Entry: the task at $2D. Exit: X as the drawing leaves it.
 */
u16 MenuTaskDraw(void)
{
    u16 task = MenuPicturesStep();

    return MenuSpriteDraw(LO(task));
}

/*
 * @routine C3:1227 MenuPicturesStep
 * WHAT IT DOES: Moves a task's list of pictures on by a frame.
 * HOW: The counter at $36CA is the frames left. $FE holds the picture for good, $FF is the end
 * of the list and starts it again, 0 takes the next entry, three bytes on; anything else counts
 * down.
 * WAITS: no.
 * Entry: the task at $2D. Exit: X is the task's slot.
 */
u16 MenuPicturesStep(void)
{
    enum { HOLD = 0xFE, AGAIN = 0xFF, ENTRY_BYTES = 3 };
    u16 task = rd16(menu_task_slot);

    wr16(menu_scratch_address_2, rd16(menu_task_animation + task));
    wr8(menu_scratch_bank_2, rd8(menu_task_animation_bank + task));
    for (;;) {
        u8 frames = rd8(menu_task_step_frames + task);

        if (frames == HOLD) {
            break;
        }
        if (frames == AGAIN) {
            wr8(menu_task_animation_step + task, 0);
        } else if (rd8(menu_task_step_frames + task) != 0) {
            (void)dec8(menu_task_step_frames + task);
            break;
        } else {
            wr8(menu_task_animation_step + task, (u8)(rd8(menu_task_animation_step + task) + ENTRY_BYTES));
        }
        task = MenuSpriteStepFrames(LO(task));
    }
    return task;
}
