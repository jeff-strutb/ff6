/* The doors to the world map for the other parts of the game. */
#include "world/world_flight.h"
#include "world/world_ground.h"

/*
 * @routine EE:0000 WorldDoorRun
 * WHAT IT DOES: Runs the world map until the party goes into a place or an event takes over.
 */
Flow WorldDoorRun(void)
{
    return WorldEnter();
}

/*
 * @routine EE:0003 WorldDoorGroundStraight
 * @routine EE:1978 WorldFarGroundScale
 * WHAT IT DOES: Works out the matrix of every line of a tilted ground that is not turned.
 */
void WorldDoorGroundStraight(const WorldGroundView *view, WorldGroundLine *lines)
{
    ground_level(view, lines);
}

/*
 * @routine EE:0012 WorldDoorTunnelRide
 * WHAT IT DOES: The ride through the trench under the sea, which an event command asks for.
 */
Flow WorldDoorTunnelRide(void)
{
    return WorldTunnelRideSetUp();
}

/*
 * @routine EE:0015 WorldDoorFarFlight
 * WHAT IT DOES: The flight seen from afar, which an event command asks for.
 */
Flow WorldDoorFarFlight(void)
{
    return WorldSceneSecondSetUp();
}
