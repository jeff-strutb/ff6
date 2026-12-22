/* object_speed.c: a map object's tile, the tile ahead of it, its speed, and the screen that follows it. */
#include "data/field_objects_tables.h"
#include "field/field_events.h"
#include "field/field_map.h"
#include "field/field_objects.h"

enum { NO_LIMIT = 0xFF };

u8 layer1_mask_x, layer1_mask_y;
LayerSpeed scroll_speed[3];

const TileStep direction_steps[DIRECTION_UP_LEFT + 1] = {
    [DIRECTION_UP] = { 0, -1 }, [DIRECTION_RIGHT] = { 1, 0 }, [DIRECTION_DOWN] = { 0, 1 }, [DIRECTION_LEFT] = { -1, 0 },
    [DIRECTION_UP_RIGHT] = { 1, -1 }, [DIRECTION_DOWN_RIGHT] = { 1, 1 },
    [DIRECTION_DOWN_LEFT] = { -1, 1 }, [DIRECTION_UP_LEFT] = { -1, -1 }
};

/*
 * @routine C0:7CE1 ObjectFindTile
 * WHAT IT DOES: Works out the tile an object is on; it goes round at the map's size.
 */
void ObjectFindTile(Object *object)
{
    object->tile.x = (u8)(object->x >> 12) & layer1_mask_x;
    object->tile.y = (u8)(object->y >> 12) & layer1_mask_y;
}

/*
 * @routine C0:7D03 ObjectTileAhead
 * WHAT IT DOES: Finds an object's own tile and gives the one next to it in a direction.
 */
MapPlace ObjectTileAhead(Object *object, Direction direction)
{
    TileStep step = direction_steps[direction];

    ObjectFindTile(object);
    return (MapPlace){
        (u8)(object->tile.x + step.x) & layer1_mask_x,
        (u8)(object->tile.y + step.y) & layer1_mask_y
    };
}

/* A further layer's share, in sixteenths, of a speed of the first layer. */
static s16 shared_speed(s16 speed, u8 share)
{
    int size = speed < 0 ? -speed : speed;
    int shared = (size >> 4 & 0xFF) * share;

    return (s16)(speed < 0 ? -shared : shared);
}

/*
 * @routine C0:7D2A ScrollLayerSpeeds
 * WHAT IT DOES: Sets the speed of the second and third layer from that of the first, by their shares.
 */
static void ScrollLayerSpeeds(void)
{
    for (unsigned layer = LAYER_2; layer <= LAYER_3; layer++) {
        scroll_speed[layer].x = shared_speed(scroll_speed[LAYER_1].x, map_layers[layer].share_x);
        scroll_speed[layer].y = shared_speed(scroll_speed[LAYER_1].y, map_layers[layer].share_y);
    }
}

/* Whether the screen may go on along one axis, or the map's edge holds it. */
static bool inside_limits(u8 tile, s16 speed, u8 first, u8 last)
{
    if (last == NO_LIMIT) {
        return true;
    }
    if (speed < 0) {
        tile--;
    }
    return tile >= first && tile < last;
}

/*
 * @routine C0:7E08 ScrollFollowObject
 * WHAT IT DOES: Sets the screen's speed for this step, so that it goes with the leader or the camera.
 * HOW: While the camera is held only its object moves the screen. Else the screen takes the leader's speed, each
 * axis by itself, whichever object was given, and stands where his tile is outside the map's limits.
 */
void ScrollFollowObject(const Object *object)
{
    LayerSpeed *speed = &scroll_speed[LAYER_1];

    if (camera_held) {
        if (object == &objects[OBJECT_CAMERA]) {
            *speed = (LayerSpeed){ object->speed_x, object->speed_y };
            ScrollLayerSpeeds();
        }
        return;
    }

    object = leader_object();
    speed->x = inside_limits(leader_tile.x, object->speed_x, camera_limits.left, camera_limits.right)
        ? object->speed_x : 0;
    speed->y = inside_limits(leader_tile.y, object->speed_y, camera_limits.top, camera_limits.bottom)
        ? object->speed_y : 0;
    ScrollLayerSpeeds();
}

/*
 * @routine C0:7E77 ObjectSetSpeed
 * WHAT IT DOES: Sets an object's speed across and down for its direction and its speed number.
 */
void ObjectSetSpeed(Object *object)
{
    const DirectionMove *move = &direction_moves[object->direction - DIRECTION_UP];
    int factor = object_speed_factors[object->speed];

    object->speed_x = (s16)(move->share_x * factor);
    object->speed_y = (s16)(move->share_y * factor);
}
