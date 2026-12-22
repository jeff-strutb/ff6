/* object_sprite_slots.c: the 24 places among the sprites' tiles where objects have their pictures: who has which. */
#include "field/field_objects.h"

u8 tile_slot_objects[TILE_SLOTS];

/*
 * @routine C0:5592 ObjectTakeSlot
 * WHAT IT DOES: Gives an object the first free place. If there is none it takes the last from whoever has it.
 */
void ObjectTakeSlot(Object *object)
{
    u8 slot = 0;

    while (slot < TILE_SLOTS - 1 && tile_slot_objects[slot] != OBJECT_NOBODY) {
        slot++;
    }
    tile_slot_objects[slot] = object_number(object);
    object->tile_slot = slot;
}

/*
 * @routine C0:55B1 ObjectGiveUpSlot
 * WHAT IT DOES: Frees an object's place, unless another object has been given it since.
 */
void ObjectGiveUpSlot(const Object *object)
{
    if (tile_slot_objects[object->tile_slot] == object_number(object)) {
        tile_slot_objects[object->tile_slot] = OBJECT_NOBODY;
    }
}

/*
 * @routine C0:55C1 ObjectGiveSlotsAll
 * WHAT IT DOES: Hands out the places when a map opens: every object that is present gets the next one, until the
 * objects or the places run out.
 */
void ObjectGiveSlotsAll(void)
{
    u8 slot = 0;

    for (u8 n = 0; n < OBJECT_CAMERA && slot < TILE_SLOTS; n++) {
        if (objects[n].state.present) {
            tile_slot_objects[slot] = n;
            objects[n].tile_slot = slot;
            slot++;
        }
    }
}

/*
 * @routine C0:55EF ObjectFreeSlotsAll
 * WHAT IT DOES: Marks all places as free.
 */
static void ObjectFreeSlotsAll(void)
{
    for (unsigned slot = 0; slot < TILE_SLOTS; slot++) {
        tile_slot_objects[slot] = OBJECT_NOBODY;
    }
}

/*
 * @routine C0:560A ObjectResetForMap
 * WHAT IT DOES: Makes everything of the objects ready for a new map: nobody stands anywhere, the tiles all maps
 * share are there, and the places for pictures are free.
 */
void ObjectResetForMap(void)
{
    ObjectClearPlaceMap();
    FieldClearObjectTiles();
    FieldLoadCommonObjectTiles();
    ObjectFreeSlotsAll();
}
