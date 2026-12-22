/* vehicle_sprites.c: drawing somebody who rides: the walking armor, the raft and the chocobo. */
#include "data/field_objects_tables.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { PIECE = 16, PIECES = 3 };        /* dots of a piece; places a vehicle takes in both parts of its group */

/* The rows of a vehicle's pieces on the screen. */
typedef struct VehicleRows { s16 rider, upper, lower; } VehicleRows;

/* Works out the rows; the rider's upper half is `rise` dots above the upper pieces. False if none of the `height` dots
   from there on is on the screen. */
static bool place_rows(const Object *object, int rise, int height, VehicleRows *rows)
{
    s16 lower = (s16)(object_dots_y(object) - map_scroll_y(LAYER_1) - 1 - shake_objects - 8);
    s16 upper = (s16)(lower - PIECE);
    s16 rider = (s16)(upper - rise);

    *rows = (VehicleRows){ rider, upper, lower };
    return rider >= -height && rider < 256 - height;
}

static bool beside_screen(s16 column)
{
    return !field_view_shows(column, 2 * PIECE);
}

static s16 screen_column(const Object *object)
{
    return (s16)(object_dots_x(object) - map_scroll_x(LAYER_1) + field_slide);
}

/* A row goes round at 256: the end of a piece that stands low enough comes in again at the top. */
static s16 round_row(int row)
{
    row &= 0xFF;
    return (s16)(row > 256 - PIECE ? row - 256 : row);
}

static Sprite vehicle_sprite(const VehiclePiece *piece, int column, int row)
{
    return (Sprite){
        .x = (s16)column, .y = round_row(row), .tile = piece->tile, .palette = piece->palette,
        .priority = piece->priority, .hflip = piece->hflip, .vflip = piece->vflip, .shown = true
    };
}

/* One half of the rider, whose picture is in the object's place for one. `half` is 0 for the upper, 1 for the lower. */
static Sprite rider_sprite(const Object *object, unsigned half, bool mirrored, int column, int row)
{
    return (Sprite){
        .x = (s16)column, .y = round_row(row), .tile = (u16)(tile_slot_tile(object->tile_slot) + 2 * half),
        .palette = object->palette, .priority = PRIORITY_BEHIND, .hflip = mirrored, .shown = object->look.rider_shown
    };
}

/* Which of four steps the object is at, one for every 8 dots of the way it goes. */
static unsigned travelled_steps(const Object *object)
{
    s32 dots = object->speed_x != 0 ? object_dots_x(object) : object_dots_y(object);

    return (unsigned)(dots >> 3 & 3);
}

/*
 * @routine C0:5D57 ObjectDrawWalkingArmor
 * WHAT IT DOES: Draws an object in a suit of walking armor: the rider's upper half, who bobs a dot at every other step,
 * and the four quarters of the machine.
 */
void ObjectDrawWalkingArmor(const Object *object)
{
    s16 left = screen_column(object);
    unsigned step = travelled_steps(object);
    const VehicleQuarters *picture = &armor_pictures[object->facing][step];
    VehicleRows rows;
    Sprite *upper, *lower;

    if (!place_rows(object, 6, 30, &rows) || beside_screen(left)
        || !SpriteTakePlaces(GROUP_USUAL, PIECES, &upper, &lower)) {
        return;
    }
    upper[0] = rider_sprite(object, 0, object->facing == FACING_RIGHT, left + 8, rows.rider + (int)(step & 1));
    upper[1] = vehicle_sprite(&picture->upper_left, left, rows.upper);
    upper[2] = vehicle_sprite(&picture->upper_right, left + PIECE, rows.upper);
    lower[0] = vehicle_sprite(&picture->lower_left, left, rows.lower);
    lower[1] = vehicle_sprite(&picture->lower_right, left + PIECE, rows.lower);
}

/*
 * @routine C0:5F36 ObjectDrawRaft
 * WHAT IT DOES: Draws an object on the raft: the rider's two halves and the four quarters of the raft.
 */
void ObjectDrawRaft(const Object *object)
{
    s16 left = screen_column(object);
    bool mirrored = object->facing == FACING_RIGHT;
    const VehicleQuarters *picture = &raft_pictures[object->facing];
    VehicleRows rows;
    Sprite *upper, *lower;

    if (!place_rows(object, 8, 30, &rows) || beside_screen(left)
        || !SpriteTakePlaces(GROUP_USUAL, PIECES, &upper, &lower)) {
        return;
    }
    upper[0] = rider_sprite(object, 0, mirrored, left + 8, rows.rider);
    upper[1] = rider_sprite(object, 1, mirrored, left + 8, rows.rider + PIECE);
    upper[2] = vehicle_sprite(&picture->upper_left, left, rows.upper);
    lower[0] = vehicle_sprite(&picture->upper_right, left + PIECE, rows.upper);
    lower[1] = vehicle_sprite(&picture->lower_left, left, rows.lower);
    lower[2] = vehicle_sprite(&picture->lower_right, left + PIECE, rows.lower);
}

/* A chocobo going up or down: one piece wide, with a small piece that sways, and the rider's upper half. */
static void draw_chocobo_lengthwise(const Object *object, const ChocoboStep *step, int middle, const VehicleRows *rows,
                                    Sprite *upper, Sprite *lower)
{
    upper[0] = vehicle_sprite(&step->sway, middle + step->sway_x, rows->upper + step->sway_y);
    upper[1] = rider_sprite(object, 0, false, middle, rows->rider + step->rider_bob);
    upper[2] = vehicle_sprite(&step->upper, middle, rows->upper);
    lower[0] = vehicle_sprite(&step->lower, middle, rows->lower);
}

/* A chocobo going left or right: the rider's two halves, set back a little from the middle, and the bird's four
   quarters. */
static void draw_chocobo_sideways(const Object *object, unsigned step, int left, const VehicleRows *rows, Sprite *upper,
                                  Sprite *lower)
{
    bool right = object->facing == FACING_RIGHT;
    const VehicleQuarters *picture = right ? &chocobo_right_pictures[step] : &chocobo_left_pictures[step];
    int rider_column = left + 8 + (right ? -3 : 3);
    int rider_row = rows->rider + chocobo_side_bob[step];

    upper[0] = rider_sprite(object, 0, right, rider_column, rider_row);
    upper[1] = rider_sprite(object, 1, right, rider_column, rider_row + PIECE);
    upper[2] = vehicle_sprite(&picture->upper_right, left + PIECE, rows->upper);
    lower[0] = vehicle_sprite(&picture->lower_right, left + PIECE, rows->upper + PIECE);
    lower[1] = vehicle_sprite(&picture->lower_left, left, rows->upper + PIECE);
    lower[2] = vehicle_sprite(&picture->upper_left, left, rows->upper);
}

/*
 * @routine C0:60BA ObjectDrawChocobo
 * WHAT IT DOES: Draws an object that rides a chocobo.
 */
void ObjectDrawChocobo(const Object *object)
{
    s16 left = screen_column(object);
    unsigned step = travelled_steps(object);
    VehicleRows rows;
    Sprite *upper, *lower;

    if (!place_rows(object, 4, 28, &rows) || beside_screen((s16)(left + 8))
        || !SpriteTakePlaces(GROUP_USUAL, PIECES, &upper, &lower)) {
        return;
    }
    switch (object->facing) {
    case FACING_UP:
        draw_chocobo_lengthwise(object, &chocobo_behind_steps[step], left + 8, &rows, upper, lower);
        break;
    case FACING_DOWN:
        draw_chocobo_lengthwise(object, &chocobo_front_steps[step], left + 8, &rows, upper, lower);
        break;
    case FACING_RIGHT:
    case FACING_LEFT:
        draw_chocobo_sideways(object, step, left, &rows, upper, lower);
        break;
    }
}
