/* What goes into video RAM and the palettes for the objects when a map is loaded. */
#include "ff6.h"

enum {
    VRAM_OBJECTS = 0x7000,      /* word address of the graphics loaded per map */
    VRAM_ROW = 0x0100,          /* one row of 16 tiles, in words */
    PORTRAIT_TILES = 25,
    PORTRAIT_BANK = 0xED,
    TILE_BYTES = 0x20,
    OBJECT_SIZE = 41,
    FIRST_NPC = 0x0290
};

/*
 * @routine C0:50EB FieldLoadObjectPalettes
 * WHAT IT DOES: Loads the objects' eight palettes.
 * HOW: 256 bytes from E6:8000 go to the object half of both palette copies,
 * at $7300 and at $7500.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadObjectPalettes(void)
{
    u16 i;

    for (i = rd16(zero_word); i != 0x0100; i++) {
        u8 v = rd8(object_colour_sets + i);

        wr8(object_colours_kept + i, v);
        wr8(object_colours + i, v);
    }
}

/*
 * @routine C0:5104 FieldLoadPortrait
 * WHAT IT DOES: Loads a character's portrait for showing on the map, if an
 * event has asked for one.
 * HOW: Flag $40 of $1EB8 asks, $0795 is the portrait's number. Its 32 palette
 * bytes go to the last object palette, 4 KB of video RAM at $7000 are cleared
 * from the zero byte at $0000, then its 25 tiles go in one at a time: the
 * table at C0:51DA says which tile of the packed picture comes next, the one
 * at C0:51F3 which of video RAM's tiles it becomes, so that the picture lies
 * there as a square of 5 by 5.
 * WAITS: no.
 * Entry: A, whose high byte is added to the palette's place by the swap and
 * is 0 in the game. Exit: nothing.
 */
void FieldLoadPortrait(u16 a)
{
    u16 from, i;

    if ((rd8(event_flags + 56) & 0x40) == 0) {
        return;
    }
    from = W(rd8(portrait_number), HI(a)) >> 3;
    for (i = rd16(zero_word); i != TILE_BYTES; i++, from++) {
        wr8(object_colours + 224 + i, rd8(portrait_palettes + from));
    }

    wr8(MDMAEN, 0);
    wr16(VMADDL, VRAM_OBJECTS);
    wr8(VMAIN, 0x80);
    wr8(DMAP0, 0x09);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, 0x0000);
    wr8(A1B0, 0);
    wr8(DASB0, 0);
    wr16(DAS0L, 0x1000);
    wr8(MDMAEN, 1);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x41);

    i = (u8)(rd8(portrait_number) << 1);
    wr16(field_scratch_pointer, rd16(portrait_places + i));
    for (i = rd16(zero_word); i != PORTRAIT_TILES; i++) {
        u16 at = (u16)(rd8(portrait_tile_order + i) * TILE_BYTES);

        at = (u16)(at + rd16(field_scratch_pointer));
        wr16(A1T0L, at);
        wr8(A1B0, PORTRAIT_BANK);
        wr16(DAS0L, TILE_BYTES);
        at = (u16)(rd8(portrait_vram_tiles + i) << 4);
        wr16(VMADDL, (u16)(at + VRAM_OBJECTS));
        wr8(MDMAEN, 1);
    }
}

/*
 * @routine C0:5454 ObjectLoadSpecialGraphicsAll
 * WHAT IT DOES: Loads the graphics of every map object of the special kind.
 * HOW: The special ones have $80 and nothing else in the top three bits of
 * $0868. Goes through as many objects as the map brought, from the first
 * after the 16 characters.
 * WAITS: no.
 * Entry: A, whose high byte comes back when the map has no objects. Exit: A
 * the number of objects.
 */
u16 ObjectLoadSpecialGraphicsAll(u16 a)
{
    u8 done = 0;
    u16 object = FIRST_NPC;

    if (rd8(map_object_count) == 0) {
        return W(HI(a), 0);
    }
    do {
        if ((rd8(object_look + object) & 0xE0) == 0x80) {
            ObjectLoadSpecialGraphics(0x80, object);
        }
        object = (u16)(object + OBJECT_SIZE);
        done++;
    } while (done != rd8(map_object_count));
    return done;
}

/* The pictures of one special object: (field_scratch_1 + 1) of them, each `rows` rows of
   tiles high, `bytes` to a row, `next` words on from the one before. */
static void load_pictures(u16 rows, u16 bytes, u16 next)
{
    wr8(DMAP0, 0x41);
    wr8(VMAIN, 0x80);
    wr8(BBAD0, LO(VMDATAL));
    do {
        u16 row;

        wr16(field_scratch_pointer_2, rd16(vram_send_to));
        for (row = rows; row != 0; row--) {
            bool carry = false;
            u16 from;

            wr8(MDMAEN, 0);
            wr16(VMADDL, rd16(field_scratch_pointer_2));
            wr16(A1T0L, rd16(field_scratch_pointer));
            wr8(A1B0, rd8(field_scratch_pointer + 2));
            wr16(DAS0L, bytes);
            wr8(MDMAEN, 1);
            wr16(field_scratch_pointer_2, (u16)(rd16(field_scratch_pointer_2) + VRAM_ROW));
            from = add16(rd16(field_scratch_pointer), bytes, &carry);
            wr16(field_scratch_pointer, from);
            wr8(field_scratch_pointer + 2, add8(0, rd8(field_scratch_pointer + 2), &carry));
        }
        wr16(vram_send_to, (u16)(rd16(vram_send_to) + next));
    } while (dec8(field_scratch_1 + 1) != 0);
}

/*
 * @routine C0:547E ObjectLoadSpecialGraphics
 * WHAT IT DOES: Loads the pictures of one special map object into video RAM.
 * HOW: The graphics number at $0879 picks the 24-bit source from C0:D0F2 and
 * C0:D23C. The object's byte $0889 says where in video RAM it goes, in steps
 * of two tiles from $7000, and its top bit becomes the walking bit of $0868.
 * Bits $18 of $088C are the number of pictures less one. A picture is 2 by 2
 * tiles, or 4 by 4 when $087C has $20 set. The low bytes of the source and of
 * both video addresses are kept at $2A, $2D and $3B.
 * WAITS: no.
 * Entry: A, whose high byte takes part in the graphics index and is 0 in the
 * game; Y the object. Exit: nothing.
 */
void ObjectLoadSpecialGraphics(u16 a, u16 y)
{
    u16 graphics, to;
    u8 v;

    set8(object_movement + y, 0x10);
    graphics = (u16)(W(HI(a), rd8(object_picture_set + y)) << 1);
    wr16(field_scratch_pointer, rd16(picture_set_low + graphics));
    wr8(field_scratch_pointer + 2, rd8(picture_set_bank + graphics));

    wr8(field_scratch_1 + 1, rd8(object_event + y) >> 7);
    v = rd8(object_look + y) & 0xFE;
    v |= rd8(field_scratch_1 + 1);
    wr8(object_look + y, v);
    to = (u16)((rd8(object_event + y) & 0x7F) << 5);
    wr16(vram_send_to, (u16)(to + VRAM_OBJECTS));
    wr8(field_scratch_1 + 1, (u8)(((rd8(object_draw_flags + y) & 0x18) >> 3) + 1));

    if ((rd8(object_movement + y) & 0x20) == 0) {
        load_pictures(2, 0x40, 0x20);
    } else {
        load_pictures(4, 0x80, 0x40);
    }
}

/*
 * @routine C0:566A ObjectClearPlaceMap
 * WHAT IT DOES: Empties the map of who stands where.
 * HOW: Fills the 16 KB at $7E:2000 with $FF through the work RAM port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectClearPlaceMap(void)
{
    u16 left;

    wr16(WMADDL, 0x2000);
    wr8(WMADDH, 0);
    for (left = 0x4000; left != 0; left--) {
        wr8(WMDATA, 0xFF);
    }
}

/*
 * @routine C0:567F FieldLoadCommonObjectTiles
 * WHAT IT DOES: Loads the tiles all maps share for their objects.
 * HOW: One transfer of 7 KB from D8:3000 to video RAM $7200.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldLoadCommonObjectTiles(void)
{
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x7200);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, 0x3000);
    wr8(A1B0, 0xD8);
    wr8(DASB0, 0xD8);
    wr16(DAS0L, 0x1C00);
    wr8(MDMAEN, 1);
}

/*
 * @routine C0:56B1 FieldClearObjectTiles
 * WHAT IT DOES: Clears the first half of the objects' video RAM.
 * HOW: One transfer of 8 KB to video RAM $6000, all from the byte at $81, which
 * is set to zero first and does not advance.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldClearObjectTiles(void)
{
    wr8(vram_clear_byte, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x6000);
    wr8(DMAP0, 0x09);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, PTR(vram_clear_byte));
    wr8(A1B0, 0);
    wr8(DASB0, 0);
    wr16(DAS0L, 0x2000);
    wr8(MDMAEN, 1);
}
