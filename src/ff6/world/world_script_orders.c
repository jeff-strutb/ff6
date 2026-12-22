/* The world map's script for a party on foot: leaving for another map, the fades, the small map, pauses. */
#include "ff6.h"

enum { CONTINUED = 0x04 };
enum { MAP_NUMBER = 0x01FF, REMEMBER_PLACE = 0x0200, NO_FADE_IN = 0x0040 };
enum { SMALL_MAP_HIDDEN = 0x01 };

/*
 * @routine EE:7D2F WorldWalkScriptMoveAirship
 * WHAT IT DOES: Commands $C5 to $C7: puts the airship at another place of the world map.
 * HOW: Two bytes, across and down, go to $1F62 and $1F63.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptMoveAirship(void)
{
    u16 place = rd16(world_script_place);

    wr8(world_airship_place, rd8(rd24(world_script_pointer) + place));
    place++;
    wr8(world_airship_place + 1, rd8(rd24(world_script_pointer) + place));
    place++;
    wr16(world_script_place, place);
    WorldWalkScriptNext();
}

/* Takes the map, the place on it and the way of opening it from the script, and tells
   the main loop to leave the world map. */
static void leave_for_map(u16 more_flags)
{
    u16 place = rd16(world_script_place);
    u16 map = rd16(rd24(world_script_pointer) + place);
    u32 script;

    wr16(world_map_number, map);
    if (map & REMEMBER_PLACE) {
        wr16(parent_map, rd16(map_number_with_flags) & MAP_NUMBER);
        wr8(parent_map_place, rd8(world_party_place_x + 1));
        wr8(parent_map_place + 1, rd8(world_party_place_y + 1));
        wr8(parent_map_facing, rd8(world_party_facing));
    }
    place += 2;
    wr16(world_next_map_place, rd16(rd24(world_script_pointer) + place));
    place += 2;
    wr16(world_next_map_flags, rd16(rd24(world_script_pointer) + place) | more_flags);
    place += 1;
    wr16(world_script_place, place);
    dec16(world_leave_asked);

    /* The pointer itself is moved behind the command: the field goes on from it. */
    script = rd24(world_script_pointer) + place;
    wr8(world_script_pointer, (u8)script);
    wr8(world_script_pointer + 1, (u8)(script >> 8));
    wr8(world_script_pointer + 2, (u8)(script >> 16));
}

/*
 * @routine EE:7DF4 WorldWalkScriptLoadMap
 * WHAT IT DOES: Command $D2: leaves the world map for the map named in the script.
 * HOW: Five bytes: the map with its flags (to $F4), the place on it (to $1C) and how to
 * open it (to $F1, read as a word, of which the high byte is already the next command's).
 * With bit 9 of the map's word the present map, place and facing are kept as the ones to
 * come back to. $19 goes from 0 to $FFFF, which ends the main loop, and the script's
 * pointer is moved on by what has been read. The offset in $ED is not cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptLoadMap(void)
{
    leave_for_map(0);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7E4C WorldWalkScriptLoadMapDark
 * WHAT IT DOES: Command $D3: as WorldWalkScriptLoadMap, but the new map stays dark until its
 * script fades it in.
 * HOW: The same with bit 6 set in the way of opening the map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptLoadMapDark(void)
{
    leave_for_map(NO_FADE_IN);
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7F0E WorldWalkScriptFadeIn
 * WHAT IT DOES: Commands $D6 to $D8: has the screen fade in.
 * HOW: The brightness to reach, $22, becomes 15; the frame's work moves toward it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptFadeIn(void)
{
    wr8(world_brightness_wanted, 0x0F);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7F17 WorldWalkScriptFadeOut
 * WHAT IT DOES: Command $D9: has the screen fade out.
 * HOW: The brightness to reach, $22, becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptFadeOut(void)
{
    wr8(world_brightness_wanted, 0);
    WorldWalkScriptNext();
}

/*
 * @routine EE:7F1E WorldWalkScriptHideSmallMap
 * WHAT IT DOES: Commands $DA to $DD: takes the small map in the corner away.
 * HOW: Sets bit 0 of $11F6 and moves the map's sprites and the two marks on it off the
 * screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptHideSmallMap(void)
{
    set8(world_flags, SMALL_MAP_HIDDEN);
    WorldSmallMapHide();
    WorldSmallMapMarksHide();
    WorldWalkScriptNext();
}

/*
 * @routine EE:7F33 WorldWalkScriptShowSmallMap
 * WHAT IT DOES: Commands $DE and $DF: brings the small map in the corner back.
 * HOW: Clears bit 0 of $11F6 and lays the map's sprites out again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptShowSmallMap(void)
{
    clear8(world_flags, SMALL_MAP_HIDDEN);
    (void)WorldSmallMapShow();
    WorldWalkScriptNext();
}

/*
 * @routine EE:7F45 WorldWalkScriptPause
 * WHAT IT DOES: Command $E0: lets the script rest.
 * HOW: The byte after the command is the number of rounds, in $EF. The first round lasts
 * 15 frames, the frame of the command included, the others 4 each. Bit 2 of $E7 keeps
 * the command going until they are over. A count of 0 does not work: the next frame finds
 * no count and takes the script's next byte for it.
 * WAITS: no; the command lasts for the frames counted.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptPause(void)
{
    if (rd8(world_script_count) == 0) {
        u16 place = rd16(world_script_place);
        wr8(world_script_count, rd8(rd24(world_script_pointer) + place));
        wr16(world_script_place, (u16)(place + 1));
        wr8(world_next_map_flags, 15);
        set8(world_party_state, CONTINUED);
    }
    if (dec8(world_next_map_flags) == 0) {
        if (dec8(world_script_count) == 0) {
            clear8(world_party_state, CONTINUED);
        } else {
            wr8(world_next_map_flags, 4);
        }
    }
    WorldWalkScriptFrameDone();
}

/*
 * @routine EE:7F76 WorldWalkScriptChangeRider
 * WHAT IT DOES: Commands $E1 to $FC: has the party drawn by drawing routine 5, which uses
 * the pictures from number $37 on, two for each facing.
 * HOW: Puts the routine's number in $CA, the first of the four places for what is drawn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldWalkScriptChangeRider(void)
{
    wr8(world_picture_routines, 5);
    WorldWalkScriptNext();
}
