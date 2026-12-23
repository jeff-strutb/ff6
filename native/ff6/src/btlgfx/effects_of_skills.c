/* effects_of_skills.c: the screen effects of the party's skills, weapons and machines, and those that no spell, esper
   or named attack uses. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "data/btlgfx_effects_tables.h"

/*
 * @routine C2:F827 BattleGfxEffectPlainStrike
 * WHAT IT DOES: Effects $01 and $07: the sprites added to layers 1 and 2, layer 1's animation held back. Two slots are
 * drawn for each member; the enemies' number is left alone.
 */
void BattleGfxEffectPlainStrike(void)
{
    layer_1_picture.held = true;
    effect_records_member = 2;
    effect_blend(SHOW_1 | SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:F832 BattleGfxEffectSixRecords
 * WHAT IT DOES: Effect $02: six slots are drawn for each figure, the sprites added to layers 1 and 2.
 */
void BattleGfxEffectSixRecords(void)
{
    set_effect_records(6);
    effect_blend(SHOW_1 | SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:F7F6 BattleGfxEffectSourMouth
 * WHAT IT DOES: Effect $03, for Sour Mouth, and part of Phantom's: layer 3 seen through a swaying window, layers 1 and
 * 2 and the sprites added to it.
 */
void BattleGfxEffectSourMouth(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_SWAYING);
    set_effect_records(2);
}

/*
 * @routine C2:F819 BattleGfxEffectBlink
 * WHAT IT DOES: Effect $05: draws the slots in turns, for there are too many: six for each enemy and two for each
 * member, in every other frame only two.
 */
void BattleGfxEffectBlink(void)
{
    effect_records_in_turns = true;
    effect_records_enemy = 6;
    effect_records_member = 2;
}

/*
 * @routine C2:F49C BattleGfxEffectPummel
 * @routine C2:F498 BattleGfxEffectPummelFar
 * WHAT IT DOES: Effect $09, for Pummel, Air Blade, Megahit and MoogleRush: eight slots are drawn for each figure, layer
 * 1's animation held back, layer 2 and the sprites added to layer 1.
 */
void BattleGfxEffectPummel(void)
{
    layer_1_picture.held = true;
    set_effect_records(8);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:F489 BattleGfxEffectSpinEdge
 * WHAT IT DOES: Effect $0A, for Spin Edge and Takedown: layer 1's animation held back, layers 1 and 2 and the sprites
 * added to layer 3.
 */
void BattleGfxEffectSpinEdge(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    layer_1_picture.held = true;
    set_effect_records(2);
}

/*
 * @routine C2:F46B BattleGfxEffectAuraBolt
 * WHAT IT DOES: Effect $0C, for AuraBolt: layer 3 seen through the window, layers 1 and 2 and the sprites added to it,
 * the animations of layers 1 and 3 held back.
 */
void BattleGfxEffectAuraBolt(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_CIRCLE);
    layer_1_picture.held = true;
    layer_3_picture.held = true;
    set_effect_records(2);
}

/*
 * @routine C2:F6F4 BattleGfxEffectThreePairs
 * WHAT IT DOES: Effect $11: three pairs of pictures at who acts, each pair on opposite sides of a circle.
 * HOW: They are his second to seventh slot. The pairs start after 1, 9 and 17 frames and use pictures further on, each
 * by one. In each pair one picture begins in the middle and the other half a turn on, at the circle's full width. The
 * rest is as effect $0F, but seven slots are drawn for a member.
 */
void BattleGfxEffectThreePairs(void)
{
    enum { PAIRS = 3, PAIRS_APART = 8, HALF_TURN = 0x80, WIDEST = 0xFF };
    AnimSlot *pair = &anim_slots[BattleGfxActorSecondSlot()];

    for (u8 n = 0; n < PAIRS; n++, pair += 2) {
        pair[0].countdown = 1 + n * PAIRS_APART;
        pair[1].countdown = 1 + n * PAIRS_APART;
        if (n > 0) {
            pair[0].picture_added = n;
            pair[1].picture_added = n;
        }
        pair[0].radius = 0;
        pair[1].radius = WIDEST;
        pair[1].orbit_angle = HALF_TURN;
    }
    BattleGfxEffectSpiraler();
    effect_records_member = 2 * PAIRS + 1;
}

/*
 * @routine C2:EBC2 BattleGfxEffectTigerBreak
 * WHAT IT DOES: Effect $6E, for TigerBreak: a picture in the first of the characters' colours, layer 2 added to layer
 * 1.
 */
Flow BattleGfxEffectTigerBreak(void)
{
    enum { PICTURE_TIGER = 0x19B, PALETTE_COLOURS = 16 };

    if (BattleGfxShowPictureHigh(PICTURE_TIGER) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    for (unsigned i = 0; i < PALETTE_COLOURS; i++) {
        battle_colours[COLOURS_ANIMATION + i] = look_colours[0][i];
        battle_colours_kept[COLOURS_ANIMATION + i] = look_colours[0][i];
    }
    effect_blend(SHOW_1, SHOW_2);
    BattleGfxTwoEffectRecords();
    return FLOW_DONE;
}

/*
 * @routine C2:F5D2 BattleGfxEffectFormationEnemy
 * WHAT IT DOES: Effect $2F: shows the picture of one of the formation's enemies on layer 1, which goes off the main
 * screen. The order that is shown says which, or asks for an empty picture.
 */
Flow BattleGfxEffectFormationEnemy(void)
{
    enum { EMPTIES, SHOWS, EMPTY_PICTURE = 0x80 };
    FlowStep *step = FLOW_ENTER_PLAIN();
    u8 enemy = shown_order->detail;
    u16 picture = (enemy & EMPTY_PICTURE) != 0 ? NO_PICTURE
        : picture_of_monster(battlers[figure_of_enemy(enemy)].monster_number);

    switch (step->at) {
    case EMPTIES:
        if (BattleGfxSendEmptyMap() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_main_layers &= (u8)~SHOW_1;
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (BattleGfxShowPictureOrNone(picture) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxTwoEffectRecords();
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F392 BattleGfxEffectTrailShape4
 * WHAT IT DOES: Effect $1E, which no attack's record names: the animation six times on each target, eight frames apart.
 * Layer 1 is seen through a tall window and held back, layer 2 and the sprites added to it.
 */
void BattleGfxEffectTrailShape4(void)
{
    effect_trail(8, 5);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_TALL);
    layer_1_picture.held = true;
}

/*
 * @routine C2:F614 BattleGfxEffectTrailShape5
 * WHAT IT DOES: Effect $21, which no attack's record names: as effect $1E through a window with small waves, and only
 * the sprites added to layer 1.
 */
void BattleGfxEffectTrailShape5(void)
{
    effect_trail(8, 5);
    effect_blend(SHOW_1, SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_WAVES_SMALL);
    layer_1_picture.held = true;
}

/*
 * @routine C2:F5FF BattleGfxEffectTrailHeld
 * WHAT IT DOES: Effect $2E, which no attack's record names: the animation six times on each target, eight frames apart,
 * layer 1's held back, layer 2 and the sprites added to it.
 */
void BattleGfxEffectTrailHeld(void)
{
    effect_trail(8, 5);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layer_1_picture.held = true;
}

/*
 * @routine C2:F79C BattleGfxEffectHalfMix
 * WHAT IT DOES: Effect $2B, which no attack's record names: layer 1 mixed half and half with layer 2 and the sprites.
 */
void BattleGfxEffectHalfMix(void)
{
    effect_blend_half(SHOW_1, SHOW_2 | SHOW_SPRITES);
    set_effect_records(2);
}

/*
 * @routine C2:F3D9 BattleGfxEffectLayer3Window
 * WHAT IT DOES: Effect $2C, which no attack's record names: layer 3 seen through the window, layer 2 and the sprites
 * added to layer 1.
 */
void BattleGfxEffectLayer3Window(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_CIRCLE);
}

/*
 * @routine C2:EABD BattleGfxEffectTrailThree
 * WHAT IT DOES: Effect $78: the animation four times on each target, three frames apart.
 */
void BattleGfxEffectTrailThree(void)
{
    effect_trail(3, 3);
}

/*
 * @routine C2:EA43 BattleGfxEffectTrailTwoBlend
 * WHAT IT DOES: Effect $7D: the animation three times on each target, five frames apart, the sprites added to layer 2.
 */
void BattleGfxEffectTrailTwoBlend(void)
{
    effect_trail(5, 2);
    effect_blend(SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:EB91 BattleGfxEffectTrailFiveSlow
 * WHAT IT DOES: Effect $71: the animation six times on each target, 16 frames apart, the sprites added to layer 2.
 */
void BattleGfxEffectTrailFiveSlow(void)
{
    effect_blend(SHOW_2, SHOW_SPRITES);
    effect_trail(16, 5);
}

/*
 * @routine C2:EF48 BattleGfxEffectKitty
 * WHAT IT DOES: Effect $4F, for Kitty and Sneeze: the sprites added to layer 2.
 */
void BattleGfxEffectKitty(void)
{
    effect_blend(SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:EF1C BattleGfxEffectBoltEdge
 * WHAT IT DOES: Effect $51, for Bolt Edge, Surge, Diffuser, Flash Rain, Engulf and Slide: layer 2 and the sprites added
 * to layers 1 and 3.
 */
void BattleGfxEffectBoltEdge(void)
{
    effect_blend(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:EF4B BattleGfxEffectTekBeam
 * WHAT IT DOES: Effect $4E, for Fire Beam, Bolt Beam, Ice Beam and Tek Laser: only the loose slots move at first, then
 * the animation runs three times on each target, eight frames apart. Layer 3's is held back; layer 2 and the sprites
 * are added to layers 1 and 3.
 */
void BattleGfxEffectTekBeam(void)
{
    animation_last_slots_only = true;
    layer_3_picture.held = true;
    effect_blend(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
    effect_trail(8, 2);
}

/*
 * @routine C2:F3B5 BattleGfxEffectTekBarrier
 * WHAT IT DOES: Effect $20, for TekBarrier: the animation six times on each target, eight frames apart. Layers 1 and 3
 * are seen through the window; layer 1 and the sprites are added to layer 3.
 */
void BattleGfxEffectTekBarrier(void)
{
    effect_trail(8, 5);
    effect_blend(SHOW_3, SHOW_1 | SHOW_SPRITES);
    layers_in_window(SHOW_1 | SHOW_3, WINDOW_CIRCLE);
}

/*
 * @routine C2:EF0A BattleGfxEffectBioBlast
 * WHAT IT DOES: Effect $52, for Bio Blast: layer 1 seen through a swaying window, layer 2 and the sprites added to it.
 */
void BattleGfxEffectBioBlast(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_SWAYING);
}

/*
 * @routine C2:F843 BattleGfxEffectCondemned
 * WHAT IT DOES: Effect $26, for Condemned: layer 3 not in front, and added to layer 1.
 */
void BattleGfxEffectCondemned(void)
{
    battle_look.layer_3_front = false;
    effect_blend(SHOW_1, SHOW_3);
}
