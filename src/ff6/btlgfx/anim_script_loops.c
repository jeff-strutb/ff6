/* Battle animation scripts: loops. */
#include "ff6.h"

/*
 * A loop begins with a command that keeps the script's place at $6F89 of the slot and the
 * number of rounds at $6F8B, and ends with one that goes back there while rounds are
 * left. The place kept is that of the opening command's last byte, so that the reader's
 * own step leads to the first command inside. Loops do not nest. A slot may also count
 * its rounds at $6F8C, which is added to the numbers of its pictures: each round then
 * shows the next set.
 */
static u8 script_byte(void)
{
    return rd8(rd24(anim_script_at));
}

static struct r_a16_x16 with_slot(u8 acc, u16 slot)
{
    return (struct r_a16_x16){ acc, slot };
}

/* A closing command has no parameter: the reader's step must lead to the next one. */
static void script_back(void)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) - 1));
}

/*
 * @routine C1:F7CF BattleGfxAnimLoopStart
 * WHAT IT DOES: Script command: begins a loop.
 * HOW: The parameter is how many times to go back.
 * WAITS: no.
 * Entry: nothing. Exit: the number and the slot.
 */
struct r_a16_x16 BattleGfxAnimLoopStart(void)
{
    u16 slot = rd16(animation_slot);
    u8 rounds;

    wr16(slot_loop_place + slot, rd16(anim_script_at));
    rounds = script_byte();
    wr8(slot_loop_rounds + slot, rounds);
    return with_slot(rounds, slot);
}

/*
 * @routine C1:F7E2 BattleGfxAnimLoopStartByTargets
 * WHAT IT DOES: Script command: begins a loop as long as the start of the attack's
 * animations on all its targets takes.
 * HOW: Goes back as many times as $6084 says: 1, and 8 more for each target's animation
 * started. The count at $6F8C starts at 0.
 * WAITS: no.
 * Entry: nothing. Exit: the number and the slot.
 */
struct r_a16_x16 BattleGfxAnimLoopStartByTargets(void)
{
    u16 slot = rd16(animation_slot);
    u8 rounds;

    wr16(slot_loop_place + slot, rd16(anim_script_at));
    rounds = rd8(targets_loop_rounds);
    wr8(slot_loop_rounds + slot, rounds);
    wr8(slot_picture_added + slot, 0);
    return with_slot(rounds, slot);
}

/*
 * @routine C1:F7F9 BattleGfxAnimPictureLoopStart
 * WHAT IT DOES: Script command: begins a loop whose rounds move the pictures on.
 * HOW: The parameter is how many times to go back; the count at $6F8C starts at 0.
 * WAITS: no.
 * Entry: nothing. Exit: the number and the slot.
 */
struct r_a16_x16 BattleGfxAnimPictureLoopStart(void)
{
    u16 slot = rd16(animation_slot);
    u8 rounds;

    wr16(slot_loop_place + slot, rd16(anim_script_at));
    rounds = script_byte();
    wr8(slot_loop_rounds + slot, rounds);
    wr8(slot_picture_added + slot, 0);
    return with_slot(rounds, slot);
}

/*
 * @routine C1:F80F BattleGfxAnimLoopWhileOthersRun
 * WHAT IT DOES: Script command: goes back to the loop's start while any slot of the
 * figures still runs.
 * HOW: Looks at $6A2E of the 80 slots of the figures and of the first layer slot. The
 * number of rounds does not count.
 * WAITS: no; the loop is the script's own.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLoopWhileOthersRun(void)
{
    enum { SLOT_SIZE = 0x10, SLOTS_END = 0x510 };
    u16 slot;

    wr8(display_scratch_10, 0);
    for (u16 other = 0; other != SLOTS_END; other += SLOT_SIZE) {
        u8 running = rd8(display_scratch_10);

        running |= rd8(slot_kind + other);
        wr8(display_scratch_10, running);
    }
    slot = rd16(animation_slot);
    if (rd8(display_scratch_10) != 0) {
        wr16(anim_script_at, rd16(slot_loop_place + slot));
    } else {
        script_back();
    }
    return with_slot(0, slot);
}

/*
 * @routine C1:F842 BattleGfxAnimLoopEnd
 * WHAT IT DOES: Script command: ends a loop.
 * HOW: Goes back while $6F8B is not 0, and takes one from it.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLoopEnd(u16 acc)
{
    u16 slot = rd16(animation_slot);

    if (rd8(slot_loop_rounds + slot) == 0) {
        script_back();
        return (struct r_a16_x16){ W(HI(acc), 0), slot };
    }
    wr16(anim_script_at, rd16(slot_loop_place + slot));
    (void)dec8(slot_loop_rounds + slot);
    return with_slot(0, slot);
}

/*
 * @routine C1:F85E BattleGfxAnimPictureLoopEnd
 * WHAT IT DOES: Script command: ends a loop whose rounds move the pictures on.
 * HOW: Goes back while $6F8B is not 0, takes one from it and adds one to $6F8C, which goes
 * back to 0 at the end.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimPictureLoopEnd(u16 acc)
{
    u16 slot = rd16(animation_slot);

    if (rd8(slot_loop_rounds + slot) == 0) {
        script_back();
        wr8(slot_picture_added + slot, 0);
        return (struct r_a16_x16){ W(HI(acc), 0), slot };
    }
    wr16(anim_script_at, rd16(slot_loop_place + slot));
    (void)dec8(slot_loop_rounds + slot);
    (void)inc8(slot_picture_added + slot);
    return with_slot(0, slot);
}

/*
 * @routine C1:FBBB BattleGfxAnimCyclePictures
 * WHAT IT DOES: Script command: moves the slot's pictures on by one every few frames, round
 * and round.
 * HOW: Two parameters: the frames between two steps; then, in the low half, the number
 * at which $6F8C starts again and, in the upper half, from where. $6F8D counts the frames.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimCyclePictures(void)
{
    u16 slot = rd16(animation_slot);

    if (dec8(slot_picture_frames + slot) == 0) {
        u8 shift;

        wr8(slot_picture_frames + slot, script_byte());
        wr8(display_scratch_10, rd8(rd24(anim_script_at) + 1) & 0x0F);
        (void)inc8(slot_picture_added + slot);
        shift = rd8(slot_picture_added + slot);
        if (shift == rd8(display_scratch_10)) {
            wr8(slot_picture_added + slot, rd8(rd24(anim_script_at) + 1) >> 4);
        }
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    return slot;
}
