/* The earthquake, and the field's random numbers. */
#include "ff6.h"

/*
 * @routine C0:062E FieldRandom
 * WHAT IT DOES: Gives a random byte.
 * HOW: Steps through a table of 256 mixed bytes in ROM; the place in it is saved with the game.
 * WAITS: no.
 * Entry: what the accumulator holds; its high byte counts as pages of the
 * table and should be 0. Exit: the byte.
 */
u8 FieldRandom(u16 left)
{
    u8 next;

    inc8(field_random_index);
    next = rd8(field_random_index);
    return rd8(random_table + W(HI(left), next));
}

/*
 * @routine C0:0EA0 FieldShakeFrame
 * WHAT IT DOES: Shakes the picture for an earthquake, layer by layer or all of it.
 * HOW: The order at $074A holds the strength (bits 0 and 1), how long (bits 2 and 3) and what
 * shakes: layer 1, 2, 3 and the objects (bits 4 to 7). On odd frames the offset drops to three
 * quarters and nothing is moved. On even ones a new offset is thrown now and then: with a
 * length given, when a random byte has none of that length's bits, and it is again random, within
 * the strength. Without a length it is one full jolt, after which the strength is taken out
 * of the order. The offset is then given to each part that shakes.
 * WAITS: no.
 * Entry: what the accumulator holds; its high byte should be 0. Exit: nothing.
 */
void FieldShakeFrame(u16 left)
{
    enum { STRENGTH = 0x03, LENGTH = 0x0C, LAYER_1 = 0x10, LAYER_2 = 0x20, LAYER_3 = 0x40, OBJECTS = 0x80 };
    u8 strength;

    if (rd8(field_frame_count_2) & 1) {
        u16 none;

        wr8(WRMPYA, rd8(shake_offset));
        wr8(WRMPYB, 0xC0);
        wr8(shake_offset, rd8(RDMPYH));
        none = rd16(zero_word);
        wr16(shake_layer_1, none);
        wr16(shake_layer_2, none);
        wr16(shake_layer_3, none);
        wr16(shake_objects, none);
        return;
    }

    strength = rd8(shake_order) & STRENGTH;
    wr8(field_scratch_5, strength);
    if (strength != 0) {
        u8 length = (rd8(shake_order) & LENGTH) >> 2;

        if (length == 0) {
            wr8(shake_order, rd8(shake_order) & 0xFC);
            strength = rd8(field_scratch_5);
            wr8(shake_offset, rd8(shake_masks + W(HI(left), strength)));
        } else {
            u16 which = W(HI(left), length);
            u8 thrown = FieldRandom(which);

            if ((thrown & rd8(shake_masks + which)) == 0) {
                strength = rd8(field_scratch_5);
                which = W(HI(left), strength);
                thrown = FieldRandom(which);
                wr8(shake_offset, thrown & rd8(shake_masks + which));
            }
        }
    }

    wr8(shake_layer_1 + 1, 0);
    wr8(shake_layer_2 + 1, 0);
    wr8(shake_layer_3 + 1, 0);
    wr8(shake_objects + 1, 0);
    if (rd8(shake_order) & LAYER_1) {
        wr8(shake_layer_1, rd8(shake_offset));
    }
    if (rd8(shake_order) & LAYER_2) {
        wr8(shake_layer_2, rd8(shake_offset));
    }
    if (rd8(shake_order) & LAYER_3) {
        wr8(shake_layer_3, rd8(shake_offset));
    }
    if (rd8(shake_order) & OBJECTS) {
        wr8(shake_objects, rd8(shake_offset));
    }
}
