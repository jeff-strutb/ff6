/* Battle animations: what the script does to the screen as a whole. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

/*
 * @routine C1:CB4A BattleGfxAnimAskHdma5
 * WHAT IT DOES: Script command: for an animation that needs its own lines while the battle's opening is shown: from
 * now on the windows and the colours of the lines are those of the battle and not of the opening.
 */
void BattleGfxAnimAskHdma5(void)
{
    line_effects_on = true;
}

/*
 * @routine C1:CB53 BattleGfxAnimForbidMenus
 * WHAT IT DOES: Script command: lets no command menu open from here on.
 */
void BattleGfxAnimForbidMenus(void)
{
    menus_forbidden = true;
}

/*
 * @routine C1:CB57 BattleGfxAnimBlankMaps
 * WHAT IT DOES: Script command: empties the maps of the animation on layer 1.
 */
void BattleGfxAnimBlankMaps(void)
{
    BattleGfxClearLayer1Maps();
}

/*
 * @routine C1:CB5A BattleGfxAnimMoveBattlerOnly
 * WHAT IT DOES: Script command: from here on the leap commands move the battler alone and not the slot's picture with
 * him.
 */
void BattleGfxAnimMoveBattlerOnly(void)
{
    leap_moves_battler_only = true;
}

/*
 * @routine C1:CB67 BattleGfxAnimDarken
 * WHAT IT DOES: Script command: makes the screen one step darker.
 */
void BattleGfxAnimDarken(void)
{
    if (battle_brightness != 0) {
        battle_brightness--;
    }
}

/*
 * @routine C1:CBE2 BattleGfxAnimSmallTiles
 * WHAT IT DOES: Script command: has the slot's pictures begin at the first tile, and layer 1 drawn with small tiles.
 */
void BattleGfxAnimSmallTiles(void)
{
    anim_slot->first_tile = 0;
    battle_look.big_tiles_1 = false;
}

/*
 * @routine C1:CC95 BattleGfxAnimSpinPlane
 * WHAT IT DOES: Script command: a frame of the turned picture spinning, two steps a frame, while it grows.
 * HOW: The smaller the scale, the larger the picture.
 */
void BattleGfxAnimSpinPlane(void)
{
    enum { QUARTER = 0x40, FRAME_TURN = 2, FRAME_SCALE = 2 };
    u8 angle = (u8)-(battle_frames * FRAME_TURN);
    s16 along = BattleGfxSineTimes(angle, plane_spin_scale);
    s16 aside = BattleGfxSineTimes((u8)(angle + QUARTER), plane_spin_scale);

    battle_plane.a = along;
    battle_plane.b = aside;
    battle_plane.c = -aside;
    battle_plane.d = along;
    if (plane_spin_scale > FRAME_SCALE) {
        plane_spin_scale -= FRAME_SCALE;
    }
}

/*
 * @routine C1:CD14 BattleGfxAnimSetRoundWindow
 * WHAT IT DOES: Script command: sets the round window's shape.
 */
void BattleGfxAnimSetRoundWindow(void)
{
    effect_window_shape = (WindowShape)anim_script[1];
    anim_script++;
}

/* How the layers are cut, in the scripts' parameters: a half for each of two layers. */
enum { LOWER_LAYER = 0x0F, UPPER_LAYER = 0xF0, LOWER_IN_EFFECT = 0x0C, UPPER_IN_EFFECT = 0xC0 };

/* Has two layers seen inside the effect's window or inside the menu's. */
static void window_layers(u8 lower, u8 upper, u8 parameter)
{
    windowed_layers &= (u8)~(lower | upper);
    if ((parameter & LOWER_LAYER) == LOWER_IN_EFFECT) {
        windowed_layers |= lower;
    }
    if ((parameter & UPPER_LAYER) == UPPER_IN_EFFECT) {
        windowed_layers |= upper;
    }
}

/*
 * @routine C1:CD1C BattleGfxAnimWindowLayers3And4
 * WHAT IT DOES: Script command: says which window cuts layers 3 and 4.
 */
void BattleGfxAnimWindowLayers3And4(void)
{
    window_layers(SHOW_3, SHOW_4, anim_script[1]);
    anim_script++;
}

/*
 * @routine C1:CFBD BattleGfxAnimWindowLayers1And2
 * WHAT IT DOES: Script command: says which window cuts layers 1 and 2.
 */
void BattleGfxAnimWindowLayers1And2(void)
{
    window_layers(SHOW_1, SHOW_2, anim_script[1]);
    anim_script++;
}

/*
 * @routine C1:CFA7 BattleGfxAnimSetColourMath
 * WHAT IT DOES: Script command: says whether layer 1 is a part of the background, with its tiles, and shakes as it
 * does.
 * HOW: The parameter's lower half says so. A cell in the native maps names its tile among all, so that nothing else
 * is to be done for the tiles.
 */
void BattleGfxAnimSetColourMath(void)
{
    layer_1_shakes_along = (anim_script[1] & 0x0F) != 0;
    anim_script++;
}

/*
 * @routine C1:CFB6 BattleGfxAnimSetLayerMap
 * WHAT IT DOES: Script command: has layer 1 show the background's map, or its own again.
 */
void BattleGfxAnimSetLayerMap(void)
{
    enum { GROUND_MAP = 0x61 };

    layer_1_shows_ground = anim_script[1] == GROUND_MAP;
    anim_script++;
}

/*
 * @routine C1:D061 BattleGfxAnimSetPlaneEdges
 * WHAT IT DOES: Script command: says whether the turned picture is mirrored.
 */
void BattleGfxAnimSetPlaneEdges(void)
{
    plane_mirrored = (anim_script[1] & 1) != 0;
    anim_script++;
}

/*
 * @routine C1:D06A BattleGfxAnimScalePlane
 * WHAT IT DOES: Script command: changes the turned picture's size and moves its middle.
 * HOW: Four signed parameters: width and height, and the middle across and down.
 */
void BattleGfxAnimScalePlane(void)
{
    battle_plane.a += (s8)anim_script[1];
    battle_plane.d += (s8)anim_script[2];
    battle_plane.centre_x += (s8)anim_script[3];
    battle_plane.centre_y += (s8)anim_script[4];
    anim_script += 4;
}

/*
 * @routine C1:D0D0 BattleGfxAnimSetMode
 * WHAT IT DOES: Script command: has the battle's picture show the turned picture, or the ordinary layers again.
 */
void BattleGfxAnimSetMode(void)
{
    enum { TURNED = 7 };

    battle_look.mode_7 = anim_script[1] == TURNED;
    anim_script++;
}

/*
 * @routine C1:D123 BattleGfxAnimSetLayersShown
 * WHAT IT DOES: Script command: says which layers the battle's picture shows.
 */
void BattleGfxAnimSetLayersShown(void)
{
    battle_main_layers = anim_script[1];
    anim_script++;
}

/*
 * @routine C1:D24A BattleGfxAnimLayer3InFront
 * WHAT IT DOES: Script command: puts layer 3 in front of everything.
 */
void BattleGfxAnimLayer3InFront(void)
{
    battle_look.layer_3_front = true;
}

/*
 * @routine C1:D451 BattleGfxAnimHideCursors
 * WHAT IT DOES: Script command: takes the arrow over the member at the menu off the screen, or allows it again.
 */
void BattleGfxAnimHideCursors(void)
{
    member_arrow_hidden = anim_script[1] != 0;
    anim_script++;
}

/*
 * @routine C1:D488 BattleGfxAnimStopFigureTransfers
 * WHAT IT DOES: Script command: keeps the party's poses from being put among the tiles, whose place the animation
 * uses, or lets them come again.
 */
void BattleGfxAnimStopFigureTransfers(void)
{
    party_tiles_held = anim_script[1] != 0;
    anim_script++;
}

/*
 * @routine C1:D490 BattleGfxAnimHideParty
 * WHAT IT DOES: Script command: hides the party's figures, or shows them again.
 */
void BattleGfxAnimHideParty(void)
{
    party_figures_off = anim_script[1] != 0;
    anim_script++;
}

/*
 * @routine C1:DAE1 BattleGfxAnimPlaySound
 * WHAT IT DOES: Script command: plays a sound at the place the animation is aimed at.
 * HOW: The parameter is the sound, 0 for the attack's own.
 */
void BattleGfxAnimPlaySound(void)
{
    u8 sound = anim_script[0] != 0 ? anim_script[0] : animation_own_sound;

    BattleGfxAskSound(sound, seen_place(anim_slot->end_x));
}
