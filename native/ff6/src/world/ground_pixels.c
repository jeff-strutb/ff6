/* The tiles the world's ground is drawn with. */
#include "system/state.h"
#include "world/world_ground.h"

const u8 (*world_squares)[4];
STATE_LINK(world_squares);

/*
 * @routine EE:3F4F WorldGroundTilesSend
 * WHAT IT DOES: Loads the 256 tiles of a world's ground, and has its squares made of them.
 */
void WorldGroundTilesSend(const WorldGroundSet *set)
{
    tiles_write(&world_ground_tiles, 0, set->tiles, COUNT(set->tiles));
    world_squares = set->squares;
}
