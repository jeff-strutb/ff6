/* animation_sprite_frames.c: the frames of animations as sprites, looking each way. */
#include "btlgfx/btlgfx_anim_player.h"

AnimFrame anim_frames[2][ANIM_FRAMES];

/*
 * @routine C1:A030 BattleGfxClearFrameLists
 * WHAT IT DOES: Leaves no sprites in any of an animation's frames.
 */
void BattleGfxClearFrameLists(void)
{
    for (u8 n = 0; n < ANIM_FRAMES; n++) {
        anim_frames[0][n].count = 0;
        anim_frames[1][n].count = 0;
    }
}

/*
 * @routine C1:A0C3 BattleGfxListFrames
 * WHAT IT DOES: Makes an animation's frames into sprites, from `plain` and `mirrored` on.
 * HOW: Places are counted from the frame's middle. Looking the other way a part lies as far from it on the other side,
 * and is turned round itself.
 */
static void list_frames(const AnimPictures *pictures, u8 plain, u8 mirrored)
{
    s16 middle_x = (s16)(pictures->size.width * 8);
    s16 middle_y = (s16)(pictures->size.height * 8);

    for (u8 n = 0; n < pictures->frames && plain + n < ANIM_FRAMES && mirrored + n < ANIM_FRAMES; n++) {
        AnimFrame *to = &anim_frames[0][plain + n];
        AnimFrame *to_mirrored = &anim_frames[1][mirrored + n];
        u32 at = anim_frame_starts[pictures->first_frame + n];
        u32 end = anim_frame_starts[pictures->first_frame + n + 1];
        u8 count = 0;

        for (; at < end && count < ANIM_FRAME_PARTS; at++, count++) {
            const FramePart *part = &anim_frame_parts[at];
            SpritePart sprite = {
                .x = (s8)(part->column * 16 - middle_x), .y = (s8)(part->row * 16 - middle_y),
                .tile = part->tile, .hflip = part->hflip, .vflip = part->vflip
            };

            to->parts[count] = sprite;
            sprite.x = (s8)(middle_x - part->column * 16 - 16);
            sprite.hflip = !sprite.hflip;
            to_mirrored->parts[count] = sprite;
        }
        to->count = count;
        to_mirrored->count = count;
    }
}

/*
 * @routine C1:A0B2 BattleGfxListOwnFrames
 * WHAT IT DOES: Makes the animation's own frames the only ones there are.
 */
void BattleGfxListOwnFrames(const AnimPictures *pictures)
{
    BattleGfxClearFrameLists();
    list_frames(pictures, 0, 0);
}

/*
 * @routine C1:A07D BattleGfxListSharedFrames
 * WHAT IT DOES: Adds the frames of one of the shared animations, in their own place behind the others.
 */
static void list_shared_frames(u8 number)
{
    const SharedFrames *shared = &shared_frames[number];

    list_frames(&anim_pictures[shared->number], shared->plain, shared->mirrored);
}

/*
 * @routine C1:A048 BattleGfxListWeaponFrames
 * WHAT IT DOES: Adds the shared animations a weapon needs.
 */
void BattleGfxListWeaponFrames(void)
{
    for (u8 number = 1; number < SHARED_ANIMATIONS; number++) {
        list_shared_frames(number);
    }
}

/*
 * @routine C1:A0A9 BattleGfxListSpellFrames
 * WHAT IT DOES: Adds the two shared animations a spell or skill needs.
 */
void BattleGfxListSpellFrames(void)
{
    list_shared_frames(0);
    list_shared_frames(SHARED_ANIMATIONS - 1);
}
