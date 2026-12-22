/* The world map's script on foot: a castle that sinks into the ground or comes up, in clouds of dust. */
#include <string.h>

#include "world/world_flight.h"
#include "world/world_ground.h"

/* Places in the list of pictures: six clouds from the second on, and the castle. */
enum { FIRST_CLOUD_PICTURE = 1, CASTLE_PICTURE = 9 };
enum { TOP = 0x6400, FIRST_RISE = 0x8B00, BOTTOM = 0x8C00, SPEED = 0x20 };  /* places down, in 256ths of a dot */

static u16 castle_y;
static WorldDustCloud clouds[WORLD_DUST_CLOUDS];

static void begin_castle(u16 y)
{
    castle_y = y;
    world_script_count = 0;
    memcpy(clouds, world_dust_clouds_start, sizeof clouds);
    world_party_state.command_goes_on = true;
    WorldSpriteSizesFlight();
}

/* The lower the castle, the less of it is seen. It shakes by 0 to 2 dots, by the low bits of the sine of the frame. */
static void draw_castle(void)
{
    enum { X = 0x76, FIRST_PICTURE = 0x2E, DOTS_A_PICTURE = 8, NO_SHAKE_OF = 3 };
    u8 shake;

    world_script_count++;
    shake = world_sine_table[world_script_count] % 4;
    if (shake == NO_SHAKE_OF) {
        shake = 1;
    }
    world_pictures[CASTLE_PICTURE] = (WorldPicture){
        .shape = (u8)((castle_y - TOP) / 256 / DOTS_A_PICTURE + FIRST_PICTURE),
        .x = (s16)(X + shake),
        .y = (u8)(castle_y / 256)
    };
}

static void draw_clouds(void)
{
    enum { FIRST_PICTURE = 0x33, PICTURES = 4, TIME_FULL = 256 };

    for (unsigned i = 0; i < WORLD_DUST_CLOUDS; i++) {
        WorldDustCloud *cloud = &clouds[i];
        int time = cloud->time + cloud->pace;

        world_pictures[FIRST_CLOUD_PICTURE + i] = (WorldPicture){
            .shape = (u8)(cloud->picture + FIRST_PICTURE), .x = (s16)(cloud->x + cloud->shake), .y = cloud->y
        };
        if (time >= TIME_FULL) {
            time -= TIME_FULL;
            cloud->picture = (u8)((cloud->picture + 1) % PICTURES);
            cloud->shake = world_sine_table[world_script_count] % 2;
        }
        cloud->time = (u8)time;
    }
}

/* Hides the sprites that the castle and its clouds have beyond those of the walking party. */
static void hide_castle_sprites(void)
{
    enum { CASTLE_SPRITES = 23 };

    for (unsigned i = 0; i < CASTLE_SPRITES; i++) {
        world_sprites[WORLD_SPRITE_HAZE + i].shown = false;
    }
}

/*
 * @routine EE:7F7F WorldWalkScriptCastleDive
 * WHAT IT DOES: A command of a script on foot: a building, by the look of it the castle that dives into the desert,
 * sinks into the ground behind six clouds of dust, 40 dots in 320 frames.
 * HOW: The frames are counted in the script's own counter, which is empty again at the end for the next command.
 */
void WorldWalkScriptCastleDive(void)
{
    if (!world_party_state.command_goes_on) {
        begin_castle(TOP);
    }
    draw_castle();
    draw_clouds();

    castle_y += SPEED;
    if (castle_y >= BOTTOM) {
        world_script_count = 0;
        world_party_state.command_goes_on = false;
        WorldSpriteSizesMap();
        WorldPicturesClear();
        hide_castle_sprites();
    }
}

/*
 * @routine EE:808A WorldWalkScriptCastleRise
 * WHAT IT DOES: A command of a script on foot: the same building comes up out of the ground, in 313 frames.
 * HOW: At the end only the clouds are taken away; the castle stays in the list, and the sprites' sizes stay as they
 * are.
 */
void WorldWalkScriptCastleRise(void)
{
    if (!world_party_state.command_goes_on) {
        begin_castle(FIRST_RISE);
    }
    draw_castle();
    draw_clouds();

    castle_y -= SPEED;
    if (castle_y < TOP) {
        world_script_count = 0;
        for (unsigned i = 0; i < WORLD_DUST_CLOUDS; i++) {
            world_pictures[FIRST_CLOUD_PICTURE + i].shape = WORLD_NO_SHAPE;
        }
        world_party_state.command_goes_on = false;
        hide_castle_sprites();
    }
}
