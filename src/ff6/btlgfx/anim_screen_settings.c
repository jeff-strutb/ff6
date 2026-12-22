/* Battle animations: what the script does to the screen as a whole. */
#include "ff6.h"

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/*
 * @routine C1:CB4A BattleGfxAnimAskHdma5
 * WHAT IT DOES: Script command: asks for a new table for HDMA channel 5.
 * HOW: The frame interrupt looks at $7B96.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimAskHdma5(void)
{
    inc8(hdma5_asked);
}

/*
 * @routine C1:CB53 BattleGfxAnimForbidMenus
 * WHAT IT DOES: Script command: lets no command menu open from here on.
 * HOW: Adds one to $628B.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimForbidMenus(void)
{
    inc8(menus_forbidden);
}

/*
 * @routine C1:CB57 BattleGfxAnimBlankMaps
 * WHAT IT DOES: Script command: empties the animation's screen maps in bank $7F.
 * HOW: Goes on in the routine that fills them with the blank tile.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimBlankMaps(void)
{
    return BattleGfxClearLayer1Maps();
}

/*
 * @routine C1:CB5A BattleGfxAnimMoveBattlerOnly
 * WHAT IT DOES: Script command: from here on the leap commands move the battler alone and
 * not the slot's picture with him.
 * HOW: Adds one to $EBFA, which those commands look at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimMoveBattlerOnly(void)
{
    inc8(leap_moves_battler_only);
}

/*
 * @routine C1:CB67 BattleGfxAnimDarken
 * WHAT IT DOES: Script command: makes the screen one step darker.
 * HOW: $E9F9 is the brightness; at 0 it stays.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimDarken(void)
{
    u8 brightness = rd8(battle_brightness);

    if (brightness != 0) {
        wr8(battle_brightness, (u8)(brightness - 1));
    }
}

/*
 * @routine C1:CBE2 BattleGfxAnimSmallTiles
 * WHAT IT DOES: Script command: sets the slot's $6A37 to 0 and the first background layer
 * to small tiles.
 * HOW: Takes bit 4 out of $896F, the background mode of the battle's upper part.
 * WAITS: no.
 * Entry: nothing. Exit: the new mode.
 */
u16 BattleGfxAnimSmallTiles(void)
{
    u16 slot = rd16(animation_slot);
    u8 mode;

    wr8(slot_first_tile + slot, 0);
    mode = rd8(battle_mode_top) & 0xEF;
    wr8(battle_mode_top, mode);
    return mode;
}

/*
 * @routine C1:CC95 BattleGfxAnimSpinPlane
 * WHAT IT DOES: Script command: a frame of the mode 7 picture spinning while its scale
 * changes.
 * HOW: The angle is the frame counter at $0E, two steps a frame, turned round. With the
 * scale at $E9F0 it gives the four values of the matrix: A and D from the angle, B from a
 * quarter turn on, C the opposite of B. The scale then goes down by two.
 * WAITS: no.
 * Entry: nothing. Exit: the new scale.
 */
u16 BattleGfxAnimSpinPlane(void)
{
    u8 angle = (u8)(0 - (rd8(battle_clock) << 1));
    u16 value;
    u8 scale;

    wr8(display_scratch_2, angle);
    wr8(display_scratch_11, rd8(plane_spin_scale));
    (void)BattleGfxSineTimes(angle);
    value = rd16(display_scratch_13);
    wr16(mode7_values, value);
    wr16(mode7_values + 6, value);
    wr8(display_scratch_11, rd8(plane_spin_scale));
    (void)BattleGfxSineTimes((u8)(rd8(display_scratch_2) + 0x40));
    value = rd16(display_scratch_13);
    wr16(mode7_values + 2, value);
    wr16(mode7_values + 4, (u16)(0 - value));
    scale = (u8)(rd8(plane_spin_scale) - 2);
    wr8(plane_spin_scale, scale);
    return scale;
}

/*
 * @routine C1:CD0F BattleGfxAnimOpenShutter
 * WHAT IT DOES: Script command: narrows the picture window to a band of lines.
 * HOW: Far call to the routine in the next bank; the parameter is how many lines from
 * the top and the bottom are shut.
 * WAITS: no.
 * Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimOpenShutter(u16 acc)
{
    return BattleGfxShutter(acc);
}

/*
 * @routine C1:CD14 BattleGfxAnimSetRoundWindow
 * WHAT IT DOES: Script command: sets $961B, which the round window's routines look at.
 * HOW: It is the parameter.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetRoundWindow(u16 arg)
{
    wr8(effect_window_shape, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CD1C BattleGfxAnimWindowLayers3And4
 * WHAT IT DOES: Script command: says which windows cut the third and fourth background
 * layers.
 * HOW: The parameter goes to the hardware register at once.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimWindowLayers3And4(u16 arg)
{
    wr8(W34SEL, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CFA7 BattleGfxAnimSetColourMath
 * WHAT IT DOES: Script command: sets the colour arithmetic byte of the battle's upper
 * part.
 * HOW: The parameter goes to $897D and its kept copy at $607D, its low four bits to
 * $62A9.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetColourMath(u16 arg)
{
    u8 value = script_byte(arg);

    wr8(battle_layer1_2_tiles_reg, value);
    wr8(message_kept_897D, value);
    wr8(layer1_shakes_along, value & 0x0F);
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CFB6 BattleGfxAnimSetLayerMap
 * WHAT IT DOES: Script command: sets the screen setting at $8971.
 * HOW: It is the parameter.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetLayerMap(u16 arg)
{
    wr8(battle_layer1_map_reg, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CFBD BattleGfxAnimWindowLayers1And2
 * WHAT IT DOES: Script command: says which windows cut the first and second background
 * layers.
 * HOW: The parameter goes to the hardware register at once.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimWindowLayers1And2(u16 arg)
{
    wr8(W12SEL, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D061 BattleGfxAnimSetPlaneEdges
 * WHAT IT DOES: Script command: sets how the mode 7 picture is flipped and what is beyond
 * its edges.
 * HOW: The parameter goes to the hardware register at once.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetPlaneEdges(u16 arg)
{
    wr8(M7SEL, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/* A signed script byte as a word, put in `scratch` as the game does. */
static u16 signed_script_byte(u16 at, u32 scratch)
{
    u8 value;

    wr8(scratch + 1, 0);
    value = script_byte(at);
    if ((value & 0x80) != 0) {
        dec8(scratch + 1);
    }
    wr8(scratch, value);
    return rd16(scratch);
}

/*
 * @routine C1:D06A BattleGfxAnimScalePlane
 * WHAT IT DOES: Script command: changes the mode 7 picture's size and moves its middle.
 * HOW: Four signed parameters are added: to A, to D, and to the middle across and down.
 * WAITS: no.
 * Entry: arg: 1, the first parameter's place. Exit: 0.
 */
u16 BattleGfxAnimScalePlane(u16 arg)
{
    u16 across;
    u16 down;
    u16 change = signed_script_byte(arg, display_scratch_1);

    wr16(mode7_values, (u16)(rd16(mode7_values) + change));
    change = signed_script_byte((u16)(arg + 1), display_scratch_1);
    wr16(mode7_values + 6, (u16)(rd16(mode7_values + 6) + change));
    across = signed_script_byte((u16)(arg + 2), display_scratch_1);
    down = signed_script_byte((u16)(arg + 3), display_scratch_2);
    wr16(mode7_values + 8, (u16)(rd16(mode7_values + 8) + across));
    wr16(mode7_values + 10, (u16)(rd16(mode7_values + 10) + down));
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 4));
    return 0;
}

/*
 * @routine C1:D0D0 BattleGfxAnimSetMode
 * WHAT IT DOES: Script command: sets the background mode of the battle's upper part.
 * HOW: The parameter takes the place of the low three bits of $896F.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetMode(u16 arg)
{
    u8 mode = rd8(battle_mode_top) & 0xF8;

    wr8(battle_mode_top, mode | script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D123 BattleGfxAnimSetLayersShown
 * WHAT IT DOES: Script command: says which layers the battle's upper part shows.
 * HOW: The parameter goes to $898D, a bit for each layer and one for the sprites.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimSetLayersShown(u16 arg)
{
    wr8(battle_main_layers, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D24A BattleGfxAnimLayer3InFront
 * WHAT IT DOES: Script command: puts the third background layer in front of everything.
 * HOW: Sets bit 3 of $896F, the background mode of the battle's upper part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimLayer3InFront(void)
{
    set8(battle_mode_top, 0x08);
}

/*
 * @routine C1:D451 BattleGfxAnimHideCursors
 * WHAT IT DOES: Script command: takes the marker over the member at the menu off the
 * screen, or allows it again.
 * HOW: The parameter goes to $62BE; anything but 0 hides it.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimHideCursors(u16 arg)
{
    wr8(member_cursor_off, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D488 BattleGfxAnimStopFigureTransfers
 * WHAT IT DOES: Script command: stops the figures' tiles from being sent each frame, or
 * lets them be sent again.
 * HOW: The parameter goes to $62BD; anything but 0 stops them.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimStopFigureTransfers(u16 arg)
{
    wr8(figure_transfers_off, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D490 BattleGfxAnimHideParty
 * WHAT IT DOES: Script command: hides the party's figures, or shows them again.
 * HOW: The parameter goes to $62BF; anything but 0 hides them.
 * WAITS: no.
 * Entry: arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimHideParty(u16 arg)
{
    wr8(party_figures_off, script_byte(arg));
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:DAE1 BattleGfxAnimPlaySound
 * WHAT IT DOES: Script command: plays a sound at the place the animation is aimed at.
 * HOW: The parameter is the sound, 0 being the attack's own at $E9E7; the slot's goal
 * across is where it is heard, left to right.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimPlaySound(void)
{
    u16 slot = rd16(animation_slot);
    u8 sound;

    wr8(display_scratch_1, rd8(slot_end_x + slot));
    sound = script_byte(0);
    if (sound == 0) {
        sound = rd8(animation_own_sound);
    }
    BattleGfxAskSound(sound);
    return slot;
}
