/* Drawing somebody who rides: the walking armor, the raft and the chocobo. */
#include "ff6.h"

/*
 * Each vehicle takes three sprites in the group at $0340 and three in the
 * group at $0400, both at the same slot, which steps down by 12 bytes in
 * middle_sprite_slot. A sprite is four bytes: left edge, top edge, tile, attributes
 * (tile and attributes are written as one word where a table has both).
 *
 * Scratch places the three share:
 *   $1A rider's tile     $1C tile of the rider's lower half
 *   $1E and $20 columns  $22 rider's row, $24 upper row, $26 lower row
 *   $2A the column being placed; bit 0 of $2B is its ninth bit
 */

enum {
    SLOT_BYTES = 12,        /* three sprites of four bytes */
    HIDDEN_ROW = 0xEF,      /* a sprite with this top edge is below the picture */
    PALETTE_BITS = 0x0E,
    OVER_MAP = 0x20,        /* attributes: priority 2 */
    OVER_MAP_MIRRORED = 0x60,
    FACING_UP = 0,
    FACING_RIGHT = 1,
    FACING_DOWN = 2
};

/* Where the object's left edge is on the screen. */
static u16 screen_column(u16 object)
{
    u16 column = rd16(object_x + object);
    return (u16)(column - rd16(layer1_scroll_x));
}

/*
 * Works out the three rows and says whether any of the vehicle is on the
 * screen from top to bottom. The borrow of each step goes into the next.
 */
static bool place_rows(u16 object, u16 rider_rise, u16 height)
{
    u16 row = rd16(object_y + object);
    row = (u16)(row - rd16(layer1_scroll_y) - 1);
    row = (u16)(row - rd16(shake_objects));

    bool carry = true;
    row = sub16(row, 8, &carry);
    wr16(field_scratch_7, row);
    row = sub16(row, 0x10, &carry);
    wr16(field_scratch_6, row);
    row = sub16(row, rider_rise, &carry);
    wr16(field_scratch_5, row);
    return HI(row + height) == 0;
}

/* True when the column at $1E leaves the vehicle outside the picture. */
static bool beside_screen(void)
{
    u16 column = rd16(field_scratch_3);
    return column >= 0x120 && column < 0xFFE0;
}

static void take_slot(void)
{
    wr16(middle_sprite_slot, (u16)(rd16(middle_sprite_slot) - SLOT_BYTES));
}

/* Notes a column for the ninth-bit routines and hands back its low byte. */
static u8 note_column(u16 column)
{
    wr16(field_scratch_pointer, column);
    return rd8(field_scratch_pointer);
}

static void upper_column(u16 slot, u8 column)
{
    wr8(sprite_table + 64 + slot, column);
    ObjectSetNinthBitUpper(column, slot);
}

static void lower_column(u16 slot, u8 column)
{
    wr8(sprite_table + 256 + slot, column);
    ObjectSetNinthBitLower(column, slot);
}

/* How far the object is along the way it moves: its place across, or its
   place down when it has no speed across. */
static u8 travelled(u16 object)
{
    if (rd16(object_speed_x + object) != 0) {
        return rd8(object_x + object);
    }
    return rd8(object_y + object);
}

/* The rider's attributes: only facing right is mirrored. */
static u8 rider_attributes(u16 object)
{
    u8 facing = rd8(object_facing + object);
    u8 palette = rd8(object_lower_attributes + object) & PALETTE_BITS;
    return palette | (facing == FACING_RIGHT ? OVER_MAP_MIRRORED : OVER_MAP);
}

static bool rider_shown(u16 object)
{
    return (rd8(object_look + object) & 0x80) != 0;
}

static void copy_word(u32 to, u32 from)
{
    wr16(to, rd16(from));
}

/*
 * @routine C0:5D57 ObjectDrawWalkingArmor
 * WHAT IT DOES: Draws an object that rides in a suit of walking armor: the
 * rider's upper half and the four quarters of the machine.
 * HOW: Leaves the object out if it is off the screen. The machine's tiles come
 * from four tables, eight bytes to a facing, two to a step; the step is the
 * place along the way it walks, in units of 8 pixels, so the legs keep time with
 * the ground. The rider bobs one pixel on every other 8. The rider is sent below
 * the picture if bit 7 of the object's second flag byte is clear. The sixth
 * sprite of the slot is not used and is hidden.
 * WAITS: no.
 * Entry: a, only its high byte counts (it is the high byte of a table index);
 * the object's offset. Exit: as the next object's drawing leaves it.
 */
u16 ObjectDrawWalkingArmor(u16 a, u16 object)
{
    u16 tile_row = W(HI(a), rd8(object_tile_slot + object));
    wr8(field_scratch_1, rd8(tile_slot_tiles + tile_row));

    u16 left = screen_column(object);
    wr16(field_scratch_3, left);
    wr16(field_scratch_4, (u16)(left + 0x10));
    if (!place_rows(object, 6, 0x1E)) {
        return SpriteBuildLoopEnd();
    }
    if (beside_screen()) {
        return SpriteBuildLoopEnd();
    }
    take_slot();

    /* The columns: the rider in the middle, the machine's quarters around. */
    u16 slot = rd16(middle_sprite_slot);
    upper_column(slot, note_column((u16)(rd16(field_scratch_3) + 8)));
    upper_column((u16)(slot + 4), note_column(rd16(field_scratch_3)));
    upper_column((u16)(slot + 8), note_column(rd16(field_scratch_4)));
    slot = rd16(middle_sprite_slot);
    lower_column(slot, note_column(rd16(field_scratch_3)));
    lower_column((u16)(slot + 4), note_column(rd16(field_scratch_4)));

    slot = rd16(middle_sprite_slot);
    u8 row = rd8(field_scratch_6);
    wr8(sprite_table + 69 + slot, row);
    wr8(sprite_table + 73 + slot, row);
    row = rd8(field_scratch_7);
    wr8(sprite_table + 257 + slot, row);
    wr8(sprite_table + 261 + slot, row);

    object = rd16(current_object);
    u8 attributes = rider_attributes(object);
    slot = rd16(middle_sprite_slot);
    wr8(sprite_table + 67 + slot, attributes);
    wr8(sprite_table + 66 + slot, rd8(field_scratch_1));

    object = rd16(current_object);
    wr8(field_scratch_1, (u8)(rd8(object_facing + object) << 3));
    u8 step = travelled(object) >> 2;
    wr8(field_scratch_1 + 1, step);
    u16 picture = (u8)((step & 6) + rd8(field_scratch_1));

    slot = rd16(middle_sprite_slot);
    u8 bob = rd8(field_scratch_1 + 1) >> 1 & 1;
    wr8(sprite_table + 65 + slot, (u8)(bob + rd8(field_scratch_5)));
    copy_word(sprite_table + 70 + slot, armor_upper_left_tiles + picture);
    copy_word(sprite_table + 74 + slot, armor_upper_right_tiles + picture);
    copy_word(sprite_table + 258 + slot, armor_lower_left_tiles + picture);
    copy_word(sprite_table + 262 + slot, armor_lower_right_tiles + picture);
    wr8(sprite_table + 265 + slot, HIDDEN_ROW);

    if (!rider_shown(rd16(current_object))) {
        wr8(sprite_table + 65 + rd16(middle_sprite_slot), HIDDEN_ROW);
    }
    return SpriteBuildLoopEnd();
}

/*
 * @routine C0:5F36 ObjectDrawRaft
 * WHAT IT DOES: Draws an object that rides on the raft: the rider's two halves
 * and the four quarters of the raft.
 * HOW: As the walking armor, but the whole rider stands on the raft and
 * the four tables have one picture to a facing; nothing moves with the way gone.
 * The rider's halves are sent below the picture if bit 7 of the object's second
 * flag byte is clear.
 * WAITS: no.
 * Entry: a, only its high byte counts; the object's offset. Exit: as the next
 * object's drawing leaves it.
 */
u16 ObjectDrawRaft(u16 a, u16 object)
{
    u16 tile_row = W(HI(a), rd8(object_tile_slot + object));
    wr8(field_scratch_1, rd8(tile_slot_tiles + tile_row));

    u16 left = screen_column(object);
    wr16(field_scratch_3, left);
    wr16(field_scratch_4, (u16)(left + 0x10));
    if (!place_rows(object, 8, 0x1E)) {
        return SpriteBuildLoopEnd();
    }
    if (beside_screen()) {
        return SpriteBuildLoopEnd();
    }
    take_slot();

    u16 slot = rd16(middle_sprite_slot);
    upper_column(slot, note_column((u16)(rd16(field_scratch_3) + 8)));
    upper_column((u16)(slot + 4), note_column((u16)(rd16(field_scratch_3) + 8)));
    upper_column((u16)(slot + 8), note_column(rd16(field_scratch_3)));
    slot = rd16(middle_sprite_slot);
    lower_column(slot, note_column(rd16(field_scratch_4)));
    lower_column((u16)(slot + 4), note_column(rd16(field_scratch_3)));
    lower_column((u16)(slot + 8), note_column(rd16(field_scratch_4)));

    slot = rd16(middle_sprite_slot);
    u8 row = rd8(field_scratch_6);
    wr8(sprite_table + 73 + slot, row);
    wr8(sprite_table + 257 + slot, row);
    row = rd8(field_scratch_7);
    wr8(sprite_table + 261 + slot, row);
    wr8(sprite_table + 265 + slot, row);

    object = rd16(current_object);
    u8 attributes = rider_attributes(object);
    slot = rd16(middle_sprite_slot);
    wr8(sprite_table + 67 + slot, attributes);
    wr8(sprite_table + 71 + slot, attributes);
    u8 tile = rd8(field_scratch_1);
    wr8(sprite_table + 66 + slot, tile);
    wr8(sprite_table + 70 + slot, (u8)(tile + 2));

    object = rd16(current_object);
    u16 picture = (u8)(rd8(object_facing + object) << 1);
    slot = rd16(middle_sprite_slot);
    row = rd8(field_scratch_5);
    wr8(sprite_table + 65 + slot, row);
    wr8(sprite_table + 69 + slot, (u8)(row + 0x10));
    copy_word(sprite_table + 74 + slot, raft_upper_left_tiles + picture);
    copy_word(sprite_table + 258 + slot, raft_upper_right_tiles + picture);
    copy_word(sprite_table + 262 + slot, raft_lower_left_tiles + picture);
    copy_word(sprite_table + 266 + slot, raft_lower_right_tiles + picture);

    if (!rider_shown(rd16(current_object))) {
        slot = rd16(middle_sprite_slot);
        wr8(sprite_table + 65 + slot, HIDDEN_ROW);
        wr8(sprite_table + 69 + slot, HIDDEN_ROW);
    }
    return SpriteBuildLoopEnd();
}

/* The tables of a chocobo seen from behind or from the front, each with one
   word for each of the four steps. */
struct lengthwise_tables {
    u32 sway_column;        /* the small piece, from the middle column */
    u32 sway_row;           /* and from the upper row */
    u32 rider_row;          /* the rider's bob */
    u32 sway_tile;
    u32 rider_attributes;
    u32 upper_tile;
    u32 lower_tile;
};

static const struct lengthwise_tables CHOCOBO_BEHIND = {
    chocobo_behind_sway_x, chocobo_behind_sway_y, chocobo_behind_bob, chocobo_behind_sway_tiles, chocobo_behind_rider_attributes, chocobo_behind_upper_tiles, chocobo_behind_lower_tiles
};
static const struct lengthwise_tables CHOCOBO_FRONT = {
    chocobo_front_sway_x, chocobo_front_sway_y, chocobo_front_bob, chocobo_front_sway_tiles, chocobo_front_rider_attributes, chocobo_front_upper_tiles, chocobo_front_lower_tiles
};

/* A chocobo going up or down: one column wide, with a small piece that sways,
   the rider's upper half, and the bird's two halves. */
static void draw_chocobo_lengthwise(const struct lengthwise_tables *tables, u16 step)
{
    u16 slot = rd16(middle_sprite_slot);
    u16 column = rd16(field_scratch_3);
    column = (u16)(column + rd16(tables->sway_column + step));
    wr16(field_scratch_pointer, column);
    wr8(sprite_table + 64 + slot, LO(column));
    ObjectSetNinthBitUpper(0, slot);
    u8 row = rd8(field_scratch_6);
    row = (u8)(row + rd8(tables->sway_row + step));
    wr8(sprite_table + 65 + slot, row);
    copy_word(sprite_table + 66 + slot, tables->sway_tile + step);
    copy_word(sprite_table + 74 + slot, tables->upper_tile + step);
    copy_word(sprite_table + 258 + slot, tables->lower_tile + step);

    u8 attributes = rd8(object_lower_attributes + rd16(current_object)) & PALETTE_BITS;
    attributes |= rd8(tables->rider_attributes + step);
    slot = rd16(middle_sprite_slot);
    wr8(sprite_table + 71 + slot, attributes);
    wr8(sprite_table + 70 + slot, rd8(field_scratch_1));

    u8 middle = rd8(field_scratch_3);
    wr8(sprite_table + 68 + slot, middle);
    wr8(sprite_table + 72 + slot, middle);
    wr8(sprite_table + 256 + slot, middle);
    row = rd8(field_scratch_5);
    row = (u8)(row + rd8(tables->rider_row + step));
    wr8(sprite_table + 69 + slot, row);
    wr8(sprite_table + 73 + slot, rd8(field_scratch_6));
    wr8(sprite_table + 257 + slot, rd8(field_scratch_7));
    wr8(sprite_table + 261 + slot, HIDDEN_ROW);
    wr8(sprite_table + 265 + slot, HIDDEN_ROW);

    if (!rider_shown(rd16(current_object))) {
        wr8(sprite_table + 69 + rd16(middle_sprite_slot), HIDDEN_ROW);
    }
}

/* The tables of a chocobo seen from the side: the tiles of its quarters, one
   word for each of the four steps. */
struct sideways_tables {
    u32 upper_right;
    u32 upper_left;
    u32 lower_right;
    u32 lower_left;
};

static const struct sideways_tables CHOCOBO_RIGHT = { chocobo_right_upper_right_tiles, chocobo_right_upper_left_tiles, chocobo_right_lower_right_tiles, chocobo_right_lower_left_tiles };
static const struct sideways_tables CHOCOBO_LEFT = { chocobo_left_upper_right_tiles, chocobo_left_upper_left_tiles, chocobo_left_lower_right_tiles, chocobo_left_lower_left_tiles };

/* A chocobo going left or right: the rider's two halves, set back a little
   from the middle, and the bird's four quarters. */
static void draw_chocobo_sideways(const struct sideways_tables *tables, u16 step, u16 rider_shift,
                                  u8 rider_look)
{
    u16 slot = rd16(middle_sprite_slot);
    u8 column = note_column((u16)(rd16(field_scratch_3) + rider_shift));
    upper_column(slot, column);
    upper_column((u16)(slot + 4), column);
    column = note_column((u16)(rd16(field_scratch_4) + 0x10));
    upper_column((u16)(slot + 8), column);
    slot = rd16(middle_sprite_slot);
    lower_column(slot, column);
    column = note_column(rd16(field_scratch_4));
    lower_column((u16)(slot + 4), column);
    lower_column((u16)(slot + 8), column);

    slot = rd16(middle_sprite_slot);
    u8 row = rd8(field_scratch_5);
    row = (u8)(row + rd8(chocobo_side_bob + step));
    wr8(sprite_table + 65 + slot, row);
    wr8(sprite_table + 69 + slot, (u8)(row + 0x10));

    u8 attributes = (rd8(object_lower_attributes + rd16(current_object)) & PALETTE_BITS) | rider_look;
    slot = rd16(middle_sprite_slot);
    wr8(sprite_table + 67 + slot, attributes);
    wr8(sprite_table + 71 + slot, attributes);
    wr8(sprite_table + 66 + slot, rd8(field_scratch_1));
    wr8(sprite_table + 70 + slot, rd8(field_scratch_2));

    row = rd8(field_scratch_6);
    wr8(sprite_table + 73 + slot, row);
    wr8(sprite_table + 265 + slot, row);
    row = (u8)(row + 0x10);
    wr8(sprite_table + 257 + slot, row);
    wr8(sprite_table + 261 + slot, row);
    copy_word(sprite_table + 74 + slot, tables->upper_right + step);
    copy_word(sprite_table + 266 + slot, tables->upper_left + step);
    copy_word(sprite_table + 258 + slot, tables->lower_right + step);
    copy_word(sprite_table + 262 + slot, tables->lower_left + step);

    if (!rider_shown(rd16(current_object))) {
        slot = rd16(middle_sprite_slot);
        wr8(sprite_table + 65 + slot, HIDDEN_ROW);
        wr8(sprite_table + 69 + slot, HIDDEN_ROW);
    }
}

/*
 * @routine C0:60BA ObjectDrawChocobo
 * WHAT IT DOES: Draws an object that rides a chocobo.
 * HOW: Leaves the object out if it is off the screen. One of four steps is
 * picked by the place along the way it goes, in units of 8 pixels. Going up or
 * down the bird is one column wide and has a small piece that sways; going left
 * or right it is two wide, and the rider sits 3 pixels back from the middle and
 * shows both halves. The step tables of the rider's bob are shared by left and
 * right. The rider is sent below the picture if bit 7 of the object's second flag
 * byte is clear.
 * WAITS: no.
 * Entry: a, only its high byte counts; the object's offset. Exit: as the next
 * object's drawing leaves it.
 */
u16 ObjectDrawChocobo(u16 a, u16 object)
{
    u16 tile_row = W(HI(a), rd8(object_tile_slot + object));
    u8 tile = rd8(tile_slot_tiles + tile_row);
    wr8(field_scratch_1, tile);
    wr8(field_scratch_2, (u8)(tile + 2));
    u16 step = W(HI(a), travelled(object) >> 2 & 6);

    u16 left = screen_column(object);
    wr16(field_scratch_4, left);
    wr16(field_scratch_3, (u16)(left + 8));
    if (!place_rows(object, 4, 0x1C)) {
        return SpriteBuildLoopEnd();
    }
    if (beside_screen()) {
        return SpriteBuildLoopEnd();
    }
    take_slot();

    u8 facing = rd8(object_facing + rd16(current_object));
    u16 slot;
    switch (facing) {
    case FACING_UP:
        wr16(field_scratch_pointer, rd16(field_scratch_3));
        slot = rd16(middle_sprite_slot);
        ObjectSetNinthBitLower(0, slot);
        ObjectSetNinthBitUpper(0, (u16)(slot + 4));
        ObjectSetNinthBitUpper(0, (u16)(slot + 8));
        draw_chocobo_lengthwise(&CHOCOBO_BEHIND, step);
        break;
    case FACING_DOWN:
        wr16(field_scratch_pointer, rd16(field_scratch_3));
        slot = rd16(middle_sprite_slot);
        ObjectSetNinthBitUpper(0, slot);
        ObjectSetNinthBitLower(0, slot);
        ObjectSetNinthBitUpper(0, (u16)(slot + 4));
        ObjectSetNinthBitUpper(0, (u16)(slot + 8));
        draw_chocobo_lengthwise(&CHOCOBO_FRONT, step);
        break;
    case FACING_RIGHT:
        draw_chocobo_sideways(&CHOCOBO_RIGHT, step, (u16)-3, OVER_MAP_MIRRORED);
        break;
    default:
        draw_chocobo_sideways(&CHOCOBO_LEFT, step, 3, OVER_MAP);
        break;
    }
    return SpriteBuildLoopEnd();
}

/* Puts one sprite's ninth column bit, from bit 0 of $2B, into its group's
   table of high bits, and makes the sprite a small one. */
static void set_ninth_bit(u32 high_bits, u16 a, u16 slot)
{
    bool past_edge = rd8(field_scratch_pointer + 1) & 1;
    u16 at = W(HI(a), rd8(sprite_high_byte + slot));
    u8 bits = rd8(high_bits + at);
    bits &= rd8(sprite_high_clear + slot);
    if (past_edge) {
        bits |= rd8(sprite_ninth_bit + slot);
    }
    wr8(high_bits + at, bits);
}

/*
 * @routine C0:6721 ObjectSetNinthBitUpper
 * WHAT IT DOES: Sets the ninth bit of the column of a sprite in the group at
 * $0340.
 * HOW: The hardware keeps two extra bits of each sprite, four sprites to a byte.
 * Three tables made beforehand give, for a sprite's offset, which byte it is in, the
 * mask that clears its two bits, and its ninth bit alone. The registers are saved
 * and put back.
 * WAITS: no.
 * Entry: a, only its high byte counts (high byte of the index into the bits); the
 * sprite's offset; the column at $2A. Exit: nothing.
 */
void ObjectSetNinthBitUpper(u16 a, u16 slot)
{
    set_ninth_bit(sprite_high_bits + 4, a, slot);
}

/*
 * @routine C0:674C ObjectSetNinthBitLower
 * WHAT IT DOES: Sets the ninth bit of the column of a sprite in the group at
 * $0400.
 * HOW: The same as for the group at $0340, with that group's part of the
 * table of high bits.
 * WAITS: no.
 * Entry: a, only its high byte counts; the sprite's offset; the column at $2A.
 * Exit: nothing.
 */
void ObjectSetNinthBitLower(u16 a, u16 slot)
{
    set_ninth_bit(sprite_high_bits + 16, a, slot);
}
