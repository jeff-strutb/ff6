/* Battle animations: how a slot uses the screen's layers. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

/* A slot draws with sprites or on layer 1 or 3. A parameter that is for the two layers has bit 7 for layer 1 and bit
   6 for layer 3. */
enum { FOR_LAYER_1 = 0x80, FOR_LAYER_3 = 0x40 };

/*
 * @routine C1:DC68 BattleGfxAnimSetSlotLayer
 * WHAT IT DOES: Script command: sets what the slot draws with: 0 sprites, 1 layer 1, 2 layer 3. Its pictures count
 * from the script's own numbers again.
 */
void BattleGfxAnimSetSlotLayer(void)
{
    enum { ON_LAYER_1 = 1, ON_LAYER_3 = 2 };

    anim_slot->on_layer_1 = (anim_script[0] & ON_LAYER_1) != 0;
    anim_slot->on_layer_3 = (anim_script[0] & ON_LAYER_3) != 0;
    anim_slot->picture_added = 0;
}

/*
 * @routine C1:DC94 BattleGfxAnimPickMapQuarter
 * WHAT IT DOES: Script command: picks which quarter of its layer's map the next picture goes into, for either layer
 * or both.
 */
void BattleGfxAnimPickMapQuarter(void)
{
    enum { QUARTER = 0x03 };

    if ((anim_script[0] & FOR_LAYER_1) != 0) {
        layer_1_picture.quarter = anim_script[0] & QUARTER;
    }
    if ((anim_script[0] & FOR_LAYER_3) != 0) {
        layer_3_picture.quarter = anim_script[0] & QUARTER;
    }
}

/*
 * @routine C1:E53B BattleGfxAnimSwingOnWave
 * WHAT IT DOES: Script command: moves the slot's picture round a middle, ever wider, and bends the lines of layer 1
 * in a wave that runs on.
 * HOW: The two parameters are added to the angles across and down. The way across grows by one dot to at most 64, the
 * other is half of it. The wave runs on by two lines in each frame.
 */
void BattleGfxAnimSwingOnWave(void)
{
    enum { WIDEST = 64, WAVE_STEP = 2 };

    anim_slot->offset_x = (s16)(BattleGfxSineTimes(swirl.angle_x, swirl.size_x) + swirl_middle_x);
    anim_slot->offset_y = (s16)(BattleGfxSineTimes(swirl.angle_y, swirl.size_y) + swirl_middle_y);

    swirl.angle_x += anim_script[0];
    swirl.angle_y += anim_script[1];
    if (swirl.size_x < WIDEST) {
        swirl.size_x++;
    }
    swirl.size_y = swirl.size_x / 2;

    for (unsigned line = 0; line < SWIRL_LINES; line++) {
        layer_1_line_shifts[line] = (LineScroll){ .x = swirl_wave[(swirl.wave_phase + line) % SWIRL_LINES], .y = 0 };
    }
    swirl.wave_phase += WAVE_STEP;
    anim_script++;
}

/*
 * @routine C1:E5C7 BattleGfxAnimClearLayerAWave
 * WHAT IT DOES: Makes the lines of layer 1 straight again.
 */
void BattleGfxAnimClearLayerAWave(void)
{
    for (int line = 0; line < SWIRL_LINES; line++) {
        layer_1_line_shifts[line] = (LineScroll){ 0, 0 };
    }
}

/*
 * @routine C1:E6E0 BattleGfxAnimSetBackgroundDrift
 * WHAT IT DOES: Script command: moves the battle's background out of its place by some dots, as if it slid by.
 * HOW: Two signed parameters, across and down. Across is turned about when the animation faces the other way.
 */
void BattleGfxAnimSetBackgroundDrift(void)
{
    s16 across = (s8)anim_script[0];
    LineScroll shift = { .x = anim_slot->facing != 0 ? (s16)-across : across, .y = (s8)anim_script[1] };

    for (int line = 0; line < WAVE_LINES; line++) {
        layer_2_line_shifts[line] = shift;
    }
    anim_script++;
}

/*
 * @routine C1:E735 BattleGfxAnimSetColourArithmetic
 * WHAT IT DOES: Script command: sets how colours are added on the battle's picture.
 * HOW: Parameters: where the screen is black and where nothing is added, two bits each, and whether the second screen
 * is added; what is changed and how; the layers on the second screen.
 */
void BattleGfxAnimSetColourArithmetic(void)
{
    enum { WITH_SUB = 0x02, SUBTRACT = 0x80, HALF = 0x40, BLENDED_LAYERS = 0x3F };
    u8 where = anim_script[0];
    u8 how = anim_script[1];
    LineBlend blend = {
        .layers = how & BLENDED_LAYERS,
        .subtract = (how & SUBTRACT) != 0,
        .half = (how & HALF) != 0,
        .with_sub = (where & WITH_SUB) != 0,
        .black = (ColourRegion)(where >> 6),
        .off = (ColourRegion)(where >> 4 & 3)
    };

    BattleGfxFillColourArithmetic(&blend, anim_script[2]);
    anim_script += 2;
}

/*
 * @routine C1:E750 BattleGfxAnimHoldDrawingOrder
 * WHAT IT DOES: Script command: sets whether the battlers keep the order they are drawn in while the animation runs.
 */
void BattleGfxAnimHoldDrawingOrder(void)
{
    drawing_order_held = anim_script[0] != 0;
}

/* Makes the picture's present place the zero point of a layer's scrolling: both the place it is shown at and the
   point of the picture that belongs there. */
static void anchor(LayerPicture *picture)
{
    picture->at_x = (s16)(anim_slot->x + anim_slot->offset_x);
    picture->at_y = (s16)(anim_slot->y + anim_slot->offset_y);
    picture->middle_x = picture->at_x;
    picture->middle_y = picture->at_y;
}

/*
 * @routine C1:E9B2 BattleGfxAnimAnchorLayer
 * WHAT IT DOES: Script command: takes the slot's present place as the one that a layer is scrolled from, for either
 * layer or both.
 */
void BattleGfxAnimAnchorLayer(void)
{
    if ((anim_script[0] & FOR_LAYER_1) != 0) {
        anchor(&layer_1_picture);
    }
    if ((anim_script[0] & FOR_LAYER_3) != 0) {
        anchor(&layer_3_picture);
    }
}

/*
 * @routine C1:E9FE BattleGfxAnimLetGoOn
 * WHAT IT DOES: Script command: lets slots go on that were being held: those on layer 1, those on layer 3, or with
 * bit 5 all that do not belong to the whole screen.
 */
void BattleGfxAnimLetGoOn(void)
{
    enum { FOR_ALL = 0x20 };

    if ((anim_script[0] & FOR_LAYER_1) != 0) {
        layer_1_picture.held = false;
    }
    if ((anim_script[0] & FOR_LAYER_3) != 0) {
        layer_3_picture.held = false;
    }
    if ((anim_script[0] & FOR_ALL) != 0) {
        animation_last_slots_only = false;
    }
}

/*
 * @routine C1:EAAB BattleGfxAnimSetMosaic
 * WHAT IT DOES: Script command: shows layers of the battle's picture in blocks.
 * HOW: The parameter's upper half is the size of the blocks less one, the lower half the layers.
 */
void BattleGfxAnimSetMosaic(void)
{
    battle_look.mosaic = (u8)((anim_script[0] >> 4) + 1);
    battle_look.mosaic_layers = anim_script[0] & 0x0F;
}

/*
 * @routine C1:EAB4 BattleGfxAnimKeepMaps
 * WHAT IT DOES: Script command: sets for either layer whether its map stays as it is and the layer only moves.
 */
void BattleGfxAnimKeepMaps(void)
{
    enum { KEEP_1 = 0x20, KEEP_3 = 0x10 };

    if ((anim_script[0] & FOR_LAYER_1) != 0) {
        layer_1_picture.keep_map = (anim_script[0] & KEEP_1) != 0;
    }
    if ((anim_script[0] & FOR_LAYER_3) != 0) {
        layer_3_picture.keep_map = (anim_script[0] & KEEP_3) != 0;
    }
}
