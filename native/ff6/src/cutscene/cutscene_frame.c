/* cutscene_frame.c: what a new frame brings to a cutscene: time goes on, and the pad is read. */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"
#include "input/pads.h"
#include "system/game.h"

u16 cutscene_countdown;
u8 cutscene_frame_count;
u8 cutscene_step;

static Buttons held_before;             /* $08: at the last reading */
static Buttons pressed;                 /* $06 */

/*
 * @routine F0:721B CutscenePadRead
 * WHAT IT DOES: Notes the first pad's buttons and which are newly pressed.
 * HOW: A button that is still held from before the scene is not a new one until it has been let go.
 */
static void CutscenePadRead(void)
{
    Buttons held = pad_held(0);

    pressed = held & (Buttons)~held_before;
    held_before = held;
}

/*
 * @routine F0:71FD CutsceneFrameWait
 * @routine F0:7233 CutsceneVblankInterrupt
 * WHAT IT DOES: The start of each frame of a scene but its first: a frame less of the step, and the pad.
 */
void CutsceneFrameTurn(void)
{
    if (cutscene_countdown != 0) {
        cutscene_countdown--;
    }
    cutscene_frame_count++;
    CutscenePadRead();
}

/*
 * WHAT IT DOES: Whether the A button ends the scene in this frame. It is noted for the event that started the scene,
 * and the scene counts as over.
 */
bool CutsceneCutShort(void)
{
    if ((pressed & BUTTON_A) == 0) {
        return false;
    }
    menu_request.which = SCENE_CUT_SHORT;
    cutscene_step = SCENE_OVER;
    return true;
}

/*
 * @routine F0:7815 CutsceneVariablesClear
 * WHAT IT DOES: Puts the scene's variables to their start, all but the count of random bytes, which goes on.
 */
void CutsceneVariablesClear(void)
{
    cutscene_countdown = 0;
    cutscene_frame_count = 0;
    cutscene_step = 0;
    cutscene_waves_over = false;
    cutscene_pictures_over = false;
    held_before = pad_held(0);
    pressed = 0;
}
