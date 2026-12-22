/* Battle animations: how a slot uses the screen's layers. */
#include "ff6.h"

/* A slot draws with sprites or on one of two layers, A and B. A parameter that is for the
   two layers has bit 7 for layer A and bit 6 for layer B. */
enum { FOR_LAYER_A = 0x80, FOR_LAYER_B = 0x40 };

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/*
 * @routine C1:DC68 BattleGfxAnimSetSlotLayer
 * WHAT IT DOES: Script command: sets what the slot draws with: 0 sprites, 1 layer A, 2 layer
 * B.
 * HOW: The parameter replaces the two lowest bits of $6F86. The number that is added to the
 * script's pictures, $6F8C, goes back to 0.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetSlotLayer(void)
{
    u16 slot = rd16(animation_slot);
    u8 bits = rd8(slot_layers + slot);

    bits &= 0xFC;
    bits |= script_byte(0);
    wr8(slot_layers + slot, bits);
    wr8(slot_picture_added + slot, 0);
    return slot;
}

/*
 * @routine C1:DC94 BattleGfxAnimPickMapQuarter
 * WHAT IT DOES: Script command: picks which quarter of its layer's map the next picture goes
 * into, for either layer or both.
 * HOW: The quarter is in the parameter's lower half.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimPickMapQuarter(void)
{
    u8 value = script_byte(0);

    if ((value & FOR_LAYER_A) != 0) {
        wr8(animation_a_map_quarter, value & 0x0F);
    }
    if ((script_byte(0) & FOR_LAYER_B) != 0) {
        wr8(animation_b_map_quarter, script_byte(0) & 0x0F);
    }
    return rd16(animation_slot);
}

/*
 * @routine C1:E53B BattleGfxAnimSwingOnWave
 * WHAT IT DOES: Script command: moves the slot's picture round a middle, ever wider, and
 * bends the lines of layer A in a wave that runs on.
 * HOW: Angles at $5F7D for across and $5F6D for down, radii at $5F9D and $5F8D, the middle at
 * $5F9E and $5F8E. The two parameters are added to the angles. The radius across grows by one
 * to at most 64, the other is half of it. The 256 bytes of the wave at $44F5 are copied to
 * $63B0, turned on by eight more bytes in each frame.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSwingOnWave(void)
{
    enum { WIDEST = 0x40 };
    u16 slot, place;
    u8 value, from, to;

    wr8(display_scratch_11, rd8(swing_size_down));
    wr8(display_scratch_11 + 1, 0);
    (void)BattleGfxSineTimes(rd8(swing_angle_down));
    slot = rd16(animation_slot);
    place = rd16(display_scratch_13);
    place += rd16(swirl_middle_across);
    wr16(slot_offset_x + slot, place);
    wr8(display_scratch_11, rd8(swing_size_across));
    (void)BattleGfxSineTimes(rd8(swing_angle_across));
    slot = rd16(animation_slot);
    place = rd16(display_scratch_13);
    place += rd16(swirl_middle_down);
    wr16(slot_offset_y + slot, place);

    wr16(display_scratch_10, rd16(rd24(anim_script_at)));
    wr16(anim_script_at, rd16(anim_script_at) + 1);
    value = rd8(swing_angle_down);
    value += rd8(display_scratch_10);
    wr8(swing_angle_down, value);
    value = rd8(swing_angle_across);
    value += rd8(display_scratch_10 + 1);
    wr8(swing_angle_across, value);
    value = rd8(swing_size_down);
    value += 1;
    if (value >= WIDEST) {
        value = WIDEST;
    }
    wr8(swing_size_down, value);
    wr8(swing_size_across, value >> 1);

    from = rd8(swing_wave_phase) << 2;
    inc8(swing_wave_phase);
    inc8(swing_wave_phase);
    to = 0;
    do {
        wr16(layer1_line_shifts + to, rd16(line_effect_table + from));
        from += 2;
        to += 2;
    } while (to != 0);
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:E5C7 BattleGfxAnimClearLayerAWave
 * WHAT IT DOES: Makes the lines of layer A straight again.
 * HOW: Clears the 256 bytes at $63B0.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimClearLayerAWave(void)
{
    u16 i;

    for (i = 0; i != 0x0100; i += 2) {
        wr16(layer1_line_shifts + i, 0);
    }
    return 0;
}

/*
 * @routine C1:E6E0 BattleGfxAnimSetBackgroundDrift
 * WHAT IT DOES: Script command: lets the battle background slide by some dots in each frame.
 * HOW: Two parameters, across and down, go to all 32 pairs of words at $6330, which are added
 * to the background's scrolling. Across it is turned about when $6F87 is not 0. The words'
 * high bytes are whatever stands at $11 and $13.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetBackgroundDrift(void)
{
    u16 slot = rd16(animation_slot);
    u16 i;

    wr8(display_scratch_1, script_byte(0));
    wr8(display_scratch_2, script_byte(1));
    if (rd8(slot_facing + slot) != 0) {
        wr8(display_scratch_1, 0 - rd8(display_scratch_1));
    }
    for (i = 0; i != 0x80; i += 4) {
        wr16(layer2_line_shifts + i, rd16(display_scratch_1));
        wr16(layer2_line_shifts + 2 + i, rd16(display_scratch_2));
    }
    wr16(anim_script_at, rd16(anim_script_at) + 1);
    return (struct r_a16_x16){ 0, rd16(animation_slot) };
}

/*
 * @routine C1:E735 BattleGfxAnimSetColourArithmetic
 * WHAT IT DOES: Script command: sets how colours are added on the battle picture.
 * HOW: Parameters: the values of CGWSEL and CGADSUB, and the layers on the second screen.
 * WAITS: no.
 * Entry: nothing. Exit: A as C1:C239 leaves it, and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetColourArithmetic(void)
{
    struct r_a16_x16 r;

    wr8(display_scratch_1, script_byte(0));
    wr8(display_scratch_1 + 1, script_byte(1));
    r.a = BattleGfxFillColourArithmetic(script_byte(2));
    r.x = rd16(animation_slot);
    wr16(anim_script_at, rd16(anim_script_at) + 2);
    return r;
}

/*
 * @routine C1:E750 BattleGfxAnimHoldDrawingOrder
 * WHAT IT DOES: Script command: sets whether the battlers keep the order they are drawn in.
 * HOW: While $62D2 is not 0 the animation's loop does not sort them by depth.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimHoldDrawingOrder(void)
{
    wr8(drawing_order_held, script_byte(0));
    return rd16(animation_slot);
}

/* Makes the picture's present place the zero point of a layer's scrolling: both the place it
   is shown at and the point of the picture that belongs there. */
static void anchor(u16 slot, u32 place_x, u32 middle_x, u32 place_y, u32 middle_y)
{
    u16 place = rd16(slot_x + slot);

    place += rd16(slot_offset_x + slot);
    wr16(place_x, place);
    wr16(middle_x, place);
    place = rd16(slot_y + slot);
    place += rd16(slot_offset_y + slot);
    wr16(place_y, place);
    wr16(middle_y, place);
}

/*
 * @routine C1:E9B2 BattleGfxAnimAnchorLayer
 * WHAT IT DOES: Script command: takes the slot's present place as the one that a layer is
 * scrolled from, for either layer or both.
 * HOW: Sets the layer's picture place and its picture's middle to the same, which makes the
 * scrolling 0 there.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimAnchorLayer(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 high = HI(acc);

    if ((script_byte(0) & FOR_LAYER_A) != 0) {
        anchor(slot, layer1_map_x, layer1_middle_x, layer1_map_y, layer1_middle_y);
        high = 0;
    }
    if ((script_byte(0) & FOR_LAYER_B) != 0) {
        anchor(slot, layer3_map_x, layer3_middle_x, layer3_map_y, layer3_middle_y);
        high = 0;
    }
    return (struct r_a16_x16){ W(high, 0), slot };
}

/*
 * @routine C1:E9FE BattleGfxAnimLetGoOn
 * WHAT IT DOES: Script command: lets slots go on that were being held.
 * HOW: Bit 7 of the parameter clears $60AC, which holds the slots on layer A, bit 6 clears
 * $60AD for layer B, and bit 5 clears $99, which holds all slots but those of the whole
 * screen.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimLetGoOn(void)
{
    enum { FOR_ALL = 0x20 };
    u16 slot = rd16(animation_slot);
    u8 which = script_byte(0);

    if ((which & FOR_LAYER_A) != 0) {
        wr8(layer1_animation_held, 0);
    }
    if ((which & FOR_LAYER_B) != 0) {
        wr8(layer3_animation_held, 0);
    }
    if ((script_byte(0) & FOR_ALL) != 0) {
        wr8(animation_last_slots_only, 0);
    }
    return slot;
}

/*
 * @routine C1:EAAB BattleGfxAnimSetMosaic
 * WHAT IT DOES: Script command: sets the byte at $8970, which stands among the battle
 * picture's screen settings between the screen mode and the map places, where MOSAIC goes.
 * HOW: The parameter is stored as it is.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetMosaic(void)
{
    wr8(battle_picture_mosaic, script_byte(0));
    return rd16(animation_slot);
}

/*
 * @routine C1:EAB4 BattleGfxAnimKeepMaps
 * WHAT IT DOES: Script command: sets for either layer whether its map stays as it is and the
 * layer only moves.
 * HOW: With bit 7, bit 5 of the parameter goes to $60A7 for layer A; with bit 6, bit 4 goes
 * to $60A8 for layer B.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimKeepMaps(void)
{
    enum { KEEP_A = 0x20, KEEP_B = 0x10 };
    u8 value = script_byte(0);

    if ((value & FOR_LAYER_A) != 0) {
        wr8(animation_a_keep_map, value & KEEP_A);
    }
    if ((script_byte(0) & FOR_LAYER_B) != 0) {
        wr8(animation_b_keep_map, script_byte(0) & KEEP_B);
    }
    return rd16(animation_slot);
}
