/* object_layer.c: whether an object is drawn before or behind the parts of the map it walks through. */
#include "field/field_map.h"
#include "field/field_objects.h"

u8 tile_floors[256], tile_exit_bits[256];

/* Ground on which an object is wholly behind: walls and bridges. */
static bool puts_behind(u8 floors)
{
    return floors == FLOOR_WALL || (floors & FLOOR_BRIDGE) != 0;
}

/*
 * @routine C0:7C2D ObjectRaiseLayer
 * WHAT IT DOES: Brings an object to the front where the ground it stands on asks for it.
 * HOW: A fixed depth goes first. Nothing is put back behind here, but on walls and bridges; that is ObjectLowerLayer's
 * part, when a step begins.
 */
void ObjectRaiseLayer(Object *object)
{
    u8 floors;

    if (object->look.depth != DEPTH_BY_GROUND) {
        ObjectFixedLayer(object);
        return;
    }
    floors = tile_floors[layer_layouts[LAYER_1][object->tile.y][object->tile.x]];
    if (puts_behind(floors)) {
        ObjectMiddleLayer(object);
        return;
    }
    if (floors & FLOOR_HEAD_IN_FRONT) {
        object->upper_priority = PRIORITY_FRONT;
    }
    if (floors & FLOOR_FEET_IN_FRONT) {
        object->lower_priority = PRIORITY_FRONT;
    }
}

/*
 * @routine C0:7C69 ObjectFixedLayer
 * WHAT IT DOES: Draws an object as deep as was fixed for it.
 */
void ObjectFixedLayer(Object *object)
{
    switch (object->look.depth) {
    case DEPTH_HEAD_IN_FRONT:
        object->upper_priority = PRIORITY_FRONT;
        object->lower_priority = PRIORITY_BEHIND;
        break;
    case DEPTH_IN_FRONT:
    case DEPTH_ARMOR_IN_FRONT:
        object->upper_priority = PRIORITY_FRONT;
        object->lower_priority = PRIORITY_FRONT;
        break;
    case DEPTH_BY_GROUND:
    case DEPTH_BEHIND:
        ObjectMiddleLayer(object);
        break;
    }
}

/*
 * @routine C0:7C94 ObjectMiddleLayer
 * WHAT IT DOES: Puts both halves of an object behind the map's front tiles.
 */
void ObjectMiddleLayer(Object *object)
{
    object->upper_priority = PRIORITY_BEHIND;
    object->lower_priority = PRIORITY_BEHIND;
}

/*
 * @routine C0:7CA9 ObjectLowerLayer
 * WHAT IT DOES: Puts an object back behind where the ground ahead does not ask for the front.
 */
void ObjectLowerLayer(Object *object, u8 kind)
{
    u8 floors = tile_floors[kind];

    if (object->look.depth != DEPTH_BY_GROUND) {
        ObjectFixedLayer(object);
        return;
    }
    if (puts_behind(floors)) {
        ObjectMiddleLayer(object);
        return;
    }
    if (!(floors & FLOOR_HEAD_IN_FRONT)) {
        object->upper_priority = PRIORITY_BEHIND;
    }
    if (!(floors & FLOOR_FEET_IN_FRONT)) {
        object->lower_priority = PRIORITY_BEHIND;
    }
}
