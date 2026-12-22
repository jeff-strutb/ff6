/* The 24 places in video RAM where objects have their pictures: who has which. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 41,
    NO_OBJECT = 0x07B0,         /* one past the last object: the place is free */
    SLOTS_END = 0x30            /* 24 places of two bytes */
};

/*
 * @routine C0:5592 ObjectTakeSlot
 * WHAT IT DOES: Gives an object the first free picture place.
 * HOW: Looks through the first 23. If none is free it takes the 24th from
 * whoever has it.
 * WAITS: no.
 * Entry: Y the object. Exit: A twice the place's number, also at $088F.
 */
u16 ObjectTakeSlot(u16 y)
{
    u16 slot;

    for (slot = rd16(zero_word); slot != SLOTS_END - 2; slot = (u16)(slot + 2)) {
        if (rd16(tile_slot_objects + slot) == NO_OBJECT) {
            break;
        }
    }
    wr16(tile_slot_objects + slot, y);
    wr8(object_tile_slot + y, LO(slot));
    return LO(slot);
}

/*
 * @routine C0:55B1 ObjectGiveUpSlot
 * WHAT IT DOES: Frees an object's picture place.
 * HOW: The place's number is at $088F.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the index and is 0 in the game; Y
 * the object. Exit: A 0.
 */
u16 ObjectGiveUpSlot(u16 a, u16 y)
{
    u16 slot = W(HI(a), rd8(object_tile_slot + y));

    wr16(tile_slot_objects + slot, NO_OBJECT);
    return 0;
}

/*
 * @routine C0:55C1 ObjectGiveSlotsAll
 * WHAT IT DOES: Hands out the picture places when a map starts.
 * HOW: Every object that is there ($40 in $0867) gets the next one, in order,
 * until the objects or the 24 places run out.
 * WAITS: no.
 * Entry: nothing. Exit: A 0, or $2E when all the places are taken.
 */
u16 ObjectGiveSlotsAll(void)
{
    u16 object = rd16(zero_word);
    u16 slot = object;

    do {
        if (rd8(object_flags + object) & 0x40) {
            wr16(tile_slot_objects + slot, object);
            wr8(object_tile_slot + object, LO(slot));
            slot = (u16)(slot + 2);
            if (slot == SLOTS_END) {
                return LO(slot - 2);
            }
        }
        object = (u16)(object + OBJECT_SIZE);
    } while (object != NO_OBJECT);
    return 0;
}

/*
 * @routine C0:55EF ObjectFreeSlotsAll
 * WHAT IT DOES: Marks all 24 picture places as free.
 * HOW: Also clears the three bytes from $48, where the transfer of pictures
 * keeps the place it is at.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 ObjectFreeSlotsAll(void)
{
    u16 slot;

    wr16(tile_slot_sent, 0);
    wr16(tile_slot_sent + 1, 0);
    for (slot = rd16(zero_word); slot != SLOTS_END; slot = (u16)(slot + 2)) {
        wr16(tile_slot_objects + slot, NO_OBJECT);
    }
    return 0;
}

/*
 * @routine C0:560A ObjectResetForMap
 * WHAT IT DOES: Makes the objects' memory ready for a new map.
 * HOW: Empties the map of who stands where, clears and loads the tiles in
 * video RAM, and frees the picture places.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 ObjectResetForMap(void)
{
    ObjectClearPlaceMap();
    FieldClearObjectTiles();
    FieldLoadCommonObjectTiles();
    return ObjectFreeSlotsAll();
}
