/* Building the frame's sprites from the objects. */
#include "ff6.h"

enum {
    NO_OBJECT = 0x07B0,
    OBJECTS_AT_ONCE = 24,
    OFF_SCREEN = 0xEF           /* a line below the picture */
};

/*
 * @routine C0:56E3 SpriteMakeHighBitTables
 * WHAT IT DOES: Makes three tables that find a sprite's bits in the part of
 * the sprite table that has two bits for each: which byte, a mask to clear
 * the ninth bit of x, and the bit to set.
 * HOW: The index is the sprite's offset, four bytes to a sprite. $7800 has
 * the byte, a new one every 16; $7900 and $7A00 repeat the 16 bytes at
 * C0:571C and C0:572C.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 SpriteMakeHighBitTables(void)
{
    u16 at = rd16(zero_word);
    u16 i;
    u8 byte = 0;

    do {
        for (i = 16; i != 0; i--) {
            wr8(sprite_high_byte + at, byte);
            at++;
        }
        byte++;
    } while (at != 0x0100);

    at = rd16(zero_word);
    do {
        for (i = rd16(zero_word); i != 16; i++) {
            wr8(sprite_high_clear + at, rd8(sprite_high_masks + i));
            wr8(sprite_ninth_bit + at, rd8(sprite_high_sets + i));
            at++;
        }
    } while (at != 0x0100);
    return 0;
}

/*
 * @routine C0:5938 SpriteOrderLeaderHalves
 * WHAT IT DOES: Moves the leader's two sprites from their usual place to one
 * that puts them right against a bridge.
 * HOW: The leader is drawn first and has the last sprite of the middle group:
 * the upper half at $03DC, the lower at $049C. The lower half always goes to
 * $04BC. The upper goes to $03F8, in front, or $04B8, behind, as $B4 says.
 * What is left over goes off the screen: a whole word $EFEF for x and y. When
 * the leader is hidden or on a vehicle all four places go off the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SpriteOrderLeaderHalves(void)
{
    enum { AWAY = OFF_SCREEN << 8 | OFF_SCREEN };
    u16 leader = rd16(leader_object);

    if ((rd8(object_look + leader) & 0x60) != 0 || (rd8(object_flags + leader) & 0x80) == 0) {
        wr8(sprite_table + 441, OFF_SCREEN);
        wr8(sprite_table + 445, OFF_SCREEN);
        wr8(sprite_table + 249, OFF_SCREEN);
        wr8(sprite_table + 253, OFF_SCREEN);
        return;
    }

    if (rd16(leader_head_sprite) == 0x00F8) {
        wr16(sprite_table + 248, rd16(sprite_table + 220));
        wr16(sprite_table + 250, rd16(sprite_table + 222));
        wr16(sprite_table + 444, rd16(sprite_table + 412));
        wr16(sprite_table + 446, rd16(sprite_table + 414));
        wr16(sprite_table + 440, AWAY);
        wr16(sprite_table + 252, AWAY);
    } else {
        wr16(sprite_table + 440, rd16(sprite_table + 220));
        wr16(sprite_table + 442, rd16(sprite_table + 222));
        wr16(sprite_table + 444, rd16(sprite_table + 412));
        wr16(sprite_table + 446, rd16(sprite_table + 414));
        wr16(sprite_table + 248, AWAY);
        wr16(sprite_table + 252, AWAY);
    }
    wr16(sprite_table + 220, AWAY);
    wr16(sprite_table + 412, AWAY);
}

/*
 * @routine C0:5A2D SpriteBuildAll
 * WHAT IT DOES: Builds this frame's sprites from the objects.
 * HOW: Moves all 128 sprites off the screen and clears their high bits
 * through the work RAM port. Then six objects of the 24 picture places, a
 * different six on each of four frames, take over the picture chosen for
 * them; the same six have it copied to video RAM. The three groups of sprites
 * get their upper ends: $A0 at $D4 for the usual one, $20 at $D6 and $D8 for
 * those drawn over and under it. Then the loop over the objects starts.
 * WAITS: no.
 * Entry: A, whose high byte takes part in two indexes and is 0 in the game.
 * Exit: A 0.
 */
u16 SpriteBuildAll(u16 a)
{
    u8 high = HI(a);
    u8 frame;
    int i;

    wr16(WMADDL, PTR(sprite_table));
    wr8(WMADDH, 0);
    for (i = 0; i < 0x0200; i++) {
        wr8(WMDATA, OFF_SCREEN);
    }
    wr16(WMADDL, PTR(sprite_high_bits));
    wr8(WMADDH, 0);
    for (i = 0; i < 0x20; i++) {
        wr8(WMDATA, 0);
    }

    wr8(object_list_left, 6);
    frame = rd8(object_frame_count) & 0x03;
    wr8(object_list_place, rd8(frame_first_slot + W(high, frame)));
    do {
        u8 slot = rd8(object_list_place);
        u16 object = rd16(tile_slot_objects + W(high, slot));

        if (object != NO_OBJECT) {
            wr8(object_pose_drawn + object, rd8(object_pose + object));
        }
        inc8(object_list_place);
        inc8(object_list_place);
    } while (dec8(object_list_left) != 0);

    wr16(middle_sprite_slot, 0x00A0);
    wr16(front_sprite_slot, 0x0020);
    wr16(back_sprite_slot, 0x0020);
    wr8(object_list_left, OBJECTS_AT_ONCE);
    wr8(object_list_place, 0);
    return SpriteBuildNext(W(high, OBJECTS_AT_ONCE));
}

/*
 * @routine C0:5AEB SpriteBuildNext
 * WHAT IT DOES: Takes the next object on the list and sends it to the routine
 * that draws its kind.
 * HOW: Goes past places after the list's end and hidden objects. The special
 * kind has $80 in the top three bits of $0868. Else, unless the object goes
 * by the clock, the bits $60 are the vehicle, and each of the three has a
 * routine of its own.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the index and is 0 in the game.
 * Exit: A 0.
 */
u16 SpriteBuildNext(u16 a)
{
    u8 high = HI(a);
    u8 place = rd8(object_list_place);
    u8 vehicle;
    u16 object;

    if (place >= rd8(object_list_length)) {
        return SpriteBuildLoopEnd();
    }
    wr8(current_object, rd8(leader_object + W(high, place)));
    wr8(current_object + 1, rd8(leader_object + 1 + W(high, place)));
    object = rd16(current_object);
    if ((rd8(object_flags + object) & 0x80) == 0) {
        return SpriteBuildLoopEnd();
    }
    if ((rd8(object_look + object) & 0xE0) == 0x80) {
        return ObjectDrawSpecial(W(high, 0x80), object);
    }
    if (rd8(object_draw_flags + object) & 0x20) {
        return SpriteBuildPerson(object);
    }
    vehicle = rd8(object_look + object) & 0x60;
    switch (vehicle) {
    case 0x00:
        return SpriteBuildPerson(object);
    case 0x20:
        return ObjectDrawChocobo(W(high, vehicle), object);
    case 0x40:
        return ObjectDrawWalkingArmor(W(high, vehicle), object);
    default:
        return ObjectDrawRaft(W(high, vehicle), object);
    }
}

/*
 * @routine C0:5B34 SpriteBuildLoopEnd
 * WHAT IT DOES: Goes on to the next object, 24 times in all, then puts the
 * leader's sprites in order.
 * HOW: Two bytes on at $DC, one less at $DE. Every drawing routine ends here.
 * WAITS: no.
 * Entry: nothing. Exit: A 0.
 */
u16 SpriteBuildLoopEnd(void)
{
    inc8(object_list_place);
    inc8(object_list_place);
    if (dec8(object_list_left) != 0) {
        return SpriteBuildNext(0);
    }
    SpriteOrderLeaderHalves();
    return 0;
}

/* One group of sprites: the upper and the lower halves of its objects. */
struct sprite_group {
    u32 used_to;                        /* the word that says how far it is filled */
    u32 upper_x, upper_y, upper_tile;
    u32 lower_x, lower_y, lower_tile;
    u32 upper_bits, lower_bits;         /* the ninth bits of x */
};

/* Works out where an object is on the screen: x at $1E, the upper half's y at
   $22, the lower's at $24, the line below at $26. False if it is off it. */
static bool find_on_screen(u16 y, u32 scroll_x, u32 scroll_y)
{
    u16 v = rd16(object_y + y);

    v = (u16)(v - rd16(scroll_y) - 1);  /* the carry is clear: one more off */
    v = (u16)(v - rd16(shake_objects));
    v = (u16)(v - rd16(object_height + y));
    wr16(field_scratch_6, v);
    v = (u16)(v - 0x10);
    wr16(field_scratch_5, v);
    v = (u16)(v + 0x20);
    wr16(field_scratch_7, v);
    v = rd16(object_x + y);
    v = (u16)(v - rd16(scroll_x));
    v = (u16)(v + 8);
    wr16(field_scratch_3, v);
    if (HI(v + 8) != 0) {
        return false;
    }
    return rd8(field_scratch_7 + 1) == 0;
}

/* Clears or sets the ninth bit of x for the sprite at `sprite`. */
static void put_high_bit(u32 bits, u16 sprite, bool set)
{
    u8 v = rd8(bits);

    v &= rd8(sprite_high_clear + sprite);
    if (set) {
        v |= rd8(sprite_ninth_bit + sprite);
    }
    wr8(bits, v);
}

/* Adds the object at $1A to $26 to a group, below what is there. */
static void add_to_group(const struct sprite_group *group)
{
    u16 sprite = (u16)(rd16(group->used_to) - 4);
    u8 v;
    bool set;

    wr16(group->used_to, sprite);
    wr16(group->upper_tile + sprite, rd16(field_scratch_1));
    wr16(group->lower_tile + sprite, rd16(field_scratch_2));
    v = rd8(field_scratch_3);
    wr8(group->upper_x + sprite, v);
    wr8(group->lower_x + sprite, v);
    wr8(group->upper_y + sprite, rd8(field_scratch_5));
    wr8(group->lower_y + sprite, rd8(field_scratch_6));
    v = rd8(sprite_high_byte + sprite);
    set = rd8(field_scratch_3 + 1) & 1;
    put_high_bit(group->upper_bits + v, sprite, set);
    put_high_bit(group->lower_bits + v, sprite, set);
}

/*
 * @routine C0:5B8B SpriteBuildPerson
 * WHAT IT DOES: Makes the two sprites of an ordinary object, an upper and a
 * lower half of 16 by 16 each.
 * HOW: The place on the screen is the object's less the scroll of its layer,
 * less the shift at $7F and the height of a jump, one line up. Objects that
 * are off the screen are left out. The tile comes from the object's picture
 * place, the lower half's two further on; the attributes from the picture,
 * with palette and priority from the object. $088C's top bits choose the
 * group: the usual one, one drawn over it, or one drawn under it. A group is
 * filled downwards, so who comes first on the list has the highest sprites.
 * WAITS: no.
 * Entry: Y the object. Exit: A 0.
 */
u16 SpriteBuildPerson(u16 y)
{
    static const struct sprite_group middle = {
        middle_sprite_slot, sprite_table + 64, sprite_table + 65, sprite_table + 66, sprite_table + 256, sprite_table + 257, sprite_table + 258, sprite_high_bits + 4, (sprite_high_bits + 16)
    };
    static const struct sprite_group over = {
        front_sprite_slot, sprite_table, sprite_table + 1, sprite_table + 2, sprite_table + 32, sprite_table + 33, sprite_table + 34, sprite_high_bits, (sprite_high_bits + 2)
    };
    static const struct sprite_group under = {
        back_sprite_slot, sprite_table + 448, sprite_table + 449, sprite_table + 450, sprite_table + 480, sprite_table + 481, sprite_table + 482, sprite_high_bits + 28, (sprite_high_bits + 30)
    };
    bool shown;
    u8 picture, slot, tile, v;

    if (rd8(object_movement + y) & 0x80) {
        shown = find_on_screen(y, layer2_scroll_x, layer2_scroll_y);
    } else {
        shown = find_on_screen(y, layer1_scroll_x, layer1_scroll_y);
    }
    if (!shown) {
        return SpriteBuildLoopEnd();
    }

    picture = rd8(object_pose_drawn + y);
    v = rd8(pose_upper_attributes + picture);
    v |= rd8(object_upper_attributes + y);
    wr8(field_scratch_1 + 1, v);
    v = rd8(pose_lower_attributes + picture);
    v |= rd8(object_lower_attributes + y);
    wr8(field_scratch_2 + 1, v);
    slot = rd8(object_tile_slot + y);
    tile = rd8(tile_slot_tiles + slot);
    wr8(field_scratch_1, tile);
    wr8(field_scratch_2, (u8)(tile + 2));

    switch (rd8(object_draw_flags + y) & 0xC0) {
    case 0x00:
        add_to_group(&middle);
        break;
    case 0x40:
        add_to_group(&over);
        break;
    default:
        add_to_group(&under);
        break;
    }
    return SpriteBuildLoopEnd();
}
