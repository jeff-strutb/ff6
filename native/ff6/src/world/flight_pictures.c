/* The pictures of flight seen from behind: the airship, its shadow and the left or right choice. */
#include <string.h>

#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { BELOW_SCREEN = 0xF0, MIDDLE = 0x80 };
enum { FLYING_PICTURE, ARROW_PICTURE = 2, OTHER_SIDE_PICTURE = 3 };   /* places in the list */

WorldBeat world_beat;

/* The arrow of the choice blinks: four pictures, the first none. */
static struct { u8 picture, frame; } arrow;

void world_picture_arrows_restart(void)
{
    arrow.picture = 0;
}

void WorldPicturesForget(void)
{
    WorldPicturesClear();
    world_beat = (WorldBeat){ 0 };
    world_airship_lift = (WorldAirshipLift){ 0 };
    world_far_airship = (WorldFarAirship){ 0 };
    memset(world_puffs, 0, sizeof world_puffs);
    arrow.picture = 0;
    arrow.frame = 0;
}

/* 1 when a speed is well to one side, -1 when it is to the other, else 0. */
static int way_of(s16 speed)
{
    enum { ENOUGH = 170 };

    return speed >= ENOUGH ? 1 : speed < -ENOUGH ? -1 : 0;
}

/* The two pictures of a machine in flight take turns, the faster the sooner. */
static bool beat(int slowest)
{
    world_beat.frames_left--;
    if (world_beat.frames_left == 0) {
        world_beat.second = !world_beat.second;
        world_beat.frames_left = (u8)((slowest - world_flight.speed / 256) / 2 + 1);
    }
    return world_beat.second;
}

u8 world_row_by_height(void)
{
    enum { LINES_BY_HEIGHT = 0x51 };

    return (u8)(MIDDLE - world_flight.height / 256 * LINES_BY_HEIGHT / 256);
}

static void show_flying(u8 shape)
{
    world_pictures[FLYING_PICTURE] = (WorldPicture){
        .shape = shape, .x = MIDDLE, .y = world_party_state.hidden ? BELOW_SCREEN : world_row_by_height()
    };
}

static u8 next_arrow_shape(bool left)
{
    enum { PICTURES = 4, FRAMES = 4, BEFORE_LEFT = 0x41, BEFORE_RIGHT = 0x3E };

    arrow.frame++;
    if (arrow.frame >= FRAMES) {
        arrow.frame = 0;
        arrow.picture = (u8)((arrow.picture + 1) % PICTURES);
    }
    if (arrow.picture == 0) {
        return WORLD_NO_SHAPE;
    }
    return (u8)(arrow.picture + (left ? BEFORE_LEFT : BEFORE_RIGHT));
}

/* The arrow stands on the side that is chosen, a little above the horizon. */
enum { LEFT_X = 0x60, RIGHT_X = 0x98 };

static u8 arrow_row(void)
{
    return (u8)(0xFF - world_view.ground_lines_level);
}

static void show_arrow(void)
{
    bool left = event_flag(FLAG_LEFT_CHOSEN);

    world_pictures[ARROW_PICTURE] = (WorldPicture){
        .shape = next_arrow_shape(left), .x = left ? LEFT_X : RIGHT_X, .y = arrow_row()
    };
}

/* The shadow is made of two halves, the right one the left one mirrored. It is another one with the height, and it
   wavers with the kind of ground below. */
static void show_shadow(void)
{
    enum { LEFT = 0x74, HALF = 8, ROW = 0xC8, FIRST_TILE = 0x28, HEIGHTS_A_TILE = 0x2000, TILES_ACROSS = 2 };
    int waver = (world_tile_properties & GROUND_SHADOW_LOWER) >> GROUND_SHADOW_SHIFT;
    int size = world_flight.height / HEIGHTS_A_TILE;

    for (unsigned half = 0; half < 2; half++) {
        Sprite *sprite = &world_sprites[WORLD_SPRITE_SHADOW + half];

        sprite->x = (s16)(LEFT + half * HALF);
        sprite->y = ROW;
        sprite->tile = (u16)(FIRST_TILE + (size - waver) * TILES_ACROSS);
        sprite->palette = 0;
        sprite->priority = 1;
        sprite->hflip = half == 1;
        sprite->vflip = false;
        sprite->shown = !world_party_state.hidden;
    }
}

/*
 * @routine EE:440F WorldPictureAirship
 * WHAT IT DOES: Shows the airship in flight from behind, with its shadow below and, when a choice of left or right is
 * up, the arrow for the side that is chosen.
 * HOW: Turning and climbing, each one way, the other or neither, give the first of its two pictures.
 */
void WorldPictureAirship(void)
{
    u8 first = world_airship_attitudes[way_of(world_flight.turn_speed) + 1][way_of(world_flight.climb_speed) + 1];

    show_flying((u8)(first + beat(8)));
    show_shadow();
    if (world_requests.arrow_shown) {
        show_arrow();
    } else {
        world_pictures[ARROW_PICTURE].shape = WORLD_NO_SHAPE;
    }
}

/*
 * @routine EE:4A04 WorldPictureArrows
 * WHAT IT DOES: Shows the choice of left or right without the airship: the moving arrow on the chosen side and a still
 * picture on the other. Without a choice both are taken away.
 */
void WorldPictureArrows(void)
{
    enum { STILL_RIGHT = 0x6A, STILL_LEFT = 0x6B };
    bool left = event_flag(FLAG_LEFT_CHOSEN);

    if (!world_requests.arrow_shown) {
        world_pictures[ARROW_PICTURE].shape = WORLD_NO_SHAPE;
        world_pictures[OTHER_SIDE_PICTURE].shape = WORLD_NO_SHAPE;
        return;
    }
    show_arrow();
    world_pictures[OTHER_SIDE_PICTURE] = (WorldPicture){
        .shape = left ? STILL_RIGHT : STILL_LEFT, .x = left ? RIGHT_X : LEFT_X, .y = arrow_row()
    };
}

/*
 * @routine EE:4A8D WorldPictureFlierStart
 * WHAT IT DOES: Brings in the flier that has colours of its own and no shadow, then shows it.
 */
void WorldPictureFlierStart(void)
{
    memcpy(&picture.colours[WORLD_FLIER_COLOURS], world_flier_colours, SET_COLOURS * sizeof *picture.colours);
    world_picture_routine = WORLD_PICTURE_FLIER;
    world_shadow_hide();
    WorldPictureFlier();
}

/*
 * @routine EE:4AD4 WorldPictureFlier
 * @routine EE:4AD6 WorldPictureFlierDraw
 * WHAT IT DOES: Shows the flier with colours of its own: two pictures each for straight on, for turning one way and
 * for the other.
 */
void WorldPictureFlier(void)
{
    static const u8 by_turning[] = { 0x52, 0x4E, 0x50 };

    show_flying((u8)(by_turning[way_of(world_flight.turn_speed) + 1] + beat(12)));
}
