/* The world map's script for a vehicle: commands that lead into a scene or change what is flying. */
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/*
 * @routine EE:74B0 WorldRideScriptBeamOther
 * @routine EE:753D WorldRideScriptBeam
 * WHAT IT DOES: Commands F3 and F5: plays the scene of the beam that sweeps over the world, F3 to the left, F5 to the
 * right.
 */
Flow WorldRideScriptBeam(bool to_left)
{
    enum { START, PLAYS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        world_beam_to_left = to_left;
        step->at = PLAYS;
    }
    if (WorldBeamScene() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine EE:74C4 WorldRideScriptLoadSprites
 * WHAT IT DOES: Command F4: brings the second world's pictures of the airship and the party in, with their first
 * sixteen colours. The screen is dark for a frame.
 */
Flow WorldRideScriptLoadSprites(void)
{
    enum { START, LOADED };
    enum { FIRST_TILE = 64, COLOURS = 16 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        picture.off = true;
        WorldSendSpriteGraphics(FIRST_TILE, &(WorldArt){ world_party_sprites_2, WORLD_PARTY_SPRITE_TILES });
        for (unsigned i = 0; i < COLOURS; i++) {
            picture.colours[WORLD_SPRITE_COLOURS + i] = world_color_sets[WORLD_COLOURS_SPRITES_2][i];
        }
        step->at = LOADED;
        return flow_wait();
    }
    return flow_done();
}

/*
 * @routine EE:759B WorldRideScriptShakenFlight
 * WHAT IT DOES: Command FC: plays the scene of the airship shaken about above the ground, with the plain airship.
 */
Flow WorldRideScriptShakenFlight(void)
{
    enum { START, PLAYS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        world_picture_routine = WORLD_PICTURE_AIRSHIP;
        step->at = PLAYS;
    }
    if (WorldSceneShakenFlight() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}

/*
 * @routine EE:755D WorldRideScriptLoneFlyer
 * WHAT IT DOES: Command F7: puts another flying figure in the airship's place.
 */
void WorldRideScriptLoneFlyer(void)
{
    world_picture_routine = WORLD_PICTURE_LONE_FLYER_START;
}

/*
 * @routine EE:758C WorldRideScriptBreakup
 * WHAT IT DOES: Command FB: lets the airship shake and lose pieces.
 */
void WorldRideScriptBreakup(void)
{
    world_picture_routine = WORLD_PICTURE_BREAKUP_START;
}

/*
 * @routine EE:75AF WorldRideScriptOtherVehicle
 * WHAT IT DOES: Command FD: changes the airship for another flying vehicle, with colours of its own.
 */
void WorldRideScriptOtherVehicle(void)
{
    world_picture_routine = WORLD_PICTURE_FLIER_START;
}
