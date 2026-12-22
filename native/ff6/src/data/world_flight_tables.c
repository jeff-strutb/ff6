/* world_flight_tables.c: binds the tables of world_flight_tables.h, which tools/convert/world_flight.py makes. */
#include "data/world_flight_tables.h"

#include "data/data.h"

const u16 (*world_tile_kinds)[WORLD_TILE_KINDS];
const WorldPictureShape *world_picture_shapes;
const WorldPicturePart *world_picture_parts;
const u8 *world_sine_table;
const u8 *world_cosine_table;
const u16 *pad_cross_degrees;
const WorldBoardingStep *boarding_view_steps;
const u8 (*world_airship_attitudes)[3];
const u8 *lone_flyer_pictures;
const u8 (*world_spray_pictures)[WORLD_PUFF_STAGES];
const u8 *beam_puff_pictures;
const u16 *world_flier_colours;
const WorldDustCloud *world_dust_clouds_start;
const s8 *flight_shakes;
const WorldFlightScripts *world_flight_scripts;

void data_bind_world_flight(void)
{
    enum { LARGE_WORLDS = 2, TURNINGS = 3, FLYER_PICTURES = 4, COLOURS = 16, ANY_NUMBER = 0, QUARTER_TURN = 90 };

    DATA_BIND(world_tile_kinds, "world_tile_kinds", LARGE_WORLDS);
    DATA_BIND(world_picture_shapes, "world_picture_shapes", WORLD_PICTURE_SHAPES);
    DATA_BIND(world_picture_parts, "world_picture_parts", ANY_NUMBER);
    DATA_BIND(world_sine_table, "world_sine_table", WORLD_SINES);
    world_cosine_table = world_sine_table + QUARTER_TURN;
    DATA_BIND(pad_cross_degrees, "pad_cross_degrees", PAD_CROSS_WAYS);
    DATA_BIND(boarding_view_steps, "boarding_view_steps", WORLD_BOARDING_STEPS);
    DATA_BIND(world_airship_attitudes, "world_airship_attitudes", TURNINGS);
    DATA_BIND(lone_flyer_pictures, "lone_flyer_pictures", FLYER_PICTURES);
    DATA_BIND(world_spray_pictures, "world_spray_pictures", WORLD_SPRAY_HEIGHTS);
    DATA_BIND(beam_puff_pictures, "beam_puff_pictures", WORLD_PUFF_STAGES);
    DATA_BIND(world_flier_colours, "world_flier_colours", COLOURS);
    DATA_BIND(world_dust_clouds_start, "world_dust_clouds_start", WORLD_DUST_CLOUDS);
    DATA_BIND(flight_shakes, "flight_shakes", FLIGHT_SHAKES);
    DATA_BIND(world_flight_scripts, "world_flight_scripts", 1);
}
