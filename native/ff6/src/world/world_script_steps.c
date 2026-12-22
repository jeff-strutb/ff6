/* The world map's script for a party on foot: walking the party, straight and aslant, and its speed. */
#include "world/world_ground.h"
#include "world/world_rides.h"

/* Sets the party off to a square so many squares away, which it faces as given. A square that does not hide the lower
   half of who stands in it lets the party come out in full at once, before it is there. */
static void walk_to(int across, int down, WorldFacing facing)
{
    world_party_speed_x = (s16)(across * world_walk_speed);
    world_party_speed_y = (s16)(down * world_walk_speed);
    world_party_facing = (u8)facing;
    if (!(WorldTileNearParty(across, down) & GROUND_HIDES)) {
        world_party_state.half_hidden = false;
    }
}

/*
 * @routine EE:7932 WorldWalkScriptWalk
 * WHAT IT DOES: Commands 80 to 9F: walks the party one to eight squares up, right, down or left.
 * HOW: The command's two low bits are the way, the next three the number of squares less one. The command goes on
 * until the walk to the last square has begun; whoever runs the script moves the party.
 */
void WorldWalkScriptWalk(u8 command)
{
    static const s8 across[4] = { [WORLD_RIGHT] = 1, [WORLD_LEFT] = -1 };
    static const s8 down[4] = { [WORLD_UP] = -1, [WORLD_DOWN] = 1 };
    WorldFacing way = command & 3;

    if (!world_party_state.command_goes_on) {
        world_script_count = (u8)((command >> 2 & 7) + 1);
        world_party_state.command_goes_on = true;
    }
    walk_to(across[way], down[way], way);
    world_script_count--;
    if (world_script_count == 0) {
        world_party_state.command_goes_on = false;
    }
}

/*
 * @routine EE:79D5 WorldWalkScriptStepUpRight
 * @routine EE:7A04 WorldWalkScriptStepDownRight
 * @routine EE:7A2E WorldWalkScriptStepDownLeft
 * @routine EE:7A5D WorldWalkScriptStepUpLeft
 * @routine EE:7A8C WorldWalkScriptStepUpUpRight
 * @routine EE:7ABC WorldWalkScriptStepUpRightRight
 * @routine EE:7AEE WorldWalkScriptStepDownRightRight
 * @routine EE:7B19 WorldWalkScriptStepDownDownRight
 * @routine EE:7B44 WorldWalkScriptStepDownDownLeft
 * @routine EE:7B76 WorldWalkScriptStepDownLeftLeft
 * @routine EE:7BA6 WorldWalkScriptStepUpLeftLeft
 * @routine EE:7BD6 WorldWalkScriptStepUpUpLeft
 * WHAT IT DOES: Commands A0 to AB: one step aslant, to a square one or two away each way. Where the party goes two
 * squares it goes twice as fast. It faces along the longer way, and up or down when both are the same.
 */
void WorldWalkScriptStepAslant(unsigned which)
{
    static const struct { s8 across, down; WorldFacing facing; } steps[] = {
        { 1, -1, WORLD_UP }, { 1, 1, WORLD_DOWN }, { -1, 1, WORLD_DOWN }, { -1, -1, WORLD_UP },
        { 1, -2, WORLD_UP }, { 2, -1, WORLD_RIGHT }, { 2, 1, WORLD_RIGHT }, { 1, 2, WORLD_DOWN },
        { -1, 2, WORLD_DOWN }, { -2, 1, WORLD_LEFT }, { -2, -1, WORLD_LEFT }, { -1, -2, WORLD_UP }
    };

    walk_to(steps[which].across, steps[which].down, steps[which].facing);
}

/*
 * @routine EE:7D02 WorldWalkScriptSpeedSlowest
 * @routine EE:7D0B WorldWalkScriptSpeedSlow
 * @routine EE:7D14 WorldWalkScriptSpeedMiddle
 * @routine EE:7D1D WorldWalkScriptSpeedFast
 * @routine EE:7D26 WorldWalkScriptSpeedFastest
 * WHAT IT DOES: Commands C0 to C4: how fast the party walks, from a 64th of a square a frame to a quarter.
 */
void WorldWalkScriptSpeed(unsigned which)
{
    world_walk_speed = (u8)(4u << which);
}
