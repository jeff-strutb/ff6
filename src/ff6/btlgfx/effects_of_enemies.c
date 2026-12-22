/* The screen effects of the enemies' attacks, and of the lores and dances that share
   them. */
#include "ff6.h"

enum {
    LAYERS_1_2_IN_WINDOW = 0x3C,    /* W12SEL: layer 1 only inside window 2, layer 2 inside 1 */
    LAYERS_3_4_IN_WINDOW = 0xCC,    /* W34SEL: layers 3 and 4 only inside window 2 */
    LAYER_1_BIG = 0x10,             /* in $896F, as BGMODE has it */
    MAP_PRIORITY = 0x20             /* in the high byte of a map entry */
};

/* All windows shut, layer 1 seen only through the window, which gets a shape. */
static void layer1_in_window(u8 shape)
{
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(effect_window_shape, shape);
}

/* The first entries of layer 1's map behind the sprites: `size` bytes of it. */
static void map_behind_sprites(u16 size)
{
    for (u16 at = 0; at != size; at += 2) {
        clear8(layer1_frame_maps + 1 + at, MAP_PRIORITY);
    }
}

/*
 * @routine C2:EB1D BattleGfxEffectWaveCannon
 * WHAT IT DOES: Effect $76, for WaveCannon: layer 1 seen through the window.
 * HOW: Layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectWaveCannon(void)
{
    layer1_in_window(0);
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:EB2C BattleGfxEffectHyperDrive
 * WHAT IT DOES: Effect $72, for HyperDrive: as Ultima, with the animation six times at once
 * on each target.
 * HOW: Effect $22, layer 1's animation let go again, then effect $32.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectHyperDrive(void)
{
    BattleGfxEffectDispel();
    wr8(layer1_animation_held, 0);
    BattleGfxEffectUltima();
}

/*
 * @routine C2:EC52 BattleGfxEffectForceField
 * WHAT IT DOES: Effect $65, for ForceField: layer 3 seen through a window of shape 6.
 * HOW: The window only.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectForceField(void)
{
    (void)BattleGfxShutWindows();
    wr8(effect_window_shape, 6);
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
}

/*
 * @routine C2:ED8E BattleGfxEffectFlareStar
 * WHAT IT DOES: Effect $61, for Flare Star: layers 1 and 3 seen through the window.
 * HOW: Layer 1 added to layer 3; two effect records for each figure. The window keeps the
 * shape it had.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFlareStar(void)
{
    BattleGfxBlend3With1();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EDA3 BattleGfxEffectGoner
 * WHAT IT DOES: Effect $60, for Goner: the window shut and of shape 0.
 * HOW: No layer is put into the window here; two effect records for each figure.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectGoner(void)
{
    (void)BattleGfxShutWindows();
    wr8(effect_window_shape, 0);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EDF5 BattleGfxEffectChocobop
 * WHAT IT DOES: Effect $5E, for Chocobop and L.4 Flare: the animation twice on each target.
 * HOW: One copy, four frames later; layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectChocobop(void)
{
    BattleGfxBlend1With2Sprites();
    BattleGfxTrailOne(4);
}

/*
 * @routine C2:EDFD BattleGfxEffectTrain
 * WHAT IT DOES: Effect $5D, for GrandTrain and Train: layer 3 seen through the window.
 * HOW: Layer 2 and the sprites added to layers 1 and 3.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTrain(void)
{
    wr8(effect_window_shape, 0);
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    BattleGfxBlend13With2Sprites();
}

/*
 * @routine C2:EE0C BattleGfxEffectMissile
 * WHAT IT DOES: Effect $5C, for TekMissile, CleanSweep, Launcher and Missile: layer 1's
 * animation three times, seen in the first 72 lines only.
 * HOW: The window is opened there. The third loose slot is copied twice, and the three
 * wait 8, 16 and 24 frames. Layer 2 and the sprites are added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMissile(void)
{
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    BattleGfxOpenWindowLines(72 * 4);
    BattleGfxCopyLooseSlot();
    wr8(slot_82_countdown, 8);
    wr8(slot_83_countdown, 16);
    wr8(slot_84_countdown, 24);
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:EE30 BattleGfxEffectAtMembersFacing
 * WHAT IT DOES: Effect $59: animations that start at the members, facing the way the
 * formation asks, with the members turned to match.
 * HOW: In a pincer attack all four face one way: 0 if any enemy that is there and shown
 * stands on the left, else 1, which mirrors the members too. In a side attack only the
 * animations of the last two members are turned round.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectAtMembersFacing(void)
{
    enum { PINCER = 2, SIDE = 3, MIRRORED = 0x40 };

    BattleGfxStartAtTarget();
    if (rd8(battle_formation_kind) == PINCER) {
        u8 on_left = rd8(enemies_in_battle);
        u8 facing, flip;

        on_left &= rd8(enemies_shown);
        on_left &= rd8(enemies_on_left);
        facing = on_left != 0 ? 0 : 1;
        wr8(slot_facing, facing);
        wr8(slot_8_facing, facing);
        wr8(slot_16_facing, facing);
        wr8(slot_24_facing, facing);
        flip = facing != 0 ? MIRRORED : 0;
        wr8(member_flips, flip);
        wr8(member_1_flips, flip);
        wr8(member_2_flips, flip);
        wr8(member_3_flips, flip);
        return;
    }
    if (rd8(battle_formation_kind) == SIDE) {
        inc8(slot_16_facing);
        inc8(slot_24_facing);
    }
}

/*
 * @routine C2:EE76 BattleGfxEffectDeltaHit
 * WHAT IT DOES: Effect $5B, for Delta Hit and Evil Toot: layer 1's animation three times,
 * seen through the window.
 * HOW: The third loose slot is copied twice; three effect records for each figure; layer 2
 * and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectDeltaHit(void)
{
    BattleGfxCopyLooseSlot();
    BattleGfxSetEffectRecords(3);
    layer1_in_window(0);
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:EEDE BattleGfxEffectConfuser
 * WHAT IT DOES: Effect $54, for Confuser, 50 Gs and Revenger: layer 3 seen through the
 * window, layer 1 with small tiles.
 * HOW: Layers 1 and 3 mixed half and half with layer 2 and the sprites.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectConfuser(void)
{
    BattleGfxBlendHalf13With2Sprites();
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, 0);
    clear8(battle_mode_top, LAYER_1_BIG);
}

/*
 * @routine C2:EEF6 BattleGfxEffectGravBomb
 * WHAT IT DOES: Effect $53, for Grav Bomb: the animation six times on each target, layer
 * 1's held back.
 * HOW: Five copies, two frames apart; layer 1 mixed half and half with layer 2 and the
 * sprites.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectGravBomb(void)
{
    BattleGfxBlendHalf1With2Sprites();
    inc8(layer1_animation_held);
    BattleGfxTrailFive(2);
}

/*
 * @routine C2:EF1F BattleGfxEffectSnare
 * WHAT IT DOES: Effect $50, for Snare: layer 1 behind the figures, seen through a window of
 * shape 6.
 * HOW: Layer 2 added to layer 1. The first 32 entries of the map lose their priority and
 * all figures are put in front.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSnare(void)
{
    BattleGfxBlend1With2();
    map_behind_sprites(0x0040);
    (void)BattleGfxFiguresOverFar();
    layer1_in_window(6);
}

/*
 * @routine C2:EFE3 BattleGfxEffectAntlion
 * WHAT IT DOES: Effect $49, for Antlion and Lifeshaver: layer 1 behind the figures.
 * HOW: As Snare without the window, for the first 16 entries of the map.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectAntlion(void)
{
    BattleGfxBlend1With2();
    map_behind_sprites(0x0020);
    (void)BattleGfxFiguresOverFar();
}

/*
 * @routine C2:EF59 BattleGfxEffectCaveIn
 * WHAT IT DOES: Effect $4D, for Cave In, Snowball and Lode Stone: the animation three times
 * on each target.
 * HOW: Two copies, 16 frames apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectCaveIn(void)
{
    BattleGfxTrailTwo(0x10);
}

/*
 * @routine C2:EF67 BattleGfxEffectLandSlide
 * WHAT IT DOES: Effect $4C, for Land Slide: the animation eight times on each target, layer
 * 1 seen through a window of shape 3.
 * HOW: Effect $16, seven copies six frames apart, and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectLandSlide(void)
{
    BattleGfxEffectRemedy();
    wr8(display_scratch_12, 6);
    BattleGfxCopyTargetSlots(7);
    BattleGfxSetEffectRecords(8);
    BattleGfxBlend1WithSprites();
}

/*
 * @routine C2:EF7B BattleGfxEffectSpecter
 * WHAT IT DOES: Effect $4B, for Specter: layer 1 shows the picture of the member who acts,
 * with the animation eight times on each target.
 * HOW: Effect $4A. Then in two maps the first 32 entries, but for those with the empty tile
 * $EE, move on by four tiles for each member before him and to the tiles from $200 on, and
 * his colours go to the layer's palette. Layer 1 is mixed half and half with layer 2 and
 * the sprites.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSpecter(void)
{
    enum { ENTRIES = 0x40, EMPTY = 0xEE, TILES_FROM_200 = 0x02, PALETTE = 0x20 };
    u8 colours;

    BattleGfxEffectElfFire();
    /* the high byte the routine passes through is 0 after effect $4A */
    (void)BattleGfxFindActorFar(0);
    wr8(display_scratch_2, (u8)(rd8(display_scratch_1) << 2));
    for (u16 at = 0; at != ENTRIES; at += 2) {
        u8 tile = rd8(layer1_frame_maps + at);

        if (tile != EMPTY) {
            tile += rd8(display_scratch_2);
            wr8(layer1_frame_maps + at, tile);
            wr8(layer1_frame_maps + 512 + at, tile);
            set8(layer1_frame_maps + 1 + at, TILES_FROM_200);
            set8(layer1_frame_maps + 513 + at, TILES_FROM_200);
        }
    }
    colours = (u8)(rd8(display_scratch_1) << 5);
    for (u16 i = 0; i != PALETTE; i++) {
        wr8(layer_palettes + i, rd8(member_palettes + colours + i));
    }
    BattleGfxBlendHalf1With2Sprites();
}

/*
 * @routine C2:EFD2 BattleGfxEffectElfFire
 * WHAT IT DOES: Effect $4A, for Elf Fire and Fire Wall: the animation eight times on each
 * target.
 * HOW: Seven copies, one frame apart; the sprites added to layer 2.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectElfFire(void)
{
    (void)BattleGfxBlend2WithSprites();
    wr8(display_scratch_12, 1);
    BattleGfxCopyTargetSlots(7);
    BattleGfxSetEffectRecords(8);
}
