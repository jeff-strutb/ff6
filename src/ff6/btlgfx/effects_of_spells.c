/* The screen effects of the magic spells. */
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
 * @routine C2:F83D BattleGfxEffectBolt
 * WHAT IT DOES: Effect $00, for Bolt and Suplex among others: the sprites added to layers
 * 1 and 2.
 * HOW: The colour arithmetic only.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBolt(void)
{
    BattleGfxBlend12WithSprites();
}

/*
 * @routine C2:F840 BattleGfxEffectIce
 * WHAT IT DOES: Effect $1B, for Ice, Fire 2, Bolt 2, Ice 3, Safe, Shell and some twenty
 * more: layer 2 and the sprites added to layer 1.
 * HOW: The colour arithmetic only.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectIce(void)
{
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:F6CB BattleGfxEffectFire
 * WHAT IT DOES: Effect $25, for Fire, Bio, Sonic Boom and Plasma: the animation three
 * times on each target.
 * HOW: Two copies, eight frames apart; the sprites added to layers 1 and 2.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFire(void)
{
    BattleGfxBlend12WithSprites();
    trail(8, 2);
}

/*
 * @routine C2:F645 BattleGfxEffectFire3
 * WHAT IT DOES: Effect $1C, for Fire 3, Muddle, Cure 2 and others: the animation four
 * times at once on each target.
 * HOW: Three copies without a delay; layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFire3(void)
{
    wr8(display_scratch_12, 0);
    BattleGfxCopyTargetSlots(3);
    BattleGfxSetEffectRecords(4);
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:EEAC BattleGfxEffectBolt3
 * WHAT IT DOES: Effect $56, for Bolt 3, Blow Fish, Exploder and others: the animation
 * three times on each target.
 * HOW: Two copies, seven frames apart; layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBolt3(void)
{
    trail(7, 2);
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:F6AB BattleGfxEffectDrain
 * WHAT IT DOES: Effect $18, for Drain, Osmose, Raid and Cold Dust: the animation six times
 * on each target.
 * HOW: Five copies, three frames apart; the sprites added to layer 1, which is seen
 * through the window and held back.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectDrain(void)
{
    BattleGfxBlend1WithSprites();
    layer1_in_window(0);
    inc8(layer1_animation_held);
    trail(3, 5);
}

/*
 * @routine C2:F5A4 BattleGfxEffectBreak
 * WHAT IT DOES: Effect $30, for Break: the animation eight times at once on each target,
 * layer 1 seen through the window.
 * HOW: Seven copies without a delay; the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectBreak(void)
{
    trail(0, 7);
    layer1_in_window(0);
    BattleGfxBlend1WithSprites();
}

/*
 * @routine C2:F3FB BattleGfxEffectPearl
 * WHAT IT DOES: Effect $31, for Pearl: the animation three times at once on each target.
 * HOW: Two copies without a delay; layer 3 not in front and added to layer 2, layer 1's
 * animation held back.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectPearl(void)
{
    trail(0, 2);
    clear8(battle_mode_top, LAYER_3_FRONT);
    BattleGfxBlend2With3();
    inc8(layer1_animation_held);
}

/*
 * @routine C2:F58D BattleGfxEffectFlare
 * WHAT IT DOES: Effect $15, for Flare, Step Mine and Dread: the animation six times on
 * each target.
 * HOW: Layers 1 and 2 and the sprites added to layer 3, then five copies, eight frames
 * apart.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectFlare(void)
{
    BattleGfxBlend3With12Sprites();
    BattleGfxTrailFiveByEight();
}

/*
 * @routine C2:EC43 BattleGfxEffectDemi
 * WHAT IT DOES: Effect $67, for Demi, Quartr, Reflect and Charm: the animation four times
 * on each target.
 * HOW: Three copies, eight frames apart; layer 1 mixed half and half with layer 2 and the
 * sprites.
 * WAITS: for line 160, twice.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectDemi(void)
{
    BattleGfxTrailThreeBlend2(8);
    BattleGfxBlendHalf1With2Sprites();
}

/*
 * @routine C2:F3E9 BattleGfxEffectXZone
 * WHAT IT DOES: Effect $2A, for X-Zone: layer 3 seen through a window of shape 2.
 * HOW: The sprites added to layer 3.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectXZone(void)
{
    BattleGfxBlend3WithSprites();
    layer3_in_window(2);
}

/*
 * @routine C2:EA88 BattleGfxEffectXZoneTrail
 * WHAT IT DOES: Effect $7A: as X-Zone, with the animation eight times on each target.
 * HOW: Seven copies, four frames apart; layer 3's animation held back.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectXZoneTrail(void)
{
    BattleGfxEffectXZone();
    trail(4, 7);
    inc8(layer3_animation_held);
}

/*
 * @routine C2:F662 BattleGfxEffectMeteor
 * WHAT IT DOES: Effect $28, for Meteor and Fire Dance: the animation several times on each
 * target, layers 1 and 3 seen through a window of shape 6.
 * HOW: Layer 1 and the sprites added to layer 3; copies by the number of targets, eight
 * frames apart.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMeteor(void)
{
    BattleGfxBlend3With1Sprites();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    BattleGfxTrailShareByEight();
}

/*
 * @routine C2:F299 BattleGfxEffectUltima
 * WHAT IT DOES: Effect $32, for Ultima: layers 1 and 3 seen through a window of shape 7.
 * HOW: Layer 1 mixed half and half with layer 3 and the sprites, layer 3 not in front.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectUltima(void)
{
    BattleGfxBlendHalf1With3Sprites();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, 7);
    clear8(battle_mode_top, LAYER_3_FRONT);
}

/*
 * @routine C2:F59E BattleGfxEffectMerton
 * WHAT IT DOES: Effect $2D, for Merton: layers 1 and 2 and the sprites added to layer 3.
 * HOW: The colour arithmetic only.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMerton(void)
{
    BattleGfxBlend3With12Sprites();
}

/*
 * @routine C2:F5A1 BattleGfxEffectHaste2
 * WHAT IT DOES: Effect $23, for Haste2 and Phantasm: layers 1 and 2 and the sprites added
 * to layer 3.
 * HOW: The colour arithmetic only.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectHaste2(void)
{
    BattleGfxBlend3With12Sprites();
}

/*
 * @routine C2:F784 BattleGfxEffectScan
 * WHAT IT DOES: Effect $19, for Scan and Targetting: layer 1 seen through the window.
 * HOW: Layer 1 mixed half and half with the sprites; two effect records for each figure.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectScan(void)
{
    BattleGfxBlendHalf1WithSprites();
    layer1_in_window(0);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F418 BattleGfxEffectRasp
 * WHAT IT DOES: Effect $1A, for Rasp: the animation six times on each target, layer 3
 * seen through the window.
 * HOW: Five copies, eight frames apart; layers 1 and 2 and the sprites added to layer 3.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectRasp(void)
{
    trail(8, 5);
    BattleGfxBlend3With12Sprites();
    layer3_in_window(0);
}

/*
 * @routine C2:F00F BattleGfxEffectMute
 * WHAT IT DOES: Effect $47, for Mute, Slow 2, Cure 3, Sun Bath, El Nino and others: the
 * animation four times on each target.
 * HOW: Three copies, three frames apart; the sprites added to layer 2.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMute(void)
{
    BattleGfxTrailThreeBlend2(3);
}

/*
 * @routine C2:EEA7 BattleGfxEffectSleep
 * WHAT IT DOES: Effect $57, for Sleep, 7-Flush, Fire Ball, Love Token and Meteo: the
 * animation four times on each target.
 * HOW: Three copies, 16 frames apart; the sprites added to layer 2.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSleep(void)
{
    BattleGfxTrailThreeBlend2(0x10);
}

/*
 * @routine C2:F5C1 BattleGfxEffectDispel
 * WHAT IT DOES: Effect $22, for Dispel and Shock Wave: the animation six times at once on
 * each target, layer 1's held back.
 * HOW: Five copies without a delay.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectDispel(void)
{
    inc8(layer1_animation_held);
    trail(0, 5);
}

/*
 * @routine C2:F637 BattleGfxEffectLife
 * WHAT IT DOES: Effect $14, for Life, Life 2, Whump and Fallen One: the animation six
 * times on each target.
 * HOW: Five copies, six frames apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectLife(void)
{
    trail(6, 5);
}

/*
 * @routine C2:F6DC BattleGfxEffectLife3
 * WHAT IT DOES: Effect $17, for Life 3: the animation twice on each target.
 * HOW: One copy, 40 frames later; layer 2 and the sprites added to layer 1.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectLife3(void)
{
    BattleGfxBlend1With2Sprites();
    BattleGfxTrailOne(40);
}

/*
 * @routine C2:F76A BattleGfxEffectRemedy
 * WHAT IT DOES: Effect $16, for Remedy and Wild Bear: layer 1 seen through a window of
 * shape 3.
 * HOW: Layer 2 and the sprites added to layer 1; two effect records for each figure.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectRemedy(void)
{
    BattleGfxBlend1With2Sprites();
    layer1_in_window(3);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}
