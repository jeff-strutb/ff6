/* object_motion.c: moving the objects by their speeds, once a frame, and choosing the pose that goes with it. */
#include "data/field_objects_tables.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { OBJECTS_AT_ONCE = 24 };

void ObjectFace(Object *object, Facing facing)
{
    object->facing = facing;
    object->pose = standing_pictures[facing];
}

/*
 * @routine C0:574B ObjectMoveOne
 * WHAT IT DOES: Moves one object by its speeds, lets a jump go on, chooses its pose, and stops it when it has come to a
 * whole tile.
 */
static void ObjectMoveOne(Object *object)
{
    object->x += object->speed_x;
    object->y += object->speed_y;
    if (object->speed_x != 0 || object->speed_y != 0) {
        object->placed_by_script = false;
    }

    object->height = 0;
    if (object->jump_left != 0) {
        object->height = jump_curves[object->jump_high][object->jump_left];
        object->jump_left--;
    }
    ObjectChoosePicture(object);

    if (object_on_whole_tile(object)) {
        object_stop(object);
    }
}

/*
 * @routine C0:573C ObjectMoveAll
 * @routine C0:5742 ObjectMoveNext
 * @routine C0:5746 ObjectMoveIfListed
 * @routine C0:5748 ObjectMoveSkip
 * @routine C0:5801 ObjectMoveLoopEnd
 * WHAT IT DOES: Moves the objects of the order, 24 at the most, for this frame.
 */
void ObjectMoveAll(void)
{
    for (unsigned i = 0; i < OBJECTS_AT_ONCE && i < object_order_length; i++) {
        current_object = object_order[i];
        ObjectMoveOne(&objects[current_object]);
    }
}

/* The pose of an object that goes by the clock. */
static u8 clock_pose(const ObjectClock *clock)
{
    enum { MIRRORED = 64 };             /* the same pose the other way round */
    u8 count = (u8)(field_frame_count >> 2 >> clock->slowness);
    u8 turn = 0;

    switch (clock->way) {
    case CLOCK_ONE:
        break;
    case CLOCK_MIRRORS:
        turn = count & 1 ? MIRRORED : 0;
        break;
    case CLOCK_TWO:
        turn = count & 1;
        break;
    case CLOCK_FOUR:
        turn = count & 3;
        break;
    }
    return (u8)(clock_pictures[clock->first] + turn);
}

/* Which of the four steps of a walk an object is at: one for every 8 dots. */
static u8 step_across(const Object *object)
{
    return object_dots_x(object) >> 3 & 3;
}

static u8 step_down(const Object *object)
{
    return object_dots_y(object) >> 3 & 3;
}

/* The column or row of the tile a step started from, by the place reached, the speed that led there, and the map's last
   column or row. */
static unsigned step_start(s32 place, s16 speed, u8 last)
{
    enum { TILE_LENGTH = 16 * 256 };
    s32 before = place - speed;

    return (unsigned)((speed < 0 ? before + TILE_LENGTH - 1 : before) >> 12) & last;
}

/* Whether the ground an object started its step from is a slope. Only the map's first layer has any. */
static bool on_slope(const Object *object)
{
    unsigned column = step_start(object->x, object->speed_x, layer1_mask_x);
    unsigned row = step_start(object->y, object->speed_y, layer1_mask_y);
    u8 floors = tile_floors[layer_layouts[LAYER_1][row][column]];

    return !object->movement.on_layer_2 && floors != FLOOR_WALL && (floors & FLOOR_SLOPE) != 0;
}

/* The pose of an object on foot; it keeps the one it has while it stands. */
static void choose_on_foot(Object *object, Facing facing)
{
    u8 step;

    if (!object->look.walks) {
        return;
    }
    if (object->speed_x != 0 && object->speed_y != 0 && on_slope(object)) {
        step = field_frame_count_2 >> 2 & 3;
    } else if (object->speed_x != 0) {
        step = step_across(object);
    } else if (object->speed_y != 0) {
        step = step_down(object);
    } else {
        return;
    }
    object->pose = walk_pictures[facing][step];
}

/*
 * @routine C0:5839 ObjectChoosePicture
 * WHAT IT DOES: Chooses the pose an object shows next: standing or walking to one of four sides, on a mount, or one
 * that changes by the clock.
 * HOW: The step of a walk follows the place; for whoever walks aslant on a slope it goes by the frames instead. The
 * leader is seen from behind on a ladder, whatever way he faces.
 */
void ObjectChoosePicture(Object *object)
{
    Facing facing = object->facing;

    if (object->clock.on) {
        object->pose = clock_pose(&object->clock);
        return;
    }
    if (object == leader_object() && leader_tile_exits != EXIT_WALL && (leader_tile_exits & EXIT_LADDER)) {
        facing = FACING_UP;
    }
    switch (object->look.vehicle) {
    case ON_FOOT:
        choose_on_foot(object, facing);
        break;
    case ON_RAFT:
        object->pose = walk_pictures[facing][0];
        break;
    case ON_CHOCOBO:
    case ON_ARMOR: {
        u8 step = 0;

        if (object->speed_x != 0) {
            step = step_across(object);
        } else if (object->speed_y != 0) {
            step = step_down(object);
        }
        object->pose = vehicle_pictures[facing][step];
        break;
    }
    }
}
