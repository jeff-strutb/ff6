/* World map effects with puffs: the puffs of the beam scene, and the airship that flies away. */
#include "data/world_rides_tables.h"
#include "system/game.h"
#include "world/world_flight.h"

static u8 puffs_set;                    /* which five have their turn, 0 or 1 */
static u16 away_clock;                  /* frames since the airship began to fly away */

/* A new puff starts by the beam's end and drifts against the beam's way. */
static void start_puff(WorldPuff *puff, u8 random)
{
    enum { BESIDE = 8, ABOVE = 7 };

    puff->speed = (random_table[--random] & 3) + 5;
    if (!world_beam_to_left) {
        puff->speed = (s8)-puff->speed;
    }
    puff->frames_each = (random_table[--random] & 1) + 1;
    puff->frames_left = puff->frames_each;
    puff->y = (u8)(world_beam_end.y - ABOVE - (random_table[--random] & 7));
    puff->x = (s16)(world_beam_end.x + (world_beam_to_left ? -BESIDE : BESIDE));
    puff->stage = 1;
}

/*
 * @routine EE:53DC WorldBeamPuffsStart
 * WHAT IT DOES: Starts the puffs that the beam scene leaves on the ground, and shows the first frame.
 */
void WorldBeamPuffsStart(void)
{
    world_shadow_hide();
    WorldSpriteSizesFlight();
    puffs_set = 0;
    world_puffs_start();
    world_picture_routine = WORLD_PICTURE_BEAM_PUFFS;
    WorldBeamPuffsStep();
}

/*
 * @routine EE:540D WorldBeamPuffsStep
 * @routine EE:540F WorldBeamPuffsFrame
 * WHAT IT DOES: One frame of the puffs where the beam meets the ground: they shrink, sink and drift to the side
 * against the beam's way, and a new one starts at the beam's end.
 * HOW: Two sets of five have their turn one after the other. The random table is read backwards from the game's
 * present place in it, which goes back by one each frame.
 */
void WorldBeamPuffsStep(void)
{
    enum { FALL_LEFT_SWEEP = 4, FALL_RIGHT_SWEEP = 6 };
    WorldPuff *puff;

    for (unsigned i = 0; i < WORLD_PUFFS_IN_SET; i++) {
        puff = &world_puffs[puffs_set * WORLD_PUFFS_IN_SET + i];
        world_pictures[i].shape = beam_puff_pictures[world_puff_step(puff)];
        puff->y += world_beam_to_left ? FALL_LEFT_SWEEP : FALL_RIGHT_SWEEP;
        puff->x += puff->speed;
        world_pictures[i].x = puff->x;
        world_pictures[i].y = puff->y;
    }

    game.field_random--;
    puff = world_puff_find_free(puffs_set);
    if (puff != NULL) {
        start_puff(puff, game.field_random);
    }
    puffs_set = !puffs_set;
}

/*
 * @routine EE:552F WorldAirshipAwayStart
 * WHAT IT DOES: Starts the effect of the airship that flies away over the horizon, and shows its first frame.
 */
void WorldAirshipAwayStart(void)
{
    world_shadow_hide();
    WorldSpriteSizesFlight();
    world_far_airship = (WorldFarAirship){
        .x = 0xC000, .y = 0x8000, .speed_x = 0x60, .speed_y = -0x100, .frames_left = 1
    };
    away_clock = 0;
    world_picture_routine = WORLD_PICTURE_AIRSHIP_AWAY;
    WorldAirshipAwayStep();
}

/* The airship's speeds for the next frame. */
static void away_change_speeds(void)
{
    enum { SWAYS_UNTIL = 120, MIDDLE = 0x8000 };
    WorldFarAirship *airship = &world_far_airship;

    if (away_clock < SWAYS_UNTIL) {
        airship->speed_x -= 1;
        airship->speed_y += airship->y < MIDDLE ? 5 : -2;
    } else {
        airship->speed_x -= 4;
        airship->speed_y -= 6;
    }
}

/*
 * @routine EE:5584 WorldAirshipAwayStep
 * @routine EE:5586 WorldAirshipAwayFrame
 * WHAT IT DOES: One frame of the airship that flies away: it sways about the middle of the screen for two seconds,
 * then climbs off to the left while the ground under it goes faster.
 * HOW: The original works out puffs for it too, but all their pictures are empty. What is left of them is that the
 * game's place in the random table moves on by one each frame.
 */
void WorldAirshipAwayStep(void)
{
    enum { FASTER_FROM = 0x98, FASTER_UNTIL = 0xB8, FIRST_SPEED = 0x400, FASTER = 0x20, SLOW_BEAT = 4, FAST_BEAT = 2 };
    WorldFarAirship *airship = &world_far_airship;

    away_clock++;
    if (away_clock >= FASTER_FROM && away_clock < FASTER_UNTIL) {
        world_flight.speed = (u16)(FIRST_SPEED + (away_clock - FASTER_FROM) * FASTER);
    }
    world_far_airship_show(away_clock < FASTER_FROM ? SLOW_BEAT : FAST_BEAT);
    airship->x += airship->speed_x;
    airship->y += airship->speed_y;
    away_change_speeds();
    game.field_random++;
}
