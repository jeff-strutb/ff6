/* effects_of_spells.c: the screen effects of the magic spells. */
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"

/*
 * @routine C2:F83D BattleGfxEffectBolt
 * WHAT IT DOES: Effect $00, for Bolt and Suplex among others: the sprites added to layers 1 and 2.
 */
void BattleGfxEffectBolt(void)
{
    effect_blend(SHOW_1 | SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:F840 BattleGfxEffectIce
 * WHAT IT DOES: Effect $1B, for Ice, Fire 2, Bolt 2, Ice 3, Safe, Shell and some twenty more: layer 2 and the sprites
 * added to layer 1.
 */
void BattleGfxEffectIce(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:F6CB BattleGfxEffectFire
 * WHAT IT DOES: Effect $25, for Fire, Bio, Sonic Boom and Plasma: the animation three times on each target, eight
 * frames apart, the sprites added to layers 1 and 2.
 */
void BattleGfxEffectFire(void)
{
    effect_blend(SHOW_1 | SHOW_2, SHOW_SPRITES);
    effect_trail(8, 2);
}

/*
 * @routine C2:F645 BattleGfxEffectFire3
 * WHAT IT DOES: Effect $1C, for Fire 3, Muddle, Cure 2 and others: the animation four times at once on each target,
 * layer 2 and the sprites added to layer 1.
 */
void BattleGfxEffectFire3(void)
{
    effect_trail(0, 3);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:EEAC BattleGfxEffectBolt3
 * WHAT IT DOES: Effect $56, for Bolt 3, Blow Fish, Exploder and others: the animation three times on each target, seven
 * frames apart, layer 2 and the sprites added to layer 1.
 */
void BattleGfxEffectBolt3(void)
{
    effect_trail(7, 2);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:F6AB BattleGfxEffectDrain
 * WHAT IT DOES: Effect $18, for Drain, Osmose, Raid and Cold Dust: the animation six times on each target, three frames
 * apart. The sprites are added to layer 1, which is seen through the window and held back.
 */
void BattleGfxEffectDrain(void)
{
    effect_blend(SHOW_1, SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    layer_1_picture.held = true;
    effect_trail(3, 5);
}

/*
 * @routine C2:F5A4 BattleGfxEffectBreak
 * WHAT IT DOES: Effect $30, for Break: the animation eight times at once on each target, layer 1 seen through the
 * window with the sprites added to it.
 */
void BattleGfxEffectBreak(void)
{
    effect_trail(0, 7);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    effect_blend(SHOW_1, SHOW_SPRITES);
}

/*
 * @routine C2:F3FB BattleGfxEffectPearl
 * WHAT IT DOES: Effect $31, for Pearl: the animation three times at once on each target. Layer 3 is not in front and is
 * added to layer 2, layer 1's animation is held back.
 */
void BattleGfxEffectPearl(void)
{
    effect_trail(0, 2);
    battle_look.layer_3_front = false;
    effect_blend(SHOW_2, SHOW_3);
    layer_1_picture.held = true;
}

/*
 * @routine C2:F58D BattleGfxEffectFlare
 * WHAT IT DOES: Effect $15, for Flare, Step Mine and Dread: the animation six times on each target, eight frames apart,
 * layers 1 and 2 and the sprites added to layer 3.
 */
void BattleGfxEffectFlare(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    effect_trail(8, 5);
}

/*
 * @routine C2:EC43 BattleGfxEffectDemi
 * WHAT IT DOES: Effect $67, for Demi, Quartr, Reflect and Charm: the animation four times on each target, eight frames
 * apart, layer 1 mixed half and half with layer 2 and the sprites.
 */
void BattleGfxEffectDemi(void)
{
    effect_trail(8, 3);
    effect_blend_half(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:F3E9 BattleGfxEffectXZone
 * WHAT IT DOES: Effect $2A, for X-Zone: layer 3 seen through a window with large waves, the sprites added to it.
 */
void BattleGfxEffectXZone(void)
{
    effect_blend(SHOW_3, SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_WAVES_LARGE);
}

/*
 * @routine C2:EA88 BattleGfxEffectXZoneTrail
 * WHAT IT DOES: Effect $7A: as X-Zone, with the animation eight times on each target, four frames apart, and layer 3's
 * held back.
 */
void BattleGfxEffectXZoneTrail(void)
{
    BattleGfxEffectXZone();
    effect_trail(4, 7);
    layer_3_picture.held = true;
}

/*
 * @routine C2:F662 BattleGfxEffectMeteor
 * WHAT IT DOES: Effect $28, for Meteor and Fire Dance: the animation several times on each target, by how many they
 * are, eight frames apart. Layers 1 and 3 are seen through a flat window; layer 1 and the sprites are added to layer 3.
 */
void BattleGfxEffectMeteor(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_SPRITES);
    layers_in_window(SHOW_1 | SHOW_3, WINDOW_FLAT);
    BattleGfxTrailShare(8);
}

/*
 * @routine C2:F299 BattleGfxEffectUltima
 * WHAT IT DOES: Effect $32, for Ultima: layers 1 and 3 seen through a window with a flat lower half, layer 1 mixed half
 * and half with layer 3 and the sprites, and layer 3 not in front.
 */
void BattleGfxEffectUltima(void)
{
    effect_blend_half(SHOW_1, SHOW_3 | SHOW_SPRITES);
    layers_in_window(SHOW_1 | SHOW_3, WINDOW_LOWER_FLAT);
    battle_look.layer_3_front = false;
}

/*
 * @routine C2:F59E BattleGfxEffectMerton
 * @routine C2:F5A1 BattleGfxEffectHaste2
 * WHAT IT DOES: Effects $2D, for Merton, and $23, for Haste2 and Phantasm: layers 1 and 2 and the sprites added to
 * layer 3.
 */
void BattleGfxEffectMerton(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:F784 BattleGfxEffectScan
 * WHAT IT DOES: Effect $19, for Scan and Targetting: layer 1 seen through the window, mixed half and half with the
 * sprites.
 */
void BattleGfxEffectScan(void)
{
    effect_blend_half(SHOW_1, SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    set_effect_records(2);
}

/*
 * @routine C2:F418 BattleGfxEffectRasp
 * WHAT IT DOES: Effect $1A, for Rasp: the animation six times on each target, eight frames apart. Layer 3 is seen
 * through the window, layers 1 and 2 and the sprites added to it.
 */
void BattleGfxEffectRasp(void)
{
    effect_trail(8, 5);
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_CIRCLE);
}

/*
 * @routine C2:F00F BattleGfxEffectMute
 * WHAT IT DOES: Effect $47, for Mute, Slow 2, Cure 3, Sun Bath, El Nino and others: the animation four times on each
 * target, three frames apart, the sprites added to layer 2.
 */
void BattleGfxEffectMute(void)
{
    effect_trail(3, 3);
    effect_blend(SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:EEA7 BattleGfxEffectSleep
 * WHAT IT DOES: Effect $57, for Sleep, 7-Flush, Fire Ball, Love Token and Meteo: as effect $47, 16 frames apart.
 */
void BattleGfxEffectSleep(void)
{
    effect_trail(16, 3);
    effect_blend(SHOW_2, SHOW_SPRITES);
}

/*
 * @routine C2:F5C1 BattleGfxEffectDispel
 * WHAT IT DOES: Effect $22, for Dispel and Shock Wave: the animation six times at once on each target, layer 1's held
 * back.
 */
void BattleGfxEffectDispel(void)
{
    layer_1_picture.held = true;
    effect_trail(0, 5);
}

/*
 * @routine C2:F637 BattleGfxEffectLife
 * WHAT IT DOES: Effect $14, for Life, Life 2, Whump and Fallen One: the animation six times on each target, six frames
 * apart.
 */
void BattleGfxEffectLife(void)
{
    effect_trail(6, 5);
}

/*
 * @routine C2:F6DC BattleGfxEffectLife3
 * WHAT IT DOES: Effect $17, for Life 3: the animation twice on each target, 40 frames apart, layer 2 and the sprites
 * added to layer 1.
 */
void BattleGfxEffectLife3(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    effect_trail(40, 1);
}

/*
 * @routine C2:F76A BattleGfxEffectRemedy
 * WHAT IT DOES: Effect $16, for Remedy and Wild Bear: layer 1 seen through a window with a beam, layer 2 and the
 * sprites added to it.
 */
void BattleGfxEffectRemedy(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_WITH_BEAM);
    set_effect_records(2);
}
