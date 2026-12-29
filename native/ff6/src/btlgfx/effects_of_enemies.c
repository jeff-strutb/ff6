/* effects_of_enemies.c: the screen effects of the enemies' attacks, and of the lores and dances that share them. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_party.h"

enum { MAP_COLUMNS = 16 };

/* Layer 1 behind all figures: the first rows of its animation's first picture lose their priority. */
static void rows_behind_figures(u8 rows)
{
    for (unsigned row = 0; row < rows; row++) {
        for (unsigned column = 0; column < MAP_COLUMNS; column++) {
            layer_1_frame_maps[0].cells[row][column].priority = 0;
        }
    }
    BattleGfxFiguresOver();
}

/*
 * @routine C2:EB1D BattleGfxEffectWaveCannon
 * WHAT IT DOES: Effect $76, for WaveCannon: layer 1 seen through the window, layer 2 and the sprites added to it.
 */
void BattleGfxEffectWaveCannon(void)
{
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:EB2C BattleGfxEffectHyperDrive
 * WHAT IT DOES: Effect $72, for HyperDrive: as Ultima, with the animation six times at once on each target.
 */
void BattleGfxEffectHyperDrive(void)
{
    BattleGfxEffectDispel();
    layer_1_picture.held = false;
    BattleGfxEffectUltima();
}

/*
 * @routine C2:EC52 BattleGfxEffectForceField
 * WHAT IT DOES: Effect $65, for ForceField: layer 3 seen through a flat window.
 */
void BattleGfxEffectForceField(void)
{
    layers_in_window(SHOW_3, WINDOW_FLAT);
}

/*
 * @routine C2:ED8E BattleGfxEffectFlareStar
 * WHAT IT DOES: Effect $61, for Flare Star: layers 1 and 3 seen through the window, layer 1 added to layer 3. The
 * window keeps its shape: a circle, as every attack leaves it.
 */
void BattleGfxEffectFlareStar(void)
{
    effect_blend(SHOW_3, SHOW_1);
    layers_in_window(SHOW_1 | SHOW_3, effect_window_shape);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EDA3 BattleGfxEffectGoner
 * WHAT IT DOES: Effect $60, for Goner: the window shut and round. No layer is put into it here.
 */
void BattleGfxEffectGoner(void)
{
    BattleGfxShutWindows();
    effect_window_shape = WINDOW_CIRCLE;
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EDF5 BattleGfxEffectChocobop
 * WHAT IT DOES: Effect $5E, for Chocobop and L.4 Flare: the animation twice on each target, four frames apart, layer 2
 * and the sprites added to layer 1.
 */
void BattleGfxEffectChocobop(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    effect_trail(4, 1);
}

/*
 * @routine C2:EDFD BattleGfxEffectTrain
 * WHAT IT DOES: Effect $5D, for GrandTrain and Train: layer 3 seen through the window, layer 2 and the sprites added to
 * layers 1 and 3.
 */
void BattleGfxEffectTrain(void)
{
    layers_in_window(SHOW_3, WINDOW_CIRCLE);
    effect_blend(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:EE0C BattleGfxEffectMissile
 * WHAT IT DOES: Effect $5C, for TekMissile, CleanSweep, Launcher and Missile: the whole screen's extra animation three
 * times, one after the other. Layer 1 is seen in the first 72 lines only, layer 2 and the sprites added to it.
 */
void BattleGfxEffectMissile(void)
{
    layers_in_window(SHOW_1, effect_window_shape);
    BattleGfxOpenWindowLines(72);
    BattleGfxCopyLooseSlot();
    effect_wait_in_turn();
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:EE30 BattleGfxEffectAtMembersFacing
 * WHAT IT DOES: Effect $59: animations that start at the members and face the way the formation asks, the members
 * turned to match.
 * HOW: With monsters on both sides all four turn one way: to the left while any enemy who is there and shown stands
 * there, else to the right, the members mirrored too. With monsters in the middle only the animations of the last two
 * members are turned round.
 */
void BattleGfxEffectAtMembersFacing(void)
{
    BattleGfxStartAtTarget();
    if (sides_stand == STAND_PARTY_BETWEEN) {
        bool turned = (enemies_in_battle & enemies_shown & enemies_on_left) == 0;

        for (u8 member = 0; member < MEMBERS; member++) {
            anim_slots_of(member)->facing = turned ? FACING_TURNED : 0;
            member_figures[member].mirrored = turned;
            member_figures[member].upside_down = false;
        }
    } else if (sides_stand == STAND_MONSTERS_BETWEEN) {
        anim_slots_of(2)->facing |= FACING_TURNED;
        anim_slots_of(3)->facing |= FACING_TURNED;
    }
}

/*
 * @routine C2:EE76 BattleGfxEffectDeltaHit
 * WHAT IT DOES: Effect $5B, for Delta Hit and Evil Toot: the whole screen's extra animation three times, layer 1 seen
 * through the window with layer 2 and the sprites added to it.
 */
void BattleGfxEffectDeltaHit(void)
{
    BattleGfxCopyLooseSlot();
    set_effect_records(3);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
}

/*
 * @routine C2:EEDE BattleGfxEffectConfuser
 * WHAT IT DOES: Effect $54, for Confuser, 50 Gs and Revenger: layer 3 seen through the window, layer 1 with small
 * tiles. Layers 1 and 3 are mixed half and half with layer 2 and the sprites.
 */
void BattleGfxEffectConfuser(void)
{
    effect_blend_half(SHOW_1 | SHOW_3, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_3, WINDOW_CIRCLE);
    battle_look.big_tiles_1 = false;
}

/*
 * @routine C2:EEF6 BattleGfxEffectGravBomb
 * WHAT IT DOES: Effect $53, for Grav Bomb: the animation six times on each target, two frames apart, layer 1's held
 * back. Layer 1 is mixed half and half with layer 2 and the sprites.
 */
void BattleGfxEffectGravBomb(void)
{
    effect_blend_half(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layer_1_picture.held = true;
    effect_trail(2, 5);
}

/*
 * @routine C2:EF1F BattleGfxEffectSnare
 * WHAT IT DOES: Effect $50, for Snare: layer 1 behind the figures, seen through a flat window, layer 2 added to it.
 */
void BattleGfxEffectSnare(void)
{
    effect_blend(SHOW_1, SHOW_2);
    rows_behind_figures(2);
    layers_in_window(SHOW_1, WINDOW_FLAT);
}

/*
 * @routine C2:EFE3 BattleGfxEffectAntlion
 * WHAT IT DOES: Effect $49, for Antlion and Lifeshaver: layer 1 behind the figures, layer 2 added to it.
 */
void BattleGfxEffectAntlion(void)
{
    effect_blend(SHOW_1, SHOW_2);
    rows_behind_figures(1);
}

/*
 * @routine C2:EF59 BattleGfxEffectCaveIn
 * WHAT IT DOES: Effect $4D, for Cave In, Snowball and Lode Stone: the animation three times on each target, 16 frames
 * apart.
 */
void BattleGfxEffectCaveIn(void)
{
    effect_trail(16, 2);
}

/*
 * @routine C2:EF67 BattleGfxEffectLandSlide
 * WHAT IT DOES: Effect $4C, for Land Slide: the animation eight times on each target, six frames apart, layer 1 seen
 * through a window with a beam, the sprites added to it.
 */
void BattleGfxEffectLandSlide(void)
{
    BattleGfxEffectRemedy();
    effect_trail(6, 7);
    effect_blend(SHOW_1, SHOW_SPRITES);
}

/*
 * @routine C2:EF7B BattleGfxEffectSpecter
 * WHAT IT DOES: Effect $4B, for Specter: layer 1 shows the picture of the member who acts, with the animation eight
 * times on each target. Layer 1 is mixed half and half with layer 2 and the sprites.
 * HOW: Two rows of the animation's first picture show his pose from the sprites' tiles in his colours, and the second
 * picture shows the same cells. For an enemy the animation's own picture stays.
 */
void BattleGfxEffectSpecter(void)
{
    enum { ROWS = 2, POSE_TILES = 4, PALETTE_COLOURS = 16 };
    u8 actor = BattleGfxWhoActs();

    BattleGfxEffectElfFire();
    effect_blend_half(SHOW_1, SHOW_2 | SHOW_SPRITES);
    if (figure_is_enemy(actor)) {
        return;
    }
    for (unsigned row = 0; row < ROWS; row++) {
        for (unsigned column = 0; column < MAP_COLUMNS; column++) {
            Cell *cell = &layer_1_frame_maps[0].cells[row][column];

            if (cell->tile != TILE_EMPTY) {
                cell->tile += TILES_SPRITES + SPRITE_TILES_POSES + actor * POSE_TILES;
                layer_1_frame_maps[1].cells[row][column].tile = cell->tile;
            }
        }
    }
    for (unsigned i = 0; i < PALETTE_COLOURS; i++) {
        battle_colours[COLOURS_LAYER + i] = battle_colours[COLOURS_MEMBERS + member_colours_of(actor) * PALETTE_COLOURS + i];
    }
}

/*
 * @routine C2:EFD2 BattleGfxEffectElfFire
 * WHAT IT DOES: Effect $4A, for Elf Fire and Fire Wall: the animation eight times on each target, a frame apart, the
 * sprites added to layer 2.
 */
void BattleGfxEffectElfFire(void)
{
    effect_blend(SHOW_2, SHOW_SPRITES);
    effect_trail(1, 7);
}
