/* What the tilted view stands on beside its matrix: the slopes the horizon leans by, and the sky's empty cells. */
#include "world/world_flight.h"
#include "world/world_ground.h"

/*
 * @routine EE:073D WorldBuildSlopeTable
 * WHAT IT DOES: Makes the slanting lines with which the horizon leans when the airship turns: 31 slopes, for each how
 * far the line has gone down at 32 places across.
 * HOW: Each line is drawn in whole numbers: twice the slope is added to an error that starts at -32, and when it is 32
 * or more the line goes one down and 64 is taken off.
 */
void WorldBuildSlopeTable(void)
{
    for (int slope = 1; slope < WORLD_LEANS; slope++) {
        int error = -WORLD_SLOPE_PLACES;
        u8 down = 0;

        for (int i = 0; i < WORLD_SLOPE_PLACES; i++) {
            error += slope * 2;
            if (error >= WORLD_SLOPE_PLACES) {
                down++;
                error -= 2 * WORLD_SLOPE_PLACES;
            }
            world_slopes[slope - 1][i] = down;
        }
    }
}

/*
 * @routine EE:079E WorldClearSkyLayer
 * WHAT IT DOES: Empties the first two of the sky's tiles.
 */
void WorldClearSkyLayer(void)
{
    tiles_clear(&world_sky_tiles, 0, 2);
}
