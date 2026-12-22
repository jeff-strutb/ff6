/* anim_script_loops.c: loops of animation scripts, one at a time to a slot; its rounds may move the pictures on. */
#include "btlgfx/btlgfx_anim_player.h"

/* Goes back to the first command of the loop. */
static void loop_again(void)
{
    anim_script = anim_slot->loop_script;
}

/* A command that ends a loop has no parameter, so the script goes on right behind it. */
static void loop_over(void)
{
    anim_script--;
}

/*
 * @routine C1:F7CF BattleGfxAnimLoopStart
 * WHAT IT DOES: Script command: begins a loop that goes back so many times.
 */
void BattleGfxAnimLoopStart(void)
{
    anim_slot->loop_script = anim_script;
    anim_slot->loop_rounds = *anim_script;
}

/*
 * @routine C1:F7E2 BattleGfxAnimLoopStartByTargets
 * WHAT IT DOES: Script command: begins a loop as long as the start of the attack's animations on all its targets takes.
 */
void BattleGfxAnimLoopStartByTargets(void)
{
    anim_slot->loop_script = anim_script;
    anim_slot->loop_rounds = targets_loop_rounds;
    anim_slot->picture_added = 0;
}

/*
 * @routine C1:F7F9 BattleGfxAnimPictureLoopStart
 * WHAT IT DOES: Script command: begins a loop whose rounds move the pictures on.
 */
void BattleGfxAnimPictureLoopStart(void)
{
    BattleGfxAnimLoopStart();
    anim_slot->picture_added = 0;
}

/*
 * @routine C1:F80F BattleGfxAnimLoopWhileOthersRun
 * WHAT IT DOES: Script command: goes back to the loop's start while any slot of the figures, or that of layer 1, runs.
 */
void BattleGfxAnimLoopWhileOthersRun(void)
{
    for (u8 n = 0; n <= SLOT_LAYER_1; n++) {
        if (anim_slots[n].kind != SLOT_FREE) {
            loop_again();
            return;
        }
    }
    loop_over();
}

/*
 * @routine C1:F842 BattleGfxAnimLoopEnd
 * WHAT IT DOES: Script command: ends a loop.
 */
void BattleGfxAnimLoopEnd(void)
{
    if (anim_slot->loop_rounds == 0) {
        loop_over();
        return;
    }
    anim_slot->loop_rounds--;
    loop_again();
}

/*
 * @routine C1:F85E BattleGfxAnimPictureLoopEnd
 * WHAT IT DOES: Script command: ends a loop whose rounds move the pictures on.
 */
void BattleGfxAnimPictureLoopEnd(void)
{
    if (anim_slot->loop_rounds == 0) {
        anim_slot->picture_added = 0;
        loop_over();
        return;
    }
    anim_slot->loop_rounds--;
    anim_slot->picture_added++;
    loop_again();
}

/*
 * @routine C1:FBBB BattleGfxAnimCyclePictures
 * WHAT IT DOES: Script command: moves the slot's pictures on by one every few frames, round and round.
 * HOW: The first parameter is the frames between two steps. The second has in its lower half the count that is one too
 * many, and in its upper half where it starts again.
 */
void BattleGfxAnimCyclePictures(void)
{
    anim_slot->picture_frames--;
    if (anim_slot->picture_frames == 0) {
        anim_slot->picture_frames = anim_script[0];
        anim_slot->picture_added++;
        if (anim_slot->picture_added == (anim_script[1] & 0x0F)) {
            anim_slot->picture_added = anim_script[1] >> 4;
        }
    }
    BattleGfxAnimSkipOne();
}
