/* Starting the world map: the picture and the variables, and the frame work of each kind of view. */
#include "system/system.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

WorldLines world_lines;

/* This part's variables as at the start of a visit. */
static void clear_ground_variables(void)
{
    world_view_mode = VIEW_NONE;
    world_centre_screen_x = 0;
    world_party_place_x = 0;
    world_party_place_y = 0;
    world_party_state = (WorldPartyState){ false };
    world_requests = (WorldRequests){ false };
    world_tile_properties = 0;
    world_leader_pose = 0;
    world_next_map = 0;
    world_next_map_flags = 0;
    world_mosaic_left = 0;
}

/*
 * @routine EE:8FAF WorldClearRegisters
 * WHAT IT DOES: Puts the picture in the state every view of the world map starts from, without pictures of the party
 * and its like, and clears the world map's variables unless the party only comes back from a battle.
 * HOW: The turned layer, the sky as layer 2, and the sprites, all inside the first window; the sprites
 * are on the other screen too, which is added to the ground, the sky and the backdrop.
 */
void WorldClearRegisters(bool goes_on)
{
    static const u8 cut_by_window[] = { LAYER_1, LAYER_2, LAYER_SPRITES, LAYER_BACKDROP };

    system_frame_work(NULL);
    picture_reset();
    picture.wide = true;
    picture.tall = true;
    picture.mode = 7;
    picture.mode7.tiles = &world_ground_tiles;
    picture.mode7.map = &world_ground_map;
    picture.layer[LAYER_2].tiles = &world_sky_tiles;
    picture.layer[LAYER_2].map = &world_sky_map;
    picture.sprite_tiles = &world_sprite_tiles;
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.sub = SHOW_SPRITES;

    for (unsigned i = 0; i < COUNT(cut_by_window); i++) {
        picture.window_use[cut_by_window[i]] = NSHVC_WIN1 | NSHVC_WIN1_INVERT;
    }
    picture.window[0] = (nshvc_window){ PICTURE_LEFT, PICTURE_RIGHT };  /* the original cut off 8 dots at each side */
    picture.window_main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.window_sub = SHOW_SPRITES;

    picture.math_with_sub = true;
    picture.math_layers = SHOW_1 | SHOW_2 | SHOW_BACKDROP;

    WorldPicturesForget();
    ground_pictures_forget();
    if (!goes_on) {
        clear_ground_variables();
        WorldFlightVariablesClear();
        WorldRidesVariablesClear();
    }
}

/*
 * @routine EE:9146 WorldStartRide
 * WHAT IT DOES: Runs the flight, the ride on a chocobo or the drift along the sea floor to its end.
 */
Flow WorldStartRide(void)
{
    enum { STARTS, RUNS };
    static const FrameWork work = { .run = WorldVehicleVblank, .frames_late = 1 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == STARTS) {
        world_lines = world_view_mode == VIEW_CHOCOBO ? LINES_CHOCOBO : LINES_RIDE;
        system_frame_work(&work);
        step->at = RUNS;
    }
    return WorldRideLoop() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}

/*
 * @routine EE:9181 WorldStartWalk
 * WHAT IT DOES: Runs the walk on the world map to its end.
 */
Flow WorldStartWalk(void)
{
    enum { STARTS, RUNS };
    static const FrameWork work = { .run = WorldWalkVblank, .frames_late = 1 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == STARTS) {
        system_frame_work(&work);
        step->at = RUNS;
    }
    return WorldWalkLoop() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}

/*
 * @routine EE:91A8 WorldStartTunnelRide
 * WHAT IT DOES: Runs the ride through the trench to its end.
 */
Flow WorldStartTunnelRide(void)
{
    enum { STARTS, RUNS };
    static const FrameWork work = { .run = WorldPictureVblank, .frames_late = 0 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == STARTS) {
        system_frame_work(&work);
        step->at = RUNS;
    }
    return WorldTunnelRideLoop() == FLOW_WAITS ? FLOW_WAITS : flow_done();
}
