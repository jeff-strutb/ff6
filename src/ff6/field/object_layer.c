/* Which layer a map object is drawn in: before or behind the parts of the map it walks through. */
#include "ff6.h"

/* Bits 4 and 5 of $0880 (the upper half) and $0881 (the lower half) are the sprite's layer. */
enum { LAYER = 0x30, MIDDLE = 0x20, FRONT = 0x30 };

/* The first byte of a kind of ground. */
enum { CLOSED = 0xF7, BRIDGE = 0x04, UPPER_FRONT = 0x08, LOWER_FRONT = 0x10 };

static void to_front(u32 half)
{
    set8(half, FRONT);
}

static void to_middle(u32 half)
{
    wr8(half, (rd8(half) & (u8)~LAYER) | MIDDLE);
}

/*
 * @routine C0:7C2D ObjectRaiseLayer
 * WHAT IT DOES: Brings an object to the front layer where the ground it stands on asks for it.
 * HOW: A layer fixed at bits 1 and 2 of $0868 goes first. Else the ground's byte at $7600
 * decides: $F7 or bit 2 puts both halves in the middle, bit 3 brings the upper half to
 * the front, bit 4 the lower one. Nothing is lowered by the last two; that is
 * ObjectLowerLayer's part, called when a step begins.
 * WAITS: no.
 * Entry: A, whose high byte is part of the ground's index (0 in the game), and the object.
 * Exit: nothing.
 */
void ObjectRaiseLayer(u16 a, u16 object)
{
    u8 fixed = rd8(object_look + object) & 0x06;
    u8 ground;
    u16 kind;

    if (fixed != 0) {
        ObjectFixedLayer(fixed, object);
        return;
    }
    kind = W(HI(a), rd8(layer1_layout + rd16(object_tile_x + object)));
    ground = rd8(tile_floors + kind);
    if (ground == CLOSED || (ground & BRIDGE)) {
        ObjectMiddleLayer(object);
        return;
    }
    if (rd8(tile_floors + kind) & UPPER_FRONT) {
        to_front(object_upper_attributes + object);
    }
    if (rd8(tile_floors + kind) & LOWER_FRONT) {
        to_front(object_lower_attributes + object);
    }
}

/*
 * @routine C0:7C69 ObjectFixedLayer
 * WHAT IT DOES: Puts an object in the layer that was fixed for it.
 * HOW: 2 brings the upper half to the front and the lower to the middle, 4 brings both to
 * the front, 6 puts both in the middle.
 * WAITS: no.
 * Entry: bits 1 and 2 of $0868, and the object. Exit: nothing.
 */
void ObjectFixedLayer(u8 fixed, u16 object)
{
    switch (fixed >> 1) {
    case 1:
        to_front(object_upper_attributes + object);
        to_middle(object_lower_attributes + object);
        break;
    case 2:
        to_front(object_upper_attributes + object);
        to_front(object_lower_attributes + object);
        break;
    default:
        ObjectMiddleLayer(object);
        break;
    }
}

/*
 * @routine C0:7C94 ObjectMiddleLayer
 * WHAT IT DOES: Puts both halves of an object in the middle layer.
 * HOW: Bits 4 and 5 of $0880 and $0881 become 2.
 * WAITS: no.
 * Entry: the object. Exit: nothing.
 */
void ObjectMiddleLayer(u16 object)
{
    to_middle(object_upper_attributes + object);
    to_middle(object_lower_attributes + object);
}

/*
 * @routine C0:7CA9 ObjectLowerLayer
 * WHAT IT DOES: Puts an object back in the middle layer where the ground ahead does not ask
 * for the front one.
 * HOW: The counterpart of ObjectRaiseLayer, for the tile a step leads to: each half whose
 * bit (3 the upper, 4 the lower) is not set goes to the middle.
 * WAITS: no.
 * Entry: the kind of ground, and the object. Exit: nothing.
 */
void ObjectLowerLayer(u16 kind, u16 object)
{
    u8 fixed = rd8(object_look + object) & 0x06;
    u8 ground;

    if (fixed != 0) {
        ObjectFixedLayer(fixed, object);
        return;
    }
    ground = rd8(tile_floors + kind);
    if (ground == CLOSED || (ground & BRIDGE)) {
        ObjectMiddleLayer(object);
        return;
    }
    if (!(rd8(tile_floors + kind) & UPPER_FRONT)) {
        to_middle(object_upper_attributes + object);
    }
    if (!(rd8(tile_floors + kind) & LOWER_FRONT)) {
        to_middle(object_lower_attributes + object);
    }
}
