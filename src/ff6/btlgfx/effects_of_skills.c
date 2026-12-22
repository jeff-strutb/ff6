/* The screen effects of the party's skills, weapons and machines, and those that no spell,
   esper or named attack uses. */
#include "ff6.h"

enum {
    LAYERS_1_2_IN_WINDOW = 0x3C,    /* W12SEL: layer 1 only inside window 2, layer 2 inside 1 */
    LAYERS_3_4_IN_WINDOW = 0xCC,    /* W34SEL: layers 3 and 4 only inside window 2 */
    LAYER_3_FRONT = 0x08            /* in $896F, as BGMODE has it */
};

/* The targets' animation drawn `copies` times more, each `delay` frames after the one
   before. */
static void trail(u8 delay, u8 copies)
{
    wr8(display_scratch_12, delay);
    BattleGfxCopyTargetSlots(copies);
    BattleGfxSetEffectRecords((u8)(copies + 1));
}

/* All windows shut, layer 1 seen only through the window, which gets a shape. */
static void layer1_in_window(u8 shape)
{
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(effect_window_shape, shape);
}

/* The same for layer 3. */
static void layer3_in_window(u8 shape)
{
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, shape);
}

/*
 * @routine C2:F827 BattleGfxEffectPlainStrike
 * WHAT IT DOES: Effects $01 and $07: the sprites added to layers 1 and 2, layer 1's
 * animation held back.
 * HOW: Two effect records for each member; the enemies' number is left alone.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectPlainStrike(void)
{
    inc8(layer1_animation_held);
    wr8(effect_records_member, 2);
    BattleGfxBlend12WithSprites();
}

/*
 * @routine C2:F832 BattleGfxEffectSixRecords
 * WHAT IT DOES: Effect $02: six effect records for each figure, the sprites added to
 * layers 1 and 2.
 * HOW: The two numbers and the colour arithmetic.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSixRecords(void)
{
    wr8(effect_records_enemy, 6);
    wr8(effect_records_member, 6);
    BattleGfxBlend12WithSprites();
}

/*
 * @routine C2:F7F6 BattleGfxEffectSourMouth
 * WHAT IT DOES: Effect $03, for Sour Mouth, and part of Phantom's: layer 3 seen through a
 * window of shape 1.
 * HOW: Layers 1 and 2 and the sprites added to layer 3; two effect records for each figure.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSourMouth(void)
{
    BattleGfxBlend3With12Sprites();
    layer3_in_window(1);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F819 BattleGfxEffectBlink
 * WHAT IT DOES: Effect $05: draws the effect records in turns, for there are too many.
 * HOW: Six for each enemy and two for each member; $60AA cuts them to two in every other
 * frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBlink(void)
{
    inc8(effect_records_in_turns);
    wr8(effect_records_enemy, 6);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F498 BattleGfxEffectPummelFar
 * WHAT IT DOES: Effect $09 for callers in bank C1.
 * HOW: Calls C2:F49C.
 * WAITS: for line 160.
 * Entry: nothing. Exit: as C2:F49C.
 */
u16 BattleGfxEffectPummelFar(void)
{
    return BattleGfxEffectPummel();
}

/*
 * @routine C2:F49C BattleGfxEffectPummel
 * WHAT IT DOES: Effect $09, for Pummel, Air Blade, Megahit and MoogleRush: eight effect
 * records for each figure, layer 1's animation held back.
 * HOW: Layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: as C1:AFFD, $12 in the low byte.
 */
u16 BattleGfxEffectPummel(void)
{
    inc8(layer1_animation_held);
    wr8(effect_records_enemy, 8);
    wr8(effect_records_member, 8);
    wr16(display_scratch_1, 0x0102);
    return BattleGfxSetColourMathFar(0x12);
}

/*
 * @routine C2:F489 BattleGfxEffectSpinEdge
 * WHAT IT DOES: Effect $0A, for Spin Edge and Takedown: layer 1's animation held back.
 * HOW: Layers 1 and 2 and the sprites added to layer 3; two effect records for each figure.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSpinEdge(void)
{
    BattleGfxBlend3With12Sprites();
    inc8(layer1_animation_held);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F46B BattleGfxEffectAuraBolt
 * WHAT IT DOES: Effect $0C, for AuraBolt: layer 3 seen through the window, the animations
 * of layers 1 and 3 held back.
 * HOW: Layers 1 and 2 and the sprites added to layer 3; two effect records for each figure.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectAuraBolt(void)
{
    BattleGfxBlend3With12Sprites();
    layer3_in_window(0);
    inc8(layer1_animation_held);
    inc8(layer3_animation_held);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F6F4 BattleGfxEffectThreePairs
 * WHAT IT DOES: Effect $11: three pairs of pictures at who acts, each pair on opposite
 * sides of a circle.
 * HOW: His second to seventh slot. The pairs start after 1, 9 and 17 frames; the second
 * and third pair use the pictures one and two further on. In each pair one angle is a half
 * turn from the other and the distance is 0 and $FF. The rest is effect $0F, and seven
 * effect records are drawn for a member. The Japanese version writes one of the angles
 * through a fixed address, to the same place in the table.
 * WAITS: for line 160.
 * Entry: only the high byte of `kept` counts, 0. Exit: nothing.
 */
void BattleGfxEffectThreePairs(u16 kept)
{
    enum { HALF_TURN = 0x80 };
    u16 slot = BattleGfxActorSecondSlot(kept);

    wr8(slot_countdown + slot, 1);
    wr8(slot_1_countdown + slot, 1);
    wr8(slot_2_countdown + slot, 9);
    wr8(slot_3_countdown + slot, 9);
    wr8(slot_4_countdown + slot, 17);
    wr8(slot_5_countdown + slot, 17);
    wr8(slot_2_picture_added + slot, 1);
    wr8(slot_3_picture_added + slot, 1);
    wr8(slot_4_picture_added + slot, 2);
    wr8(slot_5_picture_added + slot, 2);
    wr8(slot_1_orbit_angle + slot, HALF_TURN);
#if JP
    wr8(jp_slot_3_orbit_angle + slot, HALF_TURN);
#else
    wr8(slot_3_orbit_angle + slot, HALF_TURN);
#endif
    wr8(slot_5_orbit_angle + slot, HALF_TURN);
    wr8(slot_distance_gone + slot, 0);
    wr8(slot_2_distance_gone + slot, 0);
    wr8(slot_4_distance_gone + slot, 0);
    wr8(slot_1_distance_gone + slot, 0xFF);
    wr8(slot_3_distance_gone + slot, 0xFF);
    wr8(slot_5_distance_gone + slot, 0xFF);
    BattleGfxEffectSpiraler();
    wr8(effect_records_member, 7);
}

/*
 * @routine C2:EBC2 BattleGfxEffectTigerBreak
 * WHAT IT DOES: Effect $6E, for TigerBreak: picture $19B in the first of the party's
 * colours.
 * HOW: The picture goes to the upper place in video memory; 32 bytes from ED:6300 go to
 * its palette and the copy. Layer 2 is added to layer 1.
 * WAITS: for the frames the picture takes, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTigerBreak(void)
{
    BattleGfxShowPictureHighFar(0x019B);
    for (u16 i = 0; i != 0x20; i++) {
        u8 value = rd8(look_colours + i);

        wr8(animation_palette_half_a + i, value);
        wr8(battle_colours_kept + 352 + i, value);
    }
    BattleGfxBlend1With2();
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F5D2 BattleGfxEffectFormationEnemy
 * WHAT IT DOES: Effect $2F: shows the picture of one of the formation's enemies on the
 * layer.
 * HOW: Sends an empty map, takes layer 1 off the main screen, and draws the enemy whose
 * number among the six is in the fourth byte of the display command. In the American
 * version bit 7 of that byte asks for an empty picture; the Japanese one does not look.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFormationEnemy(void)
{
    u16 kept = BattleGfxSendEmptyMapFar(0x2800);
    u8 enemy;

    clear8(battle_main_layers, 0x01);
    enemy = rd8(AT(0x7E, rd16(display_command_pointer)) + 3);
#if JP
    BattleGfxShowEmptyPicture(rd16(formation_enemy_numbers + W(HI(kept), enemy << 1)));
#else
    if ((enemy & 0x80) != 0) {
        BattleGfxShowPictureOrNone(0xFFFF);
    } else {
        BattleGfxShowPictureOrNone(rd16(formation_enemy_numbers + W(HI(kept), enemy << 1)));
    }
#endif
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:F392 BattleGfxEffectTrailShape4
 * WHAT IT DOES: Effect $1E, which no attack's record names: the animation six times on
 * each target, layer 1 seen through a window of shape 4 and held back.
 * HOW: Five copies, eight frames apart; layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrailShape4(void)
{
    trail(8, 5);
    BattleGfxBlend1With2Sprites();
    layer1_in_window(4);
    inc8(layer1_animation_held);
}

/*
 * @routine C2:F614 BattleGfxEffectTrailShape5
 * WHAT IT DOES: Effect $21, which no attack's record names: as effect $1E with window
 * shape 5.
 * HOW: Only the sprites are added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrailShape5(void)
{
    trail(8, 5);
    BattleGfxBlend1WithSprites();
    layer1_in_window(5);
    inc8(layer1_animation_held);
}

/*
 * @routine C2:F5FF BattleGfxEffectTrailHeld
 * WHAT IT DOES: Effect $2E, which no attack's record names: the animation six times on
 * each target, layer 1's held back.
 * HOW: Five copies, eight frames apart; layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrailHeld(void)
{
    trail(8, 5);
    BattleGfxBlend1With2Sprites();
    inc8(layer1_animation_held);
}

/*
 * @routine C2:F79C BattleGfxEffectHalfMix
 * WHAT IT DOES: Effect $2B, which no attack's record names: layer 1 mixed half and half
 * with layer 2 and the sprites.
 * HOW: The colour arithmetic, and two effect records for each figure.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectHalfMix(void)
{
    BattleGfxBlendHalf1With2Sprites();
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F3D9 BattleGfxEffectLayer3Window
 * WHAT IT DOES: Effect $2C, which no attack's record names: layer 3 seen through the
 * window.
 * HOW: Layer 2 and the sprites added to layer 1. The window is set before the lines are
 * shut, the other way round than elsewhere.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectLayer3Window(void)
{
    BattleGfxBlend1With2Sprites();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    (void)BattleGfxShutWindows();
    wr8(effect_window_shape, 0);
}

/*
 * @routine C2:EABD BattleGfxEffectTrailThree
 * WHAT IT DOES: Effect $78: the animation four times on each target.
 * HOW: Three copies, three frames apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrailThree(void)
{
    trail(3, 3);
}

/*
 * @routine C2:EA43 BattleGfxEffectTrailTwoBlend
 * WHAT IT DOES: Effect $7D: the animation three times on each target.
 * HOW: Two copies, five frames apart; the sprites added to layer 2.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrailTwoBlend(void)
{
    trail(5, 2);
    (void)BattleGfxBlend2WithSprites();
}

/*
 * @routine C2:EB91 BattleGfxEffectTrailFiveSlow
 * WHAT IT DOES: Effect $71: the animation six times on each target.
 * HOW: Five copies. The frames between them are the $10 that the colour arithmetic hands
 * back; the sprites are added to layer 2.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrailFiveSlow(void)
{
    BattleGfxTrailFive(BattleGfxBlend2WithSprites());
}

/*
 * @routine C2:EF48 BattleGfxEffectKitty
 * WHAT IT DOES: Effect $4F, for Kitty and Sneeze: the sprites added to layer 2.
 * HOW: The colour arithmetic only.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectKitty(void)
{
    (void)BattleGfxBlend2WithSprites();
}

/*
 * @routine C2:EF1C BattleGfxEffectBoltEdge
 * WHAT IT DOES: Effect $51, for Bolt Edge, Surge, Diffuser, Flash Rain, Engulf and Slide:
 * layer 2 and the sprites added to layers 1 and 3.
 * HOW: The colour arithmetic only.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBoltEdge(void)
{
    BattleGfxBlend13With2Sprites();
}

/*
 * @routine C2:EF4B BattleGfxEffectTekBeam
 * WHAT IT DOES: Effect $4E, for Fire Beam, Bolt Beam, Ice Beam and Tek Laser: only the
 * loose slots move at first, then the animation three times on each target.
 * HOW: $99 holds back the figures' slots and $60AD layer 3's animation. Two copies, eight
 * frames apart; layer 2 and the sprites added to layers 1 and 3.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTekBeam(void)
{
    inc8(animation_last_slots_only);
    inc8(layer3_animation_held);
    BattleGfxBlend13With2Sprites();
    BattleGfxTrailTwo(8);
}

/*
 * @routine C2:F3B5 BattleGfxEffectTekBarrier
 * WHAT IT DOES: Effect $20, for TekBarrier: the animation six times on each target, layers
 * 1 and 3 seen through the window.
 * HOW: Five copies, eight frames apart; layer 1 and the sprites added to layer 3.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTekBarrier(void)
{
    trail(8, 5);
    BattleGfxBlend3With1Sprites();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, 0);
}

/*
 * @routine C2:EF0A BattleGfxEffectBioBlast
 * WHAT IT DOES: Effect $52, for Bio Blast: layer 1 seen through a window of shape 1.
 * HOW: Layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBioBlast(void)
{
    BattleGfxBlend1With2Sprites();
    layer1_in_window(1);
}

/*
 * @routine C2:F843 BattleGfxEffectCondemned
 * WHAT IT DOES: Effect $26, for Condemned: layer 3 not in front, and added to layer 1.
 * HOW: The bit of layer 3, then the colour arithmetic.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectCondemned(void)
{
    clear8(battle_mode_top, LAYER_3_FRONT);
    (void)BattleGfxBlend1With3();
}
