/* The world map's script for a vehicle: commands that set a value, a switch, the fade or the small map. */
#include "ff6.h"

enum {
    ARROWS_SHOWN = 0x02,
    ARROWS_FOLLOW_PAD = 0x04,
    VEHICLE_HIDDEN = 0x20,
    SMALL_MAP_HIDDEN = 0x01
};

/* Takes one byte of the script to `to`. */
static void script_take_byte(u32 to)
{
    u16 at = rd16(world_script_place);

    wr8(to, rd8(rd24(world_script_pointer) + at));
    wr16(world_script_place, (u16)(at + 1));
}

/* Takes two bytes of the script, one after the other. */
static void script_take_two(u32 first, u32 second)
{
    u16 at = rd16(world_script_place);

    wr8(first, rd8(rd24(world_script_pointer) + at));
    at++;
    wr8(second, rd8(rd24(world_script_pointer) + at));
    at++;
    wr16(world_script_place, at);
}

/*
 * @routine EE:71FB WorldRideScriptHold
 * WHAT IT DOES: Command C0: says which parts of the view the frame's work leaves alone.
 * HOW: The byte goes to $1E. Its bits, as the frame's work reads them: 0 the pad, 1 the heading, 2 the
 * horizon's shift, 3 the tilt to the side, 4 the horizon's height, 6 the altitude; bit 5 turns the
 * ground by the heading at $75.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptHold(void)
{
    script_take_byte(world_flight_off);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7209 WorldRideScriptSetHeading
 * WHAT IT DOES: Command C1: sets the heading.
 * HOW: Two bytes, a number of degrees, go to $73.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetHeading(void)
{
    script_take_two(world_heading, world_heading + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:721C WorldRideScriptSetGroundHeading
 * WHAT IT DOES: Command C2: sets the ground's own heading.
 * HOW: Two bytes, a number of degrees, go to $75, which counts while bit 5 of $1E is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetGroundHeading(void)
{
    script_take_two(world_ground_heading, world_ground_heading + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:722F WorldRideScriptSetTilt
 * WHAT IT DOES: Command C3: sets how far the view tilts to the side.
 * HOW: Two bytes go to $83, which each frame works out anew from the turning speed unless bit 3 of $1E
 * is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetTilt(void)
{
    script_take_two(world_lean, world_lean + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7242 WorldRideScriptSetHorizon
 * WHAT IT DOES: Command C4: sets the height of the horizon.
 * HOW: Two bytes go to $85, whose low byte each frame works out anew from the climb unless bit 4 of
 * $1E is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetHorizon(void)
{
    script_take_two(world_ground_lines_level, world_ground_lines_level + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7255 WorldRideScriptSetAltitude
 * WHAT IT DOES: Command C5: sets the altitude.
 * HOW: Two bytes go to $2F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetAltitude(void)
{
    script_take_two(world_height, world_height + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7268 WorldRideScriptSetSpeed
 * WHAT IT DOES: Command C6: sets the flying speed.
 * HOW: Two bytes go to $26.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetSpeed(void)
{
    script_take_two(world_speed, world_speed + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:727B WorldRideScriptMoveAirship
 * WHAT IT DOES: Command C7: puts the airship at another place of the world map.
 * HOW: Two bytes, across and down, go to $1F62 and $1F63.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptMoveAirship(void)
{
    script_take_two(world_airship_place, world_airship_place + 1);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:732F WorldRideScriptShowVehicle
 * WHAT IT DOES: Command D0: shows the vehicle.
 * HOW: Clears bit 5 of $E7; while it is set the vehicle and its shadow are drawn below the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptShowVehicle(void)
{
    clear8(world_party_state, VEHICLE_HIDDEN);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:733A WorldRideScriptHideVehicle
 * WHAT IT DOES: Command D1: hides the vehicle.
 * HOW: Sets bit 5 of $E7, by which the vehicle and its shadow are drawn below the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptHideVehicle(void)
{
    set8(world_party_state, VEHICLE_HIDDEN);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7402 WorldRideScriptFadeIn
 * WHAT IT DOES: Commands D4 to D8: lets the picture come up from the dark.
 * HOW: The brightness wanted becomes 15; the frame's work goes there step by step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptFadeIn(void)
{
    wr8(world_brightness_wanted, 0x0F);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:740B WorldRideScriptFadeOut
 * WHAT IT DOES: Command D9: lets the picture go dark.
 * HOW: The brightness wanted becomes 0; the frame's work goes there step by step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptFadeOut(void)
{
    wr8(world_brightness_wanted, 0);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7412 WorldRideScriptArrowsShow
 * WHAT IT DOES: Command DA: shows the blinking arrow with which the player picks left or right.
 * HOW: Sets bit 1 of $E8, the arrow, and bit 2, the pad's left and right change it; the choice is bit
 * 7 of $1EB6. The arrow's picture counter at $B660 starts at 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptArrowsShow(void)
{
    set8(world_request_flags, ARROWS_SHOWN | ARROWS_FOLLOW_PAD);
    wr8(world_picture_records, 0);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7423 WorldRideScriptArrowsFix
 * WHAT IT DOES: Command DB: ends the choice between left and right; the arrow stays.
 * HOW: Clears bit 2 of $E8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptArrowsFix(void)
{
    clear8(world_request_flags, ARROWS_FOLLOW_PAD);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:742E WorldRideScriptArrowsHide
 * WHAT IT DOES: Command DC: takes the arrow of the choice away.
 * HOW: Clears bit 1 of $E8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptArrowsHide(void)
{
    clear8(world_request_flags, ARROWS_SHOWN);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7439 WorldRideScriptHideSmallMap
 * WHAT IT DOES: Command DD: puts the small map away.
 * HOW: Sets bit 0 of $11F6 and moves the map's sprites and its two marks off the screen. The script
 * rests until the next frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptHideSmallMap(void)
{
    set8(world_flags, SMALL_MAP_HIDDEN);
    WorldSmallMapHide();
    WorldSmallMapMarksHide();
    WorldRideScriptRest();
}

/*
 * @routine EE:744E WorldRideScriptSetPair
 * WHAT IT DOES: Command DE: sets the two bytes at $7B and $7D.
 * HOW: Two bytes of the script, one for each. What reads them does not show here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptSetPair(void)
{
    script_take_two(world_centre_screen_x, world_centre_screen_y);
    WorldRideScriptNextCommand();
}

/*
 * @routine EE:7461 WorldRideScriptShowSmallMap
 * WHAT IT DOES: Command DF: brings the small map back.
 * HOW: Clears bit 0 of $11F6 and sets the map's sixteen sprites up again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptShowSmallMap(void)
{
    clear8(world_flags, SMALL_MAP_HIDDEN);
    (void)WorldSmallMapShow();
    WorldRideScriptNextCommand();
}
