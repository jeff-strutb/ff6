/* The scene in which the airship comes up out of its spray and flies away over the horizon. */
#include "data/world_rides_tables.h"
#include "system/game.h"
#include "world/world_flight.h"

enum { AIRSHIP_PICTURE = 6, SPLASH_PICTURE = 5 };       /* places in the list; the drops are the first five */
enum { START_LINE = 0xA7, HIGHEST_LINE = 0x78 };        /* where the climb begins and ends */

WorldFarAirship world_far_airship;
WorldPuff world_puffs[WORLD_PUFFS];

static u8 drops_set;                    /* which five have their turn, 0 or 1 */
static u8 drift_angle;                  /* degrees, 0 to 180 */

void world_far_airship_show(u8 frames_each)
{
    enum { FIRST = 0x64, SECOND = 0x66 };
    WorldFarAirship *airship = &world_far_airship;

    airship->frames_left--;
    if (airship->frames_left == 0) {
        airship->second = !airship->second;
        airship->frames_left = frames_each;
    }
    world_pictures[AIRSHIP_PICTURE] = (WorldPicture){
        .shape = airship->second ? SECOND : FIRST, .x = (s16)(airship->x >> 8),
        .y = world_sprite_row((u8)(airship->y >> 8))
    };
}

void world_puffs_start(void)
{
    for (unsigned i = 0; i < WORLD_PUFFS; i++) {
        world_puffs[i].stage = 0;
    }
}

u8 world_puff_step(WorldPuff *puff)
{
    if (puff->stage != 0) {
        puff->frames_left--;
        if (puff->frames_left == 0) {
            puff->stage = (u8)((puff->stage + 1) % WORLD_PUFF_STAGES);
            puff->frames_left = puff->frames_each;
        }
    }
    return puff->stage;
}

WorldPuff *world_puff_find_free(unsigned set)
{
    for (unsigned i = 0; i < WORLD_PUFFS_IN_SET; i++) {
        WorldPuff *puff = &world_puffs[set * WORLD_PUFFS_IN_SET + i];

        if (puff->stage == 0) {
            return puff;
        }
    }
    return NULL;
}

/* A new drop starts beside the airship, by three random numbers. */
static void start_drop(WorldPuff *drop, u8 random)
{
    enum { ROW = 0x8C, LEFT_OF_AIRSHIP = 20 };
    u8 airship_x = (u8)(world_far_airship.x >> 8);
    int risen = START_LINE - (world_far_airship.y >> 8);

    drop->speed = (random_table[++random] & 3) + 6;
    drop->frames_each = (random_table[++random] & 1) + 1;
    drop->frames_left = drop->frames_each;
    drop->y = (random_table[++random] & 7) + ROW;
    drop->x = (s16)(airship_x + risen - LEFT_OF_AIRSHIP);
    drop->stage = 1;
}

/* Moves and shows five of the ten drops, and starts a new one if there is a free place. Their pictures are smaller the
   higher the airship is. */
static void spray(unsigned height)
{
    WorldPuff *drop;

    for (unsigned i = 0; i < WORLD_PUFFS_IN_SET; i++) {
        drop = &world_puffs[drops_set * WORLD_PUFFS_IN_SET + i];
        world_pictures[i].shape = world_spray_pictures[height][world_puff_step(drop)];
        drop->x += drop->speed;
        world_pictures[i].x = drop->x;
        world_pictures[i].y = drop->y;
    }

    game.field_random++;
    drop = world_puff_find_free(drops_set);
    if (drop != NULL) {
        start_drop(drop, game.field_random);
    }
    drops_set = !drops_set;
}

/*
 * @routine EE:4F26 WorldPictureSprayStart
 * WHAT IT DOES: Sets up the scene of the airship that climbs out of its spray and shows its first frame.
 */
void WorldPictureSprayStart(void)
{
    world_shadow_hide();
    WorldSpriteSizesFlight();
    world_far_airship = (WorldFarAirship){ .x = 0x8000, .y = START_LINE * 256, .frames_left = 1 };
    drops_set = 0;
    world_puffs_start();
    world_picture_routine = WORLD_PICTURE_SPRAY;
    WorldPictureSpray();
}

/*
 * @routine EE:4F69 WorldPictureSpray
 * @routine EE:4F6B WorldPictureSprayDraw
 * WHAT IT DOES: One frame of the airship that climbs from the bottom to the middle of the screen with spray flying
 * from below it; at the top of the climb the next routine takes over.
 * HOW: It goes up an eighth of a line a frame. While it is low a splash is under it, the smaller the higher it is.
 */
void WorldPictureSpray(void)
{
    enum { CLIMB = 0x20, SPLASH_LINE = 0x90, FIRST_SPLASH = 0x67, LINES_A_PICTURE = 8, BEAT = 4 };
    WorldFarAirship *airship = &world_far_airship;
    unsigned line;

    world_far_airship_show(BEAT);
    airship->y -= CLIMB;
    if (airship->y < HIGHEST_LINE * 256) {
        airship->y = HIGHEST_LINE * 256;
    }
    line = airship->y >> 8;

    world_pictures[SPLASH_PICTURE] = (WorldPicture){
        .shape = (u8)(line >= SPLASH_LINE ? (line - SPLASH_LINE) / LINES_A_PICTURE + FIRST_SPLASH : WORLD_NO_SHAPE),
        .x = (s16)(airship->x >> 8),
        .y = SPLASH_LINE
    };
    spray((line - HIGHEST_LINE) / LINES_A_PICTURE);

    if (airship->y == HIGHEST_LINE * 256) {
        drift_angle = 0;
        world_picture_routine = WORLD_PICTURE_FLY_AWAY;
    }
}

/*
 * @routine EE:50D6 WorldPictureFlyAway
 * WHAT IT DOES: Shows the airship drifting to the right, slower at the start and the end, and then shooting off to
 * the left and up, ever faster.
 */
void WorldPictureFlyAway(void)
{
    enum { HALF_TURN = 180, ANGLE_STEP = 2, WIDEST_DRIFT = 0xC0, FASTER_LEFT = 0x10, FASTER_UP = 4 };
    enum { SLOW_BEAT = 6, FAST_BEAT = 2 };
    WorldFarAirship *airship = &world_far_airship;

    if (drift_angle < HALF_TURN) {
        drift_angle += ANGLE_STEP;
    }
    airship->x += world_sine_table[drift_angle] * WIDEST_DRIFT / 256;

    if (drift_angle == HALF_TURN) {
        airship->x += airship->speed_x;
        airship->speed_x -= FASTER_LEFT;
        airship->y += airship->speed_y;
        airship->speed_y -= FASTER_UP;
    }
    world_far_airship_show(drift_angle == HALF_TURN ? FAST_BEAT : SLOW_BEAT);
}
