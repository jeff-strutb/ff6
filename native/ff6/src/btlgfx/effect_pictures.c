/* effect_pictures.c: screen effects that bring in a picture of their own: colours for the espers' pictures, the clean
   start for a turned picture, and the turned pictures of three attacks. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "data/btlgfx_effects_tables.h"

/* 16 colours of the picture drawn last, two sets, to a palette and to the copy that goes with it. */
static void load_picture_colours(u16 first)
{
    enum { SETS = 2, SET_COLOURS = 8 };

    for (unsigned i = 0; i < SETS * SET_COLOURS; i++) {
        u16 colour = enemy_palette_colours[picture_colours + i / SET_COLOURS][i % SET_COLOURS];

        battle_colours[first + i] = colour;
        battle_colours_kept[first + i] = colour;
    }
}

/*
 * @routine C2:FA77 BattleGfxPictureColoursLow
 * WHAT IT DOES: Loads the colours of an esper's picture that is shown on layer 1.
 */
void picture_colours_to_layer(void)
{
    load_picture_colours(COLOURS_LAYER);
}

/*
 * @routine C2:FA8E BattleGfxPictureColoursHigh
 * WHAT IT DOES: Loads the colours of an esper's picture that is shown as sprites.
 */
void picture_colours_to_sprites(void)
{
    load_picture_colours(COLOURS_ANIMATION);
}

/*
 * @routine C2:F02D BattleGfxClearForPlane
 * WHAT IT DOES: Makes the plane and the maps of layer 1's animation empty and the plane straight, before a picture is
 * shown on it. Layer 1 goes off the main screen.
 */
void BattleGfxClearForPlane(void)
{
    enum { FULL_SIZE = 0x100 };

    BattleGfxClearLayer1Maps();
    map_fill(&battle_plane_map, 0, 0, battle_plane_map.width, battle_plane_map.height,
             (Cell){ .tile = PLANE_TILE_EMPTY });
    battle_main_layers &= (u8)~SHOW_1;
    battle_plane = (PlaneValues){ .a = FULL_SIZE, .d = FULL_SIZE };
}

/*
 * @routine C2:EC61 BattleGfxShowPlanePicture
 * WHAT IT DOES: Puts one of the three turned pictures on the plane, and lets the frames pass that it has always taken.
 * HOW: Of the main screen only layer 2 and the sprites stay. The spinning picture starts at its first size, the slots
 * stay as the effect sets them, and two of them are drawn for each figure.
 */
static Flow show_plane_picture(PlanePictureNumber number)
{
    enum { PUTS, WAITS, FRAMES = 8 };
    FlowStep *step = FLOW_ENTER_PLAIN();
    const PlanePicture *picture = &plane_pictures[number];

    switch (step->at) {
    case PUTS:
        BattleGfxClearForPlane();
        plane_spin_scale = 0xFF;
        battle_main_layers &= SHOW_2 | SHOW_SPRITES;
        tiles_write(&battle_plane_tiles, 0, picture->tiles, PLANE_PICTURE_TILES);
        tiles_clear(&battle_plane_tiles, PLANE_TILE_EMPTY, 1);
        for (u8 row = 0; row < PLANE_PICTURE_CELLS; row++) {
            for (u8 column = 0; column < PLANE_PICTURE_CELLS; column++) {
                map_put(&battle_plane_map, column, row, (Cell){ .tile = picture->map[row][column] });
            }
        }
        step->at = WAITS;
        /* fall through */
    case WAITS:
        if (BattleGfxWaitFrames(FRAMES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        effect_slots_settled = true;
        BattleGfxTwoEffectRecords();
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EB35 BattleGfxEffectHBomb
 * WHAT IT DOES: Effect $75, for H-Bomb: a turned picture, and the animation three times on each target, three frames
 * apart.
 */
Flow BattleGfxEffectHBomb(void)
{
    if (show_plane_picture(PLANE_H_BOMB) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    effect_trail(3, 2);
    return FLOW_DONE;
}

/*
 * @routine C2:ED62 BattleGfxEffectOvercast
 * WHAT IT DOES: Effect $64, for Overcast: a turned picture.
 */
Flow BattleGfxEffectOvercast(void)
{
    return show_plane_picture(PLANE_OVERCAST);
}

/*
 * @routine C2:ECF6 BattleGfxEffectSouthernCross
 * WHAT IT DOES: Effect $63, for S. Cross: a turned picture, and twelve pictures that start six frames after one
 * another.
 * HOW: They are the whole screen's extra animation, copied into the first two slots of six figures. The first of each
 * pair counts as a copy further.
 */
Flow BattleGfxEffectSouthernCross(void)
{
    enum { PAIRS = 6, APART = 6 };

    if (show_plane_picture(PLANE_SOUTHERN_CROSS) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    for (u8 pair = 0; pair < PAIRS; pair++) {
        AnimSlot *slots = anim_slots_of(pair);

        slots[0] = anim_slots[SLOT_EXTRA];
        slots[0].countdown = APART * (2 * pair + 1);
        slots[0].copy_number++;
        slots[1] = anim_slots[SLOT_EXTRA];
        slots[1].countdown = APART * (2 * pair + 2);
    }
    return FLOW_DONE;
}

/*
 * @routine C2:EDAC BattleGfxEffectQuasar
 * WHAT IT DOES: Effect $5F, for Quasar: the whole screen's extra animation three times, one after the other, and layer
 * 1's in two colours. Layer 2 and the sprites are added to layers 1 and 3.
 * HOW: In the first picture's map the upper right and the lower left block of five rows by eight cells get palette 4.
 */
void BattleGfxEffectQuasar(void)
{
    enum { BLOCK_ROWS = 5, BLOCK_COLUMNS = 8, OTHER_PALETTE = 4 };
    FrameMap *map = &layer_1_frame_maps[0];

    for (unsigned row = 0; row < BLOCK_ROWS; row++) {
        for (unsigned column = 0; column < BLOCK_COLUMNS; column++) {
            map->cells[row][BLOCK_COLUMNS + column].palette = OTHER_PALETTE;
            map->cells[BLOCK_ROWS + row][column].palette = OTHER_PALETTE;
        }
    }
    BattleGfxCopyLooseSlot();
    effect_wait_in_turn();
    effect_blend(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
}
