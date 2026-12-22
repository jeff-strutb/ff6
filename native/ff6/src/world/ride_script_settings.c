/* The world map's script for a vehicle: commands that set a value or a switch of the flight. */
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/*
 * @routine EE:71FB WorldRideScriptHold
 * WHAT IT DOES: Command C0: says which parts of the flight are switched off from now on.
 */
void WorldRideScriptHold(void)
{
    world_flight.off = WorldScriptTakeByte();
}

/*
 * @routine EE:7209 WorldRideScriptSetHeading
 * WHAT IT DOES: Command C1: sets the heading, in degrees.
 */
void WorldRideScriptSetHeading(void)
{
    world_heading_set(WorldScriptTakeWord());
}

/*
 * @routine EE:721C WorldRideScriptSetGroundHeading
 * WHAT IT DOES: Command C2: sets the ground's own heading, in degrees, which counts while the flight has
 * FLIGHT_GROUND_HEADING.
 */
void WorldRideScriptSetGroundHeading(void)
{
    world_ground_heading = WorldScriptTakeWord();
}

/*
 * @routine EE:722F WorldRideScriptSetTilt
 * WHAT IT DOES: Command C3: sets how far the view leans to the side. Each frame works it out anew from the turning
 * speed unless FLIGHT_OFF_LEANING is set.
 */
void WorldRideScriptSetTilt(void)
{
    world_view.lean = (s16)WorldScriptTakeWord();
}

/*
 * @routine EE:7242 WorldRideScriptSetHorizon
 * WHAT IT DOES: Command C4: sets the height of the horizon, as lines of ground. Each frame works it out anew from the
 * climb unless FLIGHT_OFF_PITCHING is set.
 */
void WorldRideScriptSetHorizon(void)
{
    world_view.ground_lines_level = WorldScriptTakeWord();
}

/*
 * @routine EE:7255 WorldRideScriptSetAltitude
 * WHAT IT DOES: Command C5: sets the height above the ground.
 */
void WorldRideScriptSetAltitude(void)
{
    world_flight.height = WorldScriptTakeWord();
}

/*
 * @routine EE:7268 WorldRideScriptSetSpeed
 * WHAT IT DOES: Command C6: sets the flying speed.
 */
void WorldRideScriptSetSpeed(void)
{
    world_flight.speed = WorldScriptTakeWord();
}

/*
 * @routine EE:744E WorldRideScriptSetPair
 * WHAT IT DOES: Command DE: sets where on the screen the view's middle lies, across and down.
 */
void WorldRideScriptSetPair(void)
{
    world_centre_screen_x = WorldScriptTakeByte();
    world_view.centre_y = WorldScriptTakeByte();
}

/*
 * @routine EE:732F WorldRideScriptShowVehicle
 * WHAT IT DOES: Command D0: shows the vehicle and its shadow.
 */
void WorldRideScriptShowVehicle(void)
{
    world_party_state.hidden = false;
}

/*
 * @routine EE:733A WorldRideScriptHideVehicle
 * WHAT IT DOES: Command D1: hides the vehicle and its shadow.
 */
void WorldRideScriptHideVehicle(void)
{
    world_party_state.hidden = true;
}

/*
 * @routine EE:7412 WorldRideScriptArrowsShow
 * WHAT IT DOES: Command DA: shows the blinking arrow with which the player picks left or right on the pad.
 */
void WorldRideScriptArrowsShow(void)
{
    world_requests.arrow_shown = true;
    world_requests.arrow_follows_pad = true;
    world_picture_arrows_restart();
}

/*
 * @routine EE:7423 WorldRideScriptArrowsFix
 * WHAT IT DOES: Command DB: ends the choice between left and right; the arrow stays.
 */
void WorldRideScriptArrowsFix(void)
{
    world_requests.arrow_follows_pad = false;
}

/*
 * @routine EE:742E WorldRideScriptArrowsHide
 * WHAT IT DOES: Command DC: takes the arrow of the choice away.
 */
void WorldRideScriptArrowsHide(void)
{
    world_requests.arrow_shown = false;
}
