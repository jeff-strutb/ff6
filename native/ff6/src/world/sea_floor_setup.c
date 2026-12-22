/* Loading the sea floor's map, and the pictures of the second scene the events can ask for. */
#include "menu/ending_scenes.h"
#include "sound/sound.h"
#include "system/system.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

#include <string.h>

/* Where the pictures of the airship and the party begin among the sprites' tiles, and those that go with them. */
enum { PARTY_TILES = 64, MORE_TILES = 320 };

static void load_party_sprites(const Tile *party)
{
    WorldSendSpriteGraphics(PARTY_TILES, &(WorldArt){ party, WORLD_PARTY_SPRITE_TILES });
    WorldSendSpriteGraphics(MORE_TILES, &(WorldArt){ world_more_sprites, WORLD_MORE_SPRITE_TILES });
}

/* The view's middle lies in the middle of the screen across, and near its foot. */
static void centre_view(void)
{
    world_centre_screen_x = 0x80;
    world_view.centre_y = 0xD0;
}

/*
 * @routine EE:8D48 WorldSeaFloorSetUp
 * WHAT IT DOES: Loads everything for the drift along the sea floor: music, colours, sprites, the floor's tiles and
 * its map.
 * HOW: After a battle the ride goes on where it was, dark but fading in; otherwise it begins on the party's square. The
 * music is one of two, by an event flag, unless another flag says that the running song stays.
 */
void WorldSeaFloorSetUp(void)
{
    enum { FLAG_OTHER_SONG = 440, FLAG_KEEPS_SONG = 460 };
    bool goes_on = (map_change.world_flags & WORLD_BATTLE) != 0;

    WorldScreenOff();
    WorldClearRegisters(goes_on);
    if (goes_on) {
        world_brightness = 0;
        world_brightness_wanted = 15;
    } else {
        world_place_x = game.world_place.x * (u32)WORLD_SQUARE;
        world_place_y = game.world_place.y * (u32)WORLD_SQUARE;
        centre_view();
    }
    world_picture_routine = WORLD_PICTURE_ARROWS;
    world_view_mode = VIEW_SEA_FLOOR;

    if (!event_flag(FLAG_KEEPS_SONG)) {
        game.song = sea_floor_songs[event_flag(FLAG_OTHER_SONG) ? 1 : 0];
        SoundRequest(SOUND_SONG, game.song, SOUND_FULL, 0);
    }

    picture.math_subtract = true;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2 | SHOW_BACKDROP;
    tiles_clear(&world_sky_tiles, 0, world_sky_tiles.count);
    map_fill(&world_sky_map, 0, 0, world_sky_map.width, world_sky_map.height, (Cell){ 0 });

    WorldLoadColours(sea_floor_colours);
    WorldSendSpriteGraphics(0, &world_common_sprites);
    load_party_sprites(world_party_sprites_1);
    tiles_write(&world_ground_tiles, 0, sea_floor_tiles, SEA_FLOOR_TILES);
    world_squares = sea_floor_squares;
    for (unsigned row = 0; row < SEA_FLOOR_SIDE; row++) {
        memcpy(world_map[row], sea_floor_map[row], SEA_FLOOR_SIDE);
    }
    WorldGroundLaySmall();
}

/*
 * @routine EE:8ED4 WorldSceneSecondSetUp
 * WHAT IT DOES: Loads the ground, the colours and the sprites for the flight seen from afar, and plays it.
 * HOW: The ground is that of the endings. Two of the sprites' palettes are used twice: the seventh as the third, and
 * the first as the second.
 */
Flow WorldSceneSecondSetUp(void)
{
    static const FrameWork work = { .run = WorldPlainVblank, .frames_late = 1 };
    enum { START, PLAYS };
    enum { PALETTE = 16 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        u16 *sprites = &picture.colours[WORLD_SPRITE_COLOURS];

        WorldScreenOff();
        EndingGroundForWorld(&world_ground_tiles, &world_ground_map);
        WorldClearRegisters(false);
        centre_view();

        memcpy(sprites, world_color_sets[WORLD_COLOURS_SPRITES_2], WORLD_COLOURS * sizeof *sprites);
        memcpy(&sprites[2 * PALETTE], &sprites[6 * PALETTE], PALETTE * sizeof *sprites);
        memcpy(&sprites[1 * PALETTE], &sprites[0], PALETTE * sizeof *sprites);
        memcpy(picture.colours, far_flight_colours, WORLD_COLOURS * sizeof *picture.colours);
        picture.colours[0] = 0;

        load_party_sprites(world_party_sprites_2);
        system_frame_work(&work);
        step->at = PLAYS;
    }
    if (WorldSceneFarFlight() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}
