/* Drawing the objects that are one sprite with a picture of their own. */
#include "ff6.h"

/* A group of sprites: where its next free slot is kept, its four bytes to a
   sprite, and its part of the table of high bits. */
struct sprite_group {
    u32 slot;
    u32 column;
    u32 row;
    u32 tile;
    u32 high_bits;
};

static const struct sprite_group MIDDLE_GROUP = { middle_sprite_slot, sprite_table + 64, sprite_table + 65, sprite_table + 66, (sprite_high_bits + 4) };
static const struct sprite_group FRONT_GROUP = { front_sprite_slot, sprite_table, sprite_table + 1, sprite_table + 2, sprite_high_bits };
static const struct sprite_group BACK_GROUP = { back_sprite_slot, sprite_table + 448, sprite_table + 449, sprite_table + 450, (sprite_high_bits + 28) };

/* Takes the group's next slot and puts the sprite there: column $1E, row $22,
   tile and attributes $1A. */
static void add_sprite(const struct sprite_group *group, u16 object)
{
    u16 slot = (u16)(rd16(group->slot) - 4);
    wr16(group->slot, slot);
    wr16(group->tile + slot, rd16(field_scratch_1));

    u8 size_bit = 0;
    if (rd8(object_movement + object) & 0x20) {
        size_bit = (u8)(rd8(sprite_ninth_bit + slot) << 1);
    }
    wr8(field_scratch_2, size_bit);
    wr8(group->column + slot, rd8(field_scratch_3));
    wr8(group->row + slot, rd8(field_scratch_5));

    u16 at = rd8(sprite_high_byte + slot);
    bool past_edge = rd8(field_scratch_3 + 1) & 1;
    u8 bits = rd8(group->high_bits + at);
    bits &= rd8(sprite_high_clear + slot);
    if (past_edge) {
        bits |= rd8(sprite_ninth_bit + slot);
    }
    bits |= rd8(field_scratch_2);
    wr8(group->high_bits + at, bits);
}

/* The object's place on the screen against one map layer: row to $22, bottom
   to $26, column to $1E, moved by the shift at $20 and $24. */
static void place_on_screen(u16 object, u32 scroll_column, u32 scroll_row)
{
    u16 row = rd16(object_y + object);
    row = (u16)(row + rd16(field_scratch_6));
    row = (u16)(row - rd16(scroll_row) - 1);
    row = (u16)(row - rd16(shake_objects));
    row = (u16)(row - rd16(object_height + object));
    row = (u16)(row - 8);
    wr16(field_scratch_5, row);
    wr16(field_scratch_7, (u16)(row + 0x20));

    u16 column = rd16(object_x + object);
    column = (u16)(column - rd16(scroll_column));
    column = (u16)(column + rd16(field_scratch_4));
    wr16(field_scratch_3, (u16)(column + 8));
}

/*
 * @routine C0:64F5 ObjectDrawSpecial
 * WHAT IT DOES: Draws an object that is a single sprite of its own, small or
 * large, with up to four pictures shown in turn.
 * HOW: The object's shift byte ($088A) moves the sprite across, or down if bit 0
 * of $088B is set. If bit 1 of $088B is set the sprite rides on another object,
 * whose number less 16 is in the low five bits, and the top three bits shift it in
 * steps of 16 pixels; otherwise it stands at its own place and they shift it in
 * steps of 2. Bit 7 of $087C ties it to the second map layer instead of the
 * first. The picture is the frame counter, slowed by the object's speed bits and
 * masked by its number of pictures; it is doubled, twice for a large sprite, and
 * added to twice the object's first tile. Bits 6 and 7 of $088C pick one of three
 * sprite groups.
 * WAITS: no.
 * Entry: a, only its high byte counts (high byte of the other object's index);
 * the object's offset. Exit: as the next object's drawing leaves it.
 */
u16 ObjectDrawSpecial(u16 a, u16 object)
{
    enum { RIDES_ON_ANOTHER = 0x02, SHIFTED_DOWN = 0x01, LARGE = 0x20 };

    u16 zero = rd16(zero_word);
    wr16(field_scratch_6, zero);
    wr16(field_scratch_4, zero);
    wr8(field_scratch_1, rd8(object_movement + object));

    u16 carrier = object;
    if (rd8(object_event + 2 + object) & RIDES_ON_ANOTHER) {
        u32 shift = rd8(object_event + 2 + object) & SHIFTED_DOWN ? field_scratch_6 : field_scratch_4;
        wr8(shift, (rd8(object_event + 1 + object) & 0xE0) >> 1);
        u8 number = (u8)((rd8(object_event + 1 + object) & 0x1F) + 0x10);
        carrier = rd16(object_offsets + W(HI(a), number << 1));
    } else {
        u32 shift = rd8(object_event + 2 + object) & SHIFTED_DOWN ? field_scratch_6 : field_scratch_4;
        wr8(shift, (rd8(object_event + 1 + object) & 0xE0) >> 4);
    }

    if (rd8(field_scratch_1) & 0x80) {
        place_on_screen(carrier, layer2_scroll_x, layer2_scroll_y);
    } else {
        place_on_screen(carrier, layer1_scroll_x, layer1_scroll_y);
    }

    u16 column = rd16(field_scratch_3);
    if (column < 0xFFE0 && column >= 0x100) {
        return SpriteBuildLoopEnd();
    }
    if (rd8(field_scratch_7 + 1) != 0) {
        return SpriteBuildLoopEnd();
    }

    /* Bit 0 of the flags mirrors the sprite; its tiles are in the second page. */
    u8 attributes = rd8(object_look + object) & 1 ? 0x40 : 0;
    attributes |= 0x01;
    attributes |= rd8(object_upper_attributes + object);
    wr8(field_scratch_1 + 1, attributes);

    u8 slowness = (rd8(object_look + object) & 0x60) >> 5;
    wr8(field_scratch_1, rd8(field_frame_count) >> 2 >> slowness);
    u8 pictures = (rd8(object_draw_flags + object) & 0x18) >> 3;
    u8 picture = rd8(field_scratch_1);
    picture &= rd8(special_picture_masks + pictures);
    wr8(field_scratch_1, (u8)(picture << 1));
    if (rd8(object_movement + object) & LARGE) {
        wr8(field_scratch_1, (u8)(rd8(field_scratch_1) << 1));
    }
    u8 tile = (u8)(rd8(object_event + object) << 1);
    wr8(field_scratch_1, (u8)(tile + rd8(field_scratch_1)));

    switch (rd8(object_draw_flags + object) & 0xC0) {
    case 0x00:
        add_sprite(&MIDDLE_GROUP, object);
        break;
    case 0x40:
        add_sprite(&FRONT_GROUP, object);
        break;
    default:
        add_sprite(&BACK_GROUP, object);
        break;
    }
    return SpriteBuildLoopEnd();
}
