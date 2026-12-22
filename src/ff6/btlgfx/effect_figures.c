/* Screen effects that single out a figure: they put who is struck, or who acts, on a layer
   of its own so that the effect can change it, or let figures stand before or behind the
   animation. */
#include "ff6.h"

enum {
    ENEMY = 0x80,               /* bit of a figure's number that marks an enemy */
    LAYER_1 = 0x01,             /* in $898D: layer 1 on the main screen */
    LAYER_3_FRONT = 0x08,       /* in $896F, as BGMODE has them */
    LAYER_1_BIG = 0x10,
    LAYER_3_BIG = 0x40,
    IN_FRONT = 0x30,            /* sprite priority of a member before all layers */
    ENEMY_IN_FRONT = 0x31,
    OWN_LAYER_MAP = 0x80,       /* in $627D */
    LAYERS_1_2_IN_WINDOW = 0x3C,
    LAYERS_3_4_IN_WINDOW = 0xCC
};

/* Copies the member's 16 colours to the palette of what is drawn on layer 1. */
static void member_colours_to_layer1(u16 palette)
{
    for (u16 i = 0; i != 0x20; i++) {
        wr8(layer_palettes + i, rd8(member_palettes + (u16)(palette + i)));
    }
}

/* Empties layer 1 and readies it for a member's figure: big tiles, layer 3 not in front,
   and his colours. The layer is off the screen meanwhile. */
static void ready_layer1_for_member(u8 member)
{
    u8 screens = rd8(battle_main_layers);
    u16 left;

    wr8(battle_main_layers, screens & ~LAYER_1);
    wr8(battle_mode_top, (rd8(battle_mode_top) & ~(LAYER_3_FRONT | LAYER_1_BIG)) | LAYER_3_BIG | LAYER_1_BIG);
    left = BattleGfxClearEnemyLayerFar();
    wr8(battle_main_layers, screens);
    member_colours_to_layer1(W(HI(left), (member & 3) << 5));
}

/*
 * @routine C2:FAA5 BattleGfxEnemyBit
 * WHAT IT DOES: The bit of an enemy's number.
 * HOW: From the list at C1:1A01.
 * WAITS: no.
 * Entry: the number, the high byte 0. Exit: the bit.
 */
u8 BattleGfxEnemyBit(u16 enemy)
{
    return rd8(number_bits + enemy);
}

/*
 * @routine C2:F8D1 BattleGfxEffectTargetOnLayer1
 * WHAT IT DOES: Effect $1D, for Haste, Bserk, Joker Doom, Bum Rush, Dischord and
 * WallChange, and the start of several others: puts the figure that is struck on layer 1.
 * HOW: Clears layer 3's map. An enemy is drawn alone on layer 1 and taken out of the
 * others' drawing by the mask at $60AB. For a member layer 1 is emptied and gets his
 * colours. The layer is off the main screen while its map changes. Bit 7 of $627D, which
 * asked for this, is cleared, and layer 3 is added to layer 1.
 * WAITS: for the frames of the transfers, and for line 160.
 * Entry: nothing. Exit: as C2:FA16.
 */
u16 BattleGfxEffectTargetOnLayer1(void)
{
    u16 kept;
    u8 target;

    wr8(draw_figures_way, 0);
    kept = BattleGfxFiguresOverFar();
    (void)BattleGfxFrameStepFar(kept);
    kept = BattleGfxClearLayer3MapFar();
    kept = BattleGfxPickTargetFar(kept);
    target = rd8(display_scratch_2);
    if ((target & ENEMY) != 0) {
        u8 enemy = BattleGfxEnemyBit(W(HI(kept), (target & 0x7F) - 4));
        u8 screens;

        wr8(display_scratch_3, enemy);
        BattleGfxWaitLine160();
        screens = rd8(battle_main_layers);
        wr8(battle_main_layers, screens & ~LAYER_1);
        kept = BattleGfxDrawEnemiesOnLayerFar(rd8(display_scratch_3));
        kept = BattleGfxSendEnemyLayerFar(kept);
        kept = BattleGfxTargetUnderFar(kept);
        kept = BattleGfxFrameStepFar(kept);
        BattleGfxWaitLine160();
        clear8(battle_mode_top, LAYER_3_FRONT | LAYER_1_BIG);
        wr8(battle_main_layers, screens);
        wr8(enemies_drawn_mask, enemy ^ 0xFF);
        (void)BattleGfxFrameStepFar(W(HI(kept), enemy ^ 0xFF));
    } else {
        BattleGfxWaitLine160();
        ready_layer1_for_member(target);
    }
    clear8(animation_screen_effect, OWN_LAYER_MAP);
    return BattleGfxBlend1With3();
}

/*
 * @routine C2:EACB BattleGfxEffectActorOnLayer1
 * WHAT IT DOES: Effect $77: readies layer 1 for the figure of the member who acts.
 * HOW: As C2:F8D1 does for a member who is struck, without the wait for line 160.
 * WAITS: for the frames of the transfers, and for line 160 at the end.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectActorOnLayer1(void)
{
    u16 kept;

    wr8(draw_figures_way, 0);
    kept = BattleGfxFiguresOverFar();
    (void)BattleGfxFrameStepFar(kept);
    kept = BattleGfxClearLayer3MapFar();
    ready_layer1_for_member(LO(BattleGfxFindActorFar(kept)));
    clear8(animation_screen_effect, OWN_LAYER_MAP);
    (void)BattleGfxBlend1With3();
}

/*
 * @routine C2:F84E BattleGfxEffectDoom
 * WHAT IT DOES: Effect $27, for Doom, Roulette and SabreSoul: puts the figure that is
 * struck on layer 1 and adds layer 2 and the sprites to it.
 * HOW: Nothing is done if everybody who is struck has an animation of his own. An enemy is
 * drawn alone on the layer; for a member only his colours are loaded and layer 1 gets big
 * tiles. The figure's sprite is put before all layers, and layer 3 behind.
 * WAITS: for the frames of the transfers, and for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectDoom(void)
{
    u16 struck, kept;
    u8 target;

    wr16(display_scratch_10, rd16(targets_apart) ^ 0xFFFF);
    struck = rd16(targets_struck);
    if ((struck & rd16(display_scratch_10)) == 0) {
        return;
    }
    wr8(draw_figures_way, 0);
    kept = BattleGfxFiguresOverFar();
    kept = BattleGfxFrameStepFar(kept);
    (void)BattleGfxTargetUnderFar(kept);
    kept = BattleGfxClearLayer3MapFar();
    kept = BattleGfxPickTargetFar(kept);
    target = rd8(display_scratch_2);
    if ((target & ENEMY) != 0) {
        kept = BattleGfxDrawEnemiesOnLayerFar(BattleGfxEnemyBit(W(HI(kept), (target & 0x7F) - 4)));
        kept = BattleGfxSendEnemyLayerFar(kept);
        kept = BattleGfxFrameStepFar(kept);
    } else {
        member_colours_to_layer1(W(HI(kept), (target & 3) << 5));
        set8(battle_mode_top, LAYER_1_BIG);
        kept = 0;
    }
    clear8(animation_screen_effect, OWN_LAYER_MAP);
    kept = BattleGfxTargetInFront(kept);
    (void)BattleGfxFrameStepFar(kept);
    wr8(battle_mode_top, (rd8(battle_mode_top) & ~LAYER_3_FRONT) | LAYER_3_BIG);
    BattleGfxBlend1With2Sprites();
}

/*
 * @routine C2:F2F1 BattleGfxActorInFront
 * WHAT IT DOES: Puts the member who acts before all layers.
 * HOW: His sprite priority becomes 3. Nothing is done for an enemy.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, 0. Exit: that high byte; the low one is $30,
 * or the enemy's number.
 */
u16 BattleGfxActorInFront(u16 kept)
{
    u8 actor;

    kept = BattleGfxFindActorFar(kept);
    actor = rd8(display_scratch_1);
    if ((actor & ENEMY) != 0) {
        return W(HI(kept), actor);
    }
    wr8(member_priority + W(HI(kept), actor << 5), IN_FRONT);
    return W(HI(kept), IN_FRONT);
}

/*
 * @routine C2:F36F BattleGfxTargetInFront
 * WHAT IT DOES: Puts the figure that is struck before all layers.
 * HOW: Sprite priority 3 for the enemy or the member.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, 0. Exit: that high byte, the low one the
 * attribute written.
 */
u16 BattleGfxTargetInFront(u16 kept)
{
    u8 target;

    kept = BattleGfxPickTargetFar(kept);
    target = rd8(display_scratch_2);
    if ((target & ENEMY) != 0) {
        wr8(enemy_layer + W(HI(kept), ((target & 0x0F) - 4) << 1), ENEMY_IN_FRONT);
        return W(HI(kept), ENEMY_IN_FRONT);
    }
    wr8(member_priority + W(HI(kept), (target & 3) << 5), IN_FRONT);
    return W(HI(kept), IN_FRONT);
}

/*
 * @routine C2:F322 BattleGfxEnemyOntoLayer1
 * WHAT IT DOES: Draws one enemy alone on layer 1, the member who acts before it.
 * HOW: The mask at $60AB takes the enemy out of the others' drawing. Two effect records
 * are drawn for each figure.
 * WAITS: for the frames of the transfers.
 * Entry: the enemy, 4 to 9, bit 7 not looked at; the high byte 0. Exit: nothing.
 */
void BattleGfxEnemyOntoLayer1(u16 enemy)
{
    u8 bit = BattleGfxEnemyBit(W(HI(enemy), (enemy & 0x7F) - 4));
    u16 kept = BattleGfxDrawEnemiesOnLayerFar(bit);

    kept = BattleGfxActorInFront(kept);
    kept = BattleGfxSendEnemyLayerFar(kept);
    (void)BattleGfxFrameStepFar(kept);
    wr8(enemies_drawn_mask, bit ^ 0xFF);
    clear8(animation_screen_effect, OWN_LAYER_MAP);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/* Everybody before the layers, then the target and those nearer than it behind; layer 1
   gets small tiles. Hands back what goes through the calls in the high byte. */
static u16 target_behind_layers(void)
{
    u16 kept = BattleGfxFiguresOverFar();

    wr8(draw_figures_way, 0);
    kept = BattleGfxFrameStepFar(kept);
    kept = BattleGfxTargetUnderFar(kept);
    clear8(battle_mode_top, LAYER_1_BIG);
    return kept;
}

/*
 * @routine C2:F305 BattleGfxEffectStruckEnemyOnLayer1
 * WHAT IT DOES: Effect $06: puts the enemy that is struck on layer 1.
 * HOW: The figures' depth is set by where the target stands, then C2:F322 draws the enemy.
 * WAITS: for the frames of the transfers.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectStruckEnemyOnLayer1(void)
{
    u16 kept = BattleGfxPickTargetFar(target_behind_layers());

    BattleGfxEnemyOntoLayer1(W(HI(kept), rd8(display_scratch_2)));
}

/*
 * @routine C2:ED6E BattleGfxEffectActingEnemyOnLayer1
 * WHAT IT DOES: Effect $62, for Mind Blast, Seize and Zinger: puts the enemy who acts on
 * layer 1.
 * HOW: As C2:F305 with the other figure.
 * WAITS: for the frames of the transfers.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectActingEnemyOnLayer1(void)
{
    u16 kept = BattleGfxFindActorFar(target_behind_layers());

    BattleGfxEnemyOntoLayer1(W(HI(kept), rd8(display_scratch_1)));
}

/*
 * @routine C2:EA65 BattleGfxEffectTargetOnLayer1Text
 * WHAT IT DOES: Effect $7C: the figure that is struck on layer 1, layer 3 in front.
 * HOW: C2:F8D1, then the bit of layer 3.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTargetOnLayer1Text(void)
{
    (void)BattleGfxEffectTargetOnLayer1();
    set8(battle_mode_top, LAYER_3_FRONT);
}

/*
 * @routine C2:EA71 BattleGfxEffectTargetHiddenOnLayer1
 * WHAT IT DOES: Effect $7B: as effect $7C, with layer 1 off the main screen.
 * HOW: Takes the layer off after line 160, and C2:F8D1 leaves it off.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTargetHiddenOnLayer1(void)
{
    BattleGfxWaitLine160();
    clear8(battle_main_layers, LAYER_1);
    (void)BattleGfxEffectTargetOnLayer1();
    set8(battle_mode_top, LAYER_3_FRONT);
}

/*
 * @routine C2:EC4B BattleGfxEffectMirager
 * WHAT IT DOES: Effect $66, for Mirager: the figure that is struck on layer 1, the
 * animation of that layer held back.
 * HOW: C2:F8D1, then $60AC.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMirager(void)
{
    (void)BattleGfxEffectTargetOnLayer1();
    inc8(layer1_animation_held);
}

/*
 * @routine C2:EB97 BattleGfxEffectTargetLoses
 * WHAT IT DOES: Effect $70: the figure that is struck on layer 1, with its animation six
 * times at once; nothing plays on the layers if a struck member has bit 7 set at $2EC1.
 * HOW: The copies, then C2:F8D1. The first two loose slots are ended in that case.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectTargetLoses(void)
{
    u16 kept;
    u8 target;

    BattleGfxEffectDispel();
    kept = BattleGfxEffectTargetOnLayer1();
    wr8(layer1_animation_held, 0);
    kept = BattleGfxPickTargetFar(kept);
    target = rd8(display_scratch_2);
    if ((target & ENEMY) != 0) {
        return;
    }
    if ((rd8(party_display_records + 19 + W(HI(kept), (target & 3) << 5)) & 0x80) != 0) {
        wr8(slot_80_kind, 0);
        wr8(slot_81_kind, 0);
    }
}

/*
 * @routine C2:EBBC BattleGfxEffectSlow
 * WHAT IT DOES: Effect $6F, for Slow: the animation four times on each target, and the
 * figure that is struck on layer 1.
 * HOW: Effect $47, then C2:F8D1.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSlow(void)
{
    BattleGfxEffectMute();
    (void)BattleGfxEffectTargetOnLayer1();
}

/*
 * @routine C2:F2B9 BattleGfxEffectRegen
 * WHAT IT DOES: Effect $24, for Antdot, Regen and Star Prism: the animation six times on
 * each target, and the figure that is struck on layer 1.
 * HOW: Effect $14, then C2:F8D1.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectRegen(void)
{
    BattleGfxEffectLife();
    (void)BattleGfxEffectTargetOnLayer1();
}

/*
 * @routine C2:EB87 BattleGfxEffectSoulOut
 * WHAT IT DOES: Effect $73, for Soul Out: as Doom, with the animation four times on each
 * target, all at once, and layer 1's held back.
 * HOW: Effect $27, then three copies without a delay.
 * WAITS: as effect $27.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSoulOut(void)
{
    BattleGfxEffectDoom();
    inc8(layer1_animation_held);
    BattleGfxTrailThreeBlend2(0);
}

/*
 * @routine C2:EE99 BattleGfxEffectClear
 * WHAT IT DOES: Effect $58, for Clear: the figure that is struck on layer 1, layer 3 in
 * front with layers 1 and 2 and the sprites added to it.
 * HOW: C2:F8D1, then the changes.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectClear(void)
{
    (void)BattleGfxEffectTargetOnLayer1();
    set8(battle_mode_top, LAYER_3_FRONT);
    BattleGfxBlend3With12Sprites();
}

/*
 * @routine C2:EEBD BattleGfxEffectXfer
 * WHAT IT DOES: Effect $55, for X-fer: as Clear, with layer 3 seen through a window of
 * shape 3 and the animation six times on each target.
 * HOW: C2:F8D1, the window, five copies two frames apart, and the colour arithmetic.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectXfer(void)
{
    (void)BattleGfxEffectTargetOnLayer1();
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, 3);
    set8(battle_mode_top, LAYER_3_FRONT);
    BattleGfxTrailFive(2);
    BattleGfxBlend3With12Sprites();
}

/*
 * @routine C2:F2BF BattleGfxEffectDarkenThroughLayer3
 * WHAT IT DOES: Effect $08: the figure that is struck on layer 1, and layer 3, seen
 * through the window, darkened by all the others.
 * HOW: C2:F8D1; then layers 1 and 2 and the sprites are taken away from layer 3, whose map
 * is cleared once more and put in front with big tiles. Layer 2's scroll starts at 0 and
 * layer 3's animation is held back.
 * WAITS: as C2:F8D1.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectDarkenThroughLayer3(void)
{
    (void)BattleGfxEffectTargetOnLayer1();
    wr16(display_scratch_1, 0x8402);
    (void)BattleGfxSetColourMathFar(0x13);
    (void)BattleGfxShutWindows();
    wr8(W34SEL, LAYERS_3_4_IN_WINDOW);
    wr8(effect_window_shape, 0);
    (void)BattleGfxClearLayer3MapFar();
    set8(battle_mode_top, LAYER_3_BIG | LAYER_3_FRONT);
    wr16(scroll_table_c, 0);
    wr16(scroll_table_c + 2, 0);
    inc8(layer3_animation_held);
}

/* Everybody before the animation's layer, then the figure that acts and all that stand
   nearer than it under it. Hands back what the calls leave in the high byte. */
static u16 actor_under_layer(void)
{
    u16 kept = BattleGfxFindActorFar(BattleGfxFiguresOverFar());

    kept = W(HI(kept), rd8(display_scratch_1));
    BattleGfxFiguresFromUnderFar(kept);
    return kept;
}

/*
 * @routine C2:F436 BattleGfxEffectAroundActor
 * WHAT IT DOES: Effect $04: the animation on layer 1, seen through the window, goes behind
 * the member who acts and before those nearer than him.
 * HOW: Sets everybody's sprite priority by where he stands, his own back to the front.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectAroundActor(void)
{
    u16 kept;

    BattleGfxBlend3With12Sprites();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(effect_window_shape, 0);
    kept = actor_under_layer();
    wr8(member_priority + W(HI(kept), (rd8(display_scratch_1) & 3) << 5), IN_FRONT);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F748 BattleGfxEffectSpiraler
 * WHAT IT DOES: Effect $0F, for W Wind and Spiraler: the animation on layer 1 before who
 * acts, added to layer 2 and the sprites.
 * HOW: Sets everybody's sprite priority by where he stands; layer 3 goes behind.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSpiraler(void)
{
    BattleGfxBlend1With2Sprites();
    (void)actor_under_layer();
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
    clear8(battle_mode_top, LAYER_3_FRONT);
}

/*
 * @routine C2:F7A8 BattleGfxEffectStorm
 * WHAT IT DOES: Effect $13, for Storm: as effect $0F, with layer 1 seen through a window
 * of shape 0.
 * HOW: The window first, then the figures' depth.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectStorm(void)
{
    BattleGfxBlend1With2Sprites();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    wr8(effect_window_shape, 0);
    (void)actor_under_layer();
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:F7CE BattleGfxEffectMantra
 * WHAT IT DOES: Effect $0E, for Mantra: the animation on layer 1 before who acts, seen
 * through a window of shape 2, the sprites added to it.
 * HOW: As effect $13.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectMantra(void)
{
    BattleGfxBlend1WithSprites();
    (void)BattleGfxShutWindows();
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    (void)actor_under_layer();
    wr8(effect_window_shape, 2);
    wr8(effect_records_enemy, 2);
    wr8(effect_records_member, 2);
}

/*
 * @routine C2:EE8D BattleGfxEffectSlimer
 * WHAT IT DOES: Effect $5A, for Slimer: as Mantra, with window shape 8 and layer 2 added
 * as well.
 * HOW: Effect $0E, then the two changes.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSlimer(void)
{
    BattleGfxEffectMantra();
    BattleGfxBlend1With2Sprites();
    wr8(effect_window_shape, 8);
}

/*
 * @routine C2:F35D BattleGfxEffectImp
 * WHAT IT DOES: Effect $1F, for Imp: the figure that is struck stands before layer 1,
 * whose animation is held back and seen through the window.
 * HOW: The sprites are added to layer 2; the target gets sprite priority 3.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectImp(void)
{
    u16 kept;

    inc8(layer1_animation_held);
    (void)BattleGfxBlend2WithSprites();
    kept = BattleGfxShutWindows();
    wr8(effect_window_shape, 0);
    wr8(W12SEL, LAYERS_1_2_IN_WINDOW);
    (void)BattleGfxTargetInFront(kept);
}

/*
 * @routine C2:F351 BattleGfxEffectQuake
 * WHAT IT DOES: Effect $29, for Quake: as Imp, with window shape 6 and layer 1's animation
 * running.
 * HOW: Effect $1F, then the two changes.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectQuake(void)
{
    BattleGfxEffectImp();
    wr8(effect_window_shape, 6);
    wr8(layer1_animation_held, 0);
}

/*
 * @routine C2:EFFE BattleGfxEffectHarvester
 * WHAT IT DOES: Effect $48, for Harvester and Scar Beam: the animation several times, over
 * the figures whose feet are above line 96.
 * HOW: Copies by the number of targets, 16 frames apart; everybody goes to the front and
 * the far ones back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectHarvester(void)
{
    BattleGfxTrailShare(0x10);
    (void)BattleGfxFiguresOverFar();
    BattleGfxFiguresAboveUnderFar(0x0060);
}
