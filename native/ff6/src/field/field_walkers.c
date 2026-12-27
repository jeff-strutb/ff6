/* field_walkers.c: somebody on his rounds, for the scenes that are played as Kefka (tools/convert/kefka_chapter.py).
 *
 * A script counts steps from wherever its object stands. Rounds go by the map instead: they have two ends. So the order
 * can be given again at any time, as when the map is opened again, and nothing is out of place.
 */
#include "field/field_map.h"
#include "field/field_walkers.h"

typedef struct Rounds {
    u8 object;                          /* 0: nobody */
    u8 left, right;                     /* columns */
    u8 rest_left, rest_right;           /* turns of four frames */
    Facing looks;                       /* at the right end; at the left one he looks on */
    bool rested;                        /* at the end where he is */
} Rounds;
enum { ALL_ROUNDS = 4 };

static Rounds rounds[ALL_ROUNDS];

static Rounds *rounds_of(u8 object)
{
    for (unsigned n = 0; n < ALL_ROUNDS; n++) {
        if (rounds[n].object == object) {
            return &rounds[n];
        }
    }
    return NULL;
}

static void step(Object *object, Facing way)
{
    enum { WALKING = 2 };

    object->facing = way;
    object->direction = (Direction)(DIRECTION_UP + way);
    object->speed = WALKING;
    object->steps_left = 1;
    ObjectWalkOn(object);
}

/* He has come to an end of his rounds with this turn, and stands. */
static void rest_there(Object *object, Rounds *his, Facing looks, u8 turns)
{
    his->rested = true;
    object_stop(object);
    ObjectFace(object, looks);
    object->wait = turns;
}

void ObjectWalkRounds(Object *object)
{
    Rounds *his = rounds_of(object_number(object));
    Facing way = object->facing;

    if (object->wait != 0) {
        object->wait--;
        return;
    }
    if (his == NULL) {
        object_stop(object);
        return;
    }
    if (object->tile.x <= his->left) {
        if (!his->rested) {
            rest_there(object, his, FACING_LEFT, his->rest_left);
            return;
        }
        way = FACING_RIGHT;
    } else if (object->tile.x >= his->right) {
        if (!his->rested) {
            rest_there(object, his, his->looks, his->rest_right);
            return;
        }
        way = FACING_LEFT;
    } else {
        his->rested = false;
        way = way == FACING_RIGHT ? FACING_RIGHT : FACING_LEFT;
    }
    step(object, way);
}

/* Event command 0xFC: somebody of the map goes on his rounds. The operands are his number, the columns of the two ends,
   how many turns he rests at the one and at the other, and where he looks at the right one. */
EventTurn EventObjectRounds(const u8 *operand)
{
    enum { COMMAND_LENGTH = 7 };
    Object *object = &objects[operand[0]];
    Rounds *his = rounds_of(operand[0]);

    if (his == NULL) {
        his = rounds_of(0);
    }
    if (his != NULL) {
        *his = (Rounds){ operand[0], operand[1], operand[2], operand[3], operand[4], (Facing)operand[5], false };
        object->movement.mover = MOVED_BY_ROUNDS;
        object->steps_left = 0;
        object->wait = 0;
    }
    return EventNextCommand(COMMAND_LENGTH);
}
