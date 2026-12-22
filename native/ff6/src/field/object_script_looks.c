/* object_script_looks.c: object script commands for how an object looks and is shown. */
#include "field/field_map.h"
#include "field/field_objects.h"

/*
 * @routine C0:787B ObjectCmdWalkPicturesOn
 * WHAT IT DOES: Script command $C6: the object's pose changes while it walks.
 */
Object *ObjectCmdWalkPicturesOn(Object *object)
{
    object->look.walks = true;
    object->script++;
    return object;
}

/*
 * @routine C0:7886 ObjectCmdWalkPicturesOff
 * WHAT IT DOES: Script command $C7: the pose stays while it walks.
 */
Object *ObjectCmdWalkPicturesOff(Object *object)
{
    object->look.walks = false;
    object->script++;
    return object;
}

/*
 * @routine C0:7891 ObjectCmdSetLayer
 * WHAT IT DOES: Script command $C8: fixes how deep the object is drawn, whatever the ground; 0 lets the ground decide.
 */
Object *ObjectCmdSetLayer(Object *object)
{
    object->look.depth = (FixedDepth)object_operand(object, 1);
    object->script += 2;
    return object;
}

static Object *turn_to(Object *object, Facing facing)
{
    ObjectFace(object, facing);
    object->script++;
    return object;
}

/*
 * @routine C0:78AB ObjectCmdFaceUp
 * WHAT IT DOES: Script command $CC: the object turns up.
 */
Object *ObjectCmdFaceUp(Object *object)
{
    return turn_to(object, FACING_UP);
}

/*
 * @routine C0:78B7 ObjectCmdFaceRight
 * WHAT IT DOES: Script command $CD: the object turns right.
 */
Object *ObjectCmdFaceRight(Object *object)
{
    return turn_to(object, FACING_RIGHT);
}

/*
 * @routine C0:78C4 ObjectCmdFaceDown
 * WHAT IT DOES: Script command $CE: the object turns down.
 */
Object *ObjectCmdFaceDown(Object *object)
{
    return turn_to(object, FACING_DOWN);
}

/*
 * @routine C0:78D1 ObjectCmdFaceLeft
 * WHAT IT DOES: Script command $CF: the object turns left.
 */
Object *ObjectCmdFaceLeft(Object *object)
{
    return turn_to(object, FACING_LEFT);
}

/*
 * @routine C0:78DE ObjectCmdShow
 * WHAT IT DOES: Script command $D0: shows the object, as deep as the ground says again. A character is shown in the
 * saved game too.
 */
Object *ObjectCmdShow(Object *object)
{
    if (!object->state.shown) {
        object->state.shown = true;
        object->placed_by_script = true;
        object->look.depth = DEPTH_BY_GROUND;
        ObjectMiddleLayer(object);
        if (object_number(object) < CHARACTERS) {
            game.places[object_number(object)].shown = true;
        }
    }
    object->script++;
    return object;
}

/*
 * @routine C0:7928 ObjectCmdHide
 * WHAT IT DOES: Script command $D1: hides the object, which then moves by nothing and stands on no tile. A character is
 * hidden in the saved game too.
 */
Object *ObjectCmdHide(Object *object)
{
    object->state.shown = false;
    object->movement_kept = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
    object->movement.mover = MOVED_BY_NOTHING;
    object_leave_tile(object);
    if (object_number(object) < CHARACTERS) {
        game.places[object_number(object)].shown = false;
    }
    object->script++;
    return object;
}

/*
 * @routine C0:7A05 ObjectCmdSetVehicle
 * WHAT IT DOES: Script command $C9: puts the object on a vehicle, with its rider shown or not, or takes it
 * off.
 */
Object *ObjectCmdSetVehicle(Object *object)
{
    u8 order = object_operand(object, 1);

    object->look.vehicle = (Vehicle)(order >> 5 & 3);
    object->look.rider_shown = order >> 7;
    object->script += 2;
    return object;
}
