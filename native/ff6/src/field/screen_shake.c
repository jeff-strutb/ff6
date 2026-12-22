/* The earthquake, and the field's random numbers. */
#include "data/field_frame_tables.h"
#include "data/world_rides_tables.h"
#include "field/field_frame.h"
#include "field/field_objects.h"

Shake field_shake;

/*
 * @routine C0:062E FieldRandom
 * WHAT IT DOES: Gives a random byte.
 * HOW: Steps through a table of 256 numbers in a mixed order; the place in it is saved with the game.
 */
u8 FieldRandom(void)
{
    game.field_random++;                /* round after 256 */
    return random_table[game.field_random];
}

/* Takes the script's byte apart. What the last earthquake left of its movement stays until the next frame. */
void FieldShakeSet(u8 order)
{
    field_shake.strength = order & 3;
    field_shake.length = (order >> 2) & 3;
    for (unsigned layer = 0; layer < 3; layer++) {
        field_shake.shakes_layer[layer] = (order >> (4 + layer)) & 1;
    }
    field_shake.shakes_objects = order >> 7;
}

/* Every other frame a new throw may come: at random with a length, and once at full strength without. */
static void throw_offset(void)
{
    if (field_shake.strength == 0) {
        return;
    }
    if (field_shake.length == 0) {
        field_shake.offset = shake_masks[field_shake.strength];
        field_shake.strength = 0;
    } else if ((FieldRandom() & shake_masks[field_shake.length]) == 0) {
        field_shake.offset = FieldRandom() & shake_masks[field_shake.strength];
    }
}

/*
 * @routine C0:0EA0 FieldShakeFrame
 * WHAT IT DOES: Shakes the picture for an earthquake, layer by layer or all of it.
 * HOW: Every second frame the picture is in its place, and the offset drops to three quarters. In the frames between
 * a new offset may be thrown, and each part that shakes is moved by it. Without a length there is one full jolt, which
 * dies away.
 */
void FieldShakeFrame(void)
{
    bool moved = field_frame_count_2 % 2 == 0;

    if (moved) {
        throw_offset();
    } else {
        field_shake.offset = (u8)(field_shake.offset * 3 / 4);
    }
    for (unsigned layer = 0; layer < 3; layer++) {
        field_shake.layer[layer] = moved && field_shake.shakes_layer[layer] ? field_shake.offset : 0;
    }
    shake_objects = moved && field_shake.shakes_objects ? field_shake.offset : 0;
}
