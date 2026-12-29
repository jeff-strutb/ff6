/* The world map's script for a vehicle: reading commands, pressing the vehicle's buttons, and the end. The commands
   that scripts on foot have too are in world_script_branch.c and world_script_orders.c. */
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/* The command being done, kept for one that takes more frames. */
static u8 ride_command;

/* The commands. Those up to MOVE_LAST press buttons. */
enum {
    MOVE_LAST = 0x7F, JUMP_IF_ANY_LAST = 0xB7, JUMP_IF_ALL_LAST = 0xBF, HOLD = 0xC0, SET_HEADING = 0xC1,
    SET_GROUND_HEADING = 0xC2, SET_TILT = 0xC3, SET_HORIZON = 0xC4, SET_ALTITUDE = 0xC5, SET_SPEED = 0xC6,
    MOVE_AIRSHIP = 0xC7, FLAG_SET = 0xC8, FLAG_CLEAR = 0xC9, BATTLE_LAST = 0xCF, SHOW_VEHICLE = 0xD0,
    HIDE_VEHICLE = 0xD1, LOAD_MAP = 0xD2, LOAD_MAP_DARK = 0xD3, FADE_IN_LAST = 0xD8, FADE_OUT = 0xD9,
    ARROWS_SHOW = 0xDA, ARROWS_FIX = 0xDB, ARROWS_HIDE = 0xDC, HIDE_SMALL_MAP = 0xDD, SET_PAIR = 0xDE,
    SHOW_SMALL_MAP = 0xDF, WAIT = 0xE0, FAR_LIGHT = 0xE1, FAR_FLIGHT_LAST = 0xF1, JUDGMENT = 0xF2, BEAM_OTHER = 0xF3,
    LOAD_SPRITES = 0xF4, BEAM = 0xF5,
    SPLIT_PALETTE = 0xF6, LONE_FLYER = 0xF7, TWO_BLASTS = 0xF8, RAY_AND_BLASTS = 0xF9, FLIGHT_CROSSES = 0xFA,
    BREAKUP = 0xFB, SHAKEN_FLIGHT = 0xFC, OTHER_VEHICLE = 0xFD, SWINGING_BEAMS = 0xFE, END = 0xFF
};

/*
 * @routine EE:70A8 WorldRideScriptMoveVehicle
 * WHAT IT DOES: Commands 00 to 7F: presses the vehicle's buttons for some frames.
 * HOW: The byte after the command is the number of further frames. The command's bits: L and R together, so that a turn
 * is sharp; B, slower; A, faster; then right, left, down and up.
 */
Buttons WorldRideScriptMoveVehicle(u8 command)
{
    enum { SHARP = 0x01, SLOWER = 0x02, FASTER = 0x04, WAYS_SHIFT = 3, WAYS = 0x0F };
    Buttons pressed = (Buttons)((command >> WAYS_SHIFT & WAYS) * BUTTON_RIGHT);

    if (!world_party_state.command_goes_on) {
        world_script_count = WorldScriptTakeByte();
        world_party_state.command_goes_on = true;
    }
    if (command & SHARP) {
        pressed |= BUTTON_L | BUTTON_R;
    }
    if (command & SLOWER) {
        pressed |= BUTTON_B;
    }
    if (command & FASTER) {
        pressed |= BUTTON_A;
    }
    if (world_script_count != 0) {
        world_script_count--;
    } else {
        world_party_state.command_goes_on = false;
    }
    return pressed;
}

/*
 * @routine EE:75C8 WorldRideScriptEnd
 * WHAT IT DOES: Command FF: ends the script and gives the player the vehicle back.
 */
static void WorldRideScriptEnd(void)
{
    world_party_state.script_runs = false;
    world_party_state.step_taken = false;
}

/* Does the command, if it is one that ends the script's work for the frame and takes no scene. */
static bool ride_rests(u8 command, Buttons *pressed)
{
    if (command <= MOVE_LAST) {
        *pressed = WorldRideScriptMoveVehicle(command);
        return true;
    }
    if (command > FLAG_CLEAR && command <= BATTLE_LAST) {
        WorldRideScriptBattle();
        return true;
    }
    switch (command) {
    case LOAD_MAP:
    case LOAD_MAP_DARK:
        WorldRideScriptLoadMap(command == LOAD_MAP_DARK);
        return true;
    case HIDE_SMALL_MAP:
        WorldScriptHideSmallMap();
        return true;
    case WAIT:
        WorldScriptPause();
        return true;
    case END:
        WorldRideScriptEnd();
        return true;
    }
    return false;
}

/* Does a command that the next one follows at once. */
static void ride_setting(u8 command)
{
    if (command <= JUMP_IF_ANY_LAST) {
        WorldScriptJumpIfAny(command);
        return;
    }
    if (command <= JUMP_IF_ALL_LAST) {
        WorldScriptJumpIfAll(command);
        return;
    }
    if (command > LOAD_MAP_DARK && command <= FADE_IN_LAST) {
        WorldScriptFadeIn();
        return;
    }
    switch (command) {
    case HOLD: WorldRideScriptHold(); break;
    case SET_HEADING: WorldRideScriptSetHeading(); break;
    case SET_GROUND_HEADING: WorldRideScriptSetGroundHeading(); break;
    case SET_TILT: WorldRideScriptSetTilt(); break;
    case SET_HORIZON: WorldRideScriptSetHorizon(); break;
    case SET_ALTITUDE: WorldRideScriptSetAltitude(); break;
    case SET_SPEED: WorldRideScriptSetSpeed(); break;
    case MOVE_AIRSHIP: WorldScriptMoveAirship(); break;
    case FLAG_SET: WorldScriptSetFlag(); break;
    case FLAG_CLEAR: WorldScriptClearFlag(); break;
    case SHOW_VEHICLE: WorldRideScriptShowVehicle(); break;
    case HIDE_VEHICLE: WorldRideScriptHideVehicle(); break;
    case FADE_OUT: WorldScriptFadeOut(); break;
    case ARROWS_SHOW: WorldRideScriptArrowsShow(); break;
    case ARROWS_FIX: WorldRideScriptArrowsFix(); break;
    case ARROWS_HIDE: WorldRideScriptArrowsHide(); break;
    case SET_PAIR: WorldRideScriptSetPair(); break;
    case SHOW_SMALL_MAP: WorldScriptShowSmallMap(); break;
    case SPLIT_PALETTE: WorldPaletteSplit(); break;
    case LONE_FLYER: WorldRideScriptLoneFlyer(); break;
    case BREAKUP: WorldRideScriptBreakup(); break;
    case OTHER_VEHICLE: WorldRideScriptOtherVehicle(); break;
    }
}

static bool plays_a_scene(u8 command)
{
    return command > WAIT && command != SPLIT_PALETTE && command != LONE_FLYER && command != BREAKUP
        && command != OTHER_VEHICLE && command != END;
}

/* The scene of a command, a frame of it at each call. */
static Flow ride_scene(u8 command)
{
    switch (command) {
    case BEAM_OTHER:
    case BEAM:
        return WorldRideScriptBeam(command == BEAM_OTHER);
    case JUDGMENT:
        return WorldSceneJudgment();
    case LOAD_SPRITES:
        return WorldRideScriptLoadSprites();
    case TWO_BLASTS:
        return WorldSceneTwoBlasts();
    case RAY_AND_BLASTS:
        return WorldSceneRayAndBlasts();
    case FLIGHT_CROSSES:
        return WorldSceneFlightCrosses();
    case SHAKEN_FLIGHT:
        return WorldRideScriptShakenFlight();
    case FAR_LIGHT:
        return WorldSceneFarLight();
    case SWINGING_BEAMS:
        return WorldSceneSwingingBeams();
    default:            /* up to FAR_FLIGHT_LAST */
        return WorldSceneFarFlight();
    }
}

/*
 * @routine EE:7084 WorldRideScriptStep
 * @routine EE:7093 WorldRideScriptNextCommand
 * @routine EE:709C WorldRideScriptDoCommand
 * @routine EE:70A6 WorldRideScriptRest
 * @routine EE:74A4 WorldRideScriptFarFlight
 * @routine EE:7551 WorldRideScriptSplitPalette
 * @routine EE:7568 WorldRideScriptTwoBlasts
 * @routine EE:7574 WorldRideScriptRayAndBlasts
 * @routine EE:7580 WorldRideScriptFlightCrosses
 * @routine EE:75BA WorldRideScriptSwingingBeams
 * WHAT IT DOES: One frame of the world map's script.
 * HOW: A command that takes more frames is done again; otherwise the next one is read. Commands are done until one of
 * them lets the script rest for the frame. After loading sprites and after the scene of the beam it rests too; after
 * the other scenes the next command follows at once. Commands E2 to F1 play the flight seen from afar; no script of the
 * game has one, and in the original they stop the machine, as E1 and F2 did, which here are scenes of Kefka's chapters.
 */
Flow WorldRideScriptStep(Buttons *pressed)
{
    enum { READS, DOES, PLAYS };
    FlowStep *step = FLOW_ENTER_PLAIN();
    Buttons held = 0;

    if (step->at == READS) {
        if (!world_party_state.command_goes_on) {
            ride_command = WorldScriptTakeByte();
        }
        step->at = DOES;
    }
    for (;;) {
        if (step->at == PLAYS) {
            if (ride_scene(ride_command) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            if (ride_command == BEAM || ride_command == BEAM_OTHER || ride_command == LOAD_SPRITES) {
                break;
            }
            step->at = DOES;
        } else if (plays_a_scene(ride_command)) {
            step->at = PLAYS;
            continue;
        } else if (ride_rests(ride_command, &held)) {
            break;
        } else {
            ride_setting(ride_command);
        }
        ride_command = WorldScriptTakeByte();
    }
    *pressed = held;
    return flow_done();
}
