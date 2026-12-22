/* The world map's script for a party on foot: reading commands, how the party stands, the end. The state the scripts
   and rides share is here too. */
#include "data/field_events_tables.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

u32 world_place_x, world_place_y;
u8 world_brightness_wanted;
Buttons world_pad_before;
u16 world_ground_heading;
s16 world_party_speed_x, world_party_speed_y;
u8 world_walk_speed;
u8 world_party_facing;
bool world_walk_drawn, world_beam_to_left, world_found_on_tile;
u32 world_script;
u8 world_script_count;
MapPlace world_next_map_place;
u8 world_next_map_how;

/* The command being done, kept for one that takes more frames. */
static u8 walk_command;

/*
 * This part's share of WorldClearRegisters (world_start.c)
 * WHAT IT DOES: This part's own variables as at the start of a visit to the world map: no script, no movement, the ride
 * through the trench at its beginning.
 */
void WorldRidesVariablesClear(void)
{
    world_place_x = 0;
    world_place_y = 0;
    world_brightness_wanted = 0;
    world_pad_before = 0;
    world_ground_heading = 0;
    world_party_speed_x = 0;
    world_party_speed_y = 0;
    world_walk_speed = 0;
    world_party_facing = WORLD_UP;
    world_walk_drawn = false;
    world_beam_to_left = false;
    world_found_on_tile = false;
    world_script = NO_SCRIPT;
    world_script_count = 0;
    world_next_map_place = (MapPlace){ 0, 0 };
    world_next_map_how = 0;
    trench = (TrenchRide){ 0 };
}

u8 WorldScriptTakeByte(void)
{
    return event_script[world_script++];
}

u16 WorldScriptTakeWord(void)
{
    u16 word = script_word(&event_script[world_script]);

    world_script += 2;
    return word;
}

/* The commands. Those up to POSE_LAST are poses, those up to WALK_LAST a walk, the twelve from STEP_FIRST on steps
   aslant. */
enum {
    POSE_LAST = 0x7F, WALK_LAST = 0x9F, STEP_FIRST = 0xA0, STEP_LAST = 0xAB, JUMP_IF_ANY_LAST = 0xB7,
    JUMP_IF_ALL_LAST = 0xBF, SPEED_FIRST = 0xC0, SPEED_LAST = 0xC4, MOVE_AIRSHIP_LAST = 0xC7, SET_FLAG = 0xC8,
    CLEAR_FLAG = 0xC9, TURN_UP_LAST = 0xCC, TURN_RIGHT = 0xCD, TURN_DOWN = 0xCE, TURN_LEFT = 0xCF, SHOW_PARTY = 0xD0,
    HIDE_PARTY = 0xD1, LOAD_MAP = 0xD2, LOAD_MAP_DARK = 0xD3, JUMP_UNLESS_BUTTON = 0xD4, JUMP_UNLESS_FACING = 0xD5,
    FADE_IN_LAST = 0xD8, FADE_OUT = 0xD9, HIDE_SMALL_MAP_LAST = 0xDD, SHOW_SMALL_MAP_LAST = 0xDF, PAUSE = 0xE0,
    CHANGE_RIDER_LAST = 0xFC, CASTLE_DIVE = 0xFD, CASTLE_RISE = 0xFE
};

/*
 * @routine EE:7922 WorldWalkScriptPose
 * WHAT IT DOES: Commands 00 to 7F: shows the party's leader in the pose of that number.
 */
static void WorldWalkScriptPose(u8 pose)
{
    world_leader_pose = pose;
    WorldFigureShow();
}

/*
 * @routine EE:7D9E WorldWalkScriptTurnUp
 * @routine EE:7DAE WorldWalkScriptTurnRight
 * @routine EE:7DBE WorldWalkScriptTurnDown
 * @routine EE:7DCE WorldWalkScriptTurnLeft
 * WHAT IT DOES: Commands CA to CF: turns the party and shows it standing that way.
 */
static void WorldWalkScriptTurn(WorldFacing facing)
{
    world_party_facing = (u8)facing;
    WorldFigurePose();
}

/*
 * @routine EE:817E WorldWalkScriptEnd
 * WHAT IT DOES: Command FF: ends the script and gives the party back to the player.
 */
static void WorldWalkScriptEnd(void)
{
    world_party_state.script_runs = false;
    world_party_state.step_taken = false;
}

/*
 * @routine EE:7916 WorldWalkScriptDispatch
 * @routine EE:7DDE WorldWalkScriptShowParty
 * @routine EE:7DE9 WorldWalkScriptHideParty
 * WHAT IT DOES: Does a command. True when it takes the rest of the frame, false when the next one follows at once.
 * HOW: Commands D0 and D1 show and hide the party, which is seen when its picture is next set.
 */
static bool WorldWalkScriptDispatch(u8 command)
{
    if (command <= POSE_LAST) {
        WorldWalkScriptPose(command);
        return false;
    }
    if (command <= WALK_LAST) {
        WorldWalkScriptWalk(command);
        return true;
    }
    if (command <= STEP_LAST) {
        WorldWalkScriptStepAslant(command - STEP_FIRST);
        return true;
    }
    if (command <= JUMP_IF_ANY_LAST) {
        WorldScriptJumpIfAny(command);
        return false;
    }
    if (command <= JUMP_IF_ALL_LAST) {
        WorldScriptJumpIfAll(command);
        return false;
    }
    if (command <= SPEED_LAST) {
        WorldWalkScriptSpeed(command - SPEED_FIRST);
        return false;
    }
    if (command <= MOVE_AIRSHIP_LAST) {
        WorldScriptMoveAirship();
        return false;
    }
    if (command == SET_FLAG) {
        WorldScriptSetFlag();
        return false;
    }
    if (command == CLEAR_FLAG) {
        WorldScriptClearFlag();
        return false;
    }
    if (command <= TURN_UP_LAST) {
        WorldWalkScriptTurn(WORLD_UP);
        return false;
    }
    switch (command) {
    case TURN_RIGHT:
        WorldWalkScriptTurn(WORLD_RIGHT);
        return false;
    case TURN_DOWN:
        WorldWalkScriptTurn(WORLD_DOWN);
        return false;
    case TURN_LEFT:
        WorldWalkScriptTurn(WORLD_LEFT);
        return false;
    case SHOW_PARTY:
        world_party_state.hidden = false;
        return false;
    case HIDE_PARTY:
        world_party_state.hidden = true;
        return false;
    case LOAD_MAP:
    case LOAD_MAP_DARK:
        WorldWalkScriptLoadMap(command == LOAD_MAP_DARK);
        return true;
    case JUMP_UNLESS_BUTTON:
        WorldWalkScriptJumpUnlessButton();
        return false;
    case JUMP_UNLESS_FACING:
        WorldWalkScriptJumpUnlessFacing();
        return false;
    case FADE_OUT:
        WorldScriptFadeOut();
        return false;
    case PAUSE:
        WorldScriptPause();
        return true;
    case CASTLE_DIVE:
        WorldWalkScriptCastleDive();
        return true;
    case CASTLE_RISE:
        WorldWalkScriptCastleRise();
        return true;
    }
    if (command <= FADE_IN_LAST) {
        WorldScriptFadeIn();
        return false;
    }
    if (command <= HIDE_SMALL_MAP_LAST) {
        WorldScriptHideSmallMap();
        return false;
    }
    if (command <= SHOW_SMALL_MAP_LAST) {
        WorldScriptShowSmallMap();
        return false;
    }
    if (command <= CHANGE_RIDER_LAST) {
        WorldWalkScriptChangeRider();
        return false;
    }
    WorldWalkScriptEnd();
    return true;
}

/*
 * @routine EE:78FB WorldWalkScriptFrame
 * @routine EE:790D WorldWalkScriptNext
 * @routine EE:7920 WorldWalkScriptFrameDone
 * WHAT IT DOES: Runs the world map's script for one frame.
 * HOW: The party stops first. A command that takes more frames is done again; otherwise the next one is read.
 * Commands are done until one of them takes the rest of the frame.
 */
void WorldWalkScriptFrame(void)
{
    world_party_speed_x = 0;
    world_party_speed_y = 0;
    if (!world_party_state.command_goes_on) {
        walk_command = WorldScriptTakeByte();
    }
    while (!WorldWalkScriptDispatch(walk_command)) {
        walk_command = WorldScriptTakeByte();
    }
}
