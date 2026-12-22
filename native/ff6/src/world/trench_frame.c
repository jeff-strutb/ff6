/* Riding the current of the trench under the sea: laying out the way ahead, turn by turn. */
#include "world/world_rides.h"

/*
 * @routine EE:2326 WorldTrenchStep
 * WHAT IT DOES: One turn of the ride through the trench: brings in the next step of the course when half of what is
 * laid out has gone by, does what the step orders, and works out the tunnel.
 * HOW: The rows ahead stand in rings of two halves. When the party enters one of them, the next step goes into the
 * other.
 */
void WorldTrenchStep(void)
{
    if (trench.row % TRENCH_HALF == 0) {
        WorldTrenchLoadStep(TRENCH_HALF - trench.row);
    }
    WorldTrenchDoOrder();
    WorldTrenchDrawTunnel();
}
