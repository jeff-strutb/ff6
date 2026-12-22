/* How the world map's screen goes dark: for a battle, for leaving, and the coarse blocks of a step's harm. */
#include "sound/sound.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

u8 world_mosaic_left;

static void play_battle_sound(void)
{
    enum { SOUND_BATTLE = 0xC1 };

    SoundSendDirect(SOUND_EFFECT, SOUND_BATTLE, SOUND_MIDDLE, 0);
}

static void darken(u8 step)
{
    world_brightness = world_brightness > step ? (u8)(world_brightness - step) : 0;
}

/* What each frame in the air needs of the picture: the sky's mode, the colour mathematics of the world it is, and the
   line at which the ground begins. */
static void set_up_flight_picture(void)
{
    picture.mode = 2;
    picture.math_subtract = game.map == WORLD_SEA_FLOOR;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2;
    WorldGroundFromLine(SCREEN_LINES - world_view.ground.lines);
}

/* A frame at a time until the screen is dark. */
static Flow fade_out(u8 step_down, bool flying)
{
    enum { DARKENS, SEEN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == SEEN && world_brightness == 0) {
        return flow_done();
    }
    if (flying) {
        set_up_flight_picture();
    }
    darken(step_down);
    step->at = SEEN;
    return flow_wait();
}

/*
 * @routine EE:1864 WorldMosaicEase
 * WHAT IT DOES: Lets the coarse blocks shown when a step hurts the party grow fine again, half a dot a frame.
 */
void WorldMosaicEase(void)
{
    if (world_mosaic_left != 0) {
        world_mosaic_left -= 8;
    }
    picture.layer[LAYER_1].mosaic = (u8)(world_mosaic_left / 16 + 1);
}

/*
 * @routine EE:1875 WorldFlightBattleFade
 * WHAT IT DOES: Goes over from flying to a battle: the battle's sound, and 40 frames in which the screen goes dark.
 */
Flow WorldFlightBattleFade(void)
{
    enum { SOUND, DARKENS };
    enum { FRAMES = 40 };
    struct { u8 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == SOUND) {
        play_battle_sound();
        k->left = FRAMES;
        step->at = DARKENS;
        return flow_wait();
    }
    if (k->left == 0) {
        return flow_done();
    }
    k->left--;
    set_up_flight_picture();
    darken(1);
    return flow_wait();
}

/*
 * @routine EE:18CE WorldTrenchBattleMosaic
 * WHAT IT DOES: Goes over from the trench under the sea to a battle: the battle's sound, and the picture's blocks grow
 * coarse, fine and coarse again. The last size, the coarsest, is not waited for.
 */
Flow WorldTrenchBattleMosaic(void)
{
    enum { SOUND, GOES_ON };
    struct { u8 frame; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == SOUND) {
        play_battle_sound();
        step->at = GOES_ON;
    }
    picture.layer[LAYER_1].mosaic = trench_battle_mosaic[k->frame];
    k->frame++;
    return k->frame == TRENCH_MOSAIC_FRAMES ? flow_done() : flow_wait();
}

/*
 * @routine EE:2208 WorldWalkBattleZoom
 * WHAT IT DOES: Goes over from walking on the world map to a battle: the battle's sound, and the view draws near, back
 * and near again while the screen goes dark. The sprites are gone.
 */
Flow WorldWalkBattleZoom(void)
{
    enum { SOUND, DRAWS_NEAR };
    struct { u8 frame; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == SOUND) {
        play_battle_sound();
        picture.main = SHOW_1 | SHOW_2;
        picture.sub = 0;
        step->at = DRAWS_NEAR;
    }
    if (k->frame == WALK_ZOOM_FRAMES) {
        return flow_done();
    }
    world_view.ground.scale = walk_battle_zoom[k->frame].scale;
    picture.brightness = walk_battle_zoom[k->frame].brightness;
    WorldGroundMatrixLevel();
    k->frame++;
    return flow_wait();
}

/*
 * @routine EE:2292 WorldWalkFadeOut
 * WHAT IT DOES: Fades the walking view out, two steps of brightness a frame.
 */
Flow WorldWalkFadeOut(void)
{
    return fade_out(2, false);
}

/*
 * @routine EE:22B6 WorldWalkFadeOutSlow
 * WHAT IT DOES: Fades the walking view out at half the speed.
 */
Flow WorldWalkFadeOutSlow(void)
{
    return fade_out(1, false);
}

/*
 * @routine EE:22D7 WorldFlightFadeOut
 * WHAT IT DOES: Fades the flying view out, two steps of brightness a frame, after a frame as it is.
 */
Flow WorldFlightFadeOut(void)
{
    enum { AS_IT_IS, FADES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == AS_IT_IS) {
        step->at = FADES;
        return flow_wait();
    }
    return fade_out(2, true) == FLOW_WAITS ? FLOW_WAITS : flow_done();
}
