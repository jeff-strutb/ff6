/* object_touch.c: map objects that start their event when a character stands next to them. */
#include "data/field_objects_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

TouchState touch_state;
LayerSpeed pan_speed[3];
u8 pan_target_y;

static Facing touch_side;               /* $055F: the side of the touched object the character is on */
static u8 touch_character;              /* $0560: number of the character's object */
static u8 touch_object;                 /* $0562: and of the one that was touched */

/* Has the object stand still for an event and keeps its own way of moving for afterwards. */
static void hold(Object *object)
{
    object->movement_kept = object->movement;
    object->movement.mover = MOVED_BY_EVENT;
}

/*
 * @routine C0:730E ObjectCheckTouched
 * WHAT IT DOES: For an object that acts when touched, looks whether a character stands on one of the four tiles next to
 * it, and if so notes both for its event to start.
 * HOW: Only when nothing else goes on, and only for objects that are not characters.
 */
bool ObjectCheckTouched(const Object *object)
{
    if (field_menu_wanted || !object->movement.acts_on_touch || event_running() || map_wanted
        || touch_state != TOUCH_NONE || object_number(object) < CHARACTERS) {
        return false;
    }
    for (Facing side = FACING_UP; side <= FACING_LEFT; side++) {
        TileStep step = direction_steps[DIRECTION_UP + side];
        u8 row = (u8)(object->tile.y + step.y) & layer1_mask_y;
        u8 column = (u8)(object->tile.x + step.x) & layer1_mask_x;
        u8 who = object_on_tile[row][column];

        if (who < CHARACTERS) {
            touch_object = object_number(object);
            touch_character = who;
            touch_side = side;
            touch_state = TOUCH_NOTED;
            return true;
        }
    }
    return false;
}

/* The way from the screen's middle to a tile, the shorter way round. */
static s8 way_to(u8 target, u8 middle)
{
    return (s8)(target - middle);
}

/* Sets the screen off to a tile: the longer way goes at two dots a frame, the shorter at the share of it that the ways
   have. A way of under two tiles both across and down is left alone. */
static void pan_to(MapPlace target)
{
    enum { FULL_SPEED = 0x200 };
    int across = way_to(target.x, map_layers[LAYER_1].middle.x);
    int down = way_to(target.y, map_layers[LAYER_1].middle.y);
    int size_x = across < 0 ? -across : across;
    int size_y = down < 0 ? -down : down;
    int speed_x = FULL_SPEED, speed_y = FULL_SPEED;

    /* The leader is held in the middle of his march: the screen must not go on without him. */
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        scroll_speed[layer] = (LayerSpeed){ 0, 0 };
    }
    pan_target_x = target.x;
    pan_target_y = target.y;
    if (size_x < 2 && size_y < 2) {
        return;
    }
    if (size_y < size_x) {
        speed_y = size_y * FULL_SPEED / size_x;
    } else {
        speed_x = size_x * FULL_SPEED / size_y;
    }
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        pan_speed[layer].x = (s16)(across < 0 ? -speed_x : speed_x);
        pan_speed[layer].y = (s16)(down < 0 ? -speed_y : speed_y);
    }
}

/*
 * @routine C0:73AC ObjectStartTouchEvent
 * WHAT IT DOES: Starts the event of an object that a character touched: the screen sets off towards the character, the
 * two turn to each other, and the object's event begins.
 * HOW: Waits, a frame at a time, until the leader stands on a whole tile. The character's party becomes the active one,
 * and all three are held still.
 */
void ObjectStartTouchEvent(void)
{
    Object *character = &objects[touch_character];
    Object *object = &objects[touch_object];

    if (touch_state != TOUCH_NOTED || !object_on_whole_tile(leader_object())) {
        return;
    }
    touch_state = TOUCH_STARTED;
    pan_to((MapPlace){ (u8)(character->x >> 12), (u8)(character->y >> 12) });

    character->look.facing_kept = character->facing;
    ObjectFace(character, (touch_side + 2) & 3);
    party_to_restore = game.party;
    game.party = character->state.party;
    hold(character);
    for (unsigned place = 1; place < PARTY_PLACES; place++) {
        party_objects[place] = OBJECT_NOBODY;
    }

    object->wait = 0;
    object->look.facing_kept = object->facing;
    ObjectFace(object, touch_side);
    hold(object);
    event_start(object->event);

    if (character != leader_object()) {
        hold(leader_object());
    }
    event_waits_for |= EVENT_WAITS_FOR_CAMERA;
    object_order_stale = true;
    MapNameCloseWindow();
}
