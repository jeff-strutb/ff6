/* The sky's empty cells. */
#include "world/world_ground.h"

/*
 * @routine EE:079E WorldClearSkyLayer
 * WHAT IT DOES: Empties the first two of the sky's tiles.
 */
void WorldClearSkyLayer(void)
{
    tiles_clear(&world_sky_tiles, 0, 2);
}
