/* animation_layer_maps.c: the frames of animations that are drawn on layers 1 and 3, as maps. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"

FrameMap layer_1_frame_maps[LAYER_1_FRAMES];
FrameMap layer_3_frame_maps[LAYER_3_FRAMES];

static void clear_maps(FrameMap *maps, u8 count, u16 empty)
{
    for (u8 n = 0; n < count; n++) {
        for (u8 row = 0; row < 16; row++) {
            for (u8 column = 0; column < 16; column++) {
                maps[n].cells[row][column] = (Cell){ .tile = empty };
            }
        }
    }
}

/*
 * @routine C1:9EC7 BattleGfxClearLayer1Maps
 * @routine C1:9EC3 BattleGfxClearLayer1MapsFar
 * WHAT IT DOES: Empties the maps of layer 1's animation frames.
 */
void BattleGfxClearLayer1Maps(void)
{
    clear_maps(layer_1_frame_maps, LAYER_1_FRAMES, TILE_EMPTY);
}

/*
 * @routine C1:9EEB BattleGfxClearLayer3Maps
 * WHAT IT DOES: Empties the maps of layer 3's animation frames.
 */
void BattleGfxClearLayer3Maps(void)
{
    clear_maps(layer_3_frame_maps, LAYER_3_FRAMES, EMPTY_LETTER);
}

/*
 * @routine C1:9F1E BattleGfxFaceMaps
 * WHAT IT DOES: Tells whether a figure looks to the right: then what belongs to it is mirrored.
 */
bool figure_looks_right(u8 figure)
{
    if (figure_is_enemy(figure)) {
        const EnemyFigure *enemy = &enemy_figures[enemy_of(figure)];

        return enemy->faces_left == enemy->mirror_now;
    }
    return figure < MEMBERS && member_figures[figure].facing_right;
}

/*
 * @routine C1:9F0F BattleGfxFaceMapsByTarget
 * WHAT IT DOES: Tells whether the animation's maps are mirrored, going by the target.
 */
bool BattleGfxFaceMapsByTarget(void)
{
    return figure_looks_right(BattleGfxWhoIsAimedAt());
}

/*
 * @routine C1:9F19 BattleGfxFaceMapsByActor
 * WHAT IT DOES: Tells whether the animation's maps are mirrored, going by who acts.
 */
bool BattleGfxFaceMapsByActor(void)
{
    return figure_looks_right(BattleGfxWhoActs());
}

/*
 * @routine C1:9F70 BattleGfxLayOutFrames
 * WHAT IT DOES: Puts the parts of an animation's frames into maps, one after the other.
 * HOW: Mirrored, the columns run backwards and each part is turned round.
 */
static void lay_out_frames(FrameMap *maps, u8 most, const AnimPictures *pictures, bool mirrored, u16 first_tile,
                           u8 palette)
{
    for (u8 n = 0; n < pictures->frames && n < most; n++) {
        u32 at = anim_frame_starts[pictures->first_frame + n];
        u32 end = anim_frame_starts[pictures->first_frame + n + 1];

        for (; at < end; at++) {
            const FramePart *part = &anim_frame_parts[at];
            u8 column = mirrored ? 15 - part->column : part->column;

            maps[n].cells[part->row][column] = (Cell){
                .tile = (u16)(first_tile + part->tile), .palette = palette, .priority = 1,
                .hflip = part->hflip != mirrored, .vflip = part->vflip
            };
        }
    }
}

/*
 * @routine C1:9F47 BattleGfxMakeLayer3Maps
 * WHAT IT DOES: Lays out all frames of layer 3's animation as maps.
 */
void BattleGfxMakeLayer3Maps(const AnimPictures *pictures, bool mirrored)
{
    BattleGfxClearLayer3Maps();
    lay_out_frames(layer_3_frame_maps, LAYER_3_FRAMES, pictures, mirrored, LETTERS_ANIMATION, 4);
}

/*
 * @routine C1:9F5E BattleGfxMakeLayer1Maps
 * WHAT IT DOES: Lays out all frames of layer 1's animation as maps, of the layer's own tiles or of the sprites'.
 */
void BattleGfxMakeLayer1Maps(const AnimPictures *pictures, bool mirrored, bool sprite_tiles)
{
    BattleGfxClearLayer1Maps();
    lay_out_frames(layer_1_frame_maps, LAYER_1_FRAMES, pictures, mirrored,
                   sprite_tiles ? TILES_SPRITES : TILES_ANIMATION, 3);
}
