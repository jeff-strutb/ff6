/* The cutscenes' tasks: small programs that each run once a frame, up to 128 at a time. */
#include "ff6.h"

/* A slot is two bytes in each of the arrays at $3200 to $3C00. */
enum { SLOTS_BYTES = 0x100 };

/*
 * @routine F0:7485 CutsceneTasksClear
 * WHAT IT DOES: Empties the sprite list and all task slots.
 * HOW: Clears eight of the arrays; those at $3500, $3600 and $3B00 are left as they are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTasksClear(void)
{
    u16 zero = rd16(zero_word);
    u16 slot;

    wr16(cutscene_task_now, zero);
    wr16(cutscene_task_count, zero);
    CutsceneSpritesClear();
    for (slot = 0; slot < SLOTS_BYTES; slot += 2) {
        wr16(cutscene_task_routine + slot, 0);
        wr16(cutscene_task_state + slot, 0);
        wr16(cutscene_task_look + slot, 0);
        wr16(cutscene_task_x + slot, 0);
        wr16(cutscene_task_y + slot, 0);
        wr16(cutscene_task_speed_x + slot, 0);
        wr16(cutscene_task_speed_y + slot, 0);
        wr16(cutscene_task_work + slot, 0);
    }
}

/*
 * @routine F0:74B7 CutsceneSpritesClear
 * WHAT IT DOES: Hides all 128 sprites in the list at $0300.
 * HOW: Each goes to x 1, y $E0, below the picture, with tile 1. The 32 bytes of high bits at $0500 are
 * cleared with the zero word at $00.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSpritesClear(void)
{
    enum { HIDDEN_PLACE = 0xE001, EMPTY_TILE = 0x0001, LIST_BYTES = 0x200, HIGH_BYTES = 0x20 };
    u16 zero;
    u16 at;

    for (at = 0; at != LIST_BYTES; at += 4) {
        wr16(cutscene_sprites + at, HIDDEN_PLACE);
        wr16(cutscene_sprites + at + 2, EMPTY_TILE);
    }
    zero = rd16(zero_word);
    at = zero;
    do {
        wr16(cutscene_sprite_high_bits + at, zero);
        at = (u16)(at + 2);
    } while (at != HIGH_BYTES);
}

/*
 * @routine F0:74DC CutsceneTaskStart
 * WHAT IT DOES: Starts a task.
 * HOW: Finds a slot, notes in it at $3C01 which task was running, and counts it at $1F.
 * WAITS: no, unless every slot is taken: see CutsceneTaskFindSlot.
 * Entry: A is the group, Y the task's address in the program. Exit: X is the slot; carry as the search
 * leaves it.
 */
struct r_x16_c CutsceneTaskStart(u8 a, u16 y)
{
    struct r_x16_c task = CutsceneTaskFindSlot(a, y);
    u8 running = rd8(cutscene_task_now);

    wr8(cutscene_task_look + 1 + task.x, running);
    (void)inc8(cutscene_task_count);
    return task;
}

/*
 * @routine F0:74E9 CutsceneTaskFindSlot
 * WHAT IT DOES: Finds the first free slot from a group's place on and puts a task into it.
 * HOW: The groups begin 16 slots apart, and tasks run in slot order, so a lower group's sprites
 * lie in front.
 * WAITS: no; but if no slot is free the task goes into the last one and the original stops
 * there for good in a loop, a trap for its makers.
 * Entry: A is the group, Y the task's address. Exit: X is the slot; carry is clear unless the group has
 * bit 3 set and its first slot was free.
 */
struct r_x16_c CutsceneTaskFindSlot(u8 a, u16 y)
{
    u16 slot = (u8)(a << 5);
    bool c = (a & 0x08) != 0;

    while (rd16(cutscene_task_routine + slot) != 0) {
        slot = (u16)(slot + 2);
        c = slot >= SLOTS_BYTES;
        if (slot == SLOTS_BYTES) {
            wr16(cutscene_task_routine + (SLOTS_BYTES - 2), y);
            for (;;) {
            }
        }
    }
    wr16(cutscene_task_routine + slot, y);
    return (struct r_x16_c){ slot, c };
}

/*
 * @routine F0:750F CutsceneTasksRun
 * WHAT IT DOES: Runs all tasks once and builds the frame's sprite list from what they draw.
 * HOW: Sets the pointers into the sprite list ($0A) and its high bits ($0C, with the group of four at
 * $23 and $24) and the number of sprites free ($21). Each task's slot goes to $1D, its address to $1B,
 * and it is called with twice its state. A task that hands false back is over: its slot is
 * freed and it is counted off at $1F. At the end the sprites not used are hidden.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTasksRun(void)
{
    enum { ALL_SPRITES = 0x80 };
    u16 slot;

    wr16(cutscene_sprite_next, PTR(cutscene_sprites));
    wr16(cutscene_sprite_bits_next, PTR(cutscene_sprite_high_bits));
    wr8(cutscene_sprite_bits_turn, 3);
    wr8(cutscene_sprite_bits, 0);
    wr16(cutscene_sprites_left, ALL_SPRITES);
    slot = rd16(zero_word);
    do {
        u16 routine = rd16(cutscene_task_routine + slot);

        if (routine != 0) {
            u8 state;
            bool goes_on;

            wr16(cutscene_task_now, slot);
            wr16(cutscene_task_address, routine);
            state = rd8(cutscene_task_state + slot);
            goes_on = CutsceneTaskCall((u8)(state << 1), (state & 0x80) != 0);
            if (!goes_on) {
                wr16(cutscene_task_routine + slot, 0);
                wr16(cutscene_task_state + slot, 0);
                wr16(cutscene_task_look + slot, 0);
                wr16(cutscene_task_work + slot, 0);
                (void)dec16(cutscene_task_count);
            }
        }
        slot = (u16)(slot + 2);
    } while (slot != SLOTS_BYTES);
    CutsceneSpritesHideRest();
}

/*
 * @routine F0:755C CutsceneTaskCall
 * WHAT IT DOES: Calls the task whose address is at $1B.
 * HOW: A jump through the pointer; the task's own carry comes back.
 * WAITS: no.
 * Entry: A is twice the task's state, carry that state's top bit. Exit: true if the task
 * goes on, false when it is over.
 */
bool CutsceneTaskCall(u16 a, bool c)
{
    return CutsceneTaskJump(rd16(cutscene_task_address), a, c);
}
